// SPDX-License-Identifier: MIT
// PowerFinger — Power management implementation
//
// Manages adaptive connection intervals, sleep entry/exit,
// battery voltage monitoring, thermal safety (NTC + charge MOSFET),
// USB VBUS detection, watchdog, and sensor power gating.

#include "power_manager.h"
#include "ring_config.h"
#include "ble_config.h"
#include "hal_adc.h"
#include "hal_gpio.h"
#include "hal_sleep.h"
#include "hal_timer.h"
#include "ble_gap_handler.h"

#include <math.h>
#include <limits.h>

#ifdef ESP_PLATFORM
#include "esp_log.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "sdkconfig.h"
static const char *TAG = "power_mgr";
#endif

// An untrusted P1 rail is grounds to stop on the first bad sample.
#ifdef CONFIG_POWERFINGER_P1
#define ADC_FAIL_THRESHOLD 1
#else
#define ADC_FAIL_THRESHOLD 5
#endif

// Approximate loaded-voltage state-of-charge mapping for a single-cell LiPo.
// This is intentionally conservative: the device cuts off early for cell
// protection, so values near the operating threshold are reported as effectively empty.
#define BATTERY_EMPTY_MV LOW_VOLTAGE_CUTOFF_MV
#define BATTERY_FULL_MV  4200

// --- Kconfig-gated hardware feature pins ---

#ifdef CONFIG_POWERFINGER_SENSOR_POWER_PIN
#define PIN_SENSOR_POWER ((hal_pin_t)CONFIG_POWERFINGER_SENSOR_POWER_PIN)
#else
#define PIN_SENSOR_POWER HAL_PIN_NONE
#endif

#ifdef CONFIG_POWERFINGER_VBAT_ADC_CHANNEL
#define VBAT_ADC_CHANNEL CONFIG_POWERFINGER_VBAT_ADC_CHANNEL
#else
#define VBAT_ADC_CHANNEL 0
#endif

#ifdef CONFIG_POWERFINGER_WAKE_GPIO_MASK
#define WAKE_GPIO_MASK ((uint64_t)CONFIG_POWERFINGER_WAKE_GPIO_MASK)
#elif defined(CONFIG_POWERFINGER_DOME_PIN)
#define WAKE_GPIO_MASK (1ULL << CONFIG_POWERFINGER_DOME_PIN)
#else
#define WAKE_GPIO_MASK 0ULL
#endif

// NTC temperature monitoring (Kconfig-gated: only present on boards with NTC)
#if defined(CONFIG_POWERFINGER_NTC_ADC_CHANNEL) && (CONFIG_POWERFINGER_NTC_ADC_CHANNEL >= 0)
#define NTC_ADC_CHANNEL ((hal_adc_channel_t)CONFIG_POWERFINGER_NTC_ADC_CHANNEL)
#define HAS_NTC 1
#else
#define HAS_NTC 0
#endif

// Charge enable GPIO (Kconfig-gated: P-ch MOSFET gate on VBUS line)
// GPIO high = gate high = MOSFET off = charge DISABLED (safe default via pull-up)
// GPIO low  = gate low  = MOSFET on  = charge ENABLED
#if defined(CONFIG_POWERFINGER_CHARGE_ENABLE_PIN) && (CONFIG_POWERFINGER_CHARGE_ENABLE_PIN >= 0)
#define PIN_CHARGE_ENABLE ((hal_pin_t)CONFIG_POWERFINGER_CHARGE_ENABLE_PIN)
#define HAS_CHARGE_CONTROL 1
#else
#define PIN_CHARGE_ENABLE HAL_PIN_NONE
#define HAS_CHARGE_CONTROL 0
#endif

// VBUS detection GPIO (Kconfig-gated: reads USB 5V presence)
#if defined(CONFIG_POWERFINGER_VBUS_DETECT_PIN) && (CONFIG_POWERFINGER_VBUS_DETECT_PIN >= 0)
#define PIN_VBUS_DETECT ((hal_pin_t)CONFIG_POWERFINGER_VBUS_DETECT_PIN)
#define HAS_VBUS_DETECT 1
#else
#define PIN_VBUS_DETECT HAL_PIN_NONE
#define HAS_VBUS_DETECT 0
#endif

// --- State ---

