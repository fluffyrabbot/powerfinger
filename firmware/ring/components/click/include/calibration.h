// SPDX-License-Identifier: MIT
// PowerFinger — Boot-time sensor calibration
//
// Validate consecutive reads. Estimate a stationary offset only for drivers
// that need bias correction. Relative optical deltas retain zero offset.

#pragma once

#include "hal_types.h"
#include <stdbool.h>
#include <stdint.h>

// Boot only. A failed pass leaves motion disabled.
hal_status_t calibration_run(void);

// Consume one sample per runtime tick. HAL_ERR_BUSY means more samples
// are needed. A failed read or unstable window clears all partial results.
hal_status_t calibration_sample(void);

// Clear stored offsets and mark calibration invalid.
void calibration_reset(void);

// Returns true after a complete, valid sample window.
bool calibration_is_valid(void);

// Apply calibration offset to a sensor reading (subtract offset).
void calibration_apply(int16_t *dx, int16_t *dy);

// Get calibration offsets (for diagnostics)
void calibration_get_offsets(int16_t *out_offset_x, int16_t *out_offset_y);
