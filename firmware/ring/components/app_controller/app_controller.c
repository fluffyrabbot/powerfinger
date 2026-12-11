// SPDX-License-Identifier: MIT
// PowerFinger — Ring app controller implementation

#include "app_controller.h"

#include <string.h>

#include "ble_config.h"
#include "hal_ble.h"
#include "ring_config.h"
#include "sensor_interface.h"

#ifdef ESP_PLATFORM
#include "esp_log.h"
static const char *TAG = "app_ctrl";
#define APP_CTRL_LOGI(...) ESP_LOGI(TAG, __VA_ARGS__)
#define APP_CTRL_LOGW(...) ESP_LOGW(TAG, __VA_ARGS__)
#define APP_CTRL_LOGE(...) ESP_LOGE(TAG, __VA_ARGS__)
#else
#define APP_CTRL_LOGI(...) (void)0
#define APP_CTRL_LOGW(...) (void)0
#define APP_CTRL_LOGE(...) (void)0
#endif

void app_controller_enter_deep_sleep(void)
{
    // The optical sensor is on the unswitched rail. Ask the driver to stop
    // before sleep, but a failed sensor must never prevent a low-cell cutoff.
    hal_status_t status = sensor_power_down();
    if (status != HAL_OK) {
        APP_CTRL_LOGW("sensor shutdown failed: %d", status);
    }
    power_manager_enter_sleep(true);
}

static void execute_actions(app_controller_t *controller,
                            const ring_actions_t *actions,
                            ring_state_t previous_state,
                            uint32_t now_ms)
{
    if (!controller || !actions) {
        return;
    }

    if (actions->stop_advertising && hal_ble_stop_advertising() != HAL_OK) {
        APP_CTRL_LOGW("failed to stop advertising");
    }
    if (actions->start_advertising) {
        // A failed connection ends the GAP procedure without establishing a
        // link. Resume only the unused part of the original discovery window.
        if (previous_state != RING_STATE_ADVERTISING) {
            controller->advertising_started_ms = now_ms;
        }
        uint32_t elapsed = now_ms - controller->advertising_started_ms;
        if (elapsed >= BLE_ADVERTISE_TIMEOUT_MS) {
            app_controller_check_advertising_timeout(controller, now_ms);
            return;
        }
        if (hal_ble_start_advertising(BLE_ADVERTISE_TIMEOUT_MS - elapsed) != HAL_OK) {
            APP_CTRL_LOGE("advertising start failed — entering deep sleep");
            app_controller_enter_deep_sleep();
            return;
        }
    }
    if (actions->enter_deep_sleep) {
        app_controller_enter_deep_sleep();
    }
}

static void note_connected_transition(app_controller_t *controller,
                                      uint16_t conn_interval_1_25ms,
                                      const char *reason)
{
    if (!controller) {
        return;
    }

    power_manager_on_connect();

    if (controller->runtime_health) {
        ring_runtime_health_reset_hid_send(controller->runtime_health);
    }

    if (controller->diagnostics) {
        ring_diagnostics_note_connected(controller->diagnostics,
                                        conn_interval_1_25ms);
        app_controller_log_diagnostics_snapshot(reason, controller->diagnostics);
    }

    controller->accepted_buttons = 0;
    controller->pending_releases = 0;
    controller->scale = (ring_motion_scale_t){0};
}

static void note_disconnected_transition(app_controller_t *controller,
                                         const char *reason)
{
    if (!controller) {
        return;
    }

    if (controller->primary_dead_zone) {
        dead_zone_reset(controller->primary_dead_zone);
    }
    if (controller->secondary_dead_zone) {
        dead_zone_reset(controller->secondary_dead_zone);
    }

    power_manager_on_disconnect();

    if (controller->runtime_health) {
        ring_runtime_health_reset_hid_send(controller->runtime_health);
    }

    if (controller->diagnostics) {
        ring_diagnostics_note_disconnected(controller->diagnostics);
        app_controller_log_diagnostics_snapshot(reason, controller->diagnostics);
    }

    controller->accepted_buttons = 0;
    controller->pending_releases = 0;
    controller->scale = (ring_motion_scale_t){0};
}

void app_controller_init(app_controller_t *controller,
                         ring_diagnostics_t *diagnostics,
                         ring_runtime_health_t *runtime_health,
                         dead_zone_ctx_t *primary_dead_zone,
                         dead_zone_ctx_t *secondary_dead_zone)
{
    if (!controller) {
        return;
    }

    memset(controller, 0, sizeof(*controller));
    controller->diagnostics = diagnostics;
    controller->runtime_health = runtime_health;
    controller->primary_dead_zone = primary_dead_zone;
    controller->secondary_dead_zone = secondary_dead_zone;
}

