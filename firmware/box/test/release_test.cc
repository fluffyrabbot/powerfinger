// SPDX-License-Identifier: MIT
// Can any button stay down after something goes wrong?
//
// The checks named "case" follow the release test in hardware/box/README.md. The
// rest are faults a person can't stage by hand, and ordinary use.
//
// Three builds run them:
//   stock    the release as published. Some checks fail. That is the reason for the changes.
//   general  the changes meant for everyone. No check may fail.
//   box      the same, with ACCESS_BOX. No check may fail.

#include <sys/mman.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <functional>
#include <random>
#include <string>
#include <vector>

#include "crc.h"
#include "sim.h"
#include "types.h"

int firmware_main();
extern uintptr_t fake_xip_base;

namespace sim { World* world = nullptr; }
using namespace sim;

// From release-test.json, by scripts/verify_box.py.
static const set_config_t bench_settings = {
#include "settings.inc"
};
static const mapping_config11_t bench_mappings[] = {
#include "mappings.inc"
};

#if defined(ACCESS_BOX)
constexpr bool kBox = true, kGeneral = false;
#elif defined(GENERAL)
constexpr bool kBox = false, kGeneral = true;
#else
constexpr bool kBox = false, kGeneral = false;
#endif

struct Failed { std::string why; };
#define REQUIRE(what, why) do { if (!(what)) throw Failed{why}; } while (0)

constexpr uint32_t kClick = 1u << 8, kDrag = 1u << 9;
constexpr uint8_t kLeft = 1, kRight = 2, kMiddle = 4;

// Usages
constexpr uint32_t kLeftButton = 0x00090001, kRightButton = 0x00090002, kMiddleButton = 0x00090003;
constexpr uint32_t kClickPin = 0xFFF40008, kDragPin = 0xFFF40009, kSparePin = 0xFFF40007, kOutputPin = 0xFFF4000F;
constexpr uint32_t kLayer1 = 0xFFF10001, kMacro1 = 0xFFF20001, kExpression1 = 0xFFF30001, kRegister1 = 0xFFF50001;
constexpr uint32_t kF1 = 0x0007003A, kTilt = 0x000C0238, kTrigger = 0x00010033, kNote = 0xFFF7903C;
constexpr uint8_t kSticky = 1, kTap = 2, kHold = 4;
constexpr uint32_t kSpare = 1u << 7;

constexpr unsigned kParts = 12, kRunsPerPart = 25;

static mapping_config11_t map(uint32_t source, uint32_t target, uint8_t flags = 0, uint8_t layers = 1, uint8_t port = 0) {
    return {target, source, 1000, layers, flags, port};
}

class Bench {
public:
    World& w;
    int resets = 0;
    set_config_t settings = bench_settings;
    std::vector<mapping_config11_t> mappings{std::begin(bench_mappings), std::end(bench_mappings)};

    Bench() : w(*(World*) mmap(nullptr, sizeof(World), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0)) {
        memset(&w, 0, sizeof(w));
        world = &w;
        sem_init(&w.to_firmware, 1, 0);
        sem_init(&w.to_test, 1, 0);
        memset(w.flash, 0xFF, sizeof(w.flash));
        w.polling = w.may_wake = true;
        w.erase_us = 45000;
    }
    ~Bench() {
        stop_child();
        munmap(&w, sizeof(w));
    }

    // A box with settings saved and one device plugged in, ready to use.
    void start(Kind kind = Kind::Mouse) {
        plug(0, kind);
        power_on();
        run(600);
        save();
        run(300);
        if (kind != Kind::Keyboard && kind != Kind::Gamepad) move(0);
        REQUIRE(w.buttons == 0, "a button is down before the test began");
    }
    void start_unchecked() {
        plug(0);
        power_on();
        run(600);
        save();
        run(300);
        move(0);
    }
    void start(std::vector<mapping_config11_t> with, Kind kind = Kind::Mouse) {
        mappings = std::move(with);
        start(kind);
    }

    void power_on(bool computer = true) {
        w.stop = Stop::None;
        w.watchdog_us = 0;
        w.hang = false;
        w.stall_us = 0;
        w.endpoint_full = false;
        w.configured = w.asleep = false;
        w.wake_at = 0;
        w.mount_at = computer ? w.now + 300000 : 0;
        w.outputs = 0;
        w.bus_head = w.bus_tail = w.command_head = w.command_tail = 0;
        w.report_head = w.report_tail = w.note_head = w.note_tail = 0;
        for (Device& d : w.devices) {
            d.mounted = false;
            d.plugged_at = w.now;
        }
        while (sem_trywait(&w.to_firmware) == 0) {}
        while (sem_trywait(&w.to_test) == 0) {}
        fflush(nullptr);
        child = fork();
        if (child == 0) {
            dup2(::open("/dev/null", O_WRONLY), 1);  // the firmware's serial output
            while (sem_wait(&w.to_firmware) != 0) {}
            fake_xip_base = (uintptr_t) w.flash - (kFlashSize - kFlashTail);
            firmware_main();
            end_firmware(Stop::Crash);
        }
    }

    void power_off() {
        stop_child();
        forgotten_by_computer();
    }

    // Moves time on. Restarts the box if the watchdog resets it.
    void run(uint32_t ms) {
        w.run_until = w.now + ms * 1000ull;
        while (w.now < w.run_until) {
            if (child == 0) {
                w.now = w.run_until;
                return;
            }
            sem_post(&w.to_firmware);
            wait_for_child();
            if (w.stop == Stop::None) continue;
            Stop why = w.stop;
            waitpid(child, nullptr, 0);
            child = 0;
            forgotten_by_computer();
            REQUIRE(why != Stop::Crash, "the firmware crashed");
            if (why == Stop::PowerCut) return;
            resets++;
            REQUIRE(resets < 200, "the box keeps resetting");
            power_on();
        }
    }

    void run_us(uint32_t us) {
        w.run_until = w.now + us;
        while (us && w.now < w.run_until && child) {
            sem_post(&w.to_firmware);
            wait_for_child();
        }
    }

    bool on() const { return child != 0; }

    // --- Hands ---
    void close(uint32_t pin) { w.closed |= pin; run(10); }
    void open(uint32_t pin) { w.closed &= ~pin; run(10); }
    void tap(uint32_t pin) { close(pin); run(30); open(pin); run(30); }
    // A worn switch makes and breaks contact for a while each time it moves.
    void chatter(uint32_t pin, bool closed, int ms, std::mt19937& random) {
        for (int i = 0; i < ms; i++) {
            w.closed = (random() & 1) ? w.closed | pin : w.closed & ~pin;
            run(1);
        }
        w.closed = closed ? w.closed | pin : w.closed & ~pin;
        run(40);
    }

    void plug(int i, Kind kind = Kind::Mouse, uint8_t hub = 0, uint8_t port = 0) {
        Device d{};
        d.kind = kind;
        d.plugged = true;
        d.interval = 8;
        d.hub_addr = hub;
        d.hub_port = port;
        d.plugged_at = w.now;
        w.devices[i] = d;
    }
    void unplug(int i) { w.devices[i].plugged = false; held[i] = 0; }
    bool plugged(int i) const { return w.devices[i].mounted && w.devices[i].plugged; }

    void send_report(int i, int interface, std::vector<int> bytes) {
        DeviceReport r{(uint8_t) i, (uint8_t) interface, (uint8_t) bytes.size(), {}};
        std::copy(bytes.begin(), bytes.end(), r.data);
        w.reports[w.report_tail++ % kQueue] = r;
    }
    void mouse(int i, uint8_t buttons, int x = 0, int y = 0, int wheel = 0, int tilt = 0) {
        held[i] = buttons;
        switch (w.devices[i].kind) {
            case Kind::Mouse: send_report(i, 0, {buttons, x, y, wheel}); break;
            case Kind::Touchpad: send_report(i, 0, {2, buttons, x, y, wheel}); break;
            case Kind::Receiver: send_report(i, 1, {1, buttons, x, y, wheel}); break;
            case Kind::WideMouse: send_report(i, 0, {buttons & 1, (buttons >> 1) & 1, (buttons >> 2) & 1, x, y, wheel}); break;
            case Kind::TiltMouse: send_report(i, 0, {buttons, x, y, wheel, tilt}); break;
            default: throw Failed{"set-up failed: that is not a mouse"};
        }
    }
    void media_key(int i) { send_report(i, 1, {2, 0xE9, 0}); run(8); send_report(i, 1, {2, 0, 0}); run(8); }
    void key(int i, int usage) { send_report(i, 0, {usage & 0xFF, 0, 0, 0, 0, 0}); run(20); }
    void trigger(int i, int value) { send_report(i, 0, {128, 128, value, 0, 0}); run(20); }
    void note(bool down) {
        midi(0x90, 0x3C, down ? 100 : 0);
    }
    void midi(uint8_t a, uint8_t b, uint8_t c) {
        uint8_t* n = w.notes[w.note_tail++ % kQueue];
        n[0] = a >> 4; n[1] = a; n[2] = b; n[3] = c;
        run(20);
    }
    void move(int i) { mouse(i, held[i], 3, 1); run(8); mouse(i, held[i], -3, -1); run(8); }

    // --- Computer ---
    // A sleeping computer stops asking a while before the box can notice.
    void sleep(int gap_ms = 3, const std::function<void()>& meanwhile = nullptr) {
        w.polling = false;
        if (meanwhile) meanwhile();
        run(gap_ms);
        w.polling = true;
        w.asleep = true;
        if (!remembers) w.buttons = 0;  // Linux lets go of every key when it sleeps
        w.bus[w.bus_tail++ % kQueue] = Bus::Suspend;
        run(50);
    }
    bool remembers = false;  // a computer that doesn't
    void wake() {
        if (!w.asleep) return;
        w.asleep = false;
        w.wake_at = 0;
        w.bus[w.bus_tail++ % kQueue] = Bus::Resume;
        run(50);
    }
    void restart_computer(const std::function<void()>& meanwhile = nullptr) {
        w.configured = w.asleep = false;
        w.wake_at = 0;
        w.buttons = 0;
        w.endpoint_full = false;  // a bus reset throws the parked report away
        w.mount_at = w.now + 2000000;
        if (meanwhile) meanwhile();
        while (w.mount_at) run(10);
        run(100);
    }
    // Some start-up screens ask for a simpler kind of keyboard, without a mouse. They
    // shouldn't ask something that is only a mouse, but this one does.
    void restart_computer_through_bios(const std::function<void()>& use_mice = nullptr) {
        restart_computer();
        w.bus[w.bus_tail++ % kQueue] = Bus::BootProtocol;
        run(50);
        if (use_mice) use_mice();
        for (int i = 0; !use_mice && i < kDevices; i++) {
            if (plugged(i) && w.devices[i].kind != Kind::Keyboard && w.devices[i].kind != Kind::Gamepad) move(i);
        }
        w.buttons = 0;
        restart_computer();
    }
    void caps_lock_light(bool on) {
        uint8_t* c = w.commands[w.command_tail++ % kQueue];
        c[0] = 98;  // the box's report ID for lights
        c[1] = on << 1;
        c[31] = 1;
    }

