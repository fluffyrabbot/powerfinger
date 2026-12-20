// SPDX-License-Identifier: MIT
// One diametric magnet per roller shaft. A static angle must yield zero
// displacement, even when displaced from the angle at power-up.
#include "sensor_interface.h"
#include "p1_startup.h"
#include "sensor_ball_hall.h"
#include "ring_config.h"
#include "hal_i2c.h"
#include "hal_timer.h"

#include <string.h>

#define AXES CONFIG_POWERFINGER_HALL_AXES
_Static_assert(AXES == 1 || AXES == 2, "fit one or two encoders");
_Static_assert(CONFIG_POWERFINGER_HALL_COUNTS_PER_TURN >= 24 &&
               CONFIG_POWERFINGER_HALL_COUNTS_PER_TURN <= 1440, "invalid roller scale");

typedef struct {
    int angle;
    uint8_t sequence;
#ifdef CONFIG_POWERFINGER_CAPTURE
    sensor_probe_t probe;
#endif
} sample_t;

static bool s_open, s_seeded;
static sample_t s_last[AXES];
static int32_t s_fraction[AXES];
static uint32_t s_time;

static hal_status_t configure(size_t device)
{
    uint8_t id[3];
    hal_status_t rc = hal_i2c_read(device, TMAG_DEVICE_ID, id, sizeof(id));
    if (rc != HAL_OK) return rc;
    // Version 2, TI manufacturer 0x5449 (low byte first).
    if ((id[0] & 3) != 2 || id[1] != 0x49 || id[2] != 0x54) return HAL_ERR_NOT_FOUND;

    const uint8_t config[] = { TMAG_DEVICE_CONFIG_1, TMAG_AVERAGE_8, TMAG_STANDBY,
                               TMAG_MEASURE_XYX, TMAG_ANGLE_XY };
    rc = hal_i2c_write(device, config, sizeof(config));
    if (rc != HAL_OK) return rc;
    uint8_t check[sizeof(config) - 1];
    rc = hal_i2c_read(device, TMAG_DEVICE_CONFIG_1, check, sizeof(check));
    if (rc != HAL_OK) return rc;
    if (memcmp(check, config + 1, sizeof(check)) != 0) return HAL_ERR_IO;
    const uint8_t ack[] = { TMAG_CONV_STATUS, TMAG_POR };
    return hal_i2c_write(device, ack, sizeof(ack));
}

hal_status_t sensor_power_down(void)
{
    s_seeded = false;
    s_open = false;
    return hal_i2c_close();
}

hal_status_t p1_sensor_prepare(uint32_t *quiet_ms)
{
    *quiet_ms = 0;
    return sensor_power_down();
}

hal_status_t p1_sensor_probe(void)
{
    const uint8_t addresses[] = { TMAG_X_ADDRESS, TMAG_Y_ADDRESS };
    hal_status_t rc = hal_i2c_open(CONFIG_POWERFINGER_SENSOR_SCLK_PIN,
                                   CONFIG_POWERFINGER_SENSOR_SDIO_PIN, addresses, AXES);
    if (rc != HAL_OK) return rc;
    for (size_t i = 0; i < AXES; ++i) {
        rc = configure(i);
        if (rc != HAL_OK) return sensor_power_down() == HAL_OK ? rc : HAL_ERR_IO;
    }
    s_open = true;
    return HAL_OK;
}

static uint16_t be16(const uint8_t *bytes)
{
    return (uint16_t)((uint16_t)bytes[0] << 8 | bytes[1]);
}

