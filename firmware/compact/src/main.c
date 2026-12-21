// SPDX-License-Identifier: MIT
// One acquisition owner. No console, flash settings, USB or charger.
#include "link.h"
#include <errno.h>
#include <limits.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/dt-bindings/pinctrl/nrf-pinctrl.h>
#include <zephyr/sys/byteorder.h>

#define IO DT_PATH(zephyr_user)
#define HEAD_PINS DT_CHILD(DT_NODELABEL(head_bus), group1)
// Physical U1 contacts 3, 4, 5, 8, 12 and 13 on all three routed controllers.
// Check the resolved devicetree as well as the build configuration.
BUILD_ASSERT(DT_SAME_NODE(DT_PHANDLE_BY_IDX(DT_NODELABEL(i2c0), pinctrl_0, 0),
                          DT_NODELABEL(head_bus)));
BUILD_ASSERT(DT_PROP(DT_NODELABEL(i2c0), clock_frequency) == 100000);
BUILD_ASSERT(DT_PROP(IO, head_address) == 0x75);
BUILD_ASSERT(DT_PROP_LEN(HEAD_PINS, psels) == 2);
BUILD_ASSERT(DT_PROP_BY_IDX(HEAD_PINS, psels, 0) == NRF_PSEL(TWIM_SCL, 0, 28));
BUILD_ASSERT(DT_PROP_BY_IDX(HEAD_PINS, psels, 1) == NRF_PSEL(TWIM_SDA, 0, 29));
BUILD_ASSERT(DT_PROP(HEAD_PINS, nordic_drive_mode) == NRF_DRIVE_S0D1);
BUILD_ASSERT(DT_PROP(HEAD_PINS, bias_disable) && !DT_PROP(HEAD_PINS, bias_pull_up));
BUILD_ASSERT(DT_GPIO_PIN(IO, motion_gpios) == 30 && DT_GPIO_FLAGS(IO, motion_gpios) == GPIO_ACTIVE_LOW);
BUILD_ASSERT(DT_GPIO_PIN(IO, head_enable_gpios) == 3 &&
             DT_GPIO_FLAGS(IO, head_enable_gpios) == GPIO_ACTIVE_HIGH);
BUILD_ASSERT(DT_GPIO_PIN(IO, primary_gpios) == 11 && DT_GPIO_FLAGS(IO, primary_gpios) == GPIO_ACTIVE_LOW);
BUILD_ASSERT(DT_GPIO_PIN(IO, seat_gpios) == 12 && DT_GPIO_FLAGS(IO, seat_gpios) == GPIO_ACTIVE_LOW);
static const struct gpio_dt_spec gate = GPIO_DT_SPEC_GET(IO, head_enable_gpios);
static const struct gpio_dt_spec key = GPIO_DT_SPEC_GET(IO, primary_gpios);
static const struct gpio_dt_spec seat = GPIO_DT_SPEC_GET(IO, seat_gpios);
static const struct gpio_dt_spec motion = GPIO_DT_SPEC_GET(IO, motion_gpios);
static const struct device *const bus = DEVICE_DT_GET(DT_NODELABEL(i2c0));
static const struct device *const wdt = DEVICE_DT_GET(DT_NODELABEL(wdt0));
BUILD_ASSERT(DT_SAME_NODE(DT_GPIO_CTLR(IO, head_enable_gpios), DT_NODELABEL(gpio0)));
BUILD_ASSERT(DT_SAME_NODE(DT_GPIO_CTLR(IO, seat_gpios), DT_NODELABEL(gpio0)));
BUILD_ASSERT(DT_SAME_NODE(DT_GPIO_CTLR(IO, primary_gpios), DT_NODELABEL(gpio0)));
BUILD_ASSERT(DT_SAME_NODE(DT_GPIO_CTLR(IO, motion_gpios), DT_NODELABEL(gpio0)));
static struct gpio_callback transitions;
static atomic_t seat_epoch, irq_fault;
static K_SEM_DEFINE(wake, 0, 1);
static volatile int bench_error; // debugger-visible if initialization or a delivery fails
static struct pf_input state;
static struct pf_session session;
static uint32_t contact;
static int32_t total_x, total_y;
static uint32_t stroke;
static uint16_t frames;
static uint8_t faults, clipped;
static bool primary_seen;