static uint32_t s_last_activity_ms = 0;
static uint32_t s_last_battery_check_ms = 0;
static bool s_connected = false;
static bool s_interaction_active = false;
static bool s_conn_param_rejected = false;  // active request rejected this link
static bool s_idle_param_rejected = false;
static bool s_conn_param_failed = false;    // timeout/failure: fail closed this link
static bool s_conn_param_pending = false;
static uint16_t s_conn_param_desired = 0;
static uint16_t s_conn_param_inflight = 0;
static uint16_t s_conn_param_actual = 0;
static uint32_t s_conn_param_deadline_ms = 0;
static uint32_t s_conn_param_retry_at_ms = 0;
static bool s_conn_param_retry_waiting = false;
static uint8_t s_conn_param_retry_count = 0;
static uint8_t s_adc_fail_count = 0;        // consecutive VBAT read failures
static uint32_t s_last_vbat_mv = 0;
static uint8_t s_last_battery_pct = 0;
static bool s_sensor_power_ready = false;
static bool s_sensor_power_state_known = false;
static bool s_sensor_power_enabled = false;
static uint64_t s_wake_gpio_mask = 0;
static bool s_low_battery_lockout = false;

// Thermal / charge state
static int8_t s_last_cell_temp_c = INT8_MIN;  // INT8_MIN = never read / not configured
static bool s_charging_enabled = false;
static bool s_vbus_present = false;
static bool s_charge_thermal_lockout = false;  // true when temp is outside safe range

static void request_conn_params(uint16_t interval, uint32_t now_ms)
{
    s_conn_param_desired = interval;
    if (!s_connected || s_conn_param_pending || s_conn_param_failed ||
        s_conn_param_retry_waiting ||
        (interval == BLE_CONN_ITVL_7_5MS && s_conn_param_rejected) ||
        (interval == BLE_CONN_ITVL_15MS && s_idle_param_rejected) ||
        interval == s_conn_param_actual) {
        return;
    }

    hal_status_t rc = (interval == BLE_CONN_ITVL_7_5MS) ?
        ble_gap_request_active_params() : ble_gap_request_idle_params();
    if (rc == HAL_OK) {
        s_conn_param_pending = true;
        s_conn_param_inflight = interval;
        s_conn_param_deadline_ms = now_ms + BLE_CONN_PARAM_UPDATE_TIMEOUT_MS;
    } else if (rc == HAL_ERR_REJECTED) {
#ifdef ESP_PLATFORM
        ESP_LOGW(TAG, "connection interval %u rejected for this link", interval);
#endif
        if (interval == BLE_CONN_ITVL_7_5MS) {
            s_conn_param_rejected = true;
        } else {
            s_idle_param_rejected = true;
        }
    } else if (s_conn_param_retry_count < BLE_CONN_PARAM_MAX_RETRIES) {
#ifdef ESP_PLATFORM
        ESP_LOGW(TAG, "connection interval submission failed (%d); scheduling retry", rc);
#endif
        s_conn_param_retry_count++;
        s_conn_param_retry_waiting = true;
        s_conn_param_retry_at_ms = now_ms + BLE_CONN_PARAM_RETRY_DELAY_MS *
                                   (1U << (s_conn_param_retry_count - 1U));
    } else {
        s_conn_param_failed = true;
#ifdef ESP_PLATFORM
        ESP_LOGW(TAG, "connection interval submission failed (%d); retry budget exhausted until reconnect", rc);
#endif
    }
}

// --- Switched sensor supply ---

static hal_status_t sensor_power_prepare(void)
{
    if (PIN_SENSOR_POWER == HAL_PIN_NONE || s_sensor_power_ready) {
        return HAL_OK;
    }

    hal_status_t rc = hal_gpio_init(PIN_SENSOR_POWER, HAL_GPIO_OUTPUT);
    if (rc == HAL_OK) {
        s_sensor_power_ready = true;
    }
    return rc;
}

static hal_status_t sensor_power_set(bool on)
{
    if (PIN_SENSOR_POWER == HAL_PIN_NONE) {
        return HAL_OK;
    }

    hal_status_t rc = sensor_power_prepare();
    if (rc != HAL_OK) {
        return rc;
    }

    if (on && s_low_battery_lockout) return HAL_ERR_REJECTED;
    if (s_sensor_power_state_known && s_sensor_power_enabled == on) {
        return HAL_OK;
    }

    rc = hal_gpio_set(PIN_SENSOR_POWER, on);
    if (rc == HAL_OK) {
        s_sensor_power_state_known = true;
        s_sensor_power_enabled = on;
    }
    return rc;
}

