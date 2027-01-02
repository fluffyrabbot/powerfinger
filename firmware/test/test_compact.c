// SPDX-License-Identifier: MIT
#include "input.h"
#include "unity.h"
#include <errno.h>
#include <string.h>

void setUp(void) {}
void tearDown(void) {}

struct head {
    uint8_t regs[32];
    uint8_t order[8];
    int count, fail;
};

static int fake_read(void *ctx, uint8_t reg, uint8_t *out)
{
    struct head *head = ctx;
    if (reg >= sizeof(head->regs) || head->count >= (int)sizeof(head->order)) {
        return -EINVAL;
    }
    head->order[head->count++] = reg;
    if (reg == head->fail) {
        return -ETIMEDOUT;
    }
    *out = head->regs[reg];
    return 0;
}

static void test_identification(void)
{
    struct head h = {.regs = {0x31, 0x91, [0x19] = 4}, .fail = -1};
    struct pf_reader r = {fake_read, &h};
    TEST_ASSERT_EQUAL_INT(0, pf_pat_identify(r));
    const uint8_t regs[] = {0, 1, 0x19};
    TEST_ASSERT_EQUAL_INT(0, memcmp(regs, h.order, 3));
    for (int k = 0; k < 3; ++k) {
        h.count = 0;
        h.regs[regs[k]] ^= 1;
        TEST_ASSERT_EQUAL_INT(-ENODEV, pf_pat_identify(r));
        h.regs[regs[k]] ^= 1;
        h.count = 0;
        h.fail = regs[k];
        TEST_ASSERT_EQUAL_INT(-ETIMEDOUT, pf_pat_identify(r));
        h.fail = -1;
    }
}

static void test_all_12_bit_values(void)
{
    struct head h = {.regs = {[2] = 0x80}, .fail = -1};
    struct pf_reader bus = {fake_read, &h};
    struct pf_delta d;
    const uint8_t regs[] = {2, 3, 4, 0x12};
    for (int n = 0; n <= 4095; ++n) {
        h.count = 0;
        h.regs[3] = n;
        h.regs[4] = 4095 - n;
        h.regs[0x12] = ((n >> 8) << 4) | ((4095 - n) >> 8);
        TEST_ASSERT_EQUAL_INT(1, pf_pat_sample(bus, &d));
        TEST_ASSERT_EQUAL_INT(0, memcmp(regs, h.order, 4));
        TEST_ASSERT_EQUAL_INT(n >= 2048 ? n - 4096 : n, d.x);
        TEST_ASSERT_EQUAL_INT(-d.x - 1, d.y);
    }
    for (int i = 0; i < 4; ++i) {
        h.count = 0;
        h.fail = regs[i];
        d = (struct pf_delta){22, -22};
        TEST_ASSERT_EQUAL_INT(-ETIMEDOUT, pf_pat_sample(bus, &d));
        TEST_ASSERT_EQUAL_INT(0, d.x);
        TEST_ASSERT_EQUAL_INT(0, d.y);
    }
    h.count = 0;
    h.regs[2] = 0x7f;
    TEST_ASSERT_EQUAL_INT(0, pf_pat_sample(bus, &d));
    TEST_ASSERT_EQUAL_INT(1, h.count);
}

static const struct pf_profile unity_gain = {.xx = PF_UNIT, .yy = PF_UNIT};

static void test_closed_at_start_and_rollover(void)
{
    struct pf_input s;
    uint8_t report[4];
    pf_reset(&s, 0, NULL);
    for (int i = 0; i < 1000; ++i) {
        pf_tick(&s, i, i > 100, i < 900, false);
        TEST_ASSERT_FALSE(pf_powered(&s));
        TEST_ASSERT_FALSE(s.pressed);
    }
    uint32_t t = UINT32_MAX - 50;
    pf_reset(&s, t, &unity_gain);
    pf_tick(&s, t, true, true, true);
    pf_tick(&s, t + 38, true, true, false);
    TEST_ASSERT_EQUAL_INT(PF_RELEASE, s.phase);
    pf_tick(&s, t + 45, false, false, true);
    pf_tick(&s, t + 56, false, false, false);
    TEST_ASSERT_EQUAL_INT(PF_RELEASE, s.phase);
    pf_tick(&s, t + 57, false, false, false);
    TEST_ASSERT_EQUAL_INT(PF_READY, s.phase);
    TEST_ASSERT_TRUE(pf_report(&s, report));
    uint8_t neutral[4] = {0};
    TEST_ASSERT_EQUAL_INT(0, memcmp(neutral, report, 4));
    pf_commit(&s);
    TEST_ASSERT_FALSE(pf_report(&s, report));
}

