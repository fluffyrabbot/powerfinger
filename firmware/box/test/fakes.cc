// SPDX-License-Identifier: MIT
// The board, the USB stacks and the computer, as seen by the firmware.
// Behaviour follows the pinned TinyUSB: a report can be parked on the endpoint
// while the computer sleeps, and a bus reset throws it away.

#include <set>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <tusb.h>

#include "pio_usb.h"

#include "hardware/flash.h"
#include "hardware/gpio.h"
#include "hardware/watchdog.h"
#include "pico/time.h"
#include "sim.h"

using namespace sim;

uintptr_t fake_xip_base = 0;

static repeating_timer_callback_t timer = nullptr;

// Report descriptors, in pieces.
#define THREE_BUTTONS 0x05, 0x09, 0x19, 0x01, 0x29, 0x03, 0x15, 0x00, 0x25, 0x01, 0x95, 0x03, 0x75, 0x01, 0x81, 0x02, 0x95, 0x01, 0x75, 0x05, 0x81, 0x03
#define THREE_WIDE_BUTTONS 0x05, 0x09, 0x19, 0x01, 0x29, 0x03, 0x15, 0x00, 0x25, 0x01, 0x95, 0x03, 0x75, 0x08, 0x81, 0x02
#define X_Y_WHEEL 0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x09, 0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x03, 0x81, 0x06
#define TILT 0x05, 0x0C, 0x0A, 0x38, 0x02, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06
#define ONE_BUTTON 0x05, 0x09, 0x09, 0x01, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x01, 0x81, 0x02, 0x95, 0x07, 0x81, 0x03
#define SIX_KEYS 0x05, 0x07, 0x19, 0x00, 0x29, 0x73, 0x15, 0x00, 0x25, 0x73, 0x75, 0x08, 0x95, 0x06, 0x81, 0x00

static const uint8_t mouse[] = {0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x09, 0x01, 0xA1, 0x00, THREE_BUTTONS, X_Y_WHEEL, 0xC0, 0xC0};
static const uint8_t touchpad[] = {
    0x05, 0x0D, 0x09, 0x05, 0xA1, 0x01, 0x85, 0x01, ONE_BUTTON, 0xC0,
    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, 0x02, 0x09, 0x01, 0xA1, 0x00, THREE_BUTTONS, X_Y_WHEEL, 0xC0, 0xC0};
static const uint8_t mouse_and_media[] = {
    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, 0x01, 0x09, 0x01, 0xA1, 0x00, THREE_BUTTONS, X_Y_WHEEL, 0xC0, 0xC0,
    0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, 0x02, 0x19, 0x00, 0x2A, 0x3C, 0x02, 0x15, 0x00, 0x26, 0x3C, 0x02, 0x75, 0x10, 0x95, 0x01, 0x81, 0x00, 0xC0};
static const uint8_t wide_mouse[] = {0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x09, 0x01, 0xA1, 0x00, THREE_WIDE_BUTTONS, X_Y_WHEEL, 0xC0, 0xC0};
static const uint8_t tilt_mouse[] = {0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x09, 0x01, 0xA1, 0x00, THREE_BUTTONS, X_Y_WHEEL, TILT, 0xC0, 0xC0};
static const uint8_t keyboard[] = {0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, SIX_KEYS, 0xC0};
static const uint8_t gamepad[] = {
    0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0x15, 0x00, 0x26, 0xFF, 0x00, 0x75, 0x08, 0x95, 0x04, 0x09, 0x30, 0x09, 0x31, 0x09, 0x33, 0x09, 0x34, 0x81, 0x02,
    0x05, 0x09, 0x19, 0x01, 0x29, 0x08, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02, 0xC0};

struct Interface { const uint8_t* descriptor; uint16_t length; };
struct Interfaces { int count; Interface interface[2]; };

static Interfaces interfaces_of(Kind kind) {
    switch (kind) {
        case Kind::Mouse: return {1, {{mouse, sizeof(mouse)}}};
        case Kind::Touchpad: return {1, {{touchpad, sizeof(touchpad)}}};
        case Kind::Receiver: return {2, {{keyboard, sizeof(keyboard)}, {mouse_and_media, sizeof(mouse_and_media)}}};
        case Kind::WideMouse: return {1, {{wide_mouse, sizeof(wide_mouse)}}};
        case Kind::TiltMouse: return {1, {{tilt_mouse, sizeof(tilt_mouse)}}};
        case Kind::Keyboard: return {1, {{keyboard, sizeof(keyboard)}}};
        case Kind::Gamepad: return {1, {{gamepad, sizeof(gamepad)}}};
    }
    abort();
}

