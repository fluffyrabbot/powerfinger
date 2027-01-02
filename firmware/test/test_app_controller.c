// SPDX-License-Identifier: MIT
// PowerFinger — App controller unit tests

#include "unity.h"
#include "mock_hal.h"
#include "app_controller.h"
#include "ble_config.h"
#include "power_manager.h"
#include "sensor_interface.h"
#include "ring_config.h"
#include "hal_timer.h"
#include "usb_hid_mouse.h"

static app_controller_t s_controller;
static ring_diagnostics_t s_diagnostics;
static ring_runtime_health_t s_runtime_health;

static unsigned s_sensor_shutdowns;

hal_status_t sensor_power_down(void)
{
    ++s_sensor_shutdowns;
    TEST_ASSERT_EQUAL(0, mock_hal_get_sleep_enter_count());
    return HAL_OK;
}

static void reset(void)
{
    s_sensor_shutdowns = 0;
    mock_hal_reset();
    mock_hal_set_adc_mv(1850);
    ring_state_init();
    ring_diagnostics_init(&s_diagnostics);
    ring_runtime_health_init(&s_runtime_health);
    TEST_ASSERT_EQUAL(HAL_OK, ring_settings_init());
    TEST_ASSERT_EQUAL(HAL_OK, click_init());
    TEST_ASSERT_EQUAL(HAL_OK, power_manager_init());
    app_controller_init(&s_controller, &s_diagnostics, &s_runtime_health);
}

void test_calibration_done_starts_advertising_from_boot(void)
{
    reset();

    app_controller_dispatch_ring_event(&s_controller,
                                       RING_EVT_CALIBRATION_DONE,
                                       0,
                                       100,
                                       NULL);

    TEST_ASSERT_EQUAL(RING_STATE_ADVERTISING, ring_state_get());
    TEST_ASSERT_EQUAL(1, mock_hal_get_ble_adv_start_count());
    TEST_ASSERT_EQUAL(0, mock_hal_get_ble_adv_stop_count());
    TEST_ASSERT_EQUAL(BLE_ADVERTISE_TIMEOUT_MS,
                      mock_hal_get_last_ble_adv_timeout_ms());

    ring_diag_snapshot_t snapshot = ring_diagnostics_snapshot(&s_diagnostics);
    TEST_ASSERT_EQUAL(RING_STATE_ADVERTISING, snapshot.ring_state);
}

void test_connected_event_updates_snapshot_and_clears_button_state(void)
{
    reset();
    app_controller_dispatch_ring_event(&s_controller,
                                       RING_EVT_CALIBRATION_DONE,
                                       0,
                                       10,
                                       NULL);
    s_controller.accepted_buttons = 1;

    app_controller_event_t event = {
        .type = APP_CONTROLLER_EVT_RING_STATE,
        .ring_evt = RING_EVT_BLE_CONNECTED,
        .conn_interval_1_25ms = 12,
    };
    app_controller_handle_event(&s_controller, &event, 20);

    TEST_ASSERT_EQUAL(RING_STATE_CONNECTED_IDLE, ring_state_get());
    TEST_ASSERT_EQUAL(1, mock_hal_get_ble_adv_start_count());
    TEST_ASSERT_EQUAL(1, mock_hal_get_ble_adv_stop_count());
    TEST_ASSERT_EQUAL(0, s_controller.accepted_buttons);

    ring_diag_snapshot_t snapshot = ring_diagnostics_snapshot(&s_diagnostics);
    TEST_ASSERT_TRUE(snapshot.connected);
    TEST_ASSERT_EQUAL(12, snapshot.conn_interval_1_25ms);
    TEST_ASSERT_EQUAL(RING_STATE_CONNECTED_IDLE, snapshot.ring_state);
}

