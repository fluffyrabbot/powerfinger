// SPDX-License-Identifier: MIT
// A single task owns the head bus. Only open/close allocate or free handles.
#pragma once

#include "hal_types.h"

#define HAL_I2C_MAX_DEVICES 2

hal_status_t hal_i2c_open(hal_pin_t scl, hal_pin_t sda,
                          const uint8_t *addresses, size_t count);
hal_status_t hal_i2c_write(size_t device, const uint8_t *data, size_t length);
hal_status_t hal_i2c_read(size_t device, uint8_t reg, uint8_t *data, size_t length);
// Idempotent. Release both pins to inputs without pull-ups before rail removal.
hal_status_t hal_i2c_close(void);
