// SPDX-License-Identifier: MIT
// Compile against both P1 contact policies, without any USB or charger inputs.
#include "unity.h"
#include "power_manager.h"
#include "ring_config.h"
#include "mock_hal.h"
#include "hal_timer.h"
#include "hal_gpio.h"
#ifdef CONFIG_POWERFINGER_FORM_FACTOR_PEN
#include "pen_wake_debounce.h"
#else
#include "sensor_interface.h"
#include "click_interface.h"
#include "sensor_paw3204.h"
#endif

static void supply(uint32_t pin_mv)
{
    mock_hal_reset();
    mock_hal_set_adc_mv_channel(0, pin_mv);
    mock_hal_set_supported_wake_pins(0x3f);
    mock_hal_set_gpio_input(5, true);  // board pull-ups
    mock_hal_set_gpio_input(1, true);
}

static void cutoff(void)
{
    TEST_ASSERT_EQUAL(HAL_ERR_REJECTED, power_manager_set_sensor_power(true));
    power_manager_enter_sleep(true);
    TEST_ASSERT_FALSE(hal_gpio_get(10));
    TEST_ASSERT_EQUAL(HAL_SLEEP_DEEP, mock_hal_get_last_sleep_mode());
    TEST_ASSERT_EQUAL(0, mock_hal_get_wake_gpio_config_count());
    TEST_ASSERT_EQUAL(0, mock_hal_get_wake_timer_config_count());
}

static void power_up_and_wake(void)
{
    supply(1850);
    TEST_ASSERT_EQUAL(HAL_OK, power_manager_init());
    TEST_ASSERT_EQUAL(90, hal_timer_get_ms());
    TEST_ASSERT_EQUAL(3700, power_manager_get_last_battery_mv());
    TEST_ASSERT_FALSE(power_manager_is_vbus_present());
    TEST_ASSERT_FALSE(power_manager_is_charging_enabled());
    TEST_ASSERT_TRUE(hal_gpio_get(10));

#ifdef CONFIG_POWERFINGER_FORM_FACTOR_PEN
    mock_hal_set_wake_cause(HAL_WAKE_CAUSE_GPIO);
    TEST_ASSERT_EQUAL(HAL_OK, pen_wake_debounce_init());
    TEST_ASSERT_FALSE(pen_wake_debounce_drv5032_enabled());
    TEST_ASSERT_FALSE(pen_wake_debounce_validation_pending());
    pen_wake_debounce_note_validation_failure();
    TEST_ASSERT_EQUAL(0, pen_wake_debounce_spurious_wake_count());
#endif
    power_manager_enter_sleep(false);
    TEST_ASSERT_TRUE(hal_gpio_get(10));
    TEST_ASSERT_EQUAL(HAL_OK, power_manager_set_sensor_power(false));
    power_manager_on_connect();
    power_manager_on_click();
    power_manager_on_motion();
    TEST_ASSERT_FALSE(hal_gpio_get(10));
    power_manager_enter_sleep(true);
    bool level = true;
    uint64_t mask = 0;
    mock_hal_get_last_wake_gpio_mask(&mask, &level);
    TEST_ASSERT_EQUAL(CONFIG_POWERFINGER_WAKE_GPIO_MASK, mask);
    TEST_ASSERT_FALSE(level);
    TEST_ASSERT_EQUAL(0, mock_hal_get_wake_timer_config_count());
}