extern "C" endpoint_t pio_usb_ep_pool[PIO_USB_EP_POOL_CNT];
endpoint_t pio_usb_ep_pool[PIO_USB_EP_POOL_CNT];

void sim::end_firmware(Stop why) {
    world->stop = why;
    sem_post(&world->to_test);
    _exit(0);
}

// Reads the descriptors like a computer does when it meets the box.
static void computer_meets_box() {
    World& w = *world;
    w.collection_count = 0;
    w.pages_seen = 0;
    w.boot_layout = false;
    memset(w.input_bits, 0, sizeof(w.input_bits));

    const uint8_t* c = tud_descriptor_configuration_cb(0);
    int total = c[2] | c[3] << 8, descriptor_length = 0;
    int interface = -1, hid_interfaces = 0;
    std::set<uint8_t> endpoints;
    w.wake_declared = c[7] & TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP;
    w.boot_keyboard = false;
    w.boot_interfaces = 0;
    for (int i = 0; i < total; i += c[i]) {
        if (c[i + 1] == TUSB_DESC_INTERFACE) {
            interface = c[i + 2];
            hid_interfaces += c[i + 5] == TUSB_CLASS_HID;
            w.boot_interfaces += c[i + 6] != 0 || c[i + 7] != 0;
            w.boot_keyboard |= interface == 0 && c[i + 6] == HID_SUBCLASS_BOOT && c[i + 7] == HID_ITF_PROTOCOL_KEYBOARD;
        } else if (interface == 0 && c[i + 1] == HID_DESC_TYPE_HID) {
            descriptor_length = c[i + 7] | c[i + 8] << 8;
        } else if (c[i + 1] == TUSB_DESC_ENDPOINT) {
            endpoints.insert(c[i + 2]);
        }
    }
    w.interfaces_ok = hid_interfaces == 2 && c[4] == 2 && endpoints.size() == 2;

    const uint8_t* d = tud_hid_descriptor_report_cb(0);
    uint32_t page = 0, usage = 0, size = 0, count = 0, most = 0;
    int depth = 0, id = 0;
    w.last_button = w.scroll_steps = 0;
    for (int i = 0; i < descriptor_length;) {
        int length = d[i] & 3;
        if (length == 3) length = 4;
        uint32_t value = 0;
        for (int b = 0; b < length; b++) value |= (uint32_t) d[i + 1 + b] << (8 * b);
        switch (d[i] & 0xFC) {
            case 0x04: page = value; break;
            case 0x08: if (!usage) usage = value; break;
            case 0x28: if (page == 0x09 && value > w.last_button) w.last_button = value; break;
            case 0x44: most = value; break;
            case 0x74: size = value; break;
            case 0x84: id = value; break;
            case 0x94: count = value; break;
            case 0xA0: if (depth++ == 0 && w.collection_count < 8) w.collections[w.collection_count++] = page << 16 | usage; break;
            case 0xC0: depth--; break;
            case 0xB0: if (page == 0x01 && usage == 0x48) w.scroll_steps = most; break;
            case 0x80: w.input_bits[id] += size * count; [[fallthrough]];
            case 0x90: if (!(value & 1) && page < 32) w.pages_seen |= 1u << page; break;
        }
        if ((d[i] & 0x0C) == 0) usage = 0;  // a main item uses up the usages before it
        i += 1 + length;
    }
    if (depth != 0) w.collection_count = -1;
}

static void computer_fetches_report() {
    if (!world->configured || world->asleep || !world->polling || !world->endpoint_full) {
        return;
    }
    world->endpoint_full = false;
    const uint8_t* r = world->endpoint;
    world->reports_read++;
    if (!world->boot_layout && world->input_bits[r[0]] != 8 * (world->endpoint_len - 1)) {
        world->undeclared++;
    }
    memset(world->last_report, 0, sizeof(world->last_report));
    memcpy(world->last_report, r, world->endpoint_len < sizeof(world->last_report) ? world->endpoint_len : sizeof(world->last_report));
    if (r[0] == 1) {  // our mouse report: ID, buttons, X, Y, wheel, pan
        world->mouse_reports++;
        if (r[1] != world->buttons) {
            if (r[1] & ~world->buttons) {
                world->presses++;
            }
            world->buttons = r[1];
        }
        world->x += (int16_t) (r[2] | (r[3] << 8));
        world->y += (int16_t) (r[4] | (r[5] << 8));
        world->wheel += (int16_t) (r[6] | (r[7] << 8));
        if (memcmp(world->last_position, r + 2, 4)) {
            world->position_changes++;
            memcpy(world->last_position, r + 2, 4);
        }
    }
}