static uint8_t battery_percent_from_mv(uint32_t vbat_mv)
{
    if (vbat_mv <= BATTERY_EMPTY_MV) return 0;
    if (vbat_mv >= BATTERY_FULL_MV) return 100;
    return (uint8_t)(((vbat_mv - BATTERY_EMPTY_MV) * 100U) /
                     (BATTERY_FULL_MV - BATTERY_EMPTY_MV));
}

static hal_status_t read_battery_mv(uint32_t *battery_mv)
{
    uint32_t pin_mv;
    hal_status_t status = hal_adc_read_mv(VBAT_ADC_CHANNEL, &pin_mv);
    if (status != HAL_OK) return status;
#ifdef CONFIG_POWERFINGER_VBAT_DIVIDER_EQUAL
    // Both R30 and P1 use equal dividers on the calibrated VBAT channel.
#ifdef CONFIG_POWERFINGER_P1
    // Reject a broken bottom resistor, saturated input or unexpected supply.
    if (pin_mv > P1_MAX_SENSE_MV) return HAL_ERR_IO;
#endif
    *battery_mv = pin_mv * 2U;
#else
    *battery_mv = pin_mv;
#endif
    return HAL_OK;
}

static void update_battery_cache(uint32_t vbat_mv)
{
    s_last_vbat_mv = vbat_mv;
    s_last_battery_pct = battery_percent_from_mv(vbat_mv);
}

// --- NTC temperature conversion ---
// Uses B-parameter equation: T = 1 / (1/T0 + (1/B) * ln(R_NTC / R0))
// R_NTC is derived from ADC voltage across a voltage divider:
//   R_NTC = R_DIVIDER * V_ADC / (VCC - V_ADC)
// Returns temperature in degrees Celsius, or INT8_MIN on error.

#if HAS_NTC
static int8_t ntc_adc_to_temp_c(uint32_t adc_mv)
{
    if (adc_mv == 0 || adc_mv >= NTC_VCC_MV) {
        // Short or open circuit — cannot compute
        return INT8_MIN;
    }

    float r_ntc = (float)NTC_DIVIDER_R_OHMS * (float)adc_mv /
                  (float)(NTC_VCC_MV - adc_mv);

    if (r_ntc <= 0.0f) {
        return INT8_MIN;
    }

    float ln_ratio = logf(r_ntc / (float)NTC_R0_OHMS);
    float inv_t = (1.0f / NTC_T0_K) + (1.0f / (float)NTC_BETA) * ln_ratio;

    if (inv_t <= 0.0f) {
        return INT8_MIN;
    }

    float temp_c = (1.0f / inv_t) - 273.15f;

    // Clamp to int8_t range
    if (temp_c < -127.0f) return -127;
    if (temp_c > 127.0f) return 127;
    return (int8_t)temp_c;
}
#endif

// --- Charge control ---
// Charge MOSFET: GPIO high = off (safe default), GPIO low = on.

static void charge_set_enabled(bool enable)
{
    if (!HAS_CHARGE_CONTROL) {
        return;
    }

    // GPIO low = MOSFET on = charging enabled
    // GPIO high = MOSFET off = charging disabled
    if (hal_gpio_set(PIN_CHARGE_ENABLE, !enable) != HAL_OK) {
#ifdef ESP_PLATFORM
        ESP_LOGE(TAG, "charge control GPIO write failed");
#endif
        return;
    }
    s_charging_enabled = enable;
}

// Evaluate whether charging should be enabled based on current conditions.
// Requires: VBUS present, temperature in safe range, voltage not over limit.
static void charge_evaluate(void)
{
    if (!HAS_CHARGE_CONTROL) {
        return;
    }

    if (!s_vbus_present) {
        charge_set_enabled(false);
        s_charge_thermal_lockout = false;
        return;
    }

    // Stale or unavailable samples cannot authorize charging.
    if (s_adc_fail_count || !s_last_vbat_mv || s_last_cell_temp_c == INT8_MIN) {
        charge_set_enabled(false);
        return;
    }
    if (s_last_cell_temp_c >= CHARGE_TEMP_CUTOFF_C ||
        s_last_cell_temp_c <= CHARGE_TEMP_COLD_CUTOFF_C) {
        s_charge_thermal_lockout = true;
    } else if (s_last_cell_temp_c <= CHARGE_TEMP_RESUME_C &&
               s_last_cell_temp_c >= CHARGE_TEMP_COLD_RESUME_C) {
        s_charge_thermal_lockout = false;
    }

    charge_set_enabled(!s_charge_thermal_lockout && s_last_vbat_mv < CHARGE_OVERVOLTAGE_MV);
}