static struct pf_input ready(const struct pf_profile *profile)
{
    struct pf_input s;
    pf_reset(&s, 0, profile);
    pf_tick(&s, 12, false, false, false);
    pf_commit(&s);
    return s;
}

static void test_drain_and_quiet_head_failure(void)
{
    struct pf_input s = ready(&unity_gain);
    struct head h = {.regs = {0x31, 0x91, 0x80, 42, 5, [0x19] = 4}, .fail = -1};
    struct pf_reader r = {fake_read, &h};
    struct pf_delta d;
    pf_tick(&s, 15, true, false, true);
    pf_tick(&s, 21, true, false, false);
    TEST_ASSERT_EQUAL_INT(0, pf_fetch(&s, 45, true, r, &d));
    TEST_ASSERT_EQUAL_INT(0, h.count);
    TEST_ASSERT_EQUAL_INT(0, pf_fetch(&s, 46, true, r, &d));
    TEST_ASSERT_EQUAL_INT(7, h.count);
    TEST_ASSERT_EQUAL_INT(0, d.x);
    TEST_ASSERT_EQUAL_INT(PF_TRACKING, s.phase);
    h.count = 0;
    TEST_ASSERT_EQUAL_INT(1, pf_fetch(&s, 47, true, r, &d));
    TEST_ASSERT_EQUAL_INT(42, d.x);
    TEST_ASSERT_EQUAL_INT(5, d.y);
    h.count = 0;
    h.fail = 0;
    TEST_ASSERT_EQUAL_INT(0, pf_fetch(&s, 45 + PF_RECHECK_MS, false, r, &d));
    TEST_ASSERT_EQUAL_INT(0, h.count);
    TEST_ASSERT_EQUAL_INT(-ETIMEDOUT, pf_fetch(&s, 46 + PF_RECHECK_MS, false, r, &d));
    pf_fault(&s, 46 + PF_RECHECK_MS);
    TEST_ASSERT_FALSE(pf_powered(&s));
    TEST_ASSERT_EQUAL_INT(0, pf_fetch(&s, 47 + PF_RECHECK_MS, true, r, &d));
    TEST_ASSERT_EQUAL_INT(1, h.count);
}

static void test_lift_purges_movement_and_never_clicks(void)
{
    struct pf_input s = ready(&unity_gain);
    struct pf_delta d = {19, 25};
    uint8_t r[4];
    pf_tick(&s, 15, true, false, true);
    pf_tick(&s, 19, true, false, false);
    TEST_ASSERT_FALSE(pf_powered(&s));
    pf_tick(&s, 21, true, false, false);
    TEST_ASSERT_TRUE(pf_powered(&s));
    TEST_ASSERT_TRUE(pf_move(&s, 30, d));
    TEST_ASSERT_FALSE(pf_probe_due(&s, 45));
    TEST_ASSERT_TRUE(pf_probe_due(&s, 46));
    s.phase = PF_TRACKING;
    TEST_ASSERT_FALSE(pf_move(&s, 55, d));
    TEST_ASSERT_TRUE(pf_report(&s, r));
    TEST_ASSERT_FALSE(r[0]);
    pf_tick(&s, 56, true, false, true); // opened and closed between ticks
    TEST_ASSERT_FALSE(pf_powered(&s));
    TEST_ASSERT_FALSE(pf_report(&s, r));
    pf_tick(&s, 62, true, false, false);
    TEST_ASSERT_FALSE(pf_powered(&s));
    pf_tick(&s, 56 + PF_DARK_MS - 1, true, false, false);
    TEST_ASSERT_FALSE(pf_powered(&s));
    pf_tick(&s, 56 + PF_DARK_MS, true, false, false);
    TEST_ASSERT_TRUE(pf_powered(&s));
    pf_tick(&s, 57 + PF_DARK_MS, false, false, true);
    TEST_ASSERT_FALSE(pf_powered(&s));
    TEST_ASSERT_FALSE(pf_report(&s, r));
}

