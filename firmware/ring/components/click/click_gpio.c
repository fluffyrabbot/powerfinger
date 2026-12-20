// SPDX-License-Identifier: MIT
// Active-low switches. The interrupt records edges and the main task
// determines stable intervals, including taps entirely between polls.
#include "click_interface.h"
#include "hal_gpio.h"
#include "hal_timer.h"
#include "ring_config.h"

#include <stdatomic.h>

#ifdef ESP_PLATFORM
#include "esp_log.h"
#endif

// Room for switch bounce and multiple edges within one sensor poll.
// On overflow, release and require a fresh press instead of guessing.
#define EDGE_CAPACITY 16U

typedef struct {
    uint32_t time_ms;
    bool pressed;
} edge_t;

typedef struct {
    hal_pin_t pin;
    edge_t edges[EDGE_CAPACITY];
    atomic_uint written; // ISR producer
    atomic_uint consumed; // main task consumer
    atomic_bool overflow;
    edge_t candidate;
    bool pressed;
    bool awaiting_release;
} switch_input_t;

static switch_input_t s_inputs[] = {
#ifdef CONFIG_POWERFINGER_FORM_FACTOR_PEN
    [CLICK_SOURCE_PRIMARY] = { .pin = CONFIG_POWERFINGER_BARREL_PIN },
    [CLICK_SOURCE_SECONDARY] = { .pin = CONFIG_POWERFINGER_TIP_DOME_PIN },
#else
    [CLICK_SOURCE_PRIMARY] = { .pin = CONFIG_POWERFINGER_DOME_PIN },
#endif
};

#define INPUT_COUNT (sizeof(s_inputs) / sizeof(s_inputs[0]))
static unsigned s_registered;

static void record_edge(void *arg)
{
    switch_input_t *input = arg;
    unsigned written = atomic_load_explicit(&input->written, memory_order_relaxed);
    unsigned consumed = atomic_load_explicit(&input->consumed, memory_order_acquire);
    if (written - consumed >= EDGE_CAPACITY) {
        atomic_store(&input->overflow, true);
        return;
    }
    input->edges[written % EDGE_CAPACITY] = (edge_t) {
        .time_ms = hal_timer_get_ms(),
        .pressed = !hal_gpio_get(input->pin),
    };
    atomic_store_explicit(&input->written, written + 1, memory_order_release);
}

static void reset_input(switch_input_t *input)
{
    atomic_store(&input->overflow, false);
    atomic_store(&input->consumed, atomic_load(&input->written));
    input->candidate = (edge_t) {
        .time_ms = hal_timer_get_ms(),
        .pressed = !hal_gpio_get(input->pin),
    };
    input->pressed = false;
    input->awaiting_release = input->candidate.pressed;
}

void click_reset(void)
{
    for (unsigned i = 0; i < s_registered; ++i) reset_input(&s_inputs[i]);
}

hal_status_t click_init(void)
{
#ifdef CONFIG_POWERFINGER_P1
    const hal_gpio_mode_t mode = HAL_GPIO_INPUT; // R8 and R9, including during sleep
#else
    const hal_gpio_mode_t mode = HAL_GPIO_INPUT_PULLUP;
#endif
    s_registered = 0;
    for (unsigned i = 0; i < INPUT_COUNT; ++i) {
        switch_input_t *input = &s_inputs[i];
        hal_status_t status = hal_gpio_init(input->pin, mode);
        if (status == HAL_OK) {
            status = hal_gpio_set_interrupt(input->pin, HAL_GPIO_INTR_ANY_EDGE, record_edge, input);
        }
        if (status != HAL_OK) {
            hal_status_t cleanup = click_deinit();
            return cleanup == HAL_OK ? status : cleanup;
        }
        ++s_registered;
        reset_input(input);
    }
    return HAL_OK;
}

hal_status_t click_deinit(void)
{
    hal_status_t result = HAL_OK;
    while (s_registered) {
        hal_pin_t pin = s_inputs[--s_registered].pin;
        hal_status_t status = hal_gpio_set_interrupt(pin, HAL_GPIO_INTR_NONE, NULL, NULL);
        if (status != HAL_OK) result = status;
    }
    return result;
}

// The next edge ends the previous interval. Report at most one transition
// per poll so the host sees a valid tap as a press followed by a release.
static bool accept_interval(switch_input_t *input, uint32_t end_ms)
{
    if ((uint32_t)(end_ms - input->candidate.time_ms) < CLICK_DEBOUNCE_MS) return false;
    if (!input->candidate.pressed) input->awaiting_release = false;
    if (input->awaiting_release || input->pressed == input->candidate.pressed) return false;
    input->pressed = input->candidate.pressed;
    return true;
}

click_sample_t click_read(click_source_t source)
{
    if ((unsigned)source >= s_registered) return (click_sample_t){0};
    switch_input_t *input = &s_inputs[source];
    unsigned consumed = atomic_load_explicit(&input->consumed, memory_order_relaxed);
    unsigned written = atomic_load_explicit(&input->written, memory_order_acquire);
    bool changed = false;
    while (consumed != written && !changed) {
        edge_t edge = input->edges[consumed % EDGE_CAPACITY];
        changed = accept_interval(input, edge.time_ms);
        input->candidate = edge;
        ++consumed;
    }
    atomic_store_explicit(&input->consumed, consumed, memory_order_release);

    // An edge arriving during the drain closes the current interval. Let
    // the next poll use its timestamp instead of extending it to now.
    uint32_t now = hal_timer_get_ms();
    if (!changed && written == atomic_load(&input->written)) accept_interval(input, now);
    if (atomic_load(&input->overflow)) {
        reset_input(input);
#ifdef ESP_PLATFORM
        ESP_LOGW("click", "GPIO %lu edge queue overflow, releasing input", (unsigned long)input->pin);
#endif
    }
    return (click_sample_t) {
        .pressed = input->pressed,
        .settling = !input->awaiting_release && input->candidate.pressed != input->pressed,
    };
}