static void put_bus(Bus event) {
    world->bus[world->bus_tail++ % kQueue] = event;
}

static void every_millisecond() {
    if (world->wake_at && world->now >= world->wake_at) {
        world->wake_at = 0;
        world->asleep = false;
        put_bus(Bus::Resume);
    }
    if (world->mount_at && world->now >= world->mount_at) {
        world->mount_at = 0;
        world->configured = true;
        put_bus(Bus::Mount);
    }
    computer_fetches_report();
    if (timer) {
        timer(nullptr);
    }
}

void sim::advance(uint32_t us) {
    while (us > 0) {
        uint32_t to_next_ms = 1000 - world->now % 1000;
        uint32_t step = us < to_next_ms ? us : to_next_ms;
        world->now += step;
        us -= step;
        if (world->watchdog_us && world->now - world->watchdog_fed > world->watchdog_us) {
            end_firmware(Stop::Watchdog);
        }
        if (world->now % 1000 == 0) {
            every_millisecond();
        }
        if (world->now >= world->run_until) {
            sem_post(&world->to_test);
            while (sem_wait(&world->to_firmware) != 0) {
            }
        }
    }
}

uint64_t time_us_64() { return world->now; }

bool add_repeating_timer_us(int64_t, repeating_timer_callback_t callback, void*, repeating_timer_t*) {
    timer = callback;
    return true;
}

uint32_t gpio_get_all() {
    uint32_t pins = ~(world->closed ^ world->misread);
    world->misread = 0;
    return pins;
}
void gpio_put_masked(uint32_t mask, uint32_t value) { world->outputs = (world->outputs & ~mask) | (value & mask); }
void busy_wait_us(uint64_t us) { advance(us); }

void watchdog_enable(uint32_t delay_ms, bool) {
    world->watchdog_us = delay_ms * 1000;
    world->watchdog_fed = world->now;
}
void watchdog_update() { world->watchdog_fed = world->now; }
void watchdog_disable() { world->watchdog_us = 0; }
void watchdog_reboot(uint32_t, uint32_t, uint32_t) { end_firmware(Stop::Watchdog); }

static uint8_t* flash_at(uint32_t offset, size_t count) {
    if (offset < kFlashSize - kFlashTail || offset + count > kFlashSize) {
        fprintf(stderr, "flash access outside the simulated area\n");
        end_firmware(Stop::Crash);
    }
    return world->flash + (offset - (kFlashSize - kFlashTail));
}

static bool power_fails_now() {
    return ++world->flash_steps == world->cut_at_step;
}

// Each sector and page has three moments where the power can go: before, halfway
// with the contents damaged, and after.
void flash_range_erase(uint32_t offset, size_t count) {
    for (size_t done = 0; done < count; done += FLASH_SECTOR_SIZE) {
        uint8_t* p = flash_at(offset + done, FLASH_SECTOR_SIZE);
        if (power_fails_now()) end_firmware(Stop::PowerCut);
        advance(world->erase_us);
        if (power_fails_now()) {
            for (int i = 0; i < FLASH_SECTOR_SIZE; i += 2) p[i] |= 0x5A;
            end_firmware(Stop::PowerCut);
        }
        memset(p, 0xFF, FLASH_SECTOR_SIZE);
        if (power_fails_now()) end_firmware(Stop::PowerCut);
    }
}

void flash_range_program(uint32_t offset, const uint8_t* data, size_t count) {
    for (size_t done = 0; done < count; done += FLASH_PAGE_SIZE) {
        uint8_t* p = flash_at(offset + done, FLASH_PAGE_SIZE);
        if (power_fails_now()) {
            for (int i = 0; i < FLASH_PAGE_SIZE / 2; i++) p[i] &= data[done + i];
            end_firmware(Stop::PowerCut);
        }
        advance(400);
        for (int i = 0; i < FLASH_PAGE_SIZE; i++) p[i] &= data[done + i];  // writing can only clear bits
    }
    if (power_fails_now()) end_firmware(Stop::PowerCut);
}