static void request_sensor_power(bool enabled)
{
    hal_status_t status = sensor_power_set(enabled);
    if (status != HAL_OK) {
#ifdef ESP_PLATFORM
        ESP_LOGW(TAG, "failed to set sensor power to %d: %d", enabled, status);
#endif
    }
}

static void note_activity(void)
{
    s_last_activity_ms = hal_timer_get_ms();
    // A click-only user must not cycle a disconnected or faulty head.
    // Only the recovery path may enable it again.
    if (!s_connected) {
        return;
    }

    s_interaction_active = true;

    request_conn_params(BLE_CONN_ITVL_7_5MS, s_last_activity_ms);
}

// --- Public API ---

hal_status_t power_manager_init(void)
{
    uint32_t now = hal_timer_get_ms();
    s_last_activity_ms = now;
    s_last_battery_check_ms = now;
    s_connected = false;
    s_interaction_active = false;
    s_conn_param_rejected = false;
    s_idle_param_rejected = false;
    s_conn_param_failed = false;
    s_conn_param_pending = false;
    s_conn_param_desired = BLE_CONN_ITVL_15MS;
    s_conn_param_inflight = 0;
    s_conn_param_actual = 0;
    s_conn_param_deadline_ms = 0;
    s_conn_param_retry_at_ms = 0;
    s_conn_param_retry_waiting = false;
    s_conn_param_retry_count = 0;
    s_adc_fail_count = 0;
    s_last_vbat_mv = 0;
    s_last_battery_pct = 0;
    s_sensor_power_ready = false;
    s_sensor_power_state_known = false;
    s_sensor_power_enabled = false;
    s_wake_gpio_mask = WAKE_GPIO_MASK;
#ifdef CONFIG_POWERFINGER_P1
    s_low_battery_lockout = true;  // until a valid supply reading, even on ADC init failure
#else
    s_low_battery_lockout = false;
#endif
    s_last_cell_temp_c = INT8_MIN;
    s_charging_enabled = false;
    s_vbus_present = false;
    s_charge_thermal_lockout = false;

#ifdef CONFIG_POWERFINGER_P1
    // Release both head leads before the ADC wait, even after a reset in
    // mid-transaction. Never enable a pull-up into an unpowered head.
    hal_status_t clock_rc = hal_gpio_init(CONFIG_POWERFINGER_SENSOR_SCLK_PIN, HAL_GPIO_INPUT);
    hal_status_t data_rc = hal_gpio_init(CONFIG_POWERFINGER_SENSOR_SDIO_PIN, HAL_GPIO_INPUT);
    if (clock_rc != HAL_OK || data_rc != HAL_OK) return HAL_ERR_IO;
#endif
    hal_status_t gate_rc = sensor_power_set(false);
    if (gate_rc != HAL_OK) return gate_rc;

    // Initialize battery ADC — failure is fatal for LiPo safety
    hal_status_t adc_rc = hal_adc_init(VBAT_ADC_CHANNEL);
    if (adc_rc != HAL_OK) {
#ifdef ESP_PLATFORM
        ESP_LOGE(TAG, "VBAT ADC init failed (%d) — battery monitoring unavailable", adc_rc);
#endif
        return HAL_ERR_IO;
    }

    // Initialize NTC ADC channel if configured
#if HAS_NTC
    adc_rc = hal_adc_init(NTC_ADC_CHANNEL);
    if (adc_rc != HAL_OK) {
#ifdef ESP_PLATFORM
        ESP_LOGE(TAG, "NTC ADC init failed (%d) — thermal monitoring unavailable", adc_rc);
#endif
        return HAL_ERR_IO;
    }
#endif

    // Initialize charge control GPIO (default: charging disabled via pull-up)
#if HAS_CHARGE_CONTROL
    hal_status_t charge_gpio_rc = hal_gpio_init(PIN_CHARGE_ENABLE, HAL_GPIO_OUTPUT);
    if (charge_gpio_rc != HAL_OK) {
#ifdef ESP_PLATFORM
        ESP_LOGE(TAG, "charge enable GPIO init failed (%d)", charge_gpio_rc);
#endif
        return charge_gpio_rc;
    }
    // Ensure charging is disabled until first safety check passes
    charge_set_enabled(false);
#endif

    // Initialize VBUS detection GPIO
#if HAS_VBUS_DETECT
    hal_status_t vbus_gpio_rc = hal_gpio_init(PIN_VBUS_DETECT, HAL_GPIO_INPUT);
    if (vbus_gpio_rc != HAL_OK) {
#ifdef ESP_PLATFORM
        ESP_LOGE(TAG, "VBUS detect GPIO init failed (%d)", vbus_gpio_rc);
#endif
        return vbus_gpio_rc;
    }
    s_vbus_present = hal_gpio_get(PIN_VBUS_DETECT);
#endif

    // Start with the load switch off. P1 R1 || R2 and C5 need at least
    // seven worst-case RC constants, including component tolerance.
#if defined(CONFIG_POWERFINGER_VBAT_SETTLE_MS) && CONFIG_POWERFINGER_VBAT_SETTLE_MS > 0
    hal_status_t settle_rc = hal_timer_delay_ms(CONFIG_POWERFINGER_VBAT_SETTLE_MS);
    if (settle_rc != HAL_OK) return settle_rc;
#endif

    // Prime the battery cache so the Battery Service is truthful from boot.
    uint32_t vbat_mv = 0;
    if (read_battery_mv(&vbat_mv) != HAL_OK) {
        s_low_battery_lockout = !s_vbus_present;
        return HAL_ERR_IO;
    }
    update_battery_cache(vbat_mv);
    s_low_battery_lockout = vbat_mv < LOW_VOLTAGE_CUTOFF_MV && !s_vbus_present;

#ifdef CONFIG_POWERFINGER_P1
    if (s_low_battery_lockout) return HAL_ERR_REJECTED;
#endif
    gate_rc = sensor_power_set(!s_low_battery_lockout);
    if (gate_rc != HAL_OK) return gate_rc;

    // Prime thermal cache and evaluate initial charge state
#if HAS_NTC
    {
        uint32_t ntc_mv = 0;
        if (hal_adc_read_mv(NTC_ADC_CHANNEL, &ntc_mv) == HAL_OK) {
            s_last_cell_temp_c = ntc_adc_to_temp_c(ntc_mv);
        }
    }
#endif
    charge_evaluate();

    // Register with task watchdog
#ifdef ESP_PLATFORM
    if (esp_task_wdt_add(NULL) != ESP_OK) return HAL_ERR_IO;
#endif

#ifdef ESP_PLATFORM
    ESP_LOGI(TAG, "power management initialized (VBAT ch=%d, NTC=%s, VBUS=%s, charge=%s)",
             VBAT_ADC_CHANNEL,
             HAS_NTC ? "yes" : "no",
             HAS_VBUS_DETECT ? "yes" : "no",
             HAS_CHARGE_CONTROL ? "yes" : "no");
#endif

    return HAL_OK;
}

