// SPDX-License-Identifier: MIT
// PowerFinger — PAW3204 optical sensor driver
//
// Bit-banged 2-wire serial via hal_gpio. Not SPI — the PAW3204 uses a
// proprietary protocol with a bidirectional SDIO line.

#include "sensor_interface.h"
#include "sensor_paw3204.h"
#include "hal_gpio.h"
#include "hal_timer.h"
#include "ring_config.h"
#ifdef CONFIG_POWERFINGER_P1
#include "p1_startup.h"
#endif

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

// The sensor can still be driving D0 at the end of a read. Give it the
// falling edge and a low interval before enabling the host driver again.
static bool falling_edge(void)
{
    if (hal_gpio_set(PIN_SCLK, false) != HAL_OK) return false;
    delay_us(PAW3204_T_SCLK_LOW_US);
    return true;
}

static bool rising_edge(void)
{
    if (hal_gpio_set(PIN_SCLK, true) != HAL_OK) return false;
    delay_us(PAW3204_T_SCLK_HIGH_US);
    return true;
}

static bool write_byte(uint8_t data)
{
    for (uint8_t mask = 0x80; mask; mask >>= 1) {
        if (!falling_edge() || !set_output(true)) return false;
        if (hal_gpio_set(PIN_SDIO, (data & mask) != 0) != HAL_OK) return false;
        delay_us(PAW3204_T_SDIO_SETUP_US);
        if (!rising_edge()) return false;
    }
    return true;
}

static bool read_register(uint8_t address, uint8_t *value)
{
    if (!write_byte(address & 0x7f)) return false;
    // Hold through the last address high, then release BEFORE the falling
    // edge that launches D7 (PAW3204 family Fig. 9, notes A and B).
    delay_us(PAW3204_T_READ_HOLD_US);
    if (!set_output(false)) return false;
    uint8_t byte = 0;
    for (unsigned i = 0; i < 8; ++i) {
        if (!falling_edge() || !rising_edge()) return false;
        byte = (uint8_t)((byte << 1) | hal_gpio_get(PIN_SDIO));
    }
    delay_us(PAW3204_T_WORD_GUARD_US);
    *value = byte;
    return true;
}