// --- The side of the box that mice plug into ---

static endpoint_t& endpoint_of(const Device& d, int interface) {
    return pio_usb_ep_pool[(&d - world->devices) * 2 + interface];
}

// Data changes data_id, even if there is none in it. A failure or a refusal does not.
static void transfer_is_over(const Device& d, int interface, bool answered, const uint8_t* data, uint16_t length) {
    endpoint_t& e = endpoint_of(d, interface);
    e.interval = d.interval;
    e.has_transfer = false;
    e.actual_len = length;
    e.data_id ^= answered;
    tuh_hid_report_received_cb(d.addr, d.slot[interface], data, length);
    e.has_transfer = true;
}

void tuh_task_ext(uint32_t, bool) {
    advance(50);
    if (world->stall_us) {
        uint32_t us = world->stall_us;
        world->stall_us = 0;
        advance(us);
    }
    while (world->hang) {
        advance(1000);
    }
    // Reports already in flight arrive before the stack notices an unplug.
    while (world->report_head != world->report_tail) {
        const DeviceReport& r = world->reports[world->report_head++ % kQueue];
        const Device& d = world->devices[r.device];
        if (d.mounted && !d.silent && !d.halted) {
            transfer_is_over(d, r.interface, true, r.data, r.length);
        }
    }
    if (world->note_head != world->note_tail) {
        tuh_midi_rx_cb(0, 4);
    }
    if (world->pedal_unplugged) {
        world->pedal_unplugged = false;
        tuh_midi_umount_cb(0);
    }
    for (Device& d : world->devices) {
        for (int i = 0; d.mounted && i < interfaces_of(d.kind).count; i++) {
            if (world->now < d.next_poll[i]) {
                continue;
            }
            d.next_poll[i] = world->now + d.interval * 1000;
            if (d.silent ? ++d.failures[i] == 3 : d.halted) {  // the library tries three times
                d.failures[i] = 0;
                transfer_is_over(d, i, false, nullptr, 0);
            } else if (!d.silent) {
                d.failures[i] = 0;
                if (d.empty) transfer_is_over(d, i, true, nullptr, 0);
            }
        }
        if (d.mounted && !d.plugged) {
            d.mounted = false;
            for (int i = 0; i < interfaces_of(d.kind).count; i++) {
                tuh_hid_umount_cb(d.addr, d.slot[i]);
                endpoint_of(d, i).size = 0;
            }
        }
    }
    for (Device& d : world->devices) {
        if (d.plugged && !d.mounted && world->now >= d.plugged_at + 200000) {
            // The lowest address and the lowest slots that nobody has.
            uint32_t addresses = 1, slots = 0;
            for (const Device& other : world->devices) {
                if (other.mounted) {
                    addresses |= 1 << other.addr;
                    for (int i = 0; i < interfaces_of(other.kind).count; i++) slots |= 1 << other.slot[i];
                }
            }
            d.addr = __builtin_ctz(~addresses);
            d.mounted = true;
            Interfaces all = interfaces_of(d.kind);
            for (int i = 0; i < all.count; i++) {
                d.slot[i] = __builtin_ctz(~slots);
                slots |= 1 << d.slot[i];
            }
            for (int i = 0; i < all.count; i++) {
                endpoint_of(d, i) = {d.addr, false, 64, EP_ATTR_INTERRUPT, d.interval, 0, true, 0};
                tuh_hid_mount_cb(d.addr, d.slot[i], all.interface[i].descriptor, all.interface[i].length);
            }
        }
    }
}

static const Device* find_device(uint8_t addr) {
    for (const Device& d : world->devices) {
        if (d.mounted && d.addr == addr) return &d;
    }
    return nullptr;
}

