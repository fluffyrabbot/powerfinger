// SPDX-License-Identifier: MIT
// PowerFinger — PowerPen click driver unit tests

#include "unity.h"
#include "click_interface.h"
#include "mock_hal.h"
#include "ring_config.h"

#define PIN_BARREL CONFIG_POWERFINGER_BARREL_PIN
#define PIN_TIP_DOME CONFIG_POWERFINGER_TIP_DOME_PIN

static void reset(void)
{
    mock_hal_reset();
    mock_hal_set_time_ms(0);
    TEST_ASSERT_EQUAL(HAL_OK, click_init());
}

static void set_pressed(hal_pin_t pin, bool pressed)
{
    mock_hal_set_gpio_input(pin, !pressed);
}

void test_pen_click_defaults_to_unpressed(void)
{
    reset();
    TEST_ASSERT_FALSE(click_read(CLICK_SOURCE_PRIMARY).pressed);
    TEST_ASSERT_FALSE(click_read(CLICK_SOURCE_SECONDARY).pressed);
}

void test_pen_click_primary_and_secondary_are_independent(void)
{
    reset();

    set_pressed(PIN_BARREL, true);
    TEST_ASSERT_FALSE(click_read(CLICK_SOURCE_PRIMARY).pressed);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);
    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_PRIMARY).pressed);
    TEST_ASSERT_FALSE(click_read(CLICK_SOURCE_SECONDARY).pressed);

    set_pressed(PIN_TIP_DOME, true);
    TEST_ASSERT_FALSE(click_read(CLICK_SOURCE_SECONDARY).pressed);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);
    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_PRIMARY).pressed);
    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_SECONDARY).pressed);
}

void test_pen_click_release_is_debounced_per_source(void)
{
    reset();

    set_pressed(PIN_TIP_DOME, true);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);
    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_SECONDARY).pressed);

    set_pressed(PIN_TIP_DOME, false);
    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_SECONDARY).pressed);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);
    TEST_ASSERT_FALSE(click_read(CLICK_SOURCE_SECONDARY).pressed);
}

void test_pen_click_simultaneous_press_preserves_both_sources(void)
{
    reset();

    set_pressed(PIN_BARREL, true);
    set_pressed(PIN_TIP_DOME, true);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);

    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_PRIMARY).pressed);
    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_SECONDARY).pressed);
}

static void test_long_idle_does_not_skip_debounce(void)
{
    reset();
    mock_hal_set_time_ms(1000);
    set_pressed(PIN_BARREL, true);
    TEST_ASSERT_FALSE(click_read(CLICK_SOURCE_PRIMARY).pressed);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS - 1);
    set_pressed(PIN_BARREL, false);
    mock_hal_advance_time_ms(1);
    set_pressed(PIN_BARREL, true);
    TEST_ASSERT_FALSE(click_read(CLICK_SOURCE_PRIMARY).pressed);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);
    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_PRIMARY).pressed);
}

static void test_short_tap_between_polls_preserves_press_then_release(void)
{
    reset();
    mock_hal_set_time_ms(UINT32_MAX - 2);
    set_pressed(PIN_TIP_DOME, true);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS + 1);
    set_pressed(PIN_TIP_DOME, false);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS + 1);
    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_SECONDARY).pressed);
    TEST_ASSERT_FALSE(click_read(CLICK_SOURCE_SECONDARY).pressed);
}

static void test_wake_press_needs_release_before_first_click(void)
{
    mock_hal_reset();
    set_pressed(PIN_BARREL, true);
    TEST_ASSERT_EQUAL(HAL_OK, click_init());
    mock_hal_advance_time_ms(1000);
    TEST_ASSERT_FALSE(click_read(CLICK_SOURCE_PRIMARY).pressed);
    set_pressed(PIN_BARREL, false);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);
    set_pressed(PIN_BARREL, true);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);
    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_PRIMARY).pressed);
}

// Try each phase relative to the poll clock, including both edges between
// polls. Sub-debounce presses vanish and sub-debounce gaps merge two taps.
static void test_double_tap_timing(void)
{
    const int max_interval = 2 * SENSOR_POLL_INTERVAL_MS + 2;
    for (int phase = 0; phase < SENSOR_POLL_INTERVAL_MS; ++phase) {
        for (int width = 1; width <= max_interval; ++width) {
            for (int gap = 1; gap <= max_interval; ++gap) {
                reset();
                mock_hal_set_time_ms(UINT32_MAX - 2 * SENSOR_POLL_INTERVAL_MS);
                int transitions = 0;
                bool last = false;
                int end = phase + 2 * width + gap;
                // Allow four polls to drain all four possible transitions.
                for (int i = 0; i <= end + 4 * SENSOR_POLL_INTERVAL_MS; ++i) {
                    int t = i - phase;
                    bool down = (t >= 0 && t < width) || (t >= width + gap && i < end);
                    set_pressed(PIN_TIP_DOME, down);
                    if (i % SENSOR_POLL_INTERVAL_MS == 0) {
                        bool pressed = click_read(CLICK_SOURCE_SECONDARY).pressed;
                        if (last != pressed) ++transitions;
                        last = pressed;
                    }
                    mock_hal_advance_time_ms(1);
                }
                int expected = width < CLICK_DEBOUNCE_MS ? 0 : gap < CLICK_DEBOUNCE_MS ? 2 : 4;
                if (last || transitions != expected) {
                    printf("phase=%d width=%d gap=%d\n", phase, width, gap);
                    TEST_ASSERT_EQUAL(expected, transitions);
                    TEST_ASSERT_FALSE(last);
                    return;
                }
            }
        }
    }
}

static void test_edge_overflow_releases_only_the_affected_switch(void)
{
    reset();
    set_pressed(PIN_BARREL, true);
    set_pressed(PIN_TIP_DOME, true);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);
    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_PRIMARY).pressed);
    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_SECONDARY).pressed);
    for (unsigned i = 0; i < 32; ++i) {
        set_pressed(PIN_BARREL, false);
        set_pressed(PIN_BARREL, true);
    }
    TEST_ASSERT_FALSE(click_read(CLICK_SOURCE_PRIMARY).pressed);
    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_SECONDARY).pressed);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);
    TEST_ASSERT_FALSE(click_read(CLICK_SOURCE_PRIMARY).pressed);
    set_pressed(PIN_BARREL, false);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);
    set_pressed(PIN_BARREL, true);
    mock_hal_advance_time_ms(CLICK_DEBOUNCE_MS);
    TEST_ASSERT_TRUE(click_read(CLICK_SOURCE_PRIMARY).pressed);
}

int main(void)
{
    UNITY_BEGIN();

    printf("PowerPen click tests:\n");
    RUN_TEST(test_double_tap_timing);
    RUN_TEST(test_edge_overflow_releases_only_the_affected_switch);
    RUN_TEST(test_long_idle_does_not_skip_debounce);
    RUN_TEST(test_short_tap_between_polls_preserves_press_then_release);
    RUN_TEST(test_wake_press_needs_release_before_first_click);
    RUN_TEST(test_pen_click_defaults_to_unpressed);
    RUN_TEST(test_pen_click_primary_and_secondary_are_independent);
    RUN_TEST(test_pen_click_release_is_debounced_per_source);
    RUN_TEST(test_pen_click_simultaneous_press_preserves_both_sources);

    printf("\n--- Results: %d tests, %d failures ---\n",
           unity_tests, unity_failures);
    return UNITY_END();
}