    // --- Settings tool ---
    template <class T> void send(ConfigCommand command, const T& data) {
        set_feature_t c{};
        c.version = 18;
        c.command = command;
        memcpy(c.data, &data, sizeof(T));
        c.crc32 = crc32((uint8_t*) &c, 28);
        memcpy(w.commands[w.command_tail++ % kQueue], &c, 32);
    }
    void send(ConfigCommand command) { send(command, (uint8_t) 0); }

    std::function<void()> before_resume;
    std::vector<uint32_t> macro;                   // zero starts a new step
    std::vector<std::vector<uint8_t>> expression;  // elements, see types.h

    void begin_save() {
        send(ConfigCommand::SUSPEND);
        send(ConfigCommand::SET_CONFIG, settings);
        send(ConfigCommand::CLEAR_MAPPING);
    }
    void finish_save(const std::vector<mapping_config11_t>& with) {
        for (const mapping_config11_t& m : with) {
            send(ConfigCommand::ADD_MAPPING, m);
            if ((w.command_tail - w.command_head) > 100) run(100);
        }
        send(ConfigCommand::CLEAR_MACROS);
        for (uint32_t item : macro) {
            send(ConfigCommand::APPEND_TO_MACRO, append_to_macro_t{0, 1, {item}});
        }
        send(ConfigCommand::CLEAR_EXPRESSIONS);
        for (auto const& element : expression) {
            append_to_expr_t e{0, 1, {}};
            std::copy(element.begin(), element.end(), e.elem_data);
            send(ConfigCommand::APPEND_TO_EXPRESSION, e);
        }
        send(ConfigCommand::CLEAR_QUIRKS);
        send(ConfigCommand::PERSIST_CONFIG);
        run(1500);  // the tool waits for the answer before it resumes
        if (on()) {
            if (before_resume) before_resume();
            send(ConfigCommand::RESUME);
            run(50);
        }
    }
    void save() { begin_save(); finish_save(mappings); }
    void save(const std::vector<mapping_config11_t>& with) { begin_save(); finish_save(with); }

    // A program for expression 1.
    void expression_value(uint32_t value) { push(value * 1000); }
    void push(uint32_t value) { element(Op::PUSH, value); }
    void push_usage(uint32_t usage) { element(Op::PUSH_USAGE, usage); }
    void op(Op o) { expression.push_back({(uint8_t) o}); }

    // --- Looking ---
    void must_be_up(const std::string& when) {
        REQUIRE(w.buttons == 0, "a button is still down " + when);
    }
    void must_be_down(const std::string& when) {
        REQUIRE(w.buttons & kLeft, "set-up failed: the button is not down " + when);
    }
    // The same as below, for a drag switch that wants a tap or a hold.
    void must_still_work_with(uint8_t drag_flags) {
        w.closed = 0; run(300);
        must_be_up("with nothing pressed");
        for (int i = 0; i < 2; i++) {
            close(kDrag); run(drag_flags == kHold ? 300 : 50); open(kDrag); run(50);
            REQUIRE(!!w.buttons == !i, "the drag switch no longer works");
        }
    }
    // Not just the shape of it: a computer or a tablet that finds a keyboard anywhere
    // may put its on-screen keyboard away.
    void must_be_only_a_mouse() {
        REQUIRE(w.collection_count == 1 && w.collections[0] == 0x00010002, "it says that it is something else than a mouse");
        REQUIRE(w.interfaces_ok && w.boot_interfaces == 0, "an interface says that it is a keyboard, or is wrong");
        REQUIRE(w.last_button == 8 && w.scroll_steps == 120, "it has the wrong buttons or wheel");
        REQUIRE(!(w.pages_seen & (1u << 0x07 | 1u << 0x08)), "it has keys or keyboard lights");
        for (int id = 0; id < 256; id++) {
            REQUIRE(w.input_bits[id] == (id == 1 ? 72 : 0), "report " + std::to_string(id) + " is not what a mouse sends");
        }
    }
    // Lets go of everything, then checks that ordinary use still works.
    void must_still_work(int i = 0) {
        w.closed = 0;
        run(50);
        mouse(i, 0);
        run(20);
        must_be_up("with nothing pressed");
        close(kClick); run(20);
        REQUIRE(w.buttons & kLeft, "the click switch no longer clicks");
        open(kClick); run(20);
        must_be_up("after a click");
        tap(kDrag);
        REQUIRE(w.buttons & kLeft, "the drag switch no longer holds");
        tap(kDrag);
        must_be_up("after a drag was dropped");
        mouse(i, kLeft); run(20);
        REQUIRE(w.buttons & kLeft, "the mouse no longer clicks");
        mouse(i, 0); run(20);
        must_be_up("after a mouse click");
    }

private:
    pid_t child = 0;
    uint8_t held[kDevices] = {0};

    void element(Op o, uint32_t value) {
        op(o);
        for (int i = 0; i < 4; i++) expression.back().push_back(value >> (8 * i));
    }
    void forgotten_by_computer() {
        w.buttons = 0;
        w.configured = false;
        w.endpoint_full = false;
        w.mount_at = 0;
    }
    void stop_child() {
        if (child) {
            kill(child, SIGKILL);
            waitpid(child, nullptr, 0);
            child = 0;
        }
    }
    void wait_for_child() {
        for (;;) {
            timespec t;
            clock_gettime(CLOCK_REALTIME, &t);
            t.tv_sec += 2;
            if (sem_timedwait(&w.to_test, &t) == 0) return;
            int status;
            if (waitpid(child, &status, WNOHANG) == child) {
                child = 0;
                throw Failed{"the firmware crashed (signal " + std::to_string(WTERMSIG(status)) + ")"};
            }
        }
    }
};

struct Check {
    std::string name;
    std::function<void(Bench&)> run;
    enum { Everywhere, NotGeneral, OnlyGeneral, OnlyBox, NotBox } where = Everywhere;
};

static const struct { const char* name; std::function<void(Bench&)> down; } holds[] = {
    {"a held drag", [](Bench& b) { b.tap(kDrag); }},
    {"the mouse's button held", [](Bench& b) { b.mouse(0, kLeft); b.run(20); }},
    {"the click switch held", [](Bench& b) { b.close(kClick); }},
};