bool tuh_configure(uint8_t, uint32_t, const void*) { return true; }
bool tuh_hid_receive_report(uint8_t, uint8_t) { return true; }
bool tuh_vid_pid_get(uint8_t, uint16_t* vid, uint16_t* pid) { *vid = 0x1209; *pid = 0x0001; return true; }
bool tuh_hid_itf_get_info(uint8_t, uint8_t, tuh_itf_info_t* info) { memset(info, 0, sizeof(*info)); return true; }
bool tuh_bus_info_get(uint8_t addr, tuh_bus_info_t* info) {
    const Device* d = find_device(addr);
    memset(info, 0, sizeof(*info));
    info->rhport = 1;
    if (d) { info->hub_addr = d->hub_addr; info->hub_port = d->hub_port; }
    return d != nullptr;
}
bool tuh_hid_set_report(uint8_t, uint8_t, uint8_t, uint8_t, void*, uint16_t) { return false; }
bool tuh_hid_get_report(uint8_t, uint8_t, uint8_t, uint8_t, void*, uint16_t) { return false; }
TU_ATTR_WEAK void tuh_midi_umount_cb(uint8_t) {}
bool tuh_midi_itf_get_info(uint8_t, tuh_itf_info_t* info) { memset(info, 0, sizeof(*info)); info->daddr = 9; return true; }
uint32_t tuh_midi_packet_read_n(uint8_t, uint8_t* packet, uint32_t) {
    if (world->note_head == world->note_tail) return 0;
    memcpy(packet, world->notes[world->note_head++ % kQueue], 4);
    return 4;
}

// --- The side that plugs into the computer ---

bool tusb_rhport_init(uint8_t, const tusb_rhport_init_t*) { return true; }
void tud_sof_cb_enable(bool) {}
bool tud_mounted() { return world->configured; }
bool tud_suspended() { return world->asleep; }

void tud_task_ext(uint32_t, bool) {
    advance(50);
    while (world->bus_head != world->bus_tail) {
        switch (world->bus[world->bus_head++ % kQueue]) {
            case Bus::Suspend: tud_suspend_cb(world->may_wake); break;
            case Bus::Resume: tud_resume_cb(); break;
            case Bus::Mount:
                computer_meets_box();
                tud_mount_cb();
                break;
            case Bus::BootProtocol:
                world->boot_layout = world->boot_keyboard;
                tud_hid_set_protocol_cb(0, HID_PROTOCOL_BOOT);
                break;
            case Bus::NormalProtocol:
                world->boot_layout = false;
                tud_hid_set_protocol_cb(0, HID_PROTOCOL_REPORT);
                break;
            case Bus::BootProtocolForSettings: tud_hid_set_protocol_cb(1, HID_PROTOCOL_BOOT); break;
            case Bus::FineScrolling: {  // set it, then ask if it was set, as a computer does
                uint8_t both_wheels = 5, answer[64] = {};
                tud_hid_set_report_cb(0, 99, HID_REPORT_TYPE_FEATURE, &both_wheels, 1);
                world->fine_scrolling = tud_hid_get_report_cb(0, 99, HID_REPORT_TYPE_FEATURE, answer, 64) == 1 && answer[0] == 5;
                break;
            }
        }
    }
    if (world->command_head != world->command_tail) {  // one control transfer per turn
        const uint8_t* c = world->commands[world->command_head++ % kQueue];
        if (c[0] == 98) {
            tud_hid_set_report_cb(0, 98, HID_REPORT_TYPE_OUTPUT, c + 1, 1);
        } else {
            tud_hid_set_report_cb(1, 100, HID_REPORT_TYPE_FEATURE, c, 32);
        }
    }
    if (world->falls_asleep_mid_turn) {  // the interrupt comes now, the callback in the next turn
        world->falls_asleep_mid_turn = false;
        world->asleep = true;
        put_bus(Bus::Suspend);
    }
}

bool tud_hid_n_ready(uint8_t instance) {
    return world->configured && !world->asleep && (instance != 0 || !world->endpoint_full);
}

bool tud_hid_n_report(uint8_t instance, uint8_t report_id, void const* report, uint16_t len) {
    if (instance != 0) return true;
    if (world->refuse) {
        world->refuse--;
        return false;
    }
    if (world->endpoint_full) return false;
    world->endpoint[0] = report_id;
    memcpy(world->endpoint + 1, report, len);
    world->endpoint_len = len + 1;
    world->endpoint_full = true;
    return true;
}

bool tud_remote_wakeup() {
    if (!world->asleep || !world->may_wake || !world->wake_declared) return false;
    world->wakes++;
    if (!world->wake_at) world->wake_at = world->now + 20000;
    return true;
}
