// SPDX-License-Identifier: MIT
// TMAG5273, SLYS045C §§6.3.3, 6.5.1 and 8.1. A2 and B2 share the same range.
#pragma once

#define TMAG_X_ADDRESS         0x35    // TMAG5273A2
#define TMAG_Y_ADDRESS         0x22    // TMAG5273B2
#define TMAG_DEVICE_CONFIG_1   0x00
#define TMAG_DEVICE_CONFIG_2   0x01
#define TMAG_DEVICE_ID         0x0d
#define TMAG_X_RESULT_MSB      0x12
#define TMAG_CONV_STATUS       0x18
#define TMAG_AVERAGE_8         0x0c
#define TMAG_STANDBY           0x00
#define TMAG_MEASURE_XYX       0x80    // §7.1.3.3 centres X sampling around Y
#define TMAG_ANGLE_XY          0x04
#define TMAG_TRIGGER           0x80
#define TMAG_POR               0x10
#define TMAG_DIAG_ERROR        0x02
#define TMAG_READY             0x01
#define TMAG_SET_COUNT_MASK    0xe0
#define TMAG_SET_COUNT_STEP    0x20
#define TMAG_DEVICE_ERRORS     0x0f
#define TMAG_TURN_Q4           (360 * 16)

// Provisional fixture limits. Check a complete turn, temperature and both
// magnet gaps on a bench before a pointing trial. Nominal 250 LSB/mT (TI §5.8).
#define ROLLER_MIN_FIELD_RAW   4096
#define ROLLER_MAX_FIELD_RAW   30000
#define ROLLER_MAX_STEP_Q4     (120 * 16)
#define ROLLER_MAX_GAP_MS      12
// At 1 kHz wait at least one whole tick for 8x XYX. Check READY as well.
#define ROLLER_CONVERSION_MS   2
