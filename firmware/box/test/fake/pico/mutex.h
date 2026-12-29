// SPDX-License-Identifier: MIT
#pragma once
#include <cstdlib>
#include "pico/time.h"
struct mutex_t { bool held; };
inline void mutex_init(mutex_t* m) { m->held = false; }
// The real one would wait for ever, so taking a mutex twice is a test failure.
inline void mutex_enter_blocking(mutex_t* m) { if (m->held) abort(); m->held = true; }
inline void mutex_exit(mutex_t* m) { if (!m->held) abort(); m->held = false; }