static void sleep_waits_for_the_next_switch_change(void)
{
    const uint64_t mask = CONFIG_POWERFINGER_WAKE_GPIO_MASK;
    for (unsigned state = 0; state < 4; ++state) {
        supply(2000);
        TEST_ASSERT_EQUAL(HAL_OK, power_manager_init());
        mock_hal_set_gpio_input(5, !(state & 1));
        mock_hal_set_gpio_input(1, !(state & 2));
        uint64_t held = ((state & 1 ? 32 : 0) | (state & 2 ? 2 : 0)) & mask;
        power_manager_enter_sleep(true);
        TEST_ASSERT_EQUAL(HAL_SLEEP_DEEP, mock_hal_get_last_sleep_mode());
        TEST_ASSERT_EQUAL(mask & ~held, mock_hal_wake_mask(false));
        TEST_ASSERT_EQUAL(held, mock_hal_wake_mask(true));
        TEST_ASSERT_EQUAL(HAL_GPIO_INPUT, mock_hal_gpio_mode(5));
        TEST_ASSERT_EQUAL(HAL_GPIO_INPUT, mock_hal_gpio_mode(1));
        TEST_ASSERT_EQUAL(0, mock_hal_get_wake_timer_config_count());
    }
    supply(2000);
    TEST_ASSERT_EQUAL(HAL_OK, power_manager_init());
    mock_hal_fail_next_gpio_mode(5, HAL_GPIO_INPUT);
    power_manager_enter_sleep(true);
    TEST_ASSERT_EQUAL(0, mock_hal_get_wake_gpio_config_count());
    TEST_ASSERT_EQUAL(1, mock_hal_get_wake_timer_config_count());
}

static void invalid_supply_never_starts_head(void)
{
    supply(1849);
    TEST_ASSERT_EQUAL(HAL_ERR_REJECTED, power_manager_init());
    TEST_ASSERT_FALSE(hal_gpio_get(10));
    cutoff();
    supply(2151);
    TEST_ASSERT_EQUAL(HAL_ERR_IO, power_manager_init());
    TEST_ASSERT_FALSE(hal_gpio_get(10));
    cutoff();
    supply(1900);
    TEST_ASSERT_EQUAL(HAL_OK, hal_gpio_init(4, HAL_GPIO_OUTPUT));
    TEST_ASSERT_EQUAL(HAL_OK, hal_gpio_init(7, HAL_GPIO_INPUT_PULLUP));
    mock_hal_set_adc_status(HAL_ERR_IO);
    TEST_ASSERT_EQUAL(HAL_ERR_IO, power_manager_init());
    TEST_ASSERT_EQUAL(HAL_GPIO_INPUT, mock_hal_gpio_mode(4));
    TEST_ASSERT_EQUAL(HAL_GPIO_INPUT, mock_hal_gpio_mode(7));
    TEST_ASSERT_FALSE(hal_gpio_get(10));
    cutoff();
}

static void loaded_cutoff_preserves_shutdown_order(void)
{
    for (int i = 0; i < 3; ++i) {
        supply(2000);
        TEST_ASSERT_EQUAL(HAL_OK, power_manager_init());
        TEST_ASSERT_EQUAL(4000, power_manager_get_last_battery_mv());
        if (i == 0) mock_hal_set_adc_mv_channel(0, 1750);
        if (i == 1) mock_hal_set_adc_mv_channel(0, 2200);
        if (i == 2) mock_hal_set_adc_status(HAL_ERR_IO);
        TEST_ASSERT_EQUAL(POWER_EVT_LOW_BATTERY, power_manager_tick(1000));
        // The app controller must still be able to release CLK and DAT.
        TEST_ASSERT_TRUE(hal_gpio_get(10));
        cutoff();
    }
}