static void test_switch_is_independent_and_failure_releases(void)
{
    uint8_t r[4];
    struct pf_input s = ready(&unity_gain);
    pf_tick(&s, 13, false, true, false);
    pf_tick(&s, 20, false, false, false);
    pf_tick(&s, 22, false, true, false);
    pf_tick(&s, 33, false, true, false);
    TEST_ASSERT_FALSE(pf_report(&s, r));
    pf_tick(&s, 34, false, true, false);
    TEST_ASSERT_TRUE(pf_report(&s, r));
    TEST_ASSERT_TRUE(r[0]);
    TEST_ASSERT_FALSE(pf_powered(&s));
    pf_commit(&s);
    pf_tick(&s, 60, true, true, true);
    pf_tick(&s, 66, true, true, false);
    TEST_ASSERT_TRUE(pf_powered(&s));
    pf_tick(&s, 66 + PF_LIMIT_MS, true, true, false);
    TEST_ASSERT_EQUAL_INT(PF_FAULT, s.phase);
    TEST_ASSERT_TRUE(pf_report(&s, r));
    TEST_ASSERT_EQUAL_INT(0, r[0]);
    pf_commit(&s);
    pf_tick(&s, 50000, true, true, false);
    TEST_ASSERT_FALSE(pf_powered(&s));
    TEST_ASSERT_FALSE(pf_report(&s, r));
    pf_reset(&s, 50002, NULL);
    TEST_ASSERT_EQUAL_INT(PF_LOCKED, s.phase);
    TEST_ASSERT_TRUE(pf_report(&s, r));
    TEST_ASSERT_FALSE(r[0]);
}

static void test_held_key_expires_during_lift(void)
{
    struct pf_input s = ready(&unity_gain);
    uint8_t report[PF_REPORT_BYTES];
    pf_tick(&s, 20, false, true, false);
    pf_tick(&s, 32, false, true, false);
    TEST_ASSERT_TRUE(pf_report(&s, report));
    TEST_ASSERT_EQUAL_INT(1, report[0]);
    pf_commit(&s);
    // A brief open glitch does not restart a stable hold timer.
    pf_tick(&s, 15 + PF_LIMIT_MS, false, false, false);
    pf_tick(&s, 18 + PF_LIMIT_MS, false, true, false);
    pf_tick(&s, 20 + PF_LIMIT_MS, false, true, false);
    TEST_ASSERT_EQUAL_INT(PF_FAULT, s.phase);
    TEST_ASSERT_TRUE(pf_report(&s, report));
    TEST_ASSERT_EQUAL_INT(0, report[0]);
    pf_commit(&s);
    pf_tick(&s, 40000, false, true, false);
    TEST_ASSERT_FALSE(pf_report(&s, report));
    TEST_ASSERT_EQUAL_INT(PF_FAULT, s.phase);
}

static void test_tap_survives_busy_stream(void)
{
    struct pf_input s = ready(&unity_gain);
    s.phase = PF_TRACKING;
    s.seated = true;
    uint8_t report[PF_REPORT_BYTES];
    pf_tick(&s, 20, true, true, false);
    pf_tick(&s, 32, true, true, false);
    TEST_ASSERT_TRUE(pf_report(&s, report));
    TEST_ASSERT_EQUAL_INT(1, report[0]);
    // The previous notification is still in flight. No commit yet.
    pf_tick(&s, 36, true, false, false);
    pf_tick(&s, 48, true, false, false);
    TEST_ASSERT_TRUE(pf_move(&s, 49, (struct pf_delta){1, 0}));
    for (int button = 1; button >= 0; button--) {
        TEST_ASSERT_TRUE(pf_report(&s, report));
        TEST_ASSERT_EQUAL_INT(button, report[0]);
        TEST_ASSERT_EQUAL_INT(0, report[1]);
        pf_commit(&s);
    }
    TEST_ASSERT_FALSE(pf_report(&s, report));
}

static void test_late_or_overfull_taps_fail_neutral(void)
{
    for (int timeout = 0; timeout <= 1; timeout++) {
        struct pf_input s = ready(&unity_gain);
        uint8_t report[PF_REPORT_BYTES];
        const uint32_t start = UINT32_MAX - 42;
        pf_tick(&s, start, false, true, false);
        pf_tick(&s, start+12, false, true, false);
        pf_tick(&s, start+14, false, false, false);
        pf_tick(&s, start+26, false, false, false);
        if (timeout) {
            pf_tick(&s, start+12+PF_BACKLOG_MS, false, false, false);
        } else {
            pf_tick(&s, start+28, false, true, false);
            pf_tick(&s, start+40, false, true, false);
        }
        TEST_ASSERT_EQUAL_INT(PF_FAULT, s.phase);
        TEST_ASSERT_TRUE(pf_report(&s, report));
        TEST_ASSERT_EQUAL_INT(0, report[0]);
        pf_commit(&s);
        TEST_ASSERT_FALSE(pf_report(&s, report));
    }
}