enum {
    WATCHDOG_MS = 2000,
    POLL_ACTIVE_MS = 2, POLL_IDLE_MS = 100,
    // Detect an asserted MOTION line even if an edge is lost.
    IRQ_FALLBACK_MS = 8
};

void pf_wake(void)
{
    k_sem_give(&wake);
}

uint32_t pf_contact_generation(void)
{
    return (uint32_t)atomic_get(&seat_epoch);
}

static void changed(const struct device *port, struct gpio_callback *cb, gpio_port_pins_t pins)
{
    ARG_UNUSED(port);
    ARG_UNUSED(cb);
    if (pins & BIT(seat.pin)) {
        atomic_inc(&seat_epoch);
        // Local GPIO only. Fail dark on either edge, even during an I2C transfer.
        int rc = gpio_pin_set_dt(&gate, 0);
        if (rc) {
            atomic_set(&irq_fault, rc);
        }
    }
    pf_wake();
}

static int init_pins(void)
{
    if (!gpio_is_ready_dt(&gate) || !device_is_ready(wdt) || !device_is_ready(bus)) {
        return -ENODEV;
    }
    int rc = gpio_pin_configure_dt(&gate, GPIO_OUTPUT_INACTIVE);
    if (rc) {
        return rc;
    }
    const struct gpio_dt_spec *inputs[] = {&seat, &key, &motion};
    gpio_init_callback(&transitions, changed, BIT(seat.pin) | BIT(key.pin) | BIT(motion.pin));
    rc = gpio_add_callback(gate.port, &transitions);
    for (size_t i = 0; rc == 0 && i < ARRAY_SIZE(inputs); ++i) {
        rc = gpio_pin_configure_dt(inputs[i], GPIO_INPUT);
        if (!rc) {
            rc = gpio_pin_interrupt_configure_dt(inputs[i],
                      inputs[i] == &motion ? GPIO_INT_EDGE_TO_ACTIVE : GPIO_INT_EDGE_BOTH);
        }
    }
    return rc;
}

static int drive(bool on)
{
    if (!on) {
        return gpio_pin_set_dt(&gate, 0);
    }
#if defined(CONFIG_PF_HEAD_TEST)
    unsigned int irq = irq_lock();
    int down = gpio_pin_get_dt(&seat);
    struct pf_session live = pf_session_get();
    bool allowed = down == 1 && contact == pf_contact_generation() &&
                   live.capture && live.generation == session.generation;
    int rc = allowed ? gpio_pin_set_dt(&gate, 1) : (down < 0 ? down : -ECANCELED);
    irq_unlock(irq);
    return rc;
#else
    return -EPERM;
#endif
}

static bool current(void)
{
    return contact == pf_contact_generation() &&
           session.generation == pf_session_get().generation;
}

static int read_register(void *ctx, uint8_t reg, uint8_t *value)
{
    ARG_UNUSED(ctx);
    if (!current() || !pf_powered(&state)) {
        return -ECANCELED;
    }
    int rc = i2c_write_read(bus, DT_PROP(IO, head_address), &reg, 1, value, 1);
    return current() ? rc : -ECANCELED;
}

static int acquire(uint32_t now)
{
    static const struct pf_reader reader = {.read = read_register};
    int active = gpio_pin_get_dt(&motion);
    if (active < 0) {
        return active;
    }
    struct pf_delta d;
    int rc = pf_fetch(&state, now, active, reader, &d);
    if (rc < 0) {
        return rc;
    }
    if (rc > 0) {
        int64_t x = (int64_t)total_x + d.x, y = (int64_t)total_y + d.y;
        if (x > INT32_MAX || x < INT32_MIN || y > INT32_MAX || y < INT32_MIN ||
            frames == UINT16_MAX) {
            return -EOVERFLOW;
        }
        total_x = x;
        total_y = y;
        frames++;
        if (session.notify && pf_move(&state, now, d) && clipped < UINT8_MAX) {
            clipped++;
        }
    }
    return 0;
}

static void publish(void)
{
    uint8_t data[PF_SNAPSHOT_BYTES] = {1};
    data[1] = IS_ENABLED(CONFIG_PF_POINTER_TEST) ? 2 : IS_ENABLED(CONFIG_PF_HEAD_TEST) ? 1 : 0;
    data[2] = state.phase;
    data[3] = state.seated | (state.key << 1) | (state.pressed << 2) |
              (session.capture << 3) | (session.notify << 4) | (primary_seen << 5);
    sys_put_le32(stroke, data + 4);
    sys_put_le32((uint32_t)total_x, data + 8);
    sys_put_le32((uint32_t)total_y, data + 12);
    sys_put_le16(frames, data + 16);
    data[18] = faults;
    data[19] = clipped;
    pf_publish(session.generation, data);
}