void power_manager_on_connect(void)
{
    s_connected = true;
    s_interaction_active = false;
    s_last_activity_ms = hal_timer_get_ms();
    // Reset connection parameter rejection state so the new central gets
    // asked for 7.5ms active params. A previous central may have rejected
    // them, but a new one may accept.
    s_conn_param_rejected = false;
    s_idle_param_rejected = false;
    s_conn_param_failed = false;
    s_conn_param_pending = false;
    s_conn_param_desired = BLE_CONN_ITVL_15MS;
    s_conn_param_inflight = 0;
    s_conn_param_actual = 0;
    s_conn_param_deadline_ms = 0;
    s_conn_param_retry_at_ms = 0;
    s_conn_param_retry_waiting = false;
    s_conn_param_retry_count = 0;
    request_conn_params(BLE_CONN_ITVL_15MS, s_last_activity_ms);
}

void power_manager_on_disconnect(void)
{
    s_connected = false;
    s_interaction_active = false;
    s_conn_param_rejected = false;
    s_idle_param_rejected = false;
    s_conn_param_failed = false;
    s_conn_param_pending = false;
    s_conn_param_desired = 0;
    s_conn_param_inflight = 0;
    s_conn_param_actual = 0;
    s_conn_param_deadline_ms = 0;
    s_conn_param_retry_at_ms = 0;
    s_conn_param_retry_waiting = false;
    s_conn_param_retry_count = 0;
}

void power_manager_on_motion(void)
{
    note_activity();
}

void power_manager_on_click(void)
{
    note_activity();
}

