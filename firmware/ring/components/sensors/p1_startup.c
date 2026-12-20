// SPDX-License-Identifier: MIT
#include "sensor_interface.h"
#include "p1_startup.h"
#include "hal_timer.h"
#include "ring_config.h"

// The ESP timer and the 1 kHz FreeRTOS tick truncate to milliseconds.
// Cover the partial first millisecond on both the blocking and polling paths.
#define TICK_GUARD_MS 1U

// Blocking startup is for initial boot and the isolated measurement images.
hal_status_t sensor_init(void)
{
    hal_status_t rc = hal_timer_delay_ms(HEAD_RAIL_SETTLE_MS + TICK_GUARD_MS);
    if (rc != HAL_OK) return rc;
    uint32_t quiet_ms = 0;
    rc = p1_sensor_prepare(&quiet_ms);
    if (rc != HAL_OK) return rc;
    if (quiet_ms) {
        rc = hal_timer_delay_ms(quiet_ms + TICK_GUARD_MS);
        if (rc != HAL_OK) return rc;
    }
    return p1_sensor_probe();
}

// Recovery runs in the same task that samples the accessibility switches.
// Give control back to that task throughout the two hardware settling periods.
bool sensor_start_poll(sensor_start_t *start, hal_status_t *result)
{
    uint32_t now = hal_timer_get_ms();
    if (start->phase == SENSOR_START_OFF) {
        start->phase = SENSOR_START_RAIL;
        start->due_ms = now + HEAD_RAIL_SETTLE_MS + TICK_GUARD_MS;
        return false;
    }
    if ((int32_t)(now - start->due_ms) < 0) return false;
    if (start->phase == SENSOR_START_RAIL) {
        uint32_t quiet_ms = 0;
        *result = p1_sensor_prepare(&quiet_ms);
        if (*result != HAL_OK) {
            start->phase = SENSOR_START_OFF;
            return true;
        }
        if (quiet_ms) {
            start->phase = SENSOR_START_QUIET;
            start->due_ms = hal_timer_get_ms() + quiet_ms + TICK_GUARD_MS;
            return false;
        }
    }
    *result = p1_sensor_probe();
    start->phase = SENSOR_START_OFF;
    return true;
}
