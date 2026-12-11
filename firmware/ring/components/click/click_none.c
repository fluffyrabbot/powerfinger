// SPDX-License-Identifier: MIT
// PowerFinger — Null click driver (Phase 0: no physical button)

#include "click_interface.h"

hal_status_t click_init(void)
{
    return HAL_OK;
}

void click_reset(void)
{
}

click_sample_t click_read(click_source_t source)
{
    (void)source;
    return (click_sample_t){0};
}

hal_status_t click_deinit(void)
{
    return HAL_OK;
}
