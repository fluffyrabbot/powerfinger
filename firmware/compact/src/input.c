// SPDX-License-Identifier: MIT
#include "input.h"

static int16_t coefficient(const uint8_t *data)
{
    int32_t value = data[0] | (data[1] << 8);
    return (int16_t)(value >= 32768 ? value - 65536 : value);
}

static int64_t norm_squared(int16_t a, int16_t b)
{
    return (int64_t)a * a + (int64_t)b * b;
}

bool pf_decode(struct pf_profile *out, const uint8_t *data, size_t len)
{
    if (!out || !data || len != PF_PROFILE_BYTES || data[0] != 1 ||
        data[1] > PF_MAX_QUIET_MS || data[2] > PF_MAX_SLACK || data[3] > PF_MAX_SLACK) {
        return false;
    }
    struct pf_profile p = {
        coefficient(data + 4), coefficient(data + 6), coefficient(data + 8),
        coefficient(data + 10), data[1], data[2], data[3]
    };
    int64_t x = norm_squared(p.xx, p.xy);
    int64_t y = norm_squared(p.yx, p.yy);
    const int32_t lo = PF_UNIT / 16, hi = 16 * PF_UNIT;
    if (x < lo * lo || y < lo * lo || x > hi * hi || y > hi * hi) {
        return false;
    }
    // Accept either handedness. Reject nearly parallel or collapsed axes.
    int64_t dot = (int32_t)p.xx * p.yx + (int32_t)p.xy * p.yy;
    if (4 * dot * dot > x * y) { // rows must be at least 60 degrees apart
        return false;
    }
    *out = p;
    return true;
}

void pf_reset(struct pf_input *s, uint32_t now, const struct pf_profile *profile)
{
    *s = (struct pf_input){.phase = profile ? PF_RELEASE : PF_LOCKED,
                           .dark_at = now,
                           .open_at = now, .key_at = now, .seat_at = now, .sync = true};
    if (profile) {
        s->profile = *profile;
    }
}

static void discard_motion(struct pf_input *s)
{
    s->x = s->y = 0;
    s->offset_x = s->offset_y = 0;
}

void pf_fault(struct pf_input *s, uint32_t now)
{
    if (s->phase != PF_LOCKED) {
        s->phase = PF_FAULT;
    }
    s->open_at = now;
    s->dark_at = now;
    s->pressed = false;
    s->transitions = 0;
    s->sync = true;
    discard_motion(s);
}

bool pf_powered(const struct pf_input *s)
{
    return s->phase == PF_WARMING || s->phase == PF_TRACKING;
}

bool pf_probe_due(const struct pf_input *s, uint32_t now)
{
    return s->phase == PF_WARMING && now - s->power_at >= PF_SETTLE_MS;
}

int pf_fetch(struct pf_input *s, uint32_t now, bool motion,
             struct pf_reader reader, struct pf_delta *delta)
{
    *delta = (struct pf_delta){0};
    bool first = pf_probe_due(s, now);
    if (!first && s->phase != PF_TRACKING) {
        return 0;
    }
    // A disconnected or shorted head may never assert MOTION again.
    if (first || now - s->identified_at >= PF_RECHECK_MS) {
        int rc = pf_pat_identify(reader);
        if (rc) {
            return rc;
        }
        s->identified_at = now;
    }
    if (first) {
        struct pf_delta stale;
        int rc = pf_pat_sample(reader, &stale);
        if (rc < 0) {
            return rc;
        }
        s->phase = PF_TRACKING;
        return 0;
    }
    return motion ? pf_pat_sample(reader, delta) : 0;
}

