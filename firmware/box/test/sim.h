// SPDX-License-Identifier: MIT
// A simulated bench for the real HID Remapper firmware.
//
// The firmware's own main() runs in a child process. The test runs in the parent
// and moves time forward. They share one block of memory that stands for the
// outside world: the computer, the mice, the switches, the flash chip and the
// watchdog. A reset or a power cut ends the child. The next start is a new
// process, so nothing survives except flash, as on a real board.
#pragma once

#include <semaphore.h>
#include <cstdint>

namespace sim {

constexpr uint32_t kFlashSize = 2 * 1024 * 1024;
constexpr uint32_t kFlashTail = 64 * 1024;  // only the end of flash is written at run time
constexpr int kDevices = 3;
constexpr int kQueue = 256;

enum class Stop : int { None, Watchdog, PowerCut, Crash };
enum class Bus : uint8_t { Suspend, Resume, Mount, BootProtocol, NormalProtocol, BootProtocolForSettings, FineScrolling };

// What is plugged into the box.
enum class Kind : uint8_t {
    Mouse,     // three buttons and a wheel, no report ID
    Touchpad,  // a mouse, and before it a touch surface that also lists the left button and never reports
    Receiver,  // for a wireless set: a keyboard interface, then one with a mouse and media keys
    WideMouse, // each button takes a whole byte
    TiltMouse, // a mouse whose wheel tilts
    Keyboard,  // six keys at a time
    Gamepad,   // four axes and eight buttons
};

struct Device {
    Kind kind;
    bool plugged;
    bool mounted;
    bool silent;  // stops answering, without being unplugged
    bool empty;   // answers with empty reports
    bool halted;  // refuses every time it is asked
    uint8_t interval;  // it is asked for a report this often, in milliseconds
    uint8_t failures[2];
    uint64_t next_poll[2];
    uint8_t addr;
    uint8_t slot[2];  // TinyUSB numbers interfaces across all devices
    uint8_t hub_addr;
    uint8_t hub_port;
    uint64_t plugged_at;
};

struct DeviceReport {
    uint8_t device, interface, length;
    uint8_t data[12];
};

struct World {
    sem_t to_firmware, to_test;
    uint64_t now, run_until;
    Stop stop;

    uint32_t closed;       // GPIO pins pulled to ground by a switch
    uint32_t misread;      // pins that read wrong, once
    uint32_t outputs;      // GPIO pins the box drives high

    Device devices[kDevices];
    DeviceReport reports[kQueue];
    uint32_t report_head, report_tail;
    uint8_t notes[kQueue][4];  // from a MIDI pedal
    uint32_t note_head, note_tail;
    bool pedal_unplugged;

    // The computer
    bool configured, asleep, polling, may_wake;
    uint64_t wake_at, mount_at;
    uint32_t wakes;
    Bus bus[kQueue];
    uint32_t bus_head, bus_tail;
    uint8_t buttons;  // what the computer believes is down
    int64_t x, y, wheel;
    uint32_t mouse_reports, presses;
    uint8_t last_position[4];  // from an absolute pointer
    uint32_t position_changes;
    uint32_t reports_read;  // of any kind
    uint8_t last_report[16];
    bool falls_asleep_mid_turn;

    // What the box said it is, as the computer read it
    bool boot_keyboard;       // on the first interface
    int boot_interfaces;      // interfaces that offer the simple protocol of a BIOS
    bool interfaces_ok;       // two HID interfaces, each with an endpoint of its own
    bool wake_declared;       // a computer never lets a device wake it that doesn't say it can
    uint32_t last_button;     // the highest mouse button
    uint32_t scroll_steps;    // the most steps that a wheel click can be divided into
    uint32_t collections[8];  // what each top-level collection is for
    int collection_count;
    uint32_t pages_seen;       // a bit for each usage page of an input or output, up to 31
    uint16_t input_bits[256];  // of each report ID
    bool boot_layout;          // the computer has asked for that
    bool fine_scrolling;       // it has asked for that, and the box agreed
    uint32_t undeclared;       // reports that the box never said it would send

    // The box's report endpoint: one report, waiting for the computer to fetch it
    bool endpoint_full;
    uint8_t endpoint[64];
    uint16_t endpoint_len;
    uint32_t refuse;  // refuse this many reports outright

    // The settings tool
    uint8_t commands[kQueue][32];
    uint32_t command_head, command_tail;

    // Faults
    bool hang;           // the main loop stops turning
    uint32_t stall_us;   // the main loop pauses once for this long
    int flash_steps;     // steps of erasing and writing so far
    int cut_at_step;     // cut the power at this step, 0 for never
    uint32_t erase_us;

    uint32_t watchdog_us;  // 0 when off
    uint64_t watchdog_fed;

    uint8_t flash[kFlashTail];
};

extern World* world;

// Called by the fakes, in the firmware's process.
void advance(uint32_t us);
void turn_over_usb_host();
void turn_over_usb_device();
[[noreturn]] void end_firmware(Stop why);

}  // namespace sim