static std::vector<Check> all_checks() {
    std::vector<Check> checks;
    auto check = [&](std::string name, std::function<void(Bench&)> run, decltype(Check::where) where = Check::Everywhere) {
        checks.push_back({std::move(name), std::move(run), where});
    };

    // --- The cases in hardware/box/README.md ---
    check("case 1: unplug the mouse with its button held", [](Bench& b) {
        b.start();
        b.mouse(0, kLeft, 4, 0); b.run(20);
        b.must_be_down("before the unplug");
        b.unplug(0); b.run(100);
        b.must_be_up("100 ms after the unplug");
        b.plug(0); b.run(400);
        b.must_be_up("after the mouse came back");
        b.must_still_work();
    });
    check("case 2: unplug the mouse during a held drag", [](Bench& b) {
        b.start();
        b.tap(kDrag);
        b.must_be_down("before the unplug");
        b.unplug(0); b.run(100);
        b.must_be_up("100 ms after the unplug");
        b.plug(0); b.run(400);
        b.move(0);
        b.must_be_up("after the mouse came back");
        b.must_still_work();
    }, Check::NotGeneral);
    check("case 3: pull a switch's plug while it is pressed", [](Bench& b) {
        b.start();
        b.close(kClick);
        b.must_be_down("before the plug was pulled");
        b.open(kClick); b.run(20);
        b.must_be_up("after the plug was pulled");
        b.must_still_work();
    });
    for (auto const& hold : holds) {
        // Upstream sends what is really held when something changes. The box waits until it has gone up.
        auto where = &hold == &holds[0] ? Check::Everywhere : Check::NotGeneral;
        check(std::string("case 4: computer sleeps with ") + hold.name, [&hold](Bench& b) {
            b.start();
            for (int i = 0; i < 2; i++) {
                b.remembers = i;
                hold.down(b);
                b.must_be_down("before sleep");
                b.sleep(); b.run(3000); b.wake();
                b.must_be_up("after waking");
                b.move(0);
                b.must_be_up("after waking and moving");
                b.must_still_work();
            }
        }, where);
        check(std::string("case 5: computer restarts with ") + hold.name, [&hold](Bench& b) {
            b.start();
            for (int bios = 0; bios < 2; bios++) {
                hold.down(b);
                b.must_be_down("before the restart");
                if (bios) b.restart_computer_through_bios(); else b.restart_computer();
                b.move(0);
                b.must_be_up("after the restart");
                b.must_still_work();
            }
        }, where);
    }
    check("case 6: hub pulled, only the second mouse comes back", [](Bench& b) {
        b.start();
        b.unplug(0); b.run(100);
        b.plug(0, Kind::Mouse, 1, 1); b.run(400);
        b.plug(1, Kind::Mouse, 1, 2); b.run(400);
        b.move(1);
        b.mouse(1, kLeft, 2, 0); b.run(20);
        b.must_be_down("before the hub was pulled");
        b.unplug(0); b.unplug(1); b.run(300);
        b.plug(1, Kind::Mouse, 1, 2); b.run(400);
        b.mouse(1, kLeft); b.run(20);
        b.mouse(1, 0); b.run(20);
        b.must_be_up("after a click with the mouse that came back");
        b.must_still_work(1);
    });
    check("case 9: box pulled out during a held drag", [](Bench& b) {
        b.start();
        b.tap(kDrag);
        b.must_be_down("before the box was pulled");
        b.power_off(); b.run(500);
        b.power_on(); b.run(800);
        b.move(0);
        b.must_be_up("after the box came back");
        b.must_still_work();
    });
    check("case 11: firmware stops during a held drag", [](Bench& b) {
        b.start();
        for (int after_save = 0; after_save < 2; after_save++) {
            if (after_save) { b.send(ConfigCommand::PERSIST_CONFIG); b.run(1000); }
            b.tap(kDrag);
            b.must_be_down("before the stop");
            b.w.hang = true;
            b.run(500);
            b.must_be_up("500 ms after the firmware stopped");
            b.run(1000);
            b.must_still_work();
        }
    }, Check::NotGeneral);
    for (int halfway = 0; halfway < 2; halfway++) {
        check(halfway ? "case 12: settings tool goes away halfway through" : "case 12: settings tool goes away after pausing the box", [halfway](Bench& b) {
            b.start();
            for (auto const& hold : holds) {
                hold.down(b);
                b.must_be_down("before the pause");
                if (halfway) b.begin_save(); else b.send(ConfigCommand::SUSPEND);
                b.run(100);
                b.must_be_up("100 ms after the pause");
                b.run(6000);
                b.must_still_work();
            }
        });
    }
    // Saves with the two switches swapped, and cuts the power at each step of the way.
    // Then one more time, starting from whatever that left behind. Harmless mappings come
    // first, so that half a page is not enough for the ones that matter.
    for (int part = 0; part < 4; part++) {
        check("case 13: power cut at every moment of a save, part " + std::to_string(part + 1), [part](Bench& b) {
            std::vector<mapping_config11_t> before, after;
            for (int i = 0; i < 40; i++) before.push_back(map(0x00070068, kF1));
            after = before;
            before.insert(before.end(), {map(kClickPin, kLeftButton), map(kDragPin, kLeftButton, kSticky)});
            after.insert(after.end(), {map(kDragPin, kLeftButton), map(kClickPin, kLeftButton, kSticky)});
            b.start(before);
            // Which switch holds? 1 before, 2 after.
            auto settings_now = [&](const std::string& when) {
                uint32_t holds = 0;
                for (uint32_t pin : {kClick, kDrag}) {
                    b.close(pin); b.run(30);
                    REQUIRE(b.w.buttons & kLeft, "a switch does nothing " + when);
                    b.open(pin); b.run(40);
                    if (b.w.buttons) { holds |= pin; b.tap(pin); }
                    b.must_be_up(when);
                }
                REQUIRE(holds == kClick || holds == kDrag, "the settings are a mixture " + when);
                return holds == kDrag ? 1 : 2;
            };
            auto restart = [&] { b.power_off(); b.power_on(); b.run(800); b.move(0); };
            std::vector<uint8_t> old(b.w.flash, b.w.flash + kFlashTail);
            auto start_from = [&](const std::vector<uint8_t>& flash) {
                b.power_off();
                memcpy(b.w.flash, flash.data(), kFlashTail);
                restart();
            };
            auto cut_save_at = [&](int step, const std::vector<mapping_config11_t>& with) {
                b.w.flash_steps = 0;
                b.w.cut_at_step = step;
                b.save(with);
                REQUIRE(!b.on(), "set-up failed: the power never went");
                b.w.cut_at_step = 0;
                restart();
            };
            REQUIRE(settings_now("to begin with") == 1, "set-up failed: these are not the old settings");
            int steps = b.w.flash_steps;
            b.save(after);
            steps = b.w.flash_steps - steps;
            REQUIRE(steps > 10, "the save did not reach the flash");
            REQUIRE(settings_now("after a save") == 2, "the new settings are not used");
            restart();
            REQUIRE(settings_now("after a save and a restart") == 2, "the new settings were not saved");
            // If a later save is cut, nothing older than the last one may come back.
            for (int step = 1 + part; step <= steps; step += 4) {
                cut_save_at(step, after);
                REQUIRE(settings_now("after saving the same again") == 2, "old settings came back after a cut at step " + std::to_string(step));
                b.save(after);
            }
            for (int first = 1 + part; first <= steps; first += 4) {
                std::string when = "after a cut at step " + std::to_string(first) + " of " + std::to_string(steps);
                start_from(old);
                cut_save_at(first, after);
                settings_now(when);
                std::vector<uint8_t> left(b.w.flash, b.w.flash + kFlashTail);
                for (int second = 1; second <= steps; second++) {
                    start_from(left);
                    cut_save_at(second, after);
                    settings_now(when + " and again at step " + std::to_string(second));
                }
            }
        });
    }

    // --- More ways to lose what is holding a button ---
    static const struct { const char* name; Kind kind; std::vector<mapping_config11_t> extra; std::function<void(Bench&)> press; } things[] = {
        {"a receiver with its mouse's button held", Kind::Receiver, {}, [](Bench& b) { b.mouse(0, 0); b.run(8); b.mouse(0, kLeft); }},
        {"a touchpad with its button held", Kind::Touchpad, {}, [](Bench& b) { b.mouse(0, 0); b.run(8); b.mouse(0, kLeft); }},
        {"a mouse with a byte for each button", Kind::WideMouse, {}, [](Bench& b) { b.mouse(0, 0); b.run(8); b.mouse(0, kLeft); }},
        {"a mouse whose middle button is mapped to a click", Kind::Mouse, {map(kMiddleButton, kLeftButton)}, [](Bench& b) { b.mouse(0, 0); b.run(8); b.mouse(0, kMiddle); }},
        {"a keyboard with a key mapped to a click", Kind::Keyboard, {map(kF1, kLeftButton)}, [](Bench& b) { b.key(0, 0); b.key(0, kF1); }},
        {"a gamepad with a trigger mapped to a click", Kind::Gamepad, {map(kTrigger, kLeftButton)}, [](Bench& b) { b.trigger(0, 0); b.trigger(0, 200); }},
    };
    for (auto const& thing : things) {
        for (int silent = 0; silent < 2; silent++) {
            check(std::string(silent ? "stops answering: " : "unplugged: ") + thing.name, [&thing, silent](Bench& b) {
                b.mappings.insert(b.mappings.end(), thing.extra.begin(), thing.extra.end());
                b.start(thing.kind);
                thing.press(b); b.run(20);
                b.must_be_down("before it went");
                if (silent) b.w.devices[0].silent = true; else b.unplug(0);
                b.run(100);
                b.must_be_up("100 ms after it went");
                b.close(kClick); b.run(200);
                REQUIRE(b.w.buttons == kLeft, "the click switch stopped working while it was gone");
                b.open(kClick); b.run(20);
                b.sleep(); b.run(500); b.wake();
                b.must_be_up("after the computer slept");
                if (silent) b.w.devices[0].silent = false; else b.plug(0, thing.kind);
                b.run(400);
                thing.press(b); b.run(20);
                if (silent && kBox) { thing.press(b); b.run(20); }  // the first time it comes up, the second time it clicks
                REQUIRE(b.w.buttons & kLeft, "it does not work when it comes back");
            });
        }
    }
    check("unplugged: a MIDI pedal while it is pressed", [](Bench& b) {
        b.mappings.push_back(map(kNote, kLeftButton));
        b.start();
        b.note(true);
        b.must_be_down("before the unplug");
        b.w.pedal_unplugged = true; b.run(100);
        b.must_be_up("100 ms after the unplug");
        b.note(true);
        REQUIRE(b.w.buttons & kLeft, "it does not work when it comes back");
    }, Check::NotBox);
    check("unplugged: a MIDI pedal that clicks through an expression", [](Bench& b) {
        b.push_usage(kNote); b.op(Op::INPUT_STATE_BINARY);
        b.mappings.push_back(map(kExpression1, kLeftButton));
        b.start();
        b.note(true);
        b.must_be_down("before the unplug");
        b.w.pedal_unplugged = true; b.run(100);
        b.must_be_up("100 ms after the unplug");
    }, Check::NotBox);
    check("a MIDI pedal does nothing", [](Bench& b) {
        b.mappings.push_back(map(kNote, kLeftButton));
        b.start();
        b.note(true);
        b.must_be_up("although the box cannot tell when a pedal is lost");
        b.must_still_work();
    }, Check::OnlyBox);
    for (int interval : {1, 2, 4, 8, 16, 32}) {
        check("stops answering: a mouse that is asked every " + std::to_string(interval) + " ms", [interval](Bench& b) {
            b.start();
            b.w.devices[0].interval = interval;
            for (int halted = 0; halted < 2; halted++) {
                b.mouse(0, 0); b.run(20); b.mouse(0, kLeft); b.run(20);
                b.must_be_down("before it went");
                (halted ? b.w.devices[0].halted : b.w.devices[0].silent) = true;
                b.run(interval > 16 ? 200 : 100);
                b.must_be_up(interval > 16 ? "200 ms after it went" : "100 ms after it went");
                b.w.devices[0].silent = b.w.devices[0].halted = false;
                b.must_still_work();
            }
        });
        // A mouse with nothing to say does answer, but the firmware doesn't hear about that.
        check("short dropouts are not a lost mouse, asked every " + std::to_string(interval) + " ms", [interval](Bench& b) {
            b.start();
            b.w.devices[0].interval = interval;
            if (interval <= 4) {
                b.mouse(0, kLeft); b.run(20);
                b.w.devices[0].silent = true; b.run(30);
                b.w.devices[0].silent = false; b.run(300);
                b.must_be_down("although it was only gone for 30 ms");
            }
            for (int gap = 20 + interval; gap < 300; gap += 7) {
                b.mouse(0, 0); b.run(20); b.mouse(0, kLeft); b.run(20);
                for (int i = 0; i < 6; i++) {
                    b.w.devices[0].silent = true; b.run(interval * 3 + 1);
                    b.w.devices[0].silent = false; b.run(gap);
                }
                b.must_be_down("although the mouse answered every time after that");
            }
            b.must_still_work();
        });
    }
    check("unplugged: a MIDI knob leaves the stick where it is", [](Bench& b) {
        b.settings.our_descriptor_number = 5;
        b.mappings.push_back(map(0xFFF7E000, 0x00010030));  // pitch bend to X
        b.start();
        b.power_off(); b.power_on(); b.run(800);
        b.midi(0xE0, 0, 0x40);
        std::vector<uint8_t> before(b.w.last_report, b.w.last_report + 16);
        b.w.pedal_unplugged = true; b.run(200);
        REQUIRE(!memcmp(before.data(), b.w.last_report, 16), "the stick moved");
    }, Check::NotBox);
    // These really are keyboards, so a BIOS has to be able to use them.
    for (int type : {0, 1}) {
        check("a BIOS can use the keyboard of device type " + std::to_string(type), [type](Bench& b) {
            b.settings.our_descriptor_number = type;
            b.start_unchecked();
            b.power_off(); b.power_on(); b.run(800);
            b.plug(1, Kind::Keyboard, 1, 1); b.run(400);
            b.w.bus[b.w.bus_tail++ % kQueue] = Bus::BootProtocol; b.run(50);
            b.key(1, 0x04);
            REQUIRE(b.w.boot_layout && b.w.endpoint_len == 9 && b.w.last_report[0] == 0 && b.w.last_report[3] == 0x04, "the BIOS gets no key");
            b.key(1, 0);
        }, Check::NotBox);
    }
    // Everybody can choose this type. The box is always this, whatever is chosen.
    for (int type = kBox ? 0 : 6; type <= 6; type++) {
        check("mouse only: device type " + std::to_string(type) + " is a mouse and nothing else", [type](Bench& b) {
            b.settings.our_descriptor_number = type;
            b.mappings.push_back(map(kSparePin, 0x00070004));  // a switch for a key
            b.start_unchecked();
            b.power_off(); b.power_on(); b.run(800);
            b.must_be_only_a_mouse();
            b.move(0);
            b.must_still_work();
            int64_t x = b.w.x, wheel = b.w.wheel;
            b.mouse(0, 0, 7, 0, 1); b.run(20);
            REQUIRE(b.w.x == x + 7 && b.w.wheel == wheel + 1, "it does not move or scroll");
            b.w.bus[b.w.bus_tail++ % kQueue] = Bus::FineScrolling; b.run(20);
            wheel = b.w.wheel;
            b.mouse(0, 0, 0, 0, 1); b.run(20);
            REQUIRE(b.w.fine_scrolling && b.w.wheel == wheel + 120, "it does not scroll in small steps");
            // Keys have nowhere to go.
            b.plug(1, Kind::Keyboard, 1, 1); b.run(400);
            uint32_t reports = b.w.reports_read;
            b.key(1, 0x04); b.key(1, 0); b.tap(kSpare);
            REQUIRE(b.w.reports_read == reports, "a key was sent");
            // A press still wakes the computer.
            b.sleep(); b.run(500);
            b.mouse(0, kLeft); b.run(100); b.mouse(0, 0); b.run(50);
            REQUIRE(!b.w.asleep, "a press does not wake the computer");
            b.must_still_work();
        });
    }
    check("a request about the settings interface leaves the mouse alone", [](Bench& b) {
        b.start();
        b.mouse(0, kLeft); b.run(20);
        b.w.bus[b.w.bus_tail++ % kQueue] = Bus::BootProtocolForSettings; b.run(50);
        b.mouse(0, 0); b.run(20);
        b.must_be_up("after letting go");
        b.must_still_work();
    });
    check("mouse only: a BIOS cannot turn it into a keyboard", [](Bench& b) {
        b.settings.our_descriptor_number = 6;
        b.start_unchecked();
        b.power_off(); b.power_on(); b.run(800);
        b.move(0);
        for (Bus protocol : {Bus::BootProtocol, Bus::NormalProtocol, Bus::BootProtocolForSettings}) {
            b.mouse(0, kLeft); b.run(20);
            b.must_be_down("before the BIOS asked");
            b.w.bus[b.w.bus_tail++ % kQueue] = protocol;
            b.run(50);
            b.mouse(0, kLeft, 3); b.run(20);
            b.must_be_down("because nothing changed");
            b.mouse(0, 0); b.run(20);
            b.must_be_up("after letting go");
        }
        b.must_still_work();
        b.must_be_only_a_mouse();
    });
    check("an empty answer is not a lost mouse", [](Bench& b) {
        b.start();
        b.mouse(0, kLeft); b.run(20);
        b.w.devices[0].empty = true;
        b.run(1000);
        b.must_be_down("although the mouse still answers");
        b.w.devices[0].empty = false;
        b.must_still_work();
    });

    // --- Faults a person cannot stage by hand ---
    check("a refused release is sent again", [](Bench& b) {
        b.start();
        b.close(kClick);
        b.must_be_down("before letting go");
        b.w.refuse = 1;
        b.open(kClick); b.run(50);
        b.must_be_up("after the computer refused one report");
        b.mouse(0, kLeft); b.run(20);
        b.w.refuse = 25;
        b.mouse(0, 0); b.run(100);
        b.must_be_up("after the computer refused 25 reports");
        b.must_still_work();
    });
    check("a computer that stops listening still gets the release", [](Bench& b) {
        b.start();
        b.close(kClick);
        b.must_be_down("before the computer went quiet");
        b.w.polling = false;
        b.open(kClick);
        for (int i = 0; i < 40; i++) b.tap(kClick);
        b.w.polling = true; b.run(200);
        b.must_be_up("after the computer listened again");
        b.must_still_work();
    });
    check("choosing another device type during a drag still lets go", [](Bench& b) {
        for (int gap_us = 0; gap_us <= 3000; gap_us += 300) {
            b.start();
            b.tap(kDrag);
            b.must_be_down("before the save");
            b.send(ConfigCommand::SUSPEND);
            while (b.w.command_head != b.w.command_tail) b.run_us(100);
            b.run_us(gap_us);
            b.settings.our_descriptor_number = 1;
            b.send(ConfigCommand::SET_CONFIG, b.settings);
            b.run(100);
            b.must_be_up("100 ms after the save began");
            b.settings.our_descriptor_number = 0;
            b.power_off();
        }
    });
    check("what wakes the computer does not also click", [](Bench& b) {
        b.start();
        for (int with_switch = 0; with_switch < 2; with_switch++) {
            b.sleep(); b.run(1000);
            uint32_t presses = b.w.presses, wakes = b.w.wakes;
            if (with_switch) b.close(kClick); else b.mouse(0, kLeft);
            b.run(200);
            REQUIRE(b.w.wakes > wakes && !b.w.asleep, "the press did not wake the computer");
            if (!kGeneral) b.move(0);
            b.must_be_up("after waking the computer with it");
            if (with_switch) b.open(kClick); else b.mouse(0, 0);
            b.run(50);
            REQUIRE(b.w.presses == presses, "the press that woke the computer also clicked");
        }
        b.must_still_work();
    });
    check("a button held as the computer falls asleep does not wake it", [](Bench& b) {
        b.start();
        for (int drag = 0; drag < 2; drag++) {
            if (drag) b.tap(kDrag); else b.close(kClick);
            b.mouse(0, kRight); b.run(20);
            b.sleep(); b.run(1000);
            REQUIRE(b.w.asleep, "the computer woke up by itself");
            b.wake();
            b.mouse(0, 0); b.open(kClick); b.run(30);
            if (b.w.buttons) b.tap(kDrag);  // stock keeps the drag
            b.must_be_up("after letting go");
        }
        b.must_still_work();
    });
    check("moving during a held drag does not wake the computer", [](Bench& b) {
        b.start();
        for (int gap = 3; gap <= 30; gap += 9) {
            b.tap(kDrag);
            b.must_be_down("before sleep");
            b.sleep(gap, [&] { for (int i = 0; i < 6; i++) { b.mouse(0, 0, i & 1 ? 2 : -2); b.run(1); } });
            for (int i = 0; i < 20; i++) b.move(0);
            REQUIRE(b.w.asleep, "a movement woke the computer");
            b.wake();
            b.must_still_work();
        }
    });
    check("an absolute pointer stays where it is over sleep", [](Bench& b) {
        b.settings.our_descriptor_number = 1;
        b.expression_value(2000);
        b.mappings.push_back(map(kExpression1, 0x00010030));
        b.start();
        b.power_off(); b.power_on(); b.run(800);
        b.tap(kClick);
        REQUIRE(b.w.last_position[0] | b.w.last_position[1], "set-up failed: the pointer is in the corner");
        uint32_t changes = b.w.position_changes;
        b.sleep(); b.run(1000); b.wake(); b.run(200);
        b.tap(kClick);
        REQUIRE(b.w.position_changes == changes, "the pointer jumped");
    }, Check::NotBox);
    check("an absolute pointer that was never used stays where it is too", [](Bench& b) {
        b.settings.our_descriptor_number = 1;
        b.start();
        b.power_off(); b.power_on(); b.run(800);
        uint32_t reports = b.w.mouse_reports;
        b.sleep(); b.run(1000); b.wake(); b.run(200);
        REQUIRE(b.w.mouse_reports == reports, "the pointer jumped to the corner");
    }, Check::NotBox);
    check("a gamepad says where its sticks are, before and after sleep", [](Bench& b) {
        b.settings.our_descriptor_number = 5;
        b.expression_value(250);
        b.mappings.push_back(map(kExpression1, 0x00010031));  // a stick that rests away from the middle
        b.start();
        b.power_off();
        b.w.reports_read = 0;
        b.power_on(); b.run(800);
        REQUIRE(b.w.reports_read > 0, "the computer was never told");
        std::vector<uint8_t> before(b.w.last_report, b.w.last_report + 16);
        b.sleep(); b.run(1000); b.wake(); b.run(200);
        REQUIRE(!memcmp(before.data(), b.w.last_report, 16), "the computer has the stick somewhere else after sleep");
    }, Check::NotBox);
    check("a gamepad at rest says so when it is plugged in", [](Bench& b) {
        for (int type = 2; type <= 5; type++) {
            b.settings.our_descriptor_number = type;
            b.start_unchecked();
            b.power_off();
            b.w.reports_read = 0;
            b.power_on(); b.run(800);
            REQUIRE(b.w.reports_read > 0, "the computer was never told, type " + std::to_string(type));
            b.power_off();
        }
    }, Check::NotBox);
    check("letting go of everything stops a macro", [](Bench& b) {
        b.settings.macro_entry_duration = 99;
        b.macro = {kMiddleButton, 0, 0, 0, kRightButton};
        b.mappings.push_back(map(kSparePin, kMacro1));
        b.start();
        b.tap(kSpare);
        b.sleep(); b.run(100); b.wake();
        uint32_t presses = b.w.presses;
        b.run(1000);
        REQUIRE(b.w.presses == presses, "it clicked after the computer woke");
        b.must_still_work();
    }, Check::OnlyBox);
    check("a macro that wakes the computer goes on", [](Bench& b) {
        b.settings.macro_entry_duration = 9;
        b.macro = {kMiddleButton, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kRightButton};
        b.mappings.push_back(map(kSparePin, kMacro1));
        b.start();
        b.sleep(); b.run(500);
        uint32_t presses = b.w.presses;
        b.tap(kSpare); b.run(500);
        REQUIRE(!b.w.asleep, "set-up failed: the macro did not wake the computer");
        REQUIRE(b.w.presses == presses + 1, "the rest of the macro is gone");
        b.must_be_up("after the macro");
    }, Check::NotBox);
    check("choosing a keyboard layout does not forget what is down", [](Bench& b) {
        b.start();
        for (int normal = 0; normal < 2; normal++) {
            b.mouse(0, kLeft); b.run(20);
            b.must_be_down("before the computer chose");
            b.w.bus[b.w.bus_tail++ % kQueue] = normal ? Bus::NormalProtocol : Bus::BootProtocol;
            b.run(50);
            if (!normal) {
                // This layout has no mouse, so all the computer can be told is that keys are up.
                bool keys = false;
                for (int i = 0; i < 8; i++) keys |= b.w.last_report[i] != 0;
                REQUIRE(!keys, "the computer has a key down");
                b.w.bus[b.w.bus_tail++ % kQueue] = Bus::NormalProtocol;
                b.w.buttons = 0;
                b.run(50);
            }
            b.mouse(0, 0); b.run(20);
            b.must_be_up("after letting go");
        }
        b.must_still_work();
    }, Check::NotBox);
    check("falling asleep in the middle of a turn does not wake the computer", [](Bench& b) {
        b.start();
        b.tap(kDrag);
        b.must_be_down("before sleep");
        b.w.polling = false;
        for (int i = 0; i < 3; i++) { b.mouse(0, 0, i & 1 ? 2 : -2); b.run(1); }
        b.w.falls_asleep_mid_turn = true;
        b.run(500);
        REQUIRE(b.w.asleep && b.w.wakes == 0, "it woke the computer");
        b.w.polling = true;
        b.w.buttons = 0;
        b.wake();
        b.must_still_work();
    });
    check("an unplug never leaves the pointer running", [](Bench& b) {
        b.start();
        b.mouse(0, 0, 5, 0, 1);
        b.unplug(0);  // the last movement and the unplug land in the same turn
        b.w.stall_us = 3000;
        b.run(100);
        int64_t x = b.w.x, wheel = b.w.wheel;
        b.run(1000);
        REQUIRE(b.w.x == x && b.w.wheel == wheel, "the pointer or the page keeps moving with no mouse plugged in");
        b.plug(0); b.run(400);
        b.must_still_work();
    });
    check("what is pressed while the computer restarts is not played back", [](Bench& b) {
        b.start();
        uint32_t presses = b.w.presses;
        b.restart_computer([&] { b.tap(kClick); b.tap(kDrag); b.mouse(0, kRight); b.run(20); b.mouse(0, 0); b.run(20); });
        b.move(0);
        b.must_be_up("after the restart");
        REQUIRE(b.w.presses == presses, "clicks made during the restart arrived afterwards");
        b.must_still_work();
    });
    check("an unplug is not a tap", [](Bench& b) {
        b.mappings.push_back(map(kRightButton, kMiddleButton, kTap));
        b.mappings.push_back(map(kSparePin, kMiddleButton, kTap));
        b.start();
        uint32_t presses = b.w.presses;
        b.mouse(0, kRight); b.run(50); b.mouse(0, 0); b.run(20);
        b.tap(kSpare);
        REQUIRE(b.w.presses == presses + 2, "set-up failed: the taps do not arrive");
        b.mouse(0, kRight); b.close(kSpare); b.run(50);
        b.unplug(0); b.run(100);
        REQUIRE(b.w.presses == presses + 2, "an unplug clicked");
        b.open(kSpare); b.run(400);
        b.plug(0); b.run(400);
        if (kBox) {  // or pressed just as the computer comes back
            b.restart_computer([&] { while (b.w.mount_at > b.w.now + 50000) b.run(1); b.close(kSpare); });
            REQUIRE(b.w.presses == presses + 2, "a restart clicked");
            b.open(kSpare); b.run(400);
        }
        b.must_still_work();
    });
    check("a save without a pause lets go first", [](Bench& b) {
        b.start();
        b.w.erase_us = 400000;  // the slowest erase the flash maker allows
        for (int phase_us = 0; phase_us < 1000; phase_us += 100) {
            b.tap(kDrag);
            b.must_be_down("before the save");
            b.run_us(phase_us);
            b.send(ConfigCommand::PERSIST_CONFIG); b.run(150);
            b.must_be_up("150 ms after the save was asked for");
            b.run(2000);
        }
        REQUIRE(b.resets == 0, "a slow erase tripped the watchdog");
        b.must_still_work();
    });
    check("a switch held while the box starts does nothing until let go", [](Bench& b) {
        b.start();
        b.power_off(); b.run(200);
        b.w.closed = kClick;
        b.power_on(); b.run(800);
        b.move(0);
        b.must_be_up("although the switch was only ever held");
        b.must_still_work();
    });

    // --- Ordinary use must not change ---
    check("what is really held down survives sleep and restart", [](Bench& b) {
        b.start();
        for (int restart = 0; restart < 2; restart++) {
            b.mouse(0, kRight); b.run(20);
            b.close(kClick);
            if (restart) { b.restart_computer(); } else { b.sleep(); b.run(1000); b.wake(); b.move(0); }
            REQUIRE(b.w.buttons == (kLeft | kRight), "something held down was ignored");
            b.mouse(0, 0); b.open(kClick); b.run(20);
            b.must_be_up("after letting go");
        }
        b.must_still_work();
    }, Check::OnlyGeneral);
    check("the computer's Caps Lock light is not a button", [](Bench& b) {
        b.mappings.push_back(map(0x00080002, kRightButton));
        b.start();
        b.caps_lock_light(true); b.run(20);
        REQUIRE(b.w.buttons == kRight, "set-up failed: the light does not arrive");
        b.sleep(); b.run(1000); b.wake();
        b.move(0);
        REQUIRE(b.w.buttons == kRight, "the light was forgotten when the computer slept");
        b.restart_computer();
        b.move(0);
        b.mouse(0, kMiddle); b.run(20); b.mouse(0, 0); b.run(20);
        REQUIRE(b.w.buttons == kRight, "the light was forgotten when the computer restarted");
        b.caps_lock_light(false); b.run(20);
        b.must_be_up("with the light off");
        b.must_still_work();
    }, Check::NotBox);
    check("a sticky switch that isn't for the computer stays on over sleep", [](Bench& b) {
        b.mappings = {map(kSparePin, kOutputPin, kSticky), map(kClickPin, kLeftButton), map(kDragPin, kLeftButton, kSticky)};
        b.start();
        b.tap(kSpare);
        REQUIRE(b.w.outputs & (1 << 15), "set-up failed: the output is not on");
        b.sleep(); b.run(1000); b.wake();
        b.restart_computer();
        REQUIRE(b.w.outputs & (1 << 15), "the output was switched off");
        b.must_still_work();
    });
    check("a macro ends although no computer is there", [](Bench& b) {
        b.macro = {kOutputPin};
        b.mappings = {map(kSparePin, kMacro1)};
        b.start();
        b.power_off();
        b.power_on(false); b.run(1000);
        b.close(kSpare); b.run(200);
        REQUIRE(!(b.w.outputs & (1 << 15)), "the output stays on for good");
    });
    check("ordinary use: every count of movement arrives", [](Bench& b) {
        b.start();
        int64_t x = b.w.x, y = b.w.y, wheel = b.w.wheel;
        int64_t sum_x = 0, sum_y = 0;
        for (int i = 0; i < 500; i++) {
            b.mouse(0, 0, i % 7, -(i % 5), i % 50 == 0);
            sum_x += i % 7; sum_y -= i % 5;
            if (i % 40 == 0) b.w.refuse = 3;
            b.run(1);
        }
        b.run(50);
        REQUIRE(b.w.x - x == sum_x && b.w.y - y == sum_y,
                "sent " + std::to_string(sum_x) + "," + std::to_string(sum_y) + " and the computer got " +
                std::to_string(b.w.x - x) + "," + std::to_string(b.w.y - y));
        REQUIRE(b.w.wheel != wheel, "scrolling was lost");
    });
    check("ordinary use: drag, double-click and fast taps", [](Bench& b) {
        b.start();
        b.mouse(0, kLeft); b.run(20);
        for (int i = 0; i < 30; i++) { b.mouse(0, kLeft, 3, 0); b.run(8); b.must_be_down("during an ordinary drag"); }
        b.mouse(0, 0); b.run(20);
        b.must_be_up("after an ordinary drag");
        uint32_t before = b.w.presses;
        for (int i = 0; i < 2; i++) { b.mouse(0, kLeft); b.run(2); b.mouse(0, 0); b.run(2); }
        b.run(30);
        REQUIRE(b.w.presses == before + 2, "a fast double-click did not arrive as two clicks");
        b.must_be_up("after a double-click");
        b.mouse(0, kRight); b.run(20);
        REQUIRE(b.w.buttons == kRight, "the right button does not work");
        b.mouse(0, 0); b.run(20);
        b.must_still_work();
    });
    check("one mouse unplugged, the other keeps its button", [](Bench& b) {
        b.start();
        b.plug(1, Kind::Mouse, 1, 2); b.run(400);
        b.move(1);
        b.mouse(1, kLeft); b.run(20);
        b.mouse(0, kLeft); b.run(20);
        b.unplug(0); b.run(50);
        if (kGeneral) b.must_be_down("on the mouse that is still there");
        b.mouse(1, kLeft, 1, 0); b.run(20);
        b.mouse(1, 0); b.run(20);
        b.must_be_up("after both mice were done");
        b.must_still_work(1);
    });
    check("ordinary use: nothing resets the box", [](Bench& b) {
        b.start();
        for (int i = 0; i < 20; i++) {
            b.unplug(0); b.run(50); b.plug(0); b.run(400);
            b.move(0);
        }
        b.run(20000);
        REQUIRE(b.resets == 0, "the watchdog reset a healthy box");
        b.must_still_work();
    });

    // --- The box's own rules ---
    check("switch: chatter counts as one press", [](Bench& b) {
        b.start();
        std::mt19937 random(1);
        for (int i = 0; i < 200; i++) {
            uint32_t before = b.w.presses;
            b.chatter(kDrag, true, 15, random); b.run(random() % 200); b.chatter(kDrag, false, 15, random);
            b.must_be_down("after one press of a worn drag switch");
            b.chatter(kDrag, true, 15, random); b.run(random() % 200); b.chatter(kDrag, false, 15, random);
            b.must_be_up("after the second press of a worn drag switch");
            REQUIRE(b.w.presses == before + 1, "a worn switch clicked more than once");
        }
        b.must_still_work();
    }, Check::OnlyBox);
    check("switch: a bad reading does nothing", [](Bench& b) {
        b.start();
        auto misread = [&](uint32_t pins) { for (int i = 0; i < 40; i++) { b.w.misread = pins; b.run(10); } };
        uint32_t presses = b.w.presses;
        for (int ms = 1; ms <= 4; ms++) {
            b.w.closed = kClick | kDrag; b.run(ms); b.w.closed = 0; b.run(40);
        }
        misread(kClick | kDrag);
        REQUIRE(b.w.presses == presses, "a bad reading pressed a button");
        b.tap(kDrag);
        misread(kClick); misread(kDrag);
        b.must_be_down("although only bad readings came in");
        b.close(kDrag); b.open(kDrag); b.run(40);
        // Interference that doesn't stop, on every third to sixth reading.
        for (int every = 3; every <= 6; every++) {
            auto noisy = [&](int ms) { for (int i = 0; i < ms; i++) { if (i % every == 0) b.w.misread = kClick | kDrag; b.run(1); } };
            presses = b.w.presses;
            noisy(200);
            REQUIRE(b.w.presses == presses, "interference pressed a button");
            b.w.closed = kClick; noisy(60);
            b.must_be_down("although the switch is pressed");
            b.w.closed = 0; noisy(60);
            b.must_be_up("although the switch was let go");
            REQUIRE(b.w.presses == presses + 1, "interference clicked again");
        }
        b.tap(kDrag);
        b.close(kDrag);
        b.must_be_up("after the drag was dropped");
        misread(kDrag);
        b.must_be_up("although the switch was held all the time");
        b.open(kDrag);
        b.must_still_work();
    }, Check::OnlyBox);
    static const struct { const char* name; Kind kind; uint8_t drag_flags; } drags[] = {
        {"plain", Kind::Mouse, 0}, {"tap", Kind::Mouse, kTap}, {"hold", Kind::Mouse, kHold},
        {"touchpad", Kind::Touchpad, 0}, {"receiver", Kind::Receiver, 0}, {"wide buttons", Kind::WideMouse, 0},
        {"tilting wheel", Kind::TiltMouse, 0},
    };
    for (auto const& d : drags) {
        // Every way to click must drop a held drag, and not click as well.
        check(std::string("held drag, ") + d.name + ": any press drops it without clicking", [&d](Bench& b) {
            b.push_usage(kSparePin); b.op(Op::INPUT_STATE_BINARY);
            b.macro = {kLeftButton};
            constexpr uint32_t kMacroPin = 0xFFF40006, kLayerPin = 0xFFF40005, kLayeredPin = 0xFFF40004;
            b.start({map(kClickPin, kLeftButton), map(kDragPin, kLeftButton, kSticky | d.drag_flags), map(kExpression1, kLeftButton),
                     map(0xFFF4000C, kRegister1), map(kRegister1, kRightButton),
                     map(kMacroPin, kMacro1), map(kLayerPin, kLayer1, 0, 3), map(kLayeredPin, kRightButton, 0, 2), map(kClickPin, kLeftButton, 0, 2),
                     map(kDragPin, kLeftButton, kSticky | d.drag_flags, 2), map(kTilt, kRightButton, 0, 3)}, d.kind);
            auto pin = [&](uint32_t pins) { return std::make_pair([&b, pins] { b.close(pins); }, [&b, pins] { b.open(pins); }); };
            auto button = [&](uint8_t which) { return std::make_pair([&b, which] { b.mouse(0, which); b.run(20); }, [&b] { b.mouse(0, 0); b.run(20); }); };
            struct Press { const char* name; std::pair<std::function<void()>, std::function<void()>> press; };
            std::vector<Press> presses = {
                {"the click switch", pin(kClick)}, {"the mouse's left button", button(kLeft)}, {"the mouse's right button", button(kRight)},
                {"the drag switch", pin(kDrag)}, {"a click from an expression", pin(kSpare)}, {"a click from a macro", pin(1 << 6)},
                {"a click through a register", pin(1 << 12)},
                {"a click from another layer", {[&] { b.close(1 << 4); b.run(40); b.close(1 << 5); }, [&] { b.open(1 << 4 | 1 << 5); }}},
            };
            if (d.kind == Kind::TiltMouse) {
                presses.push_back({"a click from the tilting wheel", {[&] { b.mouse(0, 0, 0, 0, 0, 1); b.run(20); }, [&] { b.mouse(0, 0); b.run(20); }}});
            }
            for (auto& p : presses) {
                b.close(kDrag); b.run(d.drag_flags == kHold ? 300 : 50); b.open(kDrag); b.run(50);
                b.must_be_down("during the drag");
                for (int i = 0; i < 5; i++) b.move(0);
                b.mouse(0, 0, 0, 0, 1); b.run(20);
                b.must_be_down("while moving and scrolling during a held drag");
                uint32_t before = b.w.presses;
                p.press.first(); b.run(50);
                b.must_be_up(std::string("after ") + p.name);
                b.move(0); b.run(300);
                b.must_be_up(std::string("while still pressing ") + p.name);
                p.press.second(); b.run(50);
                b.must_be_up(std::string("after letting go of ") + p.name);
                REQUIRE(b.w.presses == before, std::string(p.name) + " dropped the drag and also clicked");
            }
        }, Check::OnlyBox);
        check(std::string("held drag, ") + d.name + ": two presses together never start one", [&d](Bench& b) {
            b.start({map(kClickPin, kLeftButton), map(kDragPin, kLeftButton, kSticky | d.drag_flags)}, d.kind);
            for (int with_mouse = 0; with_mouse < 2; with_mouse++) {
                auto other = [&](bool down) {
                    if (with_mouse) b.mouse(0, down ? kRight : 0); else b.w.closed = down ? b.w.closed | kClick : b.w.closed & ~kClick;
                };
                for (int offset = -280; offset <= 280; offset += abs(offset) < 40 ? 3 : 24) {
                    if (offset < 0) b.w.closed |= kDrag; else other(true);
                    b.run(abs(offset));
                    if (offset < 0) other(true); else b.w.closed |= kDrag;
                    b.run(offset & 4 ? 40 : 260);
                    bool drag_first = offset & 1;
                    if (drag_first) b.w.closed &= ~kDrag; else other(false);
                    b.run(offset & 2 ? 1 : 40);
                    if (drag_first) other(false); else b.w.closed &= ~kDrag;
                    b.run(60);
                    b.must_be_up("after two presses " + std::to_string(offset) + " ms apart");
                }
            }
            b.must_still_work_with(d.drag_flags);
        }, Check::OnlyBox);
    }
    check("held drag: the first click of a new mouse drops it", [](Bench& b) {
        b.start();
        b.tap(kDrag);
        b.plug(1, Kind::Mouse, 1, 1); b.run(400);
        b.must_be_down("because plugging in a mouse is no reason to drop it");
        uint32_t presses = b.w.presses;
        b.mouse(1, kLeft); b.run(20);
        b.must_be_up("after the click");
        b.mouse(1, 0); b.run(20);
        REQUIRE(b.w.presses == presses, "it also clicked");
        b.must_still_work(1);
    }, Check::OnlyBox);
    check("held drag: the same button on a second mouse drops it", [](Bench& b) {
        b.mappings.push_back(map(kMiddleButton, kLeftButton, kSticky));
        b.start();
        b.plug(1, Kind::Mouse, 1, 1); b.run(400); b.move(1);
        b.mouse(0, kMiddle); b.run(20);
        b.must_be_down("while the first mouse holds it");
        b.mouse(1, kMiddle); b.run(20);
        b.must_be_up("after the second mouse");
        b.mouse(0, 0); b.mouse(1, 0); b.run(20);
        b.must_still_work();
    }, Check::OnlyBox);
    check("held drag: losing a keyboard does not drop it, or anything else ordinary", [](Bench& b) {
        b.mappings.push_back(map(kF1, kRightButton));  // so that the box has a use for it
        b.start();
        b.plug(1, Kind::Keyboard, 1, 1); b.run(400);
        b.key(1, 0);
        b.tap(kDrag);
        b.key(1, 0x04); b.key(1, 0);
        b.unplug(1); b.run(300);
        b.move(0);
        b.run(60000);
        b.must_be_down("because nothing dropped it");
        b.tap(kDrag);
        b.must_still_work();
    }, Check::OnlyBox);
    check("held drag: a tilting wheel starts and drops one", [](Bench& b) {
        b.mappings.push_back(map(kTilt, kLeftButton, kSticky));
        b.start(Kind::TiltMouse);
        for (int i = 0; i < 6; i++) {
            b.mouse(0, 0, 0, 0, 0, 1); b.run(20); b.mouse(0, 0); b.run(20);
            REQUIRE(!!b.w.buttons == !(i & 1), "a tilt did not switch the drag");
        }
        b.must_still_work();
    }, Check::OnlyBox);
    check("click and drag on the same input both work", [](Bench& b) {
        b.start({map(kClickPin, kLeftButton, kTap), map(kClickPin, kLeftButton, kSticky | kHold),
                 map(kLeftButton, kLeftButton), map(kLeftButton, kLeftButton, kSticky | kHold)});
        uint32_t presses = b.w.presses;
        b.tap(kClick);
        REQUIRE(b.w.presses == presses + 1 && b.w.buttons == 0, "a tap of the switch does not click");
        b.close(kClick); b.run(300); b.open(kClick); b.run(20);
        b.must_be_down("after holding the switch");
        b.tap(kClick);
        b.must_be_up("after the next tap");
        b.mouse(0, kLeft); b.run(20); b.mouse(0, 0); b.run(20);
        REQUIRE(b.w.presses == presses + 3 && b.w.buttons == 0, "the mouse's button does not click");
        b.mouse(0, kLeft); b.run(300); b.mouse(0, 0); b.run(20);
        b.must_be_down("after holding the mouse's button");
        b.mouse(0, kLeft); b.run(20); b.mouse(0, 0); b.run(20);
        b.must_be_up("after the next click");
    }, Check::OnlyBox);
    check("a button latched by an expression is let go of too", [](Bench& b) {
        // Each press of the spare switch flips register 1, which holds the left button.
        b.push_usage(kSparePin); b.op(Op::INPUT_STATE_BINARY);
        b.push_usage(kSparePin); b.op(Op::PREV_INPUT_STATE_BINARY); b.op(Op::NOT); b.op(Op::MUL);
        b.push(1000); b.op(Op::RECALL); b.op(Op::ADD); b.push(2000); b.op(Op::MOD);
        b.op(Op::DUP); b.push(1000); b.op(Op::STORE);
        b.mappings.push_back(map(kExpression1, kLeftButton));
        b.start();
        b.tap(kSpare);
        b.must_be_down("before sleep");
        b.sleep(); b.run(1000); b.wake();
        b.move(0);
        b.must_be_up("after waking");
        b.tap(kSpare);
        REQUIRE(b.w.buttons == kLeft, "the first press after that does nothing");
        b.tap(kSpare);
        b.must_be_up("after the second press");
        b.must_still_work();
    }, Check::OnlyBox);
    check("held drag: a press that a computer's restart interrupts counts before it or after it, not both", [](Bench& b) {
        b.start();
        int before = 0, after = 0;
        for (int offset = 0; offset < 40; offset++) {
            b.w.closed = kDrag; b.run(offset);
            bool counted = b.w.buttons != 0;
            b.w.bus[b.w.bus_tail++ % kQueue] = Bus::Mount;
            b.w.buttons = 0;  // the computer forgets
            b.run(60);
            (counted ? before : after)++;
            REQUIRE(!counted || b.w.buttons == 0, "a drag came back, pressed " + std::to_string(offset) + " ms before the restart");
            b.w.closed = 0; b.run(60);
            if (b.w.buttons) b.tap(kDrag);
            b.must_be_up("after the next press");
        }
        REQUIRE(before > 5 && after > 2, "set-up failed: every press came at the same side of the restart");
        b.must_still_work();
    }, Check::OnlyBox);
    check("held drag: hitting any other switch as well does not start one", [](Bench& b) {
        b.macro = {0x00070005};
        // The last four send nothing from this box, but are still a press by mistake.
        for (auto other : {map(kSparePin, 0x00010038), map(kSparePin, kMacro1), map(kSparePin, 0x00070004), map(kSparePin, 0x000C00E9),
                           map(kSparePin, kRegister1), map(kSparePin, 0)}) {
            b.start({map(kClickPin, kLeftButton), map(kDragPin, kLeftButton, kSticky), other});
            for (int offset = -12; offset <= 12; offset += 4) {
                b.w.closed = offset < 0 ? kDrag : kSpare; b.run(abs(offset));
                b.w.closed = kDrag | kSpare; b.run(60);
                b.w.closed = 0; b.run(60);
                // If the drag switch counted first, it had started before the other one was pressed.
                if (offset <= -4) { if (b.w.buttons) b.tap(kDrag); }
                b.must_be_up("after hitting both " + std::to_string(offset) + " ms apart");
            }
            b.must_still_work();
            b.power_off();
        }
    }, Check::OnlyBox);
    check("held drag: two mice pressed together never start one", [](Bench& b) {
        struct { std::vector<mapping_config11_t> mappings; uint8_t press; } setups[] = {
            {{map(kLeftButton, kLeftButton, 0, 1, 1), map(kLeftButton, kLeftButton, kSticky, 1, 2)}, kLeft},
            {{map(kLeftButton, kLeftButton), map(kLeftButton, kLeftButton, kSticky | kHold)}, kLeft},
            {{map(kMiddleButton, kLeftButton, kSticky)}, kMiddle},
        };
        for (auto const& setup : setups) {
            b.mappings = setup.mappings;
            b.start();
            b.unplug(0); b.run(50);
            b.plug(0, Kind::Mouse, 1, 1); b.plug(1, Kind::Mouse, 1, 2); b.run(400);
            b.move(0); b.move(1);
            for (int gap = 0; gap < 40; gap += 13) {
                b.mouse(0, setup.press); if (gap) b.run(gap); b.mouse(1, setup.press); b.run(300);
                if (gap && setup.press == kMiddle) b.must_be_up("after the second mouse");
                b.mouse(0, 0); b.run(5); b.mouse(1, 0); b.run(60);
                b.must_be_up("after two presses " + std::to_string(gap) + " ms apart");
            }
            b.power_off();
        }
    }, Check::OnlyBox);
    check("held drag: letting go of the layer switch first keeps it", [](Bench& b) {
        b.start({map(kSparePin, kLayer1), map(kLeftButton, kLeftButton, kSticky, 2), map(kLeftButton, kRightButton)});
        for (int layer_first = 0; layer_first < 2; layer_first++) {
            b.close(kSpare); b.run(30);
            uint32_t presses = b.w.presses;
            b.mouse(0, kLeft); b.run(40);
            b.must_be_down("after starting the drag");
            if (layer_first) { b.open(kSpare); b.run(40); b.mouse(0, 0); b.run(40); } else { b.mouse(0, 0); b.run(40); b.open(kSpare); b.run(40); }
            REQUIRE(b.w.buttons == kLeft && b.w.presses == presses + 1, "the drag was dropped, or something else was clicked");
            b.mouse(0, kLeft); b.run(20); b.mouse(0, 0); b.run(20);
            b.must_be_up("after the next click");
            REQUIRE(b.w.presses == presses + 1, "the click that dropped it also clicked");
        }
    }, Check::OnlyBox);
    check("held drag: a press that dropped one through an expression still counts as down", [](Bench& b) {
        b.push_usage(kSparePin); b.op(Op::INPUT_STATE_BINARY);
        b.start({map(kClickPin, kLeftButton), map(kDragPin, kLeftButton, kSticky), map(kExpression1, kRegister1), map(kRegister1, kLeftButton)});
        b.tap(kDrag);
        b.close(kSpare); b.run(50);
        b.must_be_up("after the press");
        b.tap(kDrag);
        b.open(kSpare); b.run(50);
        b.must_be_up("after hitting the drag switch while the other was down");
        b.must_still_work();
    }, Check::OnlyBox);
    check("held drag: the drag switch works after a toggle dropped one, or a trigger is gone", [](Bench& b) {
        // Each press of the spare switch flips register 1, which holds the right button.
        b.push_usage(kSparePin); b.op(Op::INPUT_STATE_BINARY);
        b.push_usage(kSparePin); b.op(Op::PREV_INPUT_STATE_BINARY); b.op(Op::NOT); b.op(Op::MUL);
        b.push(1000); b.op(Op::RECALL); b.op(Op::ADD); b.push(2000); b.op(Op::MOD);
        b.op(Op::DUP); b.push(1000); b.op(Op::STORE);
        b.mappings.push_back(map(kExpression1, kRightButton));
        b.start();
        b.tap(kDrag); b.tap(kSpare);
        b.must_be_up("after the toggle");
        b.must_still_work();
        b.power_off();
        b.expression.clear();
        b.push_usage(kTrigger); b.op(Op::INPUT_STATE); b.push(100000); b.op(Op::GT);
        b.start();
        b.plug(1, Kind::Gamepad, 1, 1); b.run(400);
        b.trigger(1, 0); b.trigger(1, 200);
        REQUIRE(b.w.buttons == kRight, "set-up failed: the trigger does not click");
        b.unplug(1); b.run(100);
        b.must_still_work();
    }, Check::OnlyBox);
    check("held drag: an expression that pulses drops it without clicking", [](Bench& b) {
        // Turbo: on for half of every 40 ms while the switch is pressed.
        b.push_usage(kSparePin); b.op(Op::INPUT_STATE_BINARY); b.op(Op::TIME); b.push(40000); b.op(Op::MOD); b.push(20000); b.op(Op::GT); b.op(Op::MUL);
        b.mappings.push_back(map(kExpression1, kRightButton));
        b.start();
        uint32_t presses = b.w.presses;
        b.close(kSpare); b.run(300); b.open(kSpare); b.run(60);
        REQUIRE(b.w.presses >= presses + 5, "set-up failed: it does not pulse");
        b.tap(kDrag);
        presses = b.w.presses;
        b.close(kSpare); b.run(300); b.open(kSpare); b.run(60);
        b.must_be_up("after the press");
        REQUIRE(b.w.presses == presses, "it also clicked");
        b.must_still_work();
    }, Check::OnlyBox);
    check("held drag: click lock next to a click from an expression", [](Bench& b) {
        b.push_usage(kClickPin); b.op(Op::INPUT_STATE_BINARY);
        b.start({map(kExpression1, kLeftButton), map(kClickPin, kLeftButton, kSticky | kHold)});
        uint32_t presses = b.w.presses;
        b.tap(kClick);
        REQUIRE(b.w.presses == presses + 1 && b.w.buttons == 0, "a tap does not click");
        b.close(kClick); b.run(400); b.open(kClick); b.run(40);
        b.must_be_down("after a long press");
        b.tap(kClick);
        b.must_be_up("after the next tap");
        REQUIRE(b.w.presses == presses + 2, "the tap that dropped it also clicked");
    }, Check::OnlyBox);
    check("held drag: a held switch that a layer turns into a click drops it without clicking", [](Bench& b) {
        b.start({map(kClickPin, kRightButton, kHold, 2), map(kSparePin, kLayer1), map(kDragPin, kLeftButton, kSticky, 3)});
        b.tap(kDrag);
        b.must_be_down("during the drag");
        uint32_t presses = b.w.presses;
        b.close(kClick); b.run(300);
        b.close(kSpare); b.run(50);
        b.must_be_up("after the layer came on");
        b.open(kSpare | kClick); b.run(50);
        REQUIRE(b.w.presses == presses, "it also clicked");
    }, Check::OnlyBox);
    check("a macro with the sticky flag still clicks every time", [](Bench& b) {
        b.macro = {kRightButton};
        b.mappings.push_back(map(kSparePin, kMacro1, kSticky));
        b.start();
        for (int i = 0; i < 4; i++) {
            uint32_t presses = b.w.presses;
            b.tap(kSpare);
            REQUIRE(b.w.presses == presses + 1, "a press of the macro switch was lost");
            b.tap(kClick);
            REQUIRE(b.w.presses == presses + 2, "a click was lost");
        }
        b.must_still_work();
    }, Check::OnlyBox);
    for (auto const& way : {std::vector<mapping_config11_t>{map(kExpression1, kRightButton)},
                            std::vector<mapping_config11_t>{map(kExpression1, kRegister1), map(kRegister1, kRightButton)}})
    check(std::string("letting go does not press what an expression ties to a switch being up") + (way.size() > 1 ? ", through a register" : ""), [way](Bench& b) {
        // A switch that rests closed, and clicks when it opens.
        b.push_usage(kSparePin); b.op(Op::INPUT_STATE_BINARY); b.op(Op::NOT);
        b.w.closed = kSpare;
        b.mappings.insert(b.mappings.end(), way.begin(), way.end());
        b.start_unchecked();
        auto press = [&] { b.w.closed = 0; b.run(50); b.w.closed = kSpare; b.run(50); };
        press(); press();
        uint32_t presses = b.w.presses;
        press();
        REQUIRE(b.w.presses == presses + 1 && b.w.buttons == 0, "set-up failed: the switch does not click");
        for (int fault = 0; fault < 4; fault++) {
            switch (fault) {
                case 0: b.unplug(0); b.run(300); b.plug(0); b.run(400); break;
                case 1: b.sleep(); b.run(500); b.wake(); break;
                case 2: b.restart_computer(); break;
                case 3: b.save(); break;
            }
            b.move(0); b.run(100);
            b.must_be_up("after fault " + std::to_string(fault));
            press(); press();
            b.must_be_up("after using the switch again");
        }
        presses = b.w.presses;
        press();
        REQUIRE(b.w.presses == presses + 1, "the switch no longer clicks");
    }, Check::OnlyBox);
    check("a drag held through a register is let go of too", [](Bench& b) {
        b.start({map(kClickPin, kLeftButton), map(kDragPin, kRegister1, kSticky), map(kRegister1, kLeftButton)});
        for (int fault = 0; fault < 4; fault++) {
            b.tap(kDrag);
            b.must_be_down("before the fault");
            switch (fault) {
                case 0: b.unplug(0); b.run(300); b.plug(0); b.run(400); break;
                case 1: b.sleep(); b.run(500); b.wake(); break;
                case 2: b.restart_computer(); break;
                case 3: b.w.devices[0].silent = true; b.run(200); b.w.devices[0].silent = false; b.run(300); break;
            }
            b.move(0);
            b.must_be_up("after fault " + std::to_string(fault));
        }
    }, Check::OnlyBox);
    for (int through_register = 0; through_register < 2; through_register++) {
        check(std::string("unplugged: a trigger that clicks through ") + (through_register ? "a register" : "an expression"), [through_register](Bench& b) {
            b.push_usage(kTrigger); b.op(Op::INPUT_STATE); b.push(100000); b.op(Op::GT);
            if (through_register) { b.op(Op::DUP); b.push(1000); b.op(Op::STORE); }
            b.start({map(kClickPin, kLeftButton), map(kDragPin, kLeftButton, kSticky), map(through_register ? kRegister1 : kExpression1, kLeftButton)}, Kind::Gamepad);
            for (int silent = 0; silent < 2; silent++) {
                b.trigger(0, 0); b.trigger(0, 200);
                b.must_be_down("before it went");
                if (silent) b.w.devices[0].silent = true; else b.unplug(0);
                b.run(100);
                b.must_be_up("100 ms after it went");
                b.sleep(); b.run(500); b.wake(); b.restart_computer();
                b.must_be_up("after sleep and a restart");
                if (silent) b.w.devices[0].silent = false; else b.plug(0, Kind::Gamepad);
                b.run(400);
                b.trigger(0, 0); b.trigger(0, 200);
                REQUIRE(b.w.buttons & kLeft, "it does not work when it comes back");
                b.trigger(0, 0);
                b.must_be_up("after letting go");
            }
        }, Check::OnlyBox);
    }
    check("a button pressed during a save counts once it has gone up", [](Bench& b) {
        b.start();
        b.before_resume = [&] { b.mouse(0, kLeft); b.run(20); };
        b.save();
        b.move(0);
        b.must_be_up("although it was pressed before the save was over");
        b.must_still_work();
    }, Check::OnlyBox);
    check("a button with another job on another layer stays held off", [](Bench& b) {
        b.mappings.push_back(map(kLeftButton, kMiddleButton, 0, 2));
        b.start();
        b.mouse(0, kLeft); b.run(20);
        b.must_be_down("before sleep");
        b.sleep(); b.run(500); b.wake();
        for (int i = 0; i < 3; i++) b.move(0);
        b.must_be_up("although it was never let go");
        b.must_still_work();
    }, Check::OnlyBox);
    check("a media key does not make a held button count again", [](Bench& b) {
        b.start(Kind::Receiver);
        b.mouse(0, kLeft); b.run(20);
        b.sleep(); b.run(500); b.wake();
        b.media_key(0);
        b.move(0);
        b.must_be_up("although it was never let go");
        b.unplug(0); b.run(100); b.plug(0, Kind::Receiver); b.run(400);
        b.media_key(0);
        b.mouse(0, kLeft); b.run(20);
        b.must_be_up("although it was down when the mouse was first heard");
        b.must_still_work();
    }, Check::OnlyBox);
    check("a new device does not inherit what an old one said", [](Bench& b) {
        b.start();
        b.plug(1, Kind::Receiver, 1, 1); b.run(400);
        b.media_key(1); b.move(1);
        b.plug(2, Kind::Keyboard, 1, 2); b.run(400);
        b.unplug(1); b.run(100);
        b.plug(1, Kind::Receiver, 1, 1); b.run(400);
        b.mouse(1, kLeft); b.run(20);
        b.must_be_up("although it was down when the mouse was first heard");
        b.must_still_work(1);
    }, Check::OnlyBox);
    return checks;
}