static int cycle(uint32_t now)
{
    struct pf_session next = pf_session_get();
    if (next.generation != session.generation) {
        int rc = drive(false);
        if (rc) {
            return rc;
        }
        session = next;
        pf_reset(&state, now, next.capture ? &next.profile : NULL);
        total_x = total_y = 0;
        frames = faults = clipped = 0;
        primary_seen = false;
    }
    uint32_t edge = pf_contact_generation();
    int seated = gpio_pin_get_dt(&seat);
    int primary = gpio_pin_get_dt(&key);
    if (seated < 0 || primary < 0 || atomic_get(&irq_fault)) {
        return -EIO;
    }
    bool was_on = pf_powered(&state);
    enum pf_phase phase = state.phase;
    pf_tick(&state, now, seated, primary, edge != contact);
    contact = edge;
    if (phase != PF_FAULT && state.phase == PF_FAULT && faults < UINT8_MAX) {
        faults++;
    }
    int rc = 0;
    if (was_on != pf_powered(&state)) {
        if (!was_on) {
            // Invalidate a paired start/end measurement on every new closure.
            stroke++;
            total_x = total_y = 0;
            frames = clipped = 0;
            primary_seen = false;
        }
        rc = drive(!was_on);
        if (rc && rc != -ECANCELED) {
            return rc;
        }
    }
    if (primary && pf_powered(&state)) {
        primary_seen = true;
    }
    if (IS_ENABLED(CONFIG_PF_HEAD_TEST) && !rc) {
        rc = acquire(now);
    }
    if (rc < 0 || !current()) {
        int off = drive(false);
        if (off) {
            return off;
        }
        if (!current()) {
            // A GPIO or radio edge preempted the read. Reconcile before output.
            pf_wake();
            return 0;
        }
        if (faults < UINT8_MAX) {
            faults++;
        }
        pf_fault(&state, now);
    }
    uint8_t bytes[PF_REPORT_BYTES];
    if (pf_report(&state, bytes)) {
        // Capture has no HID stream. Consume local state without queuing
        // work for a future peer or timing out hypothetical button reports.
        rc = session.notify ? pf_offer(session.generation, contact, bytes) : 0;
        if (!rc) {
            pf_commit(&state);
        } else if (rc != -EAGAIN) {
            return rc;
        }
    }
    publish();
    return 0;
}

static int run(void)
{
    int rc = init_pins();
    if (rc) {
        return rc;
    }
    const struct wdt_timeout_cfg timer = {
        .window = {.min = 0, .max = WATCHDOG_MS}, .flags = WDT_FLAG_RESET_SOC,
    };
    int channel = wdt_install_timeout(wdt, &timer);
    if (channel < 0) {
        return channel;
    }
    rc = wdt_setup(wdt, 0);
    if (rc) {
        return rc;
    }
    pf_reset(&state, k_uptime_get_32(), NULL);
    rc = pf_link_start();
    while (!rc) {
        if ((rc = pf_link_service()) || (rc = cycle(k_uptime_get_32())) ||
            (rc = wdt_feed(wdt, channel))) {
            break;
        }
        bool changing = state.transitions || ((state.phase == PF_READY || pf_powered(&state)) &&
                         state.key != state.pressed) ||
                        (state.phase == PF_READY && state.seated) ||
                        state.phase == PF_WARMING || state.phase == PF_RELEASE ||
                        (state.phase == PF_FAULT && !state.seated && !state.key);
        uint32_t wait = changing ? POLL_ACTIVE_MS :
                        state.phase == PF_TRACKING ? IRQ_FALLBACK_MS : POLL_IDLE_MS;
        rc = k_sem_take(&wake, K_MSEC(wait));
        if (rc == -EAGAIN) {
            rc = 0;
        }
    }
    return rc;
}

int main(void)
{
    int rc = run();
    int off = gpio_is_ready_dt(&gate) ? gpio_pin_set_dt(&gate, 0) : -ENODEV;
    bench_error = off ? off : rc;
    // Fail closed. A configured watchdog resets into the unarmed state.
    return bench_error;
}
