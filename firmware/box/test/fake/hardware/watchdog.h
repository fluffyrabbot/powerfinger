// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
void watchdog_enable(uint32_t delay_ms, bool pause_on_debug);
void watchdog_update();
void watchdog_disable();
void watchdog_reboot(uint32_t pc, uint32_t sp, uint32_t delay_ms);
