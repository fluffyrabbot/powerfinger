// SPDX-License-Identifier: MIT
// PowerFinger — Common sensor interface
//
// All sensor drivers (optical, ball+Hall, IMU) implement this interface.
// The main application code never includes driver-specific headers.

#pragma once

#include "hal_types.h"
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif

#ifdef CONFIG_POWERFINGER_CAPTURE
typedef struct {
    int16_t x, y;              // sensor axes before mapping, or XY field
    uint16_t angle_q4;         // sixteenths of a degree
    uint8_t status, error;     // motion byte or conversion and device status
} sensor_probe_t;
#endif

typedef struct {
    int16_t dx;                 // X delta since last read
    int16_t dy;                 // Y delta since last read
    uint8_t surface_confidence; // 0-255: SQUAL for optical, valid field for Hall, 0 for IMU
    bool    motion_detected;    // true if any delta above noise floor
#ifdef CONFIG_POWERFINGER_CAPTURE
    sensor_probe_t probe[2];    // Only included in the isolated measurement firmware
#endif
} sensor_reading_t;

// Initialize the sensor. Called once at boot after HAL init.
hal_status_t sensor_init(void);

#ifdef CONFIG_POWERFINGER_P1
// Start from zero after enabling VHEAD. Poll once per input loop. False
// means still settling. True returns the driver's final status, including
// a bus-busy failure. Discard the state on shutdown or power loss.
typedef struct {
    enum { SENSOR_START_OFF, SENSOR_START_RAIL, SENSOR_START_QUIET } phase;
    uint32_t due_ms;
} sensor_start_t;
bool sensor_start_poll(sensor_start_t *start, hal_status_t *result);
#endif

// Relative optical counts already have a zero point. Only drivers with an
// additive bias need a stationary window to estimate a correction.
bool sensor_needs_bias_calibration(void);

// Read accumulated deltas since last read.
// For optical sensors, the sensor accumulates internally.
// For Hall, the driver differences successive valid roller angles.
hal_status_t sensor_read(sensor_reading_t *out);

// Power down the sensor (for sleep modes).
hal_status_t sensor_power_down(void);

// Wake the sensor from power-down.
hal_status_t sensor_wake(void);
