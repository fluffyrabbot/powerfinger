// SPDX-License-Identifier: MIT
// PowerFinger — Common click input interface
//
// All click mechanisms (snap dome, piezo+LRA) implement this interface.

#pragma once

#include "hal_types.h"
#include <stdbool.h>

typedef enum {
    CLICK_SOURCE_PRIMARY = 0,
    CLICK_SOURCE_SECONDARY,
} click_source_t;

// Initialize click hardware (GPIO for dome, ADC+PWM for piezo).
hal_status_t click_init(void);

typedef struct {
    bool pressed;   // stable state to report to the host
    bool settling;  // withhold movement during a possible switch transition
} click_sample_t;

// Discard old edges and require release of any held switch on a new link.
void click_reset(void);

// Consume at most one debounced transition per source per main loop tick.
click_sample_t click_read(click_source_t source);

// Deinitialize (for power-down)
hal_status_t click_deinit(void);