// What the computer should see, worked out from the rules in hardware/box/README.md
// and nothing else. Whatever the order of presses and faults, the two must agree.
struct Model {
    struct Input { uint8_t button; bool down = false, counts = false; };
    Input inputs[8] = {{kLeft}, {0}, {kLeft}, {kRight}, {kMiddle}, {kLeft}, {kRight}, {kMiddle}};
    static constexpr int kDragInput = 1;  // 0 is the click switch, then three buttons on each of two mice
    bool drag = false;
    bool met[2] = {false, false};  // has this mouse reported yet?

    void press(int i) {
        inputs[i].down = true;
        if (kBox && drag) {
            drag = false;
        } else if (i == kDragInput) {
            bool alone = true;
            for (const Input& other : inputs) alone &= &other == &inputs[i] || !other.down;
            drag = kBox ? alone : !drag;
        } else {
            inputs[i].counts = true;
        }
    }
    void release(int i) { inputs[i].down = inputs[i].counts = false; }
    void let_go_of_everything() {
        drag = false;
        for (Input& i : inputs) i.counts = false;
    }
    // The box ignores whatever is down until it has gone up. Upstream only drops
    // the drag, because nobody is holding that.
    void computer_was_away() {
        if (kBox) let_go_of_everything(); else drag = false;
    }
    // Everything starts from nothing. A mouse says again what is down on it when it next reports.
    void settings_applied() {
        let_go_of_everything();
        if (!kBox) for (int i = 2; i < 8; i++) inputs[i].down = false;
    }
    uint8_t buttons() const {
        uint8_t b = drag ? kLeft : 0;
        for (const Input& i : inputs) if (i.counts) b |= i.button;
        return b;
    }
};