void app_controller_log_diagnostics_snapshot(const char *reason,
                                             const ring_diagnostics_t *diagnostics)
{
    if (!reason || !diagnostics) {
        return;
    }

#ifdef ESP_PLATFORM
    ring_diag_snapshot_t snapshot = ring_diagnostics_snapshot(diagnostics);
    // Raw interval units match the diagnostics payload. Zero means unknown.
    APP_CTRL_LOGI("diag[%s]: state=%s sensor=%s cal=%s bond=%s interval_1_25ms=%u "
                  "rejected=%s batt=%u%% (%lumV)",
                  reason, ring_state_name(snapshot.ring_state),
                  ring_diag_sensor_state_name(snapshot.sensor_state),
                  snapshot.calibration_valid ? "valid" : "pending",
                  ring_diag_bond_state_name(snapshot.bond_state),
                  snapshot.conn_interval_1_25ms,
                  snapshot.conn_param_rejected ? "yes" : "no",
                  snapshot.battery_pct, (unsigned long)snapshot.battery_mv);
#ifdef CONFIG_POWERFINGER_FORM_FACTOR_PEN
    APP_CTRL_LOGI("diag[%s]: drv5032=%s spur=%u", reason,
                  snapshot.drv5032_wake_enabled ? "enabled" : "disabled",
                  snapshot.spurious_wake_count);
#endif
#endif
}

void app_controller_dispatch_ring_event(app_controller_t *controller,
                                        ring_event_t event,
                                        uint16_t conn_interval_1_25ms,
                                        uint32_t now_ms,
                                        const char *reason)
{
    if (!controller) {
        return;
    }

    ring_actions_t actions;
    memset(&actions, 0, sizeof(actions));

    ring_state_t previous_state = ring_state_get();
    ring_state_dispatch(event, &actions);
    if (controller->diagnostics) {
        ring_diagnostics_note_ring_state(controller->diagnostics, ring_state_get());
    }

    bool transition_logs_after = (event == RING_EVT_BLE_CONNECTED ||
                                  event == RING_EVT_BLE_DISCONNECTED);
    bool log_before_actions = (reason != NULL &&
                               controller->diagnostics != NULL &&
                               !transition_logs_after &&
                               actions.enter_deep_sleep);
    if (log_before_actions) {
        app_controller_log_diagnostics_snapshot(reason, controller->diagnostics);
    }

    execute_actions(controller, &actions, previous_state, now_ms);

    if (event == RING_EVT_BLE_CONNECTED) {
        note_connected_transition(controller,
                                  conn_interval_1_25ms,
                                  reason ? reason : "connect");
        return;
    }

    if (event == RING_EVT_BLE_DISCONNECTED && previous_state != RING_STATE_ADVERTISING) {
        note_disconnected_transition(controller,
                                     reason ? reason : "disconnect");
        return;
    }

    if (reason && controller->diagnostics && !log_before_actions) {
        app_controller_log_diagnostics_snapshot(reason, controller->diagnostics);
    }
}

void app_controller_handle_event(app_controller_t *controller,
                                 const app_controller_event_t *event,
                                 uint32_t now_ms)
{
    if (!controller || !event) {
        return;
    }

    switch (event->type) {
    case APP_CONTROLLER_EVT_RING_STATE:
        app_controller_dispatch_ring_event(
            controller,
            event->ring_evt,
            event->conn_interval_1_25ms,
            now_ms,
            event->ring_evt == RING_EVT_BLE_CONNECTED ? "connect" :
            event->ring_evt == RING_EVT_BLE_DISCONNECTED ? "disconnect" : NULL);
        break;

    case APP_CONTROLLER_EVT_BOND_RESTORED:
        if (controller->diagnostics) {
            ring_diagnostics_note_bond_restored(controller->diagnostics);
            app_controller_log_diagnostics_snapshot("bond-restored",
                                                    controller->diagnostics);
        }
        break;

    case APP_CONTROLLER_EVT_BOND_FAILED:
        if (controller->diagnostics) {
            ring_diagnostics_note_bond_failed(controller->diagnostics);
            app_controller_log_diagnostics_snapshot("bond-failed",
                                                    controller->diagnostics);
        }
        break;

    case APP_CONTROLLER_EVT_CONN_PARAMS_UPDATED:
        power_manager_on_conn_params_updated(event->conn_interval_1_25ms);
        if (controller->diagnostics) {
            ring_diagnostics_note_conn_params_updated(controller->diagnostics,
                                                      event->conn_interval_1_25ms);
            app_controller_log_diagnostics_snapshot("conn-update",
                                                    controller->diagnostics);
        }
        break;

    case APP_CONTROLLER_EVT_CONN_PARAMS_REJECTED:
        power_manager_on_conn_params_rejected();
        if (controller->diagnostics) {
            ring_diagnostics_note_conn_param_rejected(controller->diagnostics);
            app_controller_log_diagnostics_snapshot("conn-rejected",
                                                    controller->diagnostics);
        }
        break;
    }
}

