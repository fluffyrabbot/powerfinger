// SPDX-License-Identifier: MIT
// Driver hooks for the switched P1 sensor rail. Only the startup code calls them.
#pragma once

#include "hal_types.h"

// Once the supply is stable, establish pin states and request any further
// quiet time. Probe performs the actual register transactions.
hal_status_t p1_sensor_prepare(uint32_t *quiet_ms);
hal_status_t p1_sensor_probe(void);