static void test_committing_first_tap_edge_advances_backlog_deadline(void)
{
    struct pf_input s = ready(&unity_gain);
    uint8_t report[PF_REPORT_BYTES];
    // Queue a press at t=112 and a release at t=212 (100 ms later).
    pf_tick(&s, 100, false, true, false);
    pf_tick(&s, 112, false, true, false);
    pf_tick(&s, 200, false, false, false);
    pf_tick(&s, 212, false, false, false);
    // Deliver the press at t=220; the queued release is only 8 ms old.
    TEST_ASSERT_TRUE(pf_report(&s, report));
    TEST_ASSERT_EQUAL_INT(1, report[0]);
    pf_commit(&s);
    // Past press_at + PF_BACKLOG_MS (232), the release must not fault early.
    pf_tick(&s, 112 + PF_BACKLOG_MS, false, false, false);
    TEST_ASSERT_EQUAL_INT(PF_READY, s.phase);
    TEST_ASSERT_TRUE(pf_report(&s, report));
    TEST_ASSERT_EQUAL_INT(0, report[0]);
    // Still faults if the release itself waits PF_BACKLOG_MS without commit.
    pf_tick(&s, 212 + PF_BACKLOG_MS - 1, false, false, false);
    TEST_ASSERT_EQUAL_INT(PF_READY, s.phase);
    pf_tick(&s, 212 + PF_BACKLOG_MS, false, false, false);
    TEST_ASSERT_EQUAL_INT(PF_FAULT, s.phase);
    TEST_ASSERT_TRUE(pf_report(&s, report));
    TEST_ASSERT_EQUAL_INT(0, report[0]);
}

static void test_all_short_tap_and_delivery_sequences(void)
{
    // Seven debounce intervals, either key state and either transport
    // outcome on each. The independent oracle stores actual edge values.
    for (unsigned trace = 0; trace < (1U << 14); trace++) {
        struct pf_input s = ready(&unity_gain);
        uint8_t queue[7], report[PF_REPORT_BYTES];
        int head = 0, tail = 0;
        bool previous = false;
        for (unsigned i = 0; i < 7; i++) {
            unsigned pair = trace >> (2*i);
            bool key = pair & 1;
            uint32_t now = 20 + i*(PF_KEY_MS+1);
            pf_tick(&s, now, false, key, false);
            pf_tick(&s, now+PF_KEY_MS, false, key, false);
            if (key != previous) {
                queue[tail++] = key;
            }
            previous = key;
            bool emitted = pf_report(&s, report);
            if (tail - head > 2) {
                TEST_ASSERT_EQUAL_INT(PF_FAULT, s.phase);
                TEST_ASSERT_TRUE(emitted);
                TEST_ASSERT_EQUAL_INT(0, report[0]);
                break;
            }
            TEST_ASSERT_EQUAL_INT(PF_READY, s.phase);
            TEST_ASSERT_EQUAL_INT(head < tail, emitted);
            if (emitted) {
                TEST_ASSERT_EQUAL_INT(queue[head], report[0]);
                if (pair & 2) {
                    pf_commit(&s);
                    head++;
                }
            }
        }
    }
}

static void test_calibration_fraction_guard_and_clamp(void)
{
    uint8_t b[] = {1, 30, 0, 0, 0, 0, 128, 255, 0, 2, 0, 0};
    struct pf_profile p;
    TEST_ASSERT_TRUE(pf_decode(&p, b, sizeof(b)));
    TEST_ASSERT_FALSE(pf_decode(&p, b, sizeof(b) - 1));
    for (size_t i = 0; i < 4; ++i) {
        uint8_t tmp = b[i];
        b[i] = 0xff;
        TEST_ASSERT_FALSE(pf_decode(&p, b, sizeof(b)));
        b[i] = tmp;
    }
    uint8_t r[4];
    struct pf_input s = ready(&p);
    s.phase = PF_TRACKING;
    s.seated = true;
    TEST_ASSERT_TRUE(pf_move(&s, 28, (struct pf_delta){3, 6}));
    TEST_ASSERT_FALSE(pf_move(&s, 31, (struct pf_delta){3, 1}));
    TEST_ASSERT_TRUE(pf_report(&s, r));
    TEST_ASSERT_EQUAL_INT(0, r[1]);
    TEST_ASSERT_EQUAL_INT(6, r[2]);
    pf_commit(&s);
    TEST_ASSERT_FALSE(pf_move(&s, 35, (struct pf_delta){0, 1}));
    TEST_ASSERT_TRUE(pf_report(&s, r));
    TEST_ASSERT_EQUAL_INT(255, r[1]);
    pf_commit(&s);
    TEST_ASSERT_TRUE(pf_move(&s, 41, (struct pf_delta){2047, 2047}));
    TEST_ASSERT_TRUE(pf_report(&s, r));
    TEST_ASSERT_EQUAL_INT(129, r[1]);
    TEST_ASSERT_EQUAL_INT(127, r[2]);
    pf_fault(&s, 42);
    TEST_ASSERT_EQUAL_INT(0, s.x);
    TEST_ASSERT_EQUAL_INT(0, s.y);
    pf_reset(&s, 43, &p);
    TEST_ASSERT_EQUAL_INT(PF_RELEASE, s.phase);
    TEST_ASSERT_FALSE(pf_powered(&s));
}

