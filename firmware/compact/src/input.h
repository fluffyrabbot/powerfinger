// SPDX-License-Identifier: MIT
#pragma once

#include "pat.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum pf_phase {
    PF_LOCKED,      // no permission to energize
    PF_RELEASE,     // both contacts must first open together
    PF_READY,       // click is independent of presence
    PF_WARMING,     // supply on, nothing to report
    PF_TRACKING,    // identified and initial sample drained
    PF_FAULT        // wait for release before a new attempt
};

enum {
    PF_PROFILE_BYTES = 12, PF_REPORT_BYTES = 4,
    PF_MAX_SLACK = 32, PF_MAX_QUIET_MS = 150,
    PF_RELEASE_MS = 12, PF_KEY_MS = 12, PF_SEAT_MS = 6, PF_DARK_MS = 16,
    PF_SETTLE_MS = 25, PF_RECHECK_MS = 100, PF_LIMIT_MS = 30000,
    PF_TRANSITIONS = 2, PF_BACKLOG_MS = 120, // one tap, at most eight 15 ms intervals
    PF_UNIT = 256
};

struct pf_profile {
    int16_t xx, xy, yx, yy; // calibrated outputs per raw count, signed Q8.8
    uint8_t quiet_ms, slack_x, slack_y;
};

struct pf_input {
    enum pf_phase phase;
    uint32_t open_at, seat_at, key_at, power_at, identified_at, dark_at;
    uint32_t held_at, queued_at, second_at;
    bool seated, key, pressed, sent, sync;
    uint8_t transitions; // debounced edges waiting for a report
    int32_t x, y; // bounded pending movement including fractional remainders
    int8_t offset_x, offset_y; // outstanding travel inside the resting dead zone
    struct pf_profile profile;
};

bool pf_decode(struct pf_profile *out, const uint8_t *data, size_t len);
void pf_reset(struct pf_input *input, uint32_t now, const struct pf_profile *profile);
void pf_fault(struct pf_input *input, uint32_t now);
void pf_tick(struct pf_input *input, uint32_t now, bool seat, bool key, bool edge);
bool pf_powered(const struct pf_input *input);
bool pf_probe_due(const struct pf_input *input, uint32_t now);
// The board owner must drop the rail on any negative return.
int pf_fetch(struct pf_input *input, uint32_t now, bool motion,
             struct pf_reader reader, struct pf_delta *delta);
// Returns true when movement had to be clipped or rejected.
bool pf_move(struct pf_input *input, uint32_t now, struct pf_delta delta);
bool pf_report(const struct pf_input *input, uint8_t report[PF_REPORT_BYTES]);
void pf_commit(struct pf_input *input);