#ifndef CONFIG_POWERFINGER_FORM_FACTOR_PEN
static void accessible_switch_while_head_restarts(void)
{
    supply(2000);
    TEST_ASSERT_EQUAL(HAL_OK, power_manager_init());
    mock_hal_set_time_ms(UINT32_MAX - 4);
    TEST_ASSERT_EQUAL(HAL_OK, click_init());
    TEST_ASSERT_EQUAL(HAL_GPIO_INPUT, mock_hal_gpio_mode(5));
    sensor_start_t start = {0};
    hal_status_t result = HAL_OK;
    uint32_t begin = hal_timer_get_ms();
    for (unsigned tick = 0; tick < 64; tick += SENSOR_POLL_INTERVAL_MS) {
        mock_hal_set_time_ms(begin + tick);
        bool finished = sensor_start_poll(&start, &result);
        TEST_ASSERT_EQUAL(begin + tick, hal_timer_get_ms());
        TEST_ASSERT_EQUAL(tick >= HEAD_RAIL_SETTLE_MS + PAW3204_T_POWERUP_MS + 4, finished);
        if (finished) break;
        TEST_ASSERT_EQUAL(tick <= HEAD_RAIL_SETTLE_MS ? HAL_GPIO_INPUT : HAL_GPIO_OUTPUT,
                          mock_hal_gpio_mode(4));
        if (tick == 12) mock_hal_set_gpio_input(5, false);
        if (tick == 32) mock_hal_set_gpio_input(5, true);
        click_sample_t sw = click_read(CLICK_SOURCE_PRIMARY);
        TEST_ASSERT_EQUAL(tick >= 20 && tick < 40, sw.pressed);
    }
    TEST_ASSERT_EQUAL(HAL_ERR_IO, result); // no sensor on the bus
    TEST_ASSERT_EQUAL(SENSOR_START_OFF, start.phase);
    TEST_ASSERT_EQUAL(HAL_OK, sensor_power_down());
    TEST_ASSERT_FALSE(sensor_start_poll(&start, &result));
    TEST_ASSERT_EQUAL(HAL_GPIO_INPUT, mock_hal_gpio_mode(4));
    TEST_ASSERT_EQUAL(HAL_OK, click_deinit());
}

static size_t s_edge;
static void optical_edges(bool high, hal_gpio_mode_t mode, bool data)
{
    // Start with the three sync levels. Check each address MSB first, and
    // ensure the driver releases D7 through D0 before their falling edges.
    const uint8_t reads[] = {0, 1, 6, 2, 3, 4, 2, 3, 4, 7};
    if (s_edge < 3) {
        TEST_ASSERT_EQUAL(s_edge != 1, high);
        TEST_ASSERT_EQUAL(HAL_GPIO_INPUT_PULLUP, mode);
    } else {
        size_t n = (s_edge-3)/32;
        size_t phase = (s_edge-3)%32;
        TEST_ASSERT(n < sizeof(reads));
        TEST_ASSERT_EQUAL(phase%2 == 1, high);
        if (phase == 0 || phase >= 16) {
            TEST_ASSERT_EQUAL(HAL_GPIO_INPUT_PULLUP, mode);
        } else if (high) {
            TEST_ASSERT_EQUAL(HAL_GPIO_OUTPUT, mode);
            TEST_ASSERT_EQUAL((reads[n] >> (7-phase/2)) & 1, data);
        }
    }
    s_edge++;
}