void app_controller_reconcile_ble_event_drops(app_controller_t *controller,
                                              unsigned int dropped,
                                              bool connected,
                                              uint32_t now_ms)
{
    if (!controller || dropped == 0U) {
        return;
    }

    ring_state_t state = ring_state_get();

    APP_CTRL_LOGW("BLE event queue dropped %u event(s) — reconciling state=%s connected=%s",
                  dropped,
                  ring_state_name(state),
                  connected ? "yes" : "no");

    if (connected && state == RING_STATE_ADVERTISING) {
        app_controller_dispatch_ring_event(controller,
                                           RING_EVT_BLE_CONNECTED,
                                           0,
                                           now_ms,
                                           "queue-reconcile-connect");
        return;
    }

    if (!connected &&
        (state == RING_STATE_CONNECTED_ACTIVE || state == RING_STATE_CONNECTED_IDLE)) {
        app_controller_dispatch_ring_event(controller,
                                           RING_EVT_BLE_DISCONNECTED,
                                           0,
                                           now_ms,
                                           "queue-reconcile-disconnect");
        return;
    }

    APP_CTRL_LOGW("BLE queue drop did not require topology repair (state=%s connected=%s)",
                  ring_state_name(state),
                  connected ? "yes" : "no");
}

void app_controller_check_advertising_timeout(app_controller_t *controller,
                                              uint32_t now_ms)
{
    if (!controller) {
        return;
    }

    if (ring_state_get() == RING_STATE_ADVERTISING &&
        (now_ms - controller->advertising_started_ms) >= BLE_ADVERTISE_TIMEOUT_MS) {
        app_controller_dispatch_ring_event(controller,
                                           RING_EVT_BLE_ADV_TIMEOUT,
                                           0,
                                           now_ms,
                                           "adv-timeout");
    }
}

void app_controller_handle_power_event(app_controller_t *controller,
                                       power_event_t event,
                                       uint32_t now_ms)
{
    ring_event_t ring_event = RING_EVT_NONE;

    switch (event) {
    case POWER_EVT_IDLE_TIMEOUT:
        ring_event = RING_EVT_IDLE_TIMEOUT;
        break;
    case POWER_EVT_LOW_BATTERY:
    case POWER_EVT_THERMAL_SHUTDOWN:
        ring_event = RING_EVT_LOW_BATTERY;
        break;
    case POWER_EVT_SLEEP_TIMEOUT:
        ring_event = RING_EVT_SLEEP_TIMEOUT;
        break;
    case POWER_EVT_NONE:
    default:
        break;
    }

    if (ring_event != RING_EVT_NONE) {
        app_controller_dispatch_ring_event(controller,
                                           ring_event,
                                           0,
                                           now_ms,
                                           "power-event");
    }
}

hal_status_t app_controller_send_input(app_controller_t *controller,
                                       uint8_t buttons, int8_t dx, int8_t dy)
{
    if (ring_state_get() != RING_STATE_CONNECTED_ACTIVE) return HAL_ERR_BUSY;
    controller->pending_releases |= controller->accepted_buttons & ~buttons;
    buttons &= ~controller->pending_releases;
    if (buttons == controller->accepted_buttons && !dx && !dy) return HAL_OK;
    hal_hid_mouse_report_t report = { .buttons = buttons, .dx = dx, .dy = dy };
    hal_status_t status = hal_ble_send_mouse_report(&report);
    if (status == HAL_OK) {
        controller->accepted_buttons = buttons;
        controller->pending_releases = 0;
    } else if (controller->pending_releases) {
        // Keep retrying in ACTIVE even if the motion sensor has failed.
        power_manager_on_click();
    }
    return status;
}