void test_disconnect_event_returns_to_advertising_and_resets_buttons(void)
{
    reset();
    app_controller_dispatch_ring_event(&s_controller,
                                       RING_EVT_CALIBRATION_DONE,
                                       0,
                                       10,
                                       NULL);
    app_controller_dispatch_ring_event(&s_controller,
                                       RING_EVT_BLE_CONNECTED,
                                       12,
                                       20,
                                       "connect");
    s_controller.accepted_buttons = 3;

    app_controller_event_t event = {
        .type = APP_CONTROLLER_EVT_RING_STATE,
        .ring_evt = RING_EVT_BLE_DISCONNECTED,
    };
    app_controller_handle_event(&s_controller, &event, 50);

    TEST_ASSERT_EQUAL(RING_STATE_ADVERTISING, ring_state_get());
    TEST_ASSERT_EQUAL(2, mock_hal_get_ble_adv_start_count());
    TEST_ASSERT_EQUAL(1, mock_hal_get_ble_adv_stop_count());
    TEST_ASSERT_EQUAL(0, s_controller.accepted_buttons);

    ring_diag_snapshot_t snapshot = ring_diagnostics_snapshot(&s_diagnostics);
    TEST_ASSERT_FALSE(snapshot.connected);
    TEST_ASSERT_EQUAL(RING_STATE_ADVERTISING, snapshot.ring_state);
}

void test_reconcile_repairs_missed_connect_event(void)
{
    reset();
    app_controller_dispatch_ring_event(&s_controller,
                                       RING_EVT_CALIBRATION_DONE,
                                       0,
                                       10,
                                       NULL);
    mock_hal_set_ble_connected(true);

    app_controller_reconcile_ble_event_drops(&s_controller, 1, true, 100);

    TEST_ASSERT_EQUAL(RING_STATE_CONNECTED_IDLE, ring_state_get());
    TEST_ASSERT_EQUAL(1, mock_hal_get_ble_adv_stop_count());

    ring_diag_snapshot_t snapshot = ring_diagnostics_snapshot(&s_diagnostics);
    TEST_ASSERT_TRUE(snapshot.connected);
    TEST_ASSERT_EQUAL(RING_STATE_CONNECTED_IDLE, snapshot.ring_state);
}

void test_low_battery_event_forces_sleep(void)
{
    reset();
    app_controller_dispatch_ring_event(&s_controller,
                                       RING_EVT_CALIBRATION_DONE,
                                       0,
                                       10,
                                       NULL);

    app_controller_handle_power_event(&s_controller, POWER_EVT_LOW_BATTERY, 200);

    TEST_ASSERT_EQUAL(RING_STATE_DEEP_SLEEP, ring_state_get());
    TEST_ASSERT_EQUAL(1, s_sensor_shutdowns);
    TEST_ASSERT_EQUAL(1, mock_hal_get_sleep_enter_count());
}

void test_conn_update_forwarded_to_power_manager_without_diagnostics(void)
{
    reset();
    app_controller_t controller;
    app_controller_init(&controller, NULL, NULL);
    app_controller_dispatch_ring_event(&controller,
                                       RING_EVT_BLE_CONNECTED,
                                       BLE_CONN_ITVL_15MS,
                                       0,
                                       NULL);
    app_controller_event_t update = {
        .type = APP_CONTROLLER_EVT_CONN_PARAMS_UPDATED,
        .conn_interval_1_25ms = BLE_CONN_ITVL_15MS,
    };
    app_controller_handle_event(&controller, &update, 1);
    power_manager_on_motion();
    TEST_ASSERT_EQUAL(2, mock_hal_get_ble_conn_param_request_count());
}

void test_conn_rejection_forwarded_to_power_manager_without_diagnostics(void)
{
    reset();
    app_controller_t controller;
    app_controller_init(&controller, NULL, NULL);
    app_controller_dispatch_ring_event(&controller,
                                       RING_EVT_BLE_CONNECTED,
                                       BLE_CONN_ITVL_15MS,
                                       0,
                                       NULL);
    app_controller_event_t rejected = {
        .type = APP_CONTROLLER_EVT_CONN_PARAMS_REJECTED,
    };
    app_controller_handle_event(&controller, &rejected, 1);
    power_manager_on_motion();
    TEST_ASSERT_EQUAL(2, mock_hal_get_ble_conn_param_request_count());
}

