// SPDX-License-Identifier: MIT
// PowerFinger — PAW3204 optical sensor driver
//
// Bit-banged 2-wire serial via hal_gpio. Not SPI — the PAW3204 uses a
// proprietary protocol with a bidirectional SDIO line.

#include "sensor_interface.h"
#include "sensor_paw3204.h"
#include "hal_gpio.h"
#include "hal_timer.h"

#ifdef ESP_PLATFORM
#include "esp_log.h"
#include "sdkconfig.h"
static const char *TAG = "paw3204";
#define LOG_I(...) ESP_LOGI(TAG, __VA_ARGS__)
#define LOG_E(...) ESP_LOGE(TAG, __VA_ARGS__)
// Use ROM delay for sub-millisecond timing
#include "rom/ets_sys.h"
#define delay_us(us) ets_delay_us(us)
#else
#define LOG_I(...) (void)0
#define LOG_E(...) (void)0
#define delay_us(us) (void)0
#endif

#define PIN_SCLK ((hal_pin_t)CONFIG_POWERFINGER_SENSOR_SCLK_PIN)
#define PIN_SDIO ((hal_pin_t)CONFIG_POWERFINGER_SENSOR_SDIO_PIN)

#define RESYNC_CLOCKS 20
#define RESYNC_SETTLE_US 10
#define WAKE_SETTLE_MS 10

static bool s_identified;
static bool s_output;

// Change direction only at phase boundaries. Never clock a register read
// past a failed turnaround, when the host may still be driving the line.
static bool set_output(bool output)
{
    if (output == s_output) return true;
    if (hal_gpio_init(PIN_SDIO, output ? HAL_GPIO_OUTPUT : HAL_GPIO_INPUT_PULLUP) != HAL_OK) {
        return false;
    }
    s_output = output;
    return true;
}

static bool clock_bit(uint8_t *input)
{
    if (hal_gpio_set(PIN_SCLK, true) != HAL_OK) return false;
    delay_us(PAW3204_T_SCLK_HIGH_US);
    if (input) *input = (uint8_t)((*input << 1) | hal_gpio_get(PIN_SDIO));
    if (hal_gpio_set(PIN_SCLK, false) != HAL_OK) return false;
    delay_us(PAW3204_T_SCLK_LOW_US);
    return true;
}

static bool synchronize(void)
{
    if (!set_output(true) || hal_gpio_set(PIN_SDIO, true) != HAL_OK) return false;
    for (unsigned i = 0; i < RESYNC_CLOCKS; ++i) {
        if (!clock_bit(NULL)) return false;
    }
    return true;
}

static bool write_byte(uint8_t data)
{
    if (!set_output(true)) return false;
    for (uint8_t mask = 0x80; mask; mask >>= 1) {
        if (hal_gpio_set(PIN_SDIO, (data & mask) != 0) != HAL_OK) return false;
        delay_us(PAW3204_T_SDIO_SETUP_US);
        if (!clock_bit(NULL)) return false;
    }
    return true;
}

static bool read_register(uint8_t address, uint8_t *value)
{
    if (!write_byte(address & 0x7f) || !set_output(false)) return false;
    delay_us(PAW3204_T_READ_DELAY_US);
    uint8_t byte = 0;
    for (unsigned i = 0; i < 8; ++i) {
        if (!clock_bit(&byte)) return false;
    }
    delay_us(PAW3204_T_RESYNC_US);
    *value = byte;
    return true;
}

static bool write_register(uint8_t address, uint8_t value)
{
    if (!write_byte(address | 0x80)) return false;
    delay_us(PAW3204_T_WRITE_DELAY_US);
    if (!write_byte(value)) return false;
    delay_us(PAW3204_T_RESYNC_US);
    return true;
}

static bool set_configuration(uint8_t value)
{
    if (!write_register(PAW3204_REG_WRITE_PROTECT, PAW3204_WRITE_PROTECT_UNLOCK)) return false;
    bool written = write_register(PAW3204_REG_CONFIG, value);
    // Attempt to restore protection even if the configuration write failed.
    bool locked = write_register(PAW3204_REG_WRITE_PROTECT, PAW3204_WRITE_PROTECT_LOCK);
    return written && locked;
}

static bool product_matches(void)
{
    uint8_t id;
    return read_register(PAW3204_REG_PRODUCT_ID, &id) && id == PAW3204_PRODUCT_ID;
}

// Reading both deltas clears the motion registers, including after wake.
static bool read_motion(uint8_t *motion, uint8_t *dx, uint8_t *dy)
{
    return read_register(PAW3204_REG_MOTION, motion) &&
           read_register(PAW3204_REG_DELTA_X, dx) &&
           read_register(PAW3204_REG_DELTA_Y, dy);
}

static hal_status_t discard_motion(void)
{
    uint8_t motion, dx, dy;
    return read_motion(&motion, &dx, &dy) ? HAL_OK : HAL_ERR_IO;
}

hal_status_t sensor_init(void)
{
    s_identified = false;
    s_output = false;
    if (hal_gpio_init(PIN_SCLK, HAL_GPIO_OUTPUT) != HAL_OK ||
        hal_gpio_set(PIN_SCLK, false) != HAL_OK || !set_output(true)) return HAL_ERR_IO;

    hal_timer_delay_ms(PAW3204_T_POWERUP_MS);
    if (!synchronize()) return HAL_ERR_IO;
    delay_us(RESYNC_SETTLE_US);

    uint8_t revision;
    if (!product_matches() || !read_register(PAW3204_REG_PRODUCT_ID2, &revision) ||
        (revision & PAW3204_PRODUCT_ID2_MASK) != PAW3204_PRODUCT_ID2_TJ3L) {
        LOG_E("PAW3204 TJ3L identification failed");
        return HAL_ERR_IO;
    }
    s_identified = true;
    // The R30 sensor supply stays on through an MCU deep-sleep reset.
    if (!set_configuration(PAW3204_CONFIG_DEFAULT)) return HAL_ERR_IO;
    LOG_I("PAW3204 TJ3L detected");
    return discard_motion();
}

hal_status_t sensor_read(sensor_reading_t *out)
{
    if (!out) return HAL_ERR_INVALID_ARG;
    uint8_t motion, dx, dy, quality;
    if (!s_identified || !read_motion(&motion, &dx, &dy) ||
        !read_register(PAW3204_REG_IMAGE_QUALITY, &quality)) return HAL_ERR_IO;

    // Disconnected SDIO can look like continuous movement of -1 on both axes.
    bool all_high = (motion & dx & dy & quality) == 0xff;
    bool all_low = (motion | dx | dy | quality) == 0;
    if ((all_high || all_low) && !product_matches()) return HAL_ERR_IO;

    *out = (sensor_reading_t) {
        .dx = (int8_t)dx,
        .dy = (int8_t)dy,
        .surface_confidence = quality,
        .motion_detected = (motion & 0x80) != 0,
    };
    return HAL_OK;
}

hal_status_t sensor_power_down(void)
{
    if (!s_identified) return HAL_ERR_NOT_FOUND;
    return set_configuration(PAW3204_CONFIG_DEFAULT | PAW3204_CONFIG_POWER_DOWN)
        ? HAL_OK : HAL_ERR_IO;
}

hal_status_t sensor_wake(void)
{
    if (!s_identified || !synchronize()) return HAL_ERR_IO;
    hal_timer_delay_ms(WAKE_SETTLE_MS);
    if (!set_configuration(PAW3204_CONFIG_DEFAULT) || !product_matches()) return HAL_ERR_IO;
    return discard_motion();
}

bool sensor_needs_bias_calibration(void)
{
    return false;
}
