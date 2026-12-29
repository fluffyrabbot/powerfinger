// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
#include "hardware/timer.h"
struct repeating_timer_t {};
typedef bool (*repeating_timer_callback_t)(repeating_timer_t*);
bool add_repeating_timer_us(int64_t delay_us, repeating_timer_callback_t callback, void* user_data, repeating_timer_t* out);