static void test_oblique_grip_and_slow_motion(void)
{
    struct pf_profile p;
    // Pen held at a consistent diagonal. One count of measured noise per axis.
    uint8_t b[] = {1, 0, 1, 1, 128, 0, 128, 0, 128, 255, 128, 0};
    TEST_ASSERT_TRUE(pf_decode(&p, b, sizeof(b)));
    struct pf_input s = ready(&p);
    s.seated = true;
    s.phase = PF_TRACKING;
    uint8_t r[4];
    for (int i = 0; i < 20; ++i) {
        int n = i % 2 ? -1 : 1;
        TEST_ASSERT_FALSE(pf_move(&s, 21 + i, (struct pf_delta){n, -n}));
        TEST_ASSERT_FALSE(pf_report(&s, r));
    }
    for (int i = 0; i < 10; ++i) {
        TEST_ASSERT_FALSE(pf_move(&s, 42 + i, (struct pf_delta){1, 1}));
    }
    TEST_ASSERT_TRUE(pf_report(&s, r));
    TEST_ASSERT_EQUAL_INT(9, r[1]);
    TEST_ASSERT_EQUAL_INT(0, r[2]);
    pf_commit(&s);
    pf_tick(&s, 52, false, false, true);
    TEST_ASSERT_EQUAL_INT(0, s.offset_x);
    TEST_ASSERT_EQUAL_INT(0, s.offset_y);
}

static void test_reject_bad_transforms(void)
{
    struct pf_profile p = unity_gain;
    uint8_t b[PF_PROFILE_BYTES] = {1};
    TEST_ASSERT_FALSE(pf_decode(&p, NULL, sizeof(b)));
    TEST_ASSERT_FALSE(pf_decode(&p, b, sizeof(b))); // collapsed
    b[5] = b[9] = 1;
    TEST_ASSERT_FALSE(pf_decode(&p, b, sizeof(b))); // both axes horizontal
    b[11] = 1;
    TEST_ASSERT_FALSE(pf_decode(&p, b, sizeof(b))); // excessive cross coupling
    b[9] = 0;
    b[5] = b[7] = 128;
    TEST_ASSERT_FALSE(pf_decode(&p, b, sizeof(b))); // maximum negative pair
    b[5] = b[7] = 0;
    b[4] = 15;
    TEST_ASSERT_FALSE(pf_decode(&p, b, sizeof(b))); // below minimum scale
    TEST_ASSERT_EQUAL_INT(PF_UNIT, p.xx);
    b[4] = 16;
    TEST_ASSERT_TRUE(pf_decode(&p, b, sizeof(b)));
    b[4] = 0;
    b[5] = 16;
    TEST_ASSERT_TRUE(pf_decode(&p, b, sizeof(b)));
    b[4] = 1;
    TEST_ASSERT_FALSE(pf_decode(&p, b, sizeof(b)));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_identification);
    RUN_TEST(test_all_12_bit_values);
    RUN_TEST(test_drain_and_quiet_head_failure);
    RUN_TEST(test_closed_at_start_and_rollover);
    RUN_TEST(test_lift_purges_movement_and_never_clicks);
    RUN_TEST(test_switch_is_independent_and_failure_releases);
    RUN_TEST(test_calibration_fraction_guard_and_clamp);
    RUN_TEST(test_held_key_expires_during_lift);
    RUN_TEST(test_tap_survives_busy_stream);
    RUN_TEST(test_late_or_overfull_taps_fail_neutral);
    RUN_TEST(test_committing_first_tap_edge_advances_backlog_deadline);
    RUN_TEST(test_all_short_tap_and_delivery_sequences);
    RUN_TEST(test_oblique_grip_and_slow_motion);
    RUN_TEST(test_reject_bad_transforms);
    return UNITY_END() != 0;
}