void pf_tick(struct pf_input *s, uint32_t now, bool seat, bool key, bool edge)
{
    // Unsigned elapsed times also work over the uptime rollover.
    if (key != s->key) {
        s->key = key;
        s->key_at = now;
        s->open_at = now;
        if (s->profile.quiet_ms) {
            discard_motion(s);
        }
    }
    if (edge || seat != s->seated) {
        s->seat_at = now;
        s->open_at = now;
        s->seated = seat;
    }
    if (s->phase == PF_LOCKED) {
        return;
    }
    if (s->phase == PF_RELEASE || s->phase == PF_FAULT) {
        if (seat || key || edge) {
            s->open_at = now;
        } else if (now - s->open_at >= PF_RELEASE_MS) {
            s->phase = PF_READY;
        }
        return;
    }
    // Every stable edge toggles a binary button. Retain a complete tap
    // across a busy notification, but never replay an unbounded backlog.
    if (now - s->key_at >= PF_KEY_MS && key != s->pressed) {
        if (s->transitions == PF_TRANSITIONS) {
            pf_fault(s, now);
            return;
        }
        if (s->transitions == 0) {
            s->queued_at = now;
        } else {
            s->second_at = now;
            discard_motion(s);
        }
        s->transitions++;
        s->pressed = key;
        if (key) {
            s->held_at = s->key_at;
        }
    }
    // The key may be held while lifted. Only a debounced release ends
    // the hold, even if the surface contact toggles repeatedly.
    if ((s->pressed && now - s->held_at >= PF_LIMIT_MS) ||
        (s->transitions && now - s->queued_at >= PF_BACKLOG_MS)) {
        pf_fault(s, now);
        return;
    }
    // One open edge invalidates the full backlog even if it closed again
    // before the worker ran. A lift never synthesizes a primary action.
    if (pf_powered(s) && (!seat || edge)) {
        discard_motion(s);
        s->phase = PF_READY;
        s->seat_at = now;
        s->dark_at = now;
    }
    if (pf_powered(s) && now - s->power_at >= PF_LIMIT_MS) {
        pf_fault(s, now);
    }
    // Nominal QOD discharge to 1% takes 6.6 ms, beyond the debounce.
    // Require a separate off interval even for an almost immediate re-seat.
    if (s->phase == PF_READY && seat && now - s->seat_at >= PF_SEAT_MS &&
        now - s->dark_at >= PF_DARK_MS) {
        s->power_at = now;
        s->phase = PF_WARMING;
    }
}

// Only the excursion outside the resting band moves the cursor. Preserve
// sub-threshold steps between frames so a slow, deliberate stroke still works.
static int32_t excursion(int16_t movement, int8_t *offset, int32_t slack)
{
    int32_t value = movement + *offset;
    *offset = (int8_t)(value < -slack ? -slack : value > slack ? slack : value);
    return value - *offset;
}

static bool accumulate(int32_t *pending, int32_t movement)
{
    const int32_t limit = 127 * PF_UNIT + PF_UNIT - 1;
    int32_t sum = *pending + movement;
    *pending = sum > limit ? limit : sum < -limit ? -limit : sum;
    return *pending != sum;
}

bool pf_move(struct pf_input *s, uint32_t now, struct pf_delta delta)
{
    if (s->phase != PF_TRACKING || s->transitions > 1 ||
        now - s->key_at < s->profile.quiet_ms) {
        return true;
    }
    const struct pf_profile *p = &s->profile;
    int32_t x = excursion(delta.x, &s->offset_x, p->slack_x);
    int32_t y = excursion(delta.y, &s->offset_y, p->slack_y);
    bool clipped_x = accumulate(&s->x, x * p->xx + y * p->xy);
    bool clipped_y = accumulate(&s->y, x * p->yx + y * p->yy);
    return clipped_x || clipped_y;
}

bool pf_report(const struct pf_input *s, uint8_t report[PF_REPORT_BYTES])
{
    // Always begin or recover a notification stream with a neutral report.
    report[0] = s->sync ? 0 : (s->transitions ? !s->sent : s->sent);
    report[1] = s->sync ? 0 : (uint8_t)(s->x / PF_UNIT);
    report[2] = s->sync ? 0 : (uint8_t)(s->y / PF_UNIT);
    report[3] = 0;
    return s->sync || s->transitions || report[1] || report[2];
}

void pf_commit(struct pf_input *s)
{
    if (s->sync) {
        s->sync = false;
        s->sent = false;
        return;
    }
    if (s->transitions) {
        s->sent = !s->sent;
        s->transitions--;
        if (s->transitions) {
            s->queued_at = s->second_at;
        }
    }
    s->x %= PF_UNIT;
    s->y %= PF_UNIT;
}