static hal_status_t sample(size_t i, sample_t *out)
{
    // Leave the bus quiet for each conversion. Per TI table 6-1, talking to
    // either device during a conversion can prevent result-register updates.
    const uint8_t trigger[] = { TMAG_TRIGGER | TMAG_DEVICE_CONFIG_2, TMAG_STANDBY };
    hal_status_t rc = hal_i2c_write(i, trigger, sizeof(trigger));
    if (rc != HAL_OK) return rc;
    rc = hal_timer_delay_ms(ROLLER_CONVERSION_MS);
    if (rc != HAL_OK) return rc;

    uint8_t data[11];  // X, Y, Z, conversion status, angle, magnitude, device status
    rc = hal_i2c_read(i, TMAG_X_RESULT_MSB, data, sizeof(data));
    if (rc != HAL_OK) return rc;
    uint8_t status = data[6];
#ifdef CONFIG_POWERFINGER_CAPTURE
    out->probe = (sensor_probe_t){(int16_t)be16(data), (int16_t)be16(data+2),
                                  be16(data+7), status, data[10]};
#endif
    if ((status & (TMAG_READY | TMAG_DIAG_ERROR | TMAG_POR)) != TMAG_READY ||
        (data[10] & TMAG_DEVICE_ERRORS)) return HAL_ERR_IO;
    int64_t x = (int16_t)be16(data);
    int64_t y = (int16_t)be16(data + 2);
    int64_t field2 = x*x + y*y;
    if (field2 < ROLLER_MIN_FIELD_RAW * ROLLER_MIN_FIELD_RAW ||
        field2 > ROLLER_MAX_FIELD_RAW * ROLLER_MAX_FIELD_RAW) return HAL_ERR_REJECTED;
    int angle = be16(data + 7);
    if (angle > TMAG_TURN_Q4) return HAL_ERR_IO;
    out->angle = angle % TMAG_TURN_Q4;
    out->sequence = status & TMAG_SET_COUNT_MASK;
    return HAL_OK;
}

static int sense(size_t i)
{
#ifdef CONFIG_POWERFINGER_HALL_INVERT_X
    if (i == 0) return -1;
#endif
#ifdef CONFIG_POWERFINGER_HALL_INVERT_Y
    if (i == 1) return -1;
#endif
    (void)i;
    return 1;
}

hal_status_t sensor_read(sensor_reading_t *out)
{
    if (!out) return HAL_ERR_INVALID_ARG;
    *out = (sensor_reading_t){0};
    if (!s_open) return HAL_ERR_IO;

    sample_t current[AXES] = {0};
    bool continuous = s_seeded;
    s_seeded = false;  // any rejected axis invalidates the whole frame
    for (size_t i = 0; i < AXES; ++i) {
        hal_status_t rc = sample(i, &current[i]);
#ifdef CONFIG_POWERFINGER_CAPTURE
        out->probe[i] = current[i].probe;
#endif
        if (rc != HAL_OK) return rc;
    }
    uint32_t now = hal_timer_get_ms();
    int16_t counts[2] = {0};
    if (continuous && now - s_time <= ROLLER_MAX_GAP_MS) {
        for (size_t i = 0; i < AXES; ++i) {
            // A trigger must advance the three-bit sample counter by one.
            // A different but skipped count is just as discontinuous as a repeat.
            if (current[i].sequence !=
                ((s_last[i].sequence + TMAG_SET_COUNT_STEP) & TMAG_SET_COUNT_MASK))
                return HAL_ERR_TIMEOUT;
            int delta = current[i].angle - s_last[i].angle;
            if (delta > TMAG_TURN_Q4 / 2) delta -= TMAG_TURN_Q4;
            if (delta < -TMAG_TURN_Q4 / 2) delta += TMAG_TURN_Q4;
            if (delta > ROLLER_MAX_STEP_Q4 || delta < -ROLLER_MAX_STEP_Q4)
                return HAL_ERR_REJECTED;
            // Keep signed fractions across samples so gentle movements survive.
            int32_t total = delta * sense(i) * CONFIG_POWERFINGER_HALL_COUNTS_PER_TURN
                            + s_fraction[i];
            counts[i] = (int16_t)(total / TMAG_TURN_Q4);
            s_fraction[i] = total % TMAG_TURN_Q4;
        }
    } else {
        memset(s_fraction, 0, sizeof(s_fraction));
    }
    memcpy(s_last, current, sizeof(current));
    s_time = now;
    s_seeded = true;
    out->dx = counts[0];
    out->dy = counts[1];
    out->motion_detected = counts[0] != 0 || counts[1] != 0;
    out->surface_confidence = UINT8_MAX;  // field in range, cannot diagnose roller slip
    return HAL_OK;
}

hal_status_t sensor_wake(void)
{
    return sensor_init();
}

bool sensor_needs_bias_calibration(void)
{
    return false;
}
