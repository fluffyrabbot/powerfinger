// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
#define GPIO_OUT 1
#define GPIO_IN 0
uint32_t gpio_get_all();
inline bool gpio_get(unsigned pin) { return (gpio_get_all() >> pin) & 1; }
inline void gpio_init(unsigned) {}
inline void gpio_init_mask(uint32_t) {}
inline void gpio_put(unsigned, bool) {}
void gpio_put_masked(uint32_t mask, uint32_t value);
inline void gpio_set_dir(unsigned, bool) {}
inline void gpio_set_dir_masked(uint32_t, uint32_t) {}
inline void gpio_set_pulls(unsigned, bool, bool) {}
