// SPDX-License-Identifier: MIT
// PowerFinger — Mock HAL for host-side unit testing
//
// Provides stub implementations of HAL functions that record calls
// and return configurable values for failure injection.

#pragma once

#include "hal_ble.h"
#include "hal_types.h"
#include "hal_sleep.h"
#include "hal_gpio.h"
#include <stdint.h>

// Reset all mock state between tests
void mock_hal_reset(void);

// --- Timer mock ---
void mock_hal_set_time_ms(uint32_t ms);
void mock_hal_advance_time_ms(uint32_t ms);
hal_sleep_mode_t mock_hal_get_last_sleep_mode(void);
int mock_hal_get_sleep_enter_count(void);

// --- ADC mock (for battery monitoring tests) ---
void mock_hal_set_adc_mv(uint32_t mv);
void mock_hal_set_adc_status(hal_status_t status);

// --- GPIO / sleep mock ---
hal_gpio_mode_t mock_hal_gpio_mode(hal_pin_t pin);
typedef void (*mock_hal_clock_observer_t)(bool level, hal_gpio_mode_t mode, bool data);
void mock_hal_observe_clock(hal_pin_t clock, hal_pin_t data, mock_hal_clock_observer_t observer);
void mock_hal_fail_next_gpio_mode(hal_pin_t pin, hal_gpio_mode_t mode);
void mock_hal_get_last_gpio_set(hal_pin_t *pin, bool *level);
int mock_hal_get_gpio_set_count(void);
void mock_hal_get_last_wake_gpio_mask(uint64_t *pin_mask, bool *level);
int mock_hal_get_wake_gpio_config_count(void);
uint64_t mock_hal_wake_mask(bool level);
uint32_t mock_hal_get_last_wake_timer_us(void);
int mock_hal_get_wake_timer_config_count(void);
void mock_hal_set_gpio_input(hal_pin_t pin, bool level);
void mock_hal_set_supported_wake_pins(uint64_t mask);
void mock_hal_set_wake_cause(hal_wake_cause_t cause);

// --- GPIO read sequence (for bit-banged protocol tests, e.g., PAW3204) ---
// Enqueue a sequence of return values for hal_gpio_get on a specific pin.
// When the sequence is exhausted, falls back to the normal pin level.
void mock_hal_set_gpio_read_sequence(hal_pin_t pin, const bool *values, int count);

// --- Storage mock (for role engine persistence tests) ---
void mock_hal_storage_seed(const char *key, const void *data, size_t len);
void mock_hal_inject_storage_init_failure(hal_status_t status, int count);
void mock_hal_inject_storage_set_failure(hal_status_t status, int count);
void mock_hal_inject_storage_commit_failure(hal_status_t status, int count);

// --- Hub BLE central mock (for hub control / companion protocol tests) ---
void mock_ble_central_clear_connected_rings(void);
void mock_ble_central_set_connected_ring(uint8_t ring_index, const uint8_t mac[6]);
void mock_ble_central_set_calibration_pending(uint8_t ring_index);
void mock_ble_central_set_ring_rssi(uint8_t ring_index, int8_t rssi_dbm);
void mock_ble_central_clear_bonds(void);
void mock_ble_central_seed_bond(const uint8_t mac[6]);
bool mock_ble_central_has_bond(const uint8_t mac[6]);
uint8_t mock_ble_central_get_scan_policy(void);
uint8_t mock_ble_central_get_expected_rings(void);
void mock_ble_central_inject_delete_bond_failure(hal_status_t status, int count);
void mock_ble_central_inject_scan_policy_failure(hal_status_t status, int count);

// --- ADC per-channel mock (for ball+Hall sensor tests) ---
void mock_hal_set_adc_mv_channel(uint8_t channel, uint32_t mv);

// --- SPI register mock (for PMW3360 sensor tests) ---
void mock_hal_spi_set_register(uint8_t addr, uint8_t value);
uint8_t mock_hal_spi_get_last_write_addr(void);
uint8_t mock_hal_spi_get_last_write_value(void);
int mock_hal_spi_get_write_count(void);
void mock_hal_inject_spi_failure(hal_status_t status, int count);

// --- Failure injection ---
// Set the return value for a specific HAL module's next N calls.
// After N calls, reverts to HAL_OK.
unsigned mock_hal_get_ble_report_count(void);
hal_hid_mouse_report_t mock_hal_get_last_ble_report(void);
void mock_hal_inject_ble_send_failure(hal_status_t status, int count);
void mock_hal_set_ble_conn_param_status(hal_status_t status);
int mock_hal_get_ble_conn_param_request_count(void);
void mock_hal_get_last_ble_conn_param_request(uint16_t *min_1_25ms,
                                              uint16_t *max_1_25ms);
void mock_hal_set_ble_connected(bool connected);
int mock_hal_get_ble_adv_start_count(void);
int mock_hal_get_ble_adv_stop_count(void);
uint32_t mock_hal_get_last_ble_adv_timeout_ms(void);