void power_manager_on_conn_params_updated(uint16_t conn_interval_1_25ms)
{
    if (!s_connected || s_conn_param_failed) {
        return;
    }
    if (!s_conn_param_pending) {
        // A central may autonomously adjust parameters. Accept that as the
        // current fact, while timeout quarantine above still drops stale data.
        s_conn_param_actual = conn_interval_1_25ms;
        return;
    }
    uint16_t completed_interval = s_conn_param_inflight;
    s_conn_param_pending = false;
    s_conn_param_actual = conn_interval_1_25ms;
    if (completed_interval != s_conn_param_actual) {
        // Suppress only the target the central declined. Activity may have
        // selected the other target while this request was pending.
        if (completed_interval == BLE_CONN_ITVL_7_5MS) {
            s_conn_param_rejected = true;
        } else {
            s_idle_param_rejected = true;
        }
    }
    // Activity may have changed while the request was pending. Coalesce that
    // state change into one follow-up request after this completion.
    request_conn_params(s_conn_param_desired, hal_timer_get_ms());
}

void power_manager_on_conn_params_rejected(void)
{
    if (!s_connected || !s_conn_param_pending) {
        return;
    }
    s_conn_param_pending = false;
    if (s_conn_param_inflight == BLE_CONN_ITVL_7_5MS) {
        s_conn_param_rejected = true;
    } else {
        s_idle_param_rejected = true;
    }
    request_conn_params(s_conn_param_desired, hal_timer_get_ms());
}

power_event_t power_manager_tick(uint32_t now_ms)
{
    if (s_connected && s_conn_param_pending &&
        (int32_t)(now_ms - s_conn_param_deadline_ms) >= 0) {
        // A lost completion cannot safely be paired with a later request, so
        // suppress further changes for this connection until reconnect.
        s_conn_param_pending = false;
        s_conn_param_failed = true;
#ifdef ESP_PLATFORM
        ESP_LOGW(TAG, "connection interval completion missing; negotiation suspended until reconnect");
#endif
    }

    bool previous_vbus = s_vbus_present;
    // --- Thermal safety check (fast path when charging) ---
    // When VBUS is present, check temperature every THERMAL_CHECK_INTERVAL_MS.
    // Thermal emergency always takes priority over all other events.
#if HAS_VBUS_DETECT
    s_vbus_present = hal_gpio_get(PIN_VBUS_DETECT);
#endif

    if (s_low_battery_lockout) {
        if (!s_vbus_present) {
            return POWER_EVT_LOW_BATTERY;
        }

        // USB power is present again, so normal charging / thermal handling
        // may resume on this boot.
        s_low_battery_lockout = false;
        s_last_activity_ms = now_ms;
    }

    // Sample both channels on plug/unplug and at the same cadence. Do not
    // enable a charge gate on a fresh connection using old measurements.
    uint32_t interval_ms = s_vbus_present ? THERMAL_CHECK_INTERVAL_MS : BATTERY_CHECK_INTERVAL_MS;
    bool sample_due = previous_vbus != s_vbus_present ||
                      now_ms - s_last_battery_check_ms >= interval_ms;
#if HAS_NTC
    if (sample_due) {
        uint32_t ntc_mv = 0;
        s_last_cell_temp_c = INT8_MIN;
        if (hal_adc_read_mv(NTC_ADC_CHANNEL, &ntc_mv) == HAL_OK) {
            s_last_cell_temp_c = ntc_adc_to_temp_c(ntc_mv);

            if (s_last_cell_temp_c != INT8_MIN &&
                s_last_cell_temp_c >= THERMAL_EMERGENCY_TEMP_C) {
#ifdef ESP_PLATFORM
                ESP_LOGE(TAG, "THERMAL EMERGENCY: cell temp %d°C >= %d°C — forcing shutdown",
                         s_last_cell_temp_c, THERMAL_EMERGENCY_TEMP_C);
#endif
                charge_set_enabled(false);
                return POWER_EVT_THERMAL_SHUTDOWN;
            }
        }
    }
#endif

    // Resolve the latest policy before retrying, but complete safety checks
    // before any retry submission or idle event is emitted.
    bool became_idle = false;
    if (s_connected && s_interaction_active &&
        (now_ms - s_last_activity_ms) >= IDLE_TRANSITION_MS) {
        s_conn_param_desired = BLE_CONN_ITVL_15MS;
        s_interaction_active = false;
        became_idle = true;
    }

    // --- Battery voltage check ---
    if (sample_due) {
        s_last_battery_check_ms = now_ms;

        uint32_t vbat_mv = 0;
        if (read_battery_mv(&vbat_mv) == HAL_OK) {
            s_adc_fail_count = 0;
            update_battery_cache(vbat_mv);

            // Overvoltage check during charging
            if (s_vbus_present && vbat_mv >= CHARGE_OVERVOLTAGE_MV) {
#ifdef ESP_PLATFORM
                ESP_LOGW(TAG, "overvoltage during charging: %lu mV >= %d mV — disabling charge",
                         (unsigned long)vbat_mv, CHARGE_OVERVOLTAGE_MV);
#endif
                charge_set_enabled(false);
            }

            if (vbat_mv < LOW_VOLTAGE_CUTOFF_MV) {
                s_low_battery_lockout = !s_vbus_present;
#ifdef ESP_PLATFORM
                ESP_LOGW(TAG, "low battery: %lu mV < %d mV cutoff",
                         (unsigned long)vbat_mv, LOW_VOLTAGE_CUTOFF_MV);
#endif
                return POWER_EVT_LOW_BATTERY;
            }
        } else {
            charge_set_enabled(false);
            s_adc_fail_count++;
            // ADC read failure — safety check skipped this cycle.
            // After ADC_FAIL_THRESHOLD consecutive failures, force shutdown
            // rather than running indefinitely without LiPo protection.
#ifdef ESP_PLATFORM
            ESP_LOGW(TAG, "VBAT ADC read failed (%d/%d consecutive)",
                     s_adc_fail_count, ADC_FAIL_THRESHOLD);
#endif
            if (s_adc_fail_count >= ADC_FAIL_THRESHOLD) {
                s_low_battery_lockout = !s_vbus_present;
#ifdef ESP_PLATFORM
                ESP_LOGE(TAG, "VBAT ADC failed %d consecutive reads — forcing shutdown (LiPo safety)",
                         s_adc_fail_count);
#endif
                return POWER_EVT_LOW_BATTERY;
            }
        }
        charge_evaluate();
    }

    // Retry transient HAL submission failures only after battery and thermal
    // safety work has completed for this tick.
    if (s_connected && !s_conn_param_pending && !s_conn_param_failed &&
        s_conn_param_retry_waiting &&
        (int32_t)(now_ms - s_conn_param_retry_at_ms) >= 0) {
        s_conn_param_retry_at_ms = 0;
        s_conn_param_retry_waiting = false;
    }
    if (s_connected) {
        request_conn_params(s_conn_param_desired, now_ms);
    }
    if (became_idle) {
        return POWER_EVT_IDLE_TIMEOUT;
    }

    // --- Sleep timeout check (idle only) ---
    if (s_connected && !s_interaction_active &&
        (now_ms - s_last_activity_ms) >= SLEEP_TIMEOUT_MS) {

        // Suppress sleep timeout while USB is plugged in.
        // The device stays awake for charging + thermal monitoring.
        // Note: thermal emergency and low-battery ALWAYS override this.
        if (s_vbus_present) {
            // Reset sleep timer so we don't immediately re-trigger next tick
            s_last_activity_ms = now_ms;
            return POWER_EVT_NONE;
        }

        // app_controller releases the bus before the switch is turned off.
        return POWER_EVT_SLEEP_TIMEOUT;
    }

    return POWER_EVT_NONE;
}