#ifndef CONFIG_POWERFINGER_P1
static bool write_register(uint8_t address, uint8_t value)
{
    if (!write_byte(address | 0x80)) return false;
    delay_us(PAW3204_T_WRITE_DELAY_US);
    if (!write_byte(value)) return false;
    delay_us(PAW3204_T_WORD_GUARD_US);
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
#endif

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

static hal_status_t prepare_bus(void)
{
    s_identified = false;
    s_output = false;
    // One low pulse followed by the caller's high, quiet startup interval.
    // Never clock a string of ones into a device in an unknown serial phase.
    if (hal_gpio_init(PIN_SDIO, HAL_GPIO_INPUT_PULLUP) != HAL_OK ||
        hal_gpio_init(PIN_SCLK, HAL_GPIO_OUTPUT) != HAL_OK ||
        !rising_edge() || !falling_edge()) return HAL_ERR_IO;
    delay_us(PAW3204_T_RESYNC_US);
    if (!rising_edge()) return HAL_ERR_IO;
    return HAL_OK;
}

static hal_status_t identify(void)
{
    uint8_t revision;
    if (!product_matches() || !read_register(PAW3204_REG_PRODUCT_ID2, &revision) ||
        (revision & PAW3204_PRODUCT_ID2_MASK) != PAW3204_PRODUCT_ID2_TJ3L) {
        LOG_E("PAW3204 TJ3L identification failed");
        return HAL_ERR_IO;
    }
#ifdef CONFIG_POWERFINGER_P1
    // P1 switches the rail. Verify a fresh reset instead of issuing any
    // configuration writes with the unqualified optical kit.
    uint8_t config;
    if (!read_register(PAW3204_REG_CONFIG, &config) || config != PAW3204_CONFIG_DEFAULT)
        return HAL_ERR_IO;
#else
    // The R30 sensor supply stays on through an MCU deep-sleep reset.
    if (!set_configuration(PAW3204_CONFIG_DEFAULT)) return HAL_ERR_IO;
#endif
    hal_status_t ready = discard_motion();
    if (ready == HAL_OK) {
        s_identified = true;
        LOG_I("PAW3204 TJ3L detected");
    }
    return ready;
}

#ifdef CONFIG_POWERFINGER_P1
hal_status_t p1_sensor_prepare(uint32_t *quiet_ms)
{
    *quiet_ms = PAW3204_T_POWERUP_MS;
    return prepare_bus();
}

hal_status_t p1_sensor_probe(void)
{
    return identify();
}
#else
hal_status_t sensor_init(void)
{
    if (prepare_bus() != HAL_OK ||
        hal_timer_delay_ms(PAW3204_T_POWERUP_MS) != HAL_OK) return HAL_ERR_IO;
    return identify();
}
#endif

static hal_status_t serial_fault(void)
{
#ifdef CONFIG_POWERFINGER_P1
    // A failed turnaround leaves the phase unknown. Quiesce the bus now
    // and wait for a fresh switched-rail probe before any more clocks.
    if (sensor_power_down() != HAL_OK) LOG_E("failed to release optical lines");
#endif
    return HAL_ERR_IO;
}

hal_status_t sensor_read(sensor_reading_t *out)
{
    if (!out) return HAL_ERR_INVALID_ARG;
    *out = (sensor_reading_t){0};
    uint8_t motion, dx, dy, quality;
    if (!s_identified) return HAL_ERR_IO;
    if (!read_motion(&motion, &dx, &dy) ||
        !read_register(PAW3204_REG_IMAGE_QUALITY, &quality)) return serial_fault();
#ifdef CONFIG_POWERFINGER_CAPTURE
    out->probe[0] = (sensor_probe_t){(int8_t)dx, (int8_t)dy, 0, motion, 0};
#endif

    // Disconnected SDIO can look like continuous movement of -1 on both axes.
    bool all_high = (motion & dx & dy & quality) == 0xff;
    bool all_low = (motion | dx | dy | quality) == 0;
    if ((all_high || all_low) && !product_matches()) return serial_fault();
#ifdef CONFIG_POWERFINGER_P1
    if ((motion & PAW3204_OVERFLOW) ||
        (!(motion & PAW3204_MOTION) && (dx || dy))) return HAL_ERR_REJECTED;
#endif

    // Widen before inversion so -128 does not turn back into -128.
#ifdef CONFIG_POWERFINGER_OPTICAL_SWAP_XY
    int16_t horizontal = (int8_t)dy, vertical = (int8_t)dx;
#else
    int16_t horizontal = (int8_t)dx, vertical = (int8_t)dy;
#endif
#ifdef CONFIG_POWERFINGER_OPTICAL_INVERT_X
    horizontal = -horizontal;
#endif
#ifdef CONFIG_POWERFINGER_OPTICAL_INVERT_Y
    vertical = -vertical;
#endif
    out->dx = horizontal;
    out->dy = vertical;
    out->surface_confidence = quality;
    out->motion_detected = (motion & PAW3204_MOTION) != 0;
    return HAL_OK;
}

hal_status_t sensor_power_down(void)
{
#ifdef CONFIG_POWERFINGER_P1
    // GPIO pull-ups also feed an unpowered chip through its input clamps.
    // Always release both lines, including after an identification failure.
    s_identified = false;
    s_output = false;
    hal_status_t clock = hal_gpio_init(PIN_SCLK, HAL_GPIO_INPUT);
    hal_status_t data = hal_gpio_init(PIN_SDIO, HAL_GPIO_INPUT);
    return clock == HAL_OK ? data : clock;
#else
    if (!s_identified) return HAL_ERR_NOT_FOUND;
    return set_configuration(PAW3204_CONFIG_DEFAULT | PAW3204_CONFIG_POWER_DOWN)
        ? HAL_OK : HAL_ERR_IO;
#endif
}

hal_status_t sensor_wake(void)
{
#ifdef CONFIG_POWERFINGER_P1
    return sensor_init();
#else
    if (!s_identified) return HAL_ERR_IO;
    if (hal_timer_delay_ms(WAKE_SETTLE_MS) != HAL_OK) return HAL_ERR_IO;
    if (!set_configuration(PAW3204_CONFIG_DEFAULT) || !product_matches()) return HAL_ERR_IO;
    return discard_motion();
#endif
}

bool sensor_needs_bias_calibration(void)
{
    return false;
}
