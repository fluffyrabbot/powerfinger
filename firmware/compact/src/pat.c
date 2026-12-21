// SPDX-License-Identifier: MIT
// PAT9125EL-TKIT, public register table v1.2. Diagnostic reads only.
// No bank switching, emitter writes or speculative surface tuning.
#include "pat.h"

#include <errno.h>
#include <stddef.h>

enum {
    ID1 = 0x00, ID2 = 0x01, STATUS = 0x02, X_LO = 0x03, Y_LO = 0x04,
    XY_HI = 0x12, ORIENTATION = 0x19,
    EXPECTED_ID1 = 0x31, EXPECTED_ID2 = 0x91,
    MOTION_VALID = 0x80, DEFAULT_ORIENTATION = 0x04
};

int pf_pat_identify(struct pf_reader bus)
{
    static const uint8_t expected[][2] = {
        {ID1, EXPECTED_ID1}, {ID2, EXPECTED_ID2}, {ORIENTATION, DEFAULT_ORIENTATION}
    };
    if (!bus.read) {
        return -EINVAL;
    }
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        uint8_t value;
        int rc = bus.read(bus.ctx, expected[i][0], &value);
        if (rc != 0) {
            return rc;
        }
        if (value != expected[i][1]) {
            return -ENODEV;
        }
    }
    return 0;
}

static int16_t signed12(uint8_t low, uint8_t high)
{
    int value = low | ((high & 0x0f) << 8);
    return (int16_t)(value >= 2048 ? value - 4096 : value);
}

int pf_pat_sample(struct pf_reader bus, struct pf_delta *delta)
{
    if (!delta) {
        return -EINVAL;
    }
    *delta = (struct pf_delta){0};
    if (!bus.read) {
        return -EINVAL;
    }
    uint8_t status, x, y, high;
    int rc = bus.read(bus.ctx, STATUS, &status);
    if (rc != 0 || !(status & MOTION_VALID)) {
        return rc;
    }
    if ((rc = bus.read(bus.ctx, X_LO, &x)) != 0 ||
        (rc = bus.read(bus.ctx, Y_LO, &y)) != 0 ||
        (rc = bus.read(bus.ctx, XY_HI, &high)) != 0) {
        return rc;
    }
    delta->x = signed12(x, high >> 4);
    delta->y = signed12(y, high);
    return 1;
}