uint8_t power_manager_get_battery_level(void)
{
    return s_last_battery_pct;
}

uint32_t power_manager_get_last_battery_mv(void)
{
    return s_last_vbat_mv;
}

int8_t power_manager_get_cell_temp_c(void)
{
    return s_last_cell_temp_c;
}

bool power_manager_is_vbus_present(void)
{
    return s_vbus_present;
}

bool power_manager_is_charging_enabled(void)
{
    return s_charging_enabled;
}

void power_manager_feed_watchdog(void)
{
#ifdef ESP_PLATFORM
    esp_task_wdt_reset();
#endif
}

hal_status_t power_manager_set_sensor_power(bool enabled)
{
    return sensor_power_set(enabled);
}

void power_manager_set_wake_gpio_mask(uint64_t pin_mask)
{
    s_wake_gpio_mask = pin_mask;
}

#ifdef CONFIG_POWERFINGER_P1
static hal_status_t arm_contact_wake(uint64_t mask)
{
    // GPIO wake is level-sensitive. A held contact must wait for release
    // instead of immediately rebooting at the advertising timeout. The other
    // pen contact can still wake on press. R8/R9 provide the only pull-ups.
    if (!mask || (mask & ~WAKE_GPIO_MASK)) return HAL_ERR_INVALID_ARG;
    uint64_t held = 0;
    for (hal_pin_t pin = 0; pin < 64; ++pin) {
        uint64_t bit = UINT64_C(1) << pin;
        if (!(mask & bit)) continue;
        if (!hal_sleep_gpio_can_wake(pin)) return HAL_ERR_NOT_SUPPORTED;
        // Sleep can also follow a failed click initialization.
        hal_status_t rc = hal_gpio_init(pin, HAL_GPIO_INPUT);
        if (rc != HAL_OK) return rc;
        if (!hal_gpio_get(pin)) held |= bit;
    }
    if (mask != held) {
        hal_status_t rc = hal_sleep_configure_wake_gpio_mask(mask & ~held, false);
        if (rc != HAL_OK) return rc;
    }
    return held ? hal_sleep_configure_wake_gpio_mask(held, true) : HAL_OK;
}
#endif