static void optical_pins_release_after_failure_and_success(void)
{
    supply(2000);
    TEST_ASSERT_EQUAL(HAL_OK, power_manager_init());
    TEST_ASSERT_EQUAL(HAL_ERR_IO, sensor_init());
    TEST_ASSERT_EQUAL(HAL_OK, sensor_power_down());
    TEST_ASSERT_EQUAL(HAL_GPIO_INPUT, mock_hal_gpio_mode(4));
    TEST_ASSERT_EQUAL(HAL_GPIO_INPUT, mock_hal_gpio_mode(7));
    const uint8_t id[] = {0x30, 0xd3, 0x02, 0, 0, 0, 0x80, 0x80, 0xfc, 50,
                          0x80, 1, 0, 50, 0x80, 0, 1, 50,
                          0x80, 0xff, 0, 50, 0x80, 0, 0xff, 50,
                          0x88, 1, 0, 50, 0x90, 0, 1, 50, 0, 0, 1, 50};
    bool bits[sizeof(id)*8];
    for (size_t i = 0; i < sizeof(id)*8; ++i)
        bits[i] = (id[i/8] >> (7 - i%8)) & 1;
    mock_hal_set_gpio_read_sequence(7, bits, sizeof(id)*8);
    s_edge = 0;
    mock_hal_observe_clock(4, 7, optical_edges);
    uint32_t start = hal_timer_get_ms();
    TEST_ASSERT_EQUAL(HAL_OK, sensor_wake());
    TEST_ASSERT(hal_timer_get_ms() - start >= HEAD_RAIL_SETTLE_MS);
    TEST_ASSERT_EQUAL(HAL_GPIO_OUTPUT, mock_hal_gpio_mode(4));
    sensor_reading_t value;
    TEST_ASSERT_EQUAL(HAL_OK, sensor_read(&value));
    TEST_ASSERT_EQUAL(-128, value.probe[0].x);
    TEST_ASSERT_EQUAL(-4, value.probe[0].y);
    TEST_ASSERT_EQUAL(0x80, value.probe[0].status);
    TEST_ASSERT_EQUAL(4, value.dx);
    TEST_ASSERT_EQUAL(128, value.dy);
    TEST_ASSERT_EQUAL(3 + 10*32, s_edge);
    mock_hal_observe_clock(4, 7, NULL);
    const int expected[][2] = {{0,-1}, {-1,0}, {0,1}, {1,0}};
    for (size_t i = 0; i < sizeof(expected)/sizeof(expected[0]); ++i) {
        TEST_ASSERT_EQUAL(HAL_OK, sensor_read(&value));
        TEST_ASSERT_EQUAL(expected[i][0], value.dx);
        TEST_ASSERT_EQUAL(expected[i][1], value.dy);
    }
    for (int i = 0; i < 3; ++i) {
        TEST_ASSERT_EQUAL(HAL_ERR_REJECTED, sensor_read(&value));
        TEST_ASSERT_EQUAL(0, value.dx);
        TEST_ASSERT_EQUAL(0, value.dy);
    }
    mock_hal_fail_next_gpio_mode(7, HAL_GPIO_INPUT_PULLUP);
    s_edge = 3 + 6*32;
    mock_hal_observe_clock(4, 7, optical_edges);
    TEST_ASSERT_EQUAL(HAL_ERR_IO, sensor_read(&value));
    TEST_ASSERT_EQUAL(HAL_GPIO_INPUT, mock_hal_gpio_mode(4));
    TEST_ASSERT_EQUAL(HAL_GPIO_INPUT, mock_hal_gpio_mode(7));
    TEST_ASSERT_EQUAL(HAL_ERR_IO, sensor_read(&value));
    TEST_ASSERT_EQUAL(3 + 6*32 + 16, s_edge);
    mock_hal_observe_clock(4, 7, NULL);
    TEST_ASSERT_EQUAL(HAL_OK, sensor_power_down());
    bits[8*2+6] = false;  // stale CONFIG, no longer the expected 0x02
    mock_hal_set_gpio_read_sequence(7, bits, sizeof(id)*8);
    TEST_ASSERT_EQUAL(HAL_ERR_IO, sensor_init());
    TEST_ASSERT_EQUAL(HAL_OK, sensor_power_down());
    TEST_ASSERT_EQUAL(HAL_GPIO_INPUT, mock_hal_gpio_mode(4));
    TEST_ASSERT_EQUAL(HAL_GPIO_INPUT, mock_hal_gpio_mode(7));
    TEST_ASSERT_EQUAL(HAL_ERR_IO, sensor_read(&value));
    TEST_ASSERT_EQUAL(0, value.dx);
    TEST_ASSERT_EQUAL(0, value.dy);
}
#endif

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(power_up_and_wake);
    RUN_TEST(sleep_waits_for_the_next_switch_change);
    RUN_TEST(invalid_supply_never_starts_head);
    RUN_TEST(loaded_cutoff_preserves_shutdown_order);
#ifndef CONFIG_POWERFINGER_FORM_FACTOR_PEN
    RUN_TEST(accessible_switch_while_head_restarts);
    RUN_TEST(optical_pins_release_after_failure_and_success);
#endif
    return UNITY_END();
}