static void test_failed_connection_resumes_remaining_advertising_window(void)
{
    reset();
    app_controller_dispatch_ring_event(&s_controller, RING_EVT_CALIBRATION_DONE, 0, 0, NULL);
    app_controller_dispatch_ring_event(&s_controller, RING_EVT_BLE_DISCONNECTED, 0, 100, NULL);
    TEST_ASSERT_EQUAL(2, mock_hal_get_ble_adv_start_count());
    TEST_ASSERT_EQUAL(BLE_ADVERTISE_TIMEOUT_MS - 100, mock_hal_get_last_ble_adv_timeout_ms());
    app_controller_check_advertising_timeout(&s_controller, BLE_ADVERTISE_TIMEOUT_MS);
    TEST_ASSERT_EQUAL(RING_STATE_DEEP_SLEEP, ring_state_get());
}

static hal_status_t poll_input(int16_t dx)
{
    return app_controller_process_input(&s_controller,
                                        click_read(CLICK_SOURCE_PRIMARY),
                                        click_read(CLICK_SOURCE_SECONDARY),
                                        dx, 0, hal_timer_get_ms());
}

static void set_dome(bool pressed)
{
    mock_hal_set_gpio_input(CONFIG_POWERFINGER_DOME_PIN, !pressed);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);
}

static void check_usb_buttons(unsigned count, uint8_t buttons)
{
    TEST_ASSERT_EQUAL(count, mock_hal_get_ble_report_count());
    hal_hid_mouse_report_t report = mock_hal_get_last_ble_report();
    event_composer_feed(0, report.buttons, report.dx, report.dy);
    TEST_ASSERT_EQUAL(HAL_OK, usb_hid_mouse_poll());
    TEST_ASSERT_EQUAL(count, usb_hid_mouse_test_get_send_count());
    TEST_ASSERT_EQUAL(buttons, usb_hid_mouse_test_get_last_report()[0]);
}

static void test_wake_hold_then_short_tap_reaches_usb_once(void)
{
    reset();
    usb_hid_mouse_test_reset();
    TEST_ASSERT_EQUAL(HAL_OK, usb_hid_mouse_init());
    event_composer_init();
    event_composer_mark_connected(0, ROLE_CURSOR);
    app_controller_dispatch_ring_event(&s_controller, RING_EVT_CALIBRATION_DONE, 0, 0, NULL);
    set_dome(true);
    app_controller_dispatch_ring_event(&s_controller, RING_EVT_BLE_CONNECTED, 12, 10, NULL);
    mock_hal_advance_time_ms(500);
    TEST_ASSERT_EQUAL(HAL_ERR_BUSY, poll_input(0));
    set_dome(false);
    TEST_ASSERT_EQUAL(HAL_ERR_BUSY, poll_input(0));
    TEST_ASSERT_EQUAL(0, mock_hal_get_ble_report_count());

    set_dome(true);
    set_dome(false);
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(0));
    check_usb_buttons(1, 1);
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(0));
    check_usb_buttons(2, 0);
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(0));
    TEST_ASSERT_EQUAL(2, mock_hal_get_ble_report_count());
}

static void test_drag_threshold_uses_sensor_counts_and_resets_without_motion(void)
{
    reset();
    app_controller_dispatch_ring_event(&s_controller, RING_EVT_CALIBRATION_DONE, 0, 0, NULL);
    app_controller_dispatch_ring_event(&s_controller, RING_EVT_BLE_CONNECTED, 12, 0, NULL);
    app_controller_dispatch_ring_event(&s_controller, RING_EVT_MOTION_DETECTED, 0, 0, NULL);
    TEST_ASSERT_EQUAL(HAL_OK, ring_settings_set_dpi_multiplier(20));
    mock_hal_set_gpio_input(CONFIG_POWERFINGER_DOME_PIN, false);
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(12)); // Actuation before debounce completes.
    TEST_ASSERT_EQUAL(0, mock_hal_get_ble_report_count());
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(12));
    TEST_ASSERT_EQUAL(0, mock_hal_get_last_ble_report().dx);
    mock_hal_advance_time_ms(DEAD_ZONE_TIME_MS);
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(6));
    TEST_ASSERT_EQUAL(1, mock_hal_get_ble_report_count());
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(4));
    TEST_ASSERT_EQUAL(8, mock_hal_get_last_ble_report().dx);

    set_dome(false);
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(0)); // No sensor reading at release.
    TEST_ASSERT_EQUAL(0, mock_hal_get_last_ble_report().buttons);
    set_dome(true);
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(10));
    TEST_ASSERT_EQUAL(1, mock_hal_get_last_ble_report().buttons);
    TEST_ASSERT_EQUAL(0, mock_hal_get_last_ble_report().dx);
}