void power_manager_enter_sleep(bool deep)
{
    // Disable charging before sleep — hardware pull-up provides backup,
    // but explicitly disabling is defense-in-depth.
    charge_set_enabled(false);

    if (deep) {
        request_sensor_power(false);
#ifdef CONFIG_POWERFINGER_P1
        // No VBUS on P1. Removal and replacement of the pack or EN reset
        // restores power. Periodic boot loops would further drain a weak pack.
        if (s_low_battery_lockout) {
            hal_status_t sleep = hal_sleep_enter(HAL_SLEEP_DEEP);
#ifdef ESP_PLATFORM
            ESP_LOGE(TAG, "unexpected return from cutoff sleep (%d)", sleep);
#else
            (void)sleep;
#endif
            return;
        }
#endif
#ifdef ESP_PLATFORM
        ESP_LOGI(TAG, "entering deep sleep");
#endif
        // Select one wake policy, with timer recovery if it cannot be armed.
        bool has_wake_source = false;
        bool low_battery_vbus_only = s_low_battery_lockout;

        if (low_battery_vbus_only) {
#if HAS_VBUS_DETECT
            hal_status_t vbus_rc = hal_sleep_configure_wake_gpio(PIN_VBUS_DETECT, true);
            if (vbus_rc == HAL_OK) {
                has_wake_source = true;
            } else {
#ifdef ESP_PLATFORM
                ESP_LOGW(TAG, "low-battery VBUS wake config failed (%d) — falling back to timer wake",
                         vbus_rc);
#endif
            }
#else
#ifdef ESP_PLATFORM
            ESP_LOGW(TAG, "low-battery lockout requested but no VBUS detect pin is configured");
#endif
#endif
        }

        hal_status_t gpio_rc = HAL_ERR_NOT_SUPPORTED;
        if (!low_battery_vbus_only && s_wake_gpio_mask != 0) {
#ifdef CONFIG_POWERFINGER_P1
            gpio_rc = arm_contact_wake(s_wake_gpio_mask);
#else
            gpio_rc = hal_sleep_configure_wake_gpio_mask(s_wake_gpio_mask, false);
#endif
        }
        if (!low_battery_vbus_only && gpio_rc == HAL_OK) {
            has_wake_source = true;
        } else if (!low_battery_vbus_only && s_wake_gpio_mask != 0) {
#ifdef ESP_PLATFORM
            ESP_LOGW(TAG, "wake GPIO mask 0x%llx config failed (%d) — adding timer wake",
                     (unsigned long long)s_wake_gpio_mask, gpio_rc);
#endif
        }
        // Safety net: timer wake so device eventually wakes even if a GPIO wake
        // source is unavailable. When low-battery lockout is active we prefer a
        // VBUS-only wake, but still fall back to a timer so the device is not
        // left in an unrecoverable sleep if board support is incomplete.
        if (!has_wake_source) {
            hal_status_t timer_rc = hal_sleep_configure_wake_timer(60 * 1000 * 1000);
            if (timer_rc == HAL_OK) {
                has_wake_source = true;
            } else {
#ifdef ESP_PLATFORM
                ESP_LOGE(TAG, "wake timer config failed (%d)", timer_rc);
#endif
            }
        }

        // Guard: if no wake source is available, deep sleep is permanent.
        // Restart instead so the device remains recoverable.
        if (!has_wake_source) {
#ifdef ESP_PLATFORM
            ESP_LOGE(TAG, "no wake source available — restarting instead of deep sleep");
            esp_restart();
#endif
        }

        hal_sleep_enter(HAL_SLEEP_DEEP);
        // Does not return — device reboots on wake
    } else {
        // The CPU resumes in place. Retain the configured head and its rail.
        hal_status_t sleep = hal_sleep_enter(HAL_SLEEP_LIGHT);
#ifdef ESP_PLATFORM
        if (sleep != HAL_OK) ESP_LOGW(TAG, "light sleep failed (%d)", sleep);
#else
        (void)sleep;
#endif
    }
}
