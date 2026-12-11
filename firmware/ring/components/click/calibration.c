// SPDX-License-Identifier: MIT
// PowerFinger — Boot-time sensor calibration implementation

#include "calibration.h"
#include "sensor_interface.h"
#include "ring_config.h"
#include "hal_timer.h"

#ifdef ESP_PLATFORM
#include "esp_log.h"
static const char *TAG = "calibration";
#define LOG_I(...) ESP_LOGI(TAG, __VA_ARGS__)
#define LOG_W(...) ESP_LOGW(TAG, __VA_ARGS__)
#else
#define LOG_I(...) (void)0
#define LOG_W(...) (void)0
#endif

#include <limits.h>

typedef struct {
    int64_t sum;
    int64_t squares;
    int16_t offset;
} calibration_axis_t;

static calibration_axis_t s_x, s_y;
static unsigned s_samples;
static bool s_calibration_valid;

void calibration_reset(void)
{
    s_x = (calibration_axis_t){0};
    s_y = (calibration_axis_t){0};
    s_samples = 0;
    s_calibration_valid = false;
}

bool calibration_is_valid(void)
{
    return s_calibration_valid;
}

static void accumulate(calibration_axis_t *axis, int16_t value)
{
    axis->sum += value;
    axis->squares += (int32_t)value * value;
}

hal_status_t calibration_sample(void)
{
    if (s_calibration_valid) return HAL_OK;
    sensor_reading_t reading;
    hal_status_t status = sensor_read(&reading);
    if (status != HAL_OK) {
        calibration_reset();
        return status;
    }
    // Validate the read window for every driver. Learning a mean from an
    // optical delta stream would turn steady travel into drift at rest.
    bool estimate_bias = sensor_needs_bias_calibration();
    if (estimate_bias) {
        accumulate(&s_x, reading.dx);
        accumulate(&s_y, reading.dy);
    }
    if (++s_samples < CALIBRATION_SAMPLE_COUNT) return HAL_ERR_BUSY;
    if (!estimate_bias) {
        s_calibration_valid = true;
        return HAL_OK;
    }

    // Compare variance scaled by n² to avoid rounding the means first.
    const int64_t count = CALIBRATION_SAMPLE_COUNT;
    int64_t variance = count * (s_x.squares + s_y.squares)
                     - s_x.sum * s_x.sum - s_y.sum * s_y.sum;
    int64_t limit = count * CALIBRATION_MOTION_THRESHOLD;
    if (variance > limit * limit) {
        calibration_reset();
        return HAL_ERR_TIMEOUT;
    }
    s_x.offset = (int16_t)(s_x.sum / count);
    s_y.offset = (int16_t)(s_y.sum / count);
    s_calibration_valid = true;
    return HAL_OK;
}

hal_status_t calibration_run(void)
{
    calibration_reset();
    uint32_t start = hal_timer_get_ms();
    for (unsigned attempt = 0; attempt <= CALIBRATION_MAX_RETRIES; ++attempt) {
        for (unsigned i = 0; i < CALIBRATION_SAMPLE_COUNT; ++i) {
            if (hal_timer_get_ms() - start >= CALIBRATION_TIMEOUT_MS) goto timeout;
            hal_status_t status = calibration_sample();
            if (hal_timer_get_ms() - start >= CALIBRATION_TIMEOUT_MS) goto timeout;
            if (status == HAL_OK) return HAL_OK;
            if (status != HAL_ERR_BUSY || !s_samples) break;
            hal_timer_delay_ms(CALIBRATION_SAMPLE_PERIOD_MS);
        }
        uint32_t elapsed = hal_timer_get_ms() - start;
        if (attempt == CALIBRATION_MAX_RETRIES ||
            elapsed >= CALIBRATION_TIMEOUT_MS - CALIBRATION_RETRY_DELAY_MS) break;
        hal_timer_delay_ms(CALIBRATION_RETRY_DELAY_MS);
    }
timeout:
    LOG_W("calibration incomplete, deferring motion until a valid sample window");
    calibration_reset();
    return HAL_ERR_TIMEOUT;
}

static int16_t subtract_offset(int16_t delta, int16_t offset)
{
    int32_t result = (int32_t)delta - offset;
    if (result < INT16_MIN) return INT16_MIN;
    if (result > INT16_MAX) return INT16_MAX;
    return (int16_t)result;
}

void calibration_apply(int16_t *dx, int16_t *dy)
{
    if (!s_calibration_valid) return;
    if (dx) *dx = subtract_offset(*dx, s_x.offset);
    if (dy) *dy = subtract_offset(*dy, s_y.offset);
}

void calibration_get_offsets(int16_t *out_offset_x, int16_t *out_offset_y)
{
    if (out_offset_x) *out_offset_x = s_x.offset;
    if (out_offset_y) *out_offset_y = s_y.offset;
}
