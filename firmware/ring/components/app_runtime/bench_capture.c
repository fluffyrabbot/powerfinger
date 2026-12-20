// SPDX-License-Identifier: MIT
// Optional P1 service image. No radio, bonded settings, flash writes or HID.
#include "app_runtime.h"
#include "click_interface.h"
#include "esp_log.h"
#include "hal_timer.h"
#include "power_manager.h"
#include "ring_config.h"
#include "sensor_interface.h"

#if !defined(CONFIG_POWERFINGER_P1) || !defined(CONFIG_POWERFINGER_CAPTURE) || \
    CONFIG_ESP_CONSOLE_UART_NUM != 0 || CONFIG_ESP_CONSOLE_UART_BAUDRATE != 460800 || \
    CONFIG_ESP_CONSOLE_UART_TX_GPIO != 21 || CONFIG_ESP_CONSOLE_UART_RX_GPIO != 20 || \
    CONFIG_LOG_DEFAULT_LEVEL < 3
#error "P1 measurement image requires UART0 at 460800 and info logs"
#endif

#ifdef CONFIG_SENSOR_BALL_HALL
#define HEAD_TYPE CONFIG_POWERFINGER_HALL_AXES
#else
#define HEAD_TYPE 0
#endif

static const char *TAG = "bench";

static void release_head(void)
{
    if (sensor_power_down() != HAL_OK) ESP_LOGE(TAG, "bus release failed");
    if (power_manager_set_sensor_power(false) != HAL_OK) ESP_LOGE(TAG, "rail shutdown failed");
}

static unsigned mask(bool primary, bool secondary)
{
    return (primary ? 1U : 0U) | (secondary ? 2U : 0U);
}

static void capture(void)
{
    hal_status_t init = sensor_init();
    if (init != HAL_OK) {
        ESP_LOGE(TAG, "head initialization failed (%d), measuring switches only", init);
        release_head();
    }
    unsigned errors = 0;
    for (uint32_t frame = 0; ; ++frame) {
        power_manager_feed_watchdog();
        if (power_manager_tick(hal_timer_get_ms()) != POWER_EVT_NONE) {
            ESP_LOGE(TAG, "power stop");
            break;
        }

        sensor_reading_t r = {0};
        hal_status_t rc = init == HAL_OK ? sensor_read(&r) : init;
        uint32_t now = hal_timer_get_ms();
        click_sample_t a = click_read(CLICK_SOURCE_PRIMARY);
        click_sample_t b = click_read(CLICK_SOURCE_SECONDARY);
        sensor_probe_t x = r.probe[0], y = r.probe[1];
        // P1T1 is one ASCII record per attempted read. The monotonic counter
        // exposes UART losses. Never use an instrumented loop to claim latency.
        ESP_LOGI(TAG, "P1T1,%u,%lu,%lu,%lu,%u,%u,%u,%d,%d,%u,%d,%d,%u,%u,%u,%d,%d,%u,%u,%u",
                 (unsigned)HEAD_TYPE, (unsigned long)frame, (unsigned long)now,
                 (unsigned long)power_manager_get_last_battery_mv(),
                 mask(a.pressed, b.pressed), mask(a.settling, b.settling), (unsigned)rc,
                 r.dx, r.dy, r.surface_confidence,
                 x.x, x.y, x.angle_q4, x.status, x.error, y.x, y.y, y.angle_q4, y.status, y.error);
        if (init == HAL_OK) {
            errors = rc == HAL_OK ? 0 : errors + 1;
            if (errors >= SENSOR_READ_FAIL_DEGRADE_THRESHOLD) {
                init = HAL_ERR_NOT_FOUND;
                release_head();
                ESP_LOGE(TAG, "head disabled after repeated loss, reset after inspection");
            }
        }
        if (hal_timer_delay_ms(SENSOR_POLL_INTERVAL_MS) != HAL_OK) {
            ESP_LOGE(TAG, "sample timer failure");
            break;
        }
    }
}

void powerfinger_app_main(const powerfinger_app_config_t *config)
{
    (void)config;
    if (power_manager_init() != HAL_OK) {
        ESP_LOGE(TAG, "power check failed");
    } else if (click_init() != HAL_OK) {
        ESP_LOGE(TAG, "switch initialization failed");
    } else {
        capture();
        if (click_deinit() != HAL_OK) ESP_LOGE(TAG, "switch shutdown failed");
    }
    release_head();
    power_manager_enter_sleep(true);
}