static void presses_and_faults(Bench& b, unsigned seed) {
    std::mt19937 random(seed);
    auto pick = [&](int n) { return (int) (random() % n); };
    Model model;
    uint8_t held[2] = {0, 0};
    std::string history;
    // Not the one with a byte for each button. HID Remapper lets that overrule the other mouse.
    static const Kind mice[] = {Kind::Mouse, Kind::Touchpad, Kind::Receiver, Kind::TiltMouse};
    Kind kinds[2] = {mice[pick(4)], mice[pick(4)]};
    b.remembers = pick(2);

    b.start(kinds[0]);
    b.plug(1, kinds[1], 1, 2); b.run(400); b.move(1);
    model.met[0] = model.met[1] = true;

    // Upstream tells the computer what is really held when something changes, so
    // until then the computer may believe that less is down.
    bool untold = false;

    auto report = [&](int m, int x) {  // the mouse says what is down on it now
        b.mouse(m, held[m], x);
        for (int k = 0; k < 3; k++) {
            int i = 2 + m * 3 + k;
            bool down = held[m] & (1 << k);
            if (down && !model.inputs[i].down) {
                if (kBox && !model.met[m]) {
                    model.inputs[i].down = true;
                    model.drag = false;
                } else {
                    model.press(i);
                }
            }
            if (!down) model.release(i);
        }
        model.met[m] = true;
    };
    auto flip_switch = [&](int i) {
        uint32_t pin = i == Model::kDragInput ? kDrag : kClick;
        b.w.closed ^= pin;
        bool down = b.w.closed & pin;
        history += std::string(i ? " drag" : " click") + (down ? " down" : " up");
        if (down) model.press(i); else model.release(i);
    };
    auto unplug = [&](int m) {
        history += " unplug " + std::to_string(m);
        b.unplug(m);
        for (int k = 0; k < 3; k++) model.release(2 + m * 3 + k);
        if (kBox) model.let_go_of_everything();
        model.met[m] = false;
        b.run(20);
    };
    auto plug = [&](int m) {
        history += " plug " + std::to_string(m);
        b.plug(m, kinds[m], m, m * 2); b.run(300);
    };
    auto box_restarted = [&] {
        model.let_go_of_everything();
        for (int i = 2; i < 8; i++) model.inputs[i].down = false;  // the box has forgotten the mice
        model.met[0] = model.met[1] = false;
    };
    // Something else that goes wrong before the last thing is over.
    auto meanwhile = [&] {
        int m = pick(2);
        switch (pick(5)) {
            case 0: if (b.w.devices[m].plugged) unplug(m); break;
            case 1: if (!b.w.devices[m].plugged) plug(m); break;
            case 2: flip_switch(pick(2)); b.run(40); break;
            default: break;
        }
    };

    for (int step = 0; step < 80; step++) {
        uint32_t presses = b.w.presses;
        uint8_t was = model.buttons();
        bool fault = true;
        bool was_untold = untold;
        history += ",";
        if (pick(4) == 0) b.w.refuse = pick(20);
        switch (pick(24)) {
            default: {
                fault = false;
                int i = pick(8);
                if (i < 2) {
                    flip_switch(i);
                } else {
                    int m = (i - 2) / 3, k = (i - 2) % 3;
                    held[m] ^= 1 << k;
                    history += " mouse " + std::to_string(m) + " button " + std::to_string(k) + (held[m] & (1 << k) ? " down" : " up");
                    if (b.plugged(m)) report(m, pick(3) - 1);
                }
                break;
            }
            case 0: case 1: {
                fault = false;
                int m = pick(2);
                history += " move " + std::to_string(m);
                if (b.plugged(m)) report(m, 1 + pick(5));
                break;
            }
            case 2: {
                int m = pick(2);
                if (b.w.devices[m].plugged) {
                    if (b.plugged(m)) report(m, 5);
                    b.run(pick(3));
                    unplug(m);
                } else {
                    plug(m);
                }
                break;
            }
            case 3:
                history += " sleep";
                b.sleep(3 + pick(20), [&] { for (int m = 0; m < 2; m++) if (b.plugged(m) && pick(2)) { report(m, 3); b.run(1); report(m, -3); } });
                b.run(pick(300));
                if (pick(2)) meanwhile();
                b.wake(); b.run(50);
                history += " wake";
                model.computer_was_away();
                break;
            case 4: {
                bool bios = pick(2);
                history += bios ? " restart the computer through a BIOS" : " restart the computer";
                auto use_mice = [&] { for (int m = 0; m < 2; m++) if (b.plugged(m)) { report(m, 3); b.run(8); report(m, -3); b.run(8); } };
                if (bios) b.restart_computer_through_bios(use_mice); else b.restart_computer([&] { if (pick(2)) meanwhile(); });
                model.computer_was_away();
                // A keyboard-only layout has no place for mouse buttons, so they start from nothing.
                // The box is only a mouse, so it takes no notice.
                if (bios && !kBox) for (int i = 0; i < 8; i++) {
                    model.inputs[i].counts = false;
                    if (i >= 2) model.inputs[i].down = false;
                }
                break;
            }
            case 5:
                history += " save";
                b.save();
                model.settings_applied();
                break;
            case 6:
                history += " settings tool goes away";
                if (pick(2)) b.begin_save(); else b.send(ConfigCommand::SUSPEND);
                b.run(100);
                if (pick(2)) meanwhile();
                b.run(6000);
                box_restarted();
                break;
            case 7:
                if (!kBox) break;
                history += " firmware stops";
                b.w.hang = true;
                b.run(1200);
                box_restarted();
                break;
            case 8:
                history += " computer stops listening:";
                b.w.polling = false;
                for (int n = pick(30); n > 0; n--) { flip_switch(pick(2)); b.run(35); }
                b.w.polling = true;
                break;
            case 9: {
                int m = pick(2);
                if (!b.plugged(m)) break;
                history += " mouse " + std::to_string(m) + " goes silent";
                b.w.devices[m].silent = true; b.run(100);
                for (int k = 0; k < 3; k++) model.release(2 + m * 3 + k);
                if (kBox) { model.let_go_of_everything(); model.met[m] = false; }
                b.w.devices[m].silent = false; b.run(300);
                break;
            }
        }
        b.run(35 + pick(20));
        auto fail = [&](const std::string& why) {
            throw Failed{why + ", seed " + std::to_string(seed) + ":" + history};
        };
        if (!kBox && fault) {
            untold = true;
            for (int m = 0; m < 2; m++) if (b.plugged(m)) { report(m, 1); b.run(20); untold = false; }
        }
        if (!fault && model.buttons() != was) untold = false;
        if (untold ? (b.w.buttons & ~model.buttons()) != 0 : b.w.buttons != model.buttons()) {
            fail("the computer has buttons " + std::to_string(b.w.buttons) + " and the rules say " + std::to_string(model.buttons()));
        }
        if (!fault && !was_untold && b.w.presses != presses + !!(model.buttons() & ~was)) {
            fail("the computer saw a press that nobody made");
        }
    }

    // Let go of everything. Only a drag that was asked for may be left.
    b.w.refuse = 0;
    for (int m = 0; m < 2; m++) {
        held[m] = 0;
        if (!b.plugged(m)) plug(m);
        report(m, 0); b.run(20);
    }
    b.w.closed = 0; b.run(50);
    b.move(0);
    model.release(0); model.release(1);
    REQUIRE(b.w.buttons == (model.drag ? kLeft : 0), "with everything let go the computer has buttons " + std::to_string(b.w.buttons) + ", seed " + std::to_string(seed) + ":" + history);
    if (b.w.buttons) b.tap(kDrag);
    b.must_still_work();
}