static void test_click_only_release_survives_send_failure_and_new_press(void)
{
    reset();
    app_controller_dispatch_ring_event(&s_controller, RING_EVT_CALIBRATION_DONE, 0, 1, NULL);
    app_controller_dispatch_ring_event(&s_controller, RING_EVT_BLE_CONNECTED, 12, 2, NULL);
    set_dome(true);
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(0));
    set_dome(false);
    mock_hal_inject_ble_send_failure(HAL_ERR_IO, 2);
    TEST_ASSERT_EQUAL(HAL_ERR_IO, poll_input(0));
    TEST_ASSERT_EQUAL(1, s_controller.accepted_buttons);
    TEST_ASSERT_EQUAL(HAL_ERR_IO, poll_input(0));
    set_dome(true);
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(0));
    TEST_ASSERT_EQUAL(0, s_controller.accepted_buttons);
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(0));
    TEST_ASSERT_EQUAL(1, s_controller.accepted_buttons);
}

static void test_release_in_connected_idle_wakes_and_clears_host_button(void)
{
    reset();
    app_controller_dispatch_ring_event(&s_controller, RING_EVT_CALIBRATION_DONE, 0, 1, NULL);
    app_controller_dispatch_ring_event(&s_controller, RING_EVT_BLE_CONNECTED, 12, 2, NULL);
    set_dome(true);
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(0));
    TEST_ASSERT_EQUAL(RING_STATE_CONNECTED_ACTIVE, ring_state_get());
    TEST_ASSERT_EQUAL(1, s_controller.accepted_buttons);

    // Transition to CONNECTED_IDLE while the host still has button 1 down.
    app_controller_handle_power_event(&s_controller, POWER_EVT_IDLE_TIMEOUT, hal_timer_get_ms());
    TEST_ASSERT_EQUAL(RING_STATE_CONNECTED_IDLE, ring_state_get());

    // Releasing the switch must wake back to CONNECTED_ACTIVE and send button-up.
    set_dome(false);
    TEST_ASSERT_EQUAL(HAL_OK, poll_input(0));
    TEST_ASSERT_EQUAL(RING_STATE_CONNECTED_ACTIVE, ring_state_get());
    TEST_ASSERT_EQUAL(0, s_controller.accepted_buttons);
    TEST_ASSERT_EQUAL(0, mock_hal_get_last_ble_report().buttons);
    TEST_ASSERT_EQUAL(2, mock_hal_get_ble_report_count());
}

void run_app_controller_tests(void)
{
    printf("App controller tests:\n");
    RUN_TEST(test_wake_hold_then_short_tap_reaches_usb_once);
    RUN_TEST(test_drag_threshold_uses_sensor_counts_and_resets_without_motion);
    RUN_TEST(test_click_only_release_survives_send_failure_and_new_press);
    RUN_TEST(test_release_in_connected_idle_wakes_and_clears_host_button);
    RUN_TEST(test_failed_connection_resumes_remaining_advertising_window);
    RUN_TEST(test_calibration_done_starts_advertising_from_boot);
    RUN_TEST(test_connected_event_updates_snapshot_and_clears_button_state);
    RUN_TEST(test_disconnect_event_returns_to_advertising_and_resets_buttons);
    RUN_TEST(test_reconcile_repairs_missed_connect_event);
    RUN_TEST(test_low_battery_event_forces_sleep);
    RUN_TEST(test_conn_update_forwarded_to_power_manager_without_diagnostics);
    RUN_TEST(test_conn_rejection_forwarded_to_power_manager_without_diagnostics);
}
