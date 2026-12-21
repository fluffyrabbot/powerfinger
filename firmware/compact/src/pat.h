// SPDX-License-Identifier: MIT
#pragma once

#include <stdint.h>

struct pf_delta {
    int16_t x;
    int16_t y;
};

// One addressed register read. Negative errno on timeout, NACK, or lift.
typedef int (*pf_read_fn)(void *ctx, uint8_t reg, uint8_t *value);
struct pf_reader {
    pf_read_fn read;
    void *ctx;
};

int pf_pat_identify(struct pf_reader bus);
// Returns 1 for a complete frame, 0 for no motion, negative errno on error.
int pf_pat_sample(struct pf_reader bus, struct pf_delta *delta);