static bool try_check(const std::function<void(Bench&)>& check, std::string& why) {
    Bench bench;
    try {
        check(bench);
        REQUIRE(bench.w.undeclared == 0, "it sent " + std::to_string(bench.w.undeclared) + " reports that it had not announced");
        return true;
    } catch (Failed& f) {
        why = f.why;
        return false;
    }
}

// Without arguments, runs everything. With --list, names the checks. With a name, runs that one.
int main(int argc, char** argv) {
    std::string only = argc > 1 ? argv[1] : "";
    std::vector<Check> checks = all_checks();
    for (unsigned part = 0; (kBox || kGeneral) && part < kParts; part++) {
        checks.push_back({"any order of presses and faults, part " + std::to_string(part + 1), [part](Bench&) {
            for (unsigned seed = part * kRunsPerPart; seed < (part + 1) * kRunsPerPart; seed++) {
                Bench bench;
                presses_and_faults(bench, seed);
            }
        }});
    }

    int failed = 0;
    for (const Check& c : checks) {
        if ((c.where == Check::NotGeneral && kGeneral) || (c.where == Check::OnlyGeneral && !kGeneral) ||
            (c.where == Check::OnlyBox && !kBox) || (c.where == Check::NotBox && kBox)) continue;
        if (only == "--list") {
            puts(c.name.c_str());
            continue;
        }
        if (!only.empty() && only != c.name) continue;
        std::string why;
        bool ok = try_check(c.run, why);
        failed += !ok;
        printf("%s\t%s\t%s\n", ok ? "pass" : "FAIL", c.name.c_str(), why.c_str());
        fflush(stdout);
    }
    return failed ? 1 : 0;
}
