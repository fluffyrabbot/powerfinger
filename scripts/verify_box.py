#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Test the access box changes against the real HID Remapper source. Never flashes a board.

Needs a clone of HID Remapper at the pinned commit, with submodules:

    git clone https://github.com/jfedor2/hid-remapper ~/.powerfinger-sdk/hid-remapper
    cd ~/.powerfinger-sdk/hid-remapper
    git checkout ccc5e06ff14c9414b3eea2c32b799a0e25717dd3
    git submodule update --init

The tests run offline. The first --pico build may fetch picotool, a tool of the Pico SDK.
"""
from __future__ import annotations

import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BOX = ROOT / "firmware/box"
SOURCE = Path.home() / ".powerfinger-sdk/hid-remapper"
PINS = {
    ".": "ccc5e06ff14c9414b3eea2c32b799a0e25717dd3",
    "firmware/tinyusb": "0d34d3c",
    "firmware/pico-sdk": "079c6f3",
    "firmware/Pico-PIO-USB": "7969c6a",
}
FILES = ("main our_gpio remapper remapper_single crc descriptor_parser tinyusb_stuff our_descriptor globals config "
         "quirks interval_override out_report tick activity_led ps_auth").split()
# As in upstream's CMakeLists.txt for a Raspberry Pi Pico.
DEFINES = dict(PICO_COPY_TO_RAM=1, PICO_RP2350=0, PICO_FLASH_SIZE_BYTES=2 * 1024 * 1024, PERSISTED_CONFIG_SIZE=4096,
               PICO_DEFAULT_PIO_USB_DP_PIN=0, PICO_DEFAULT_PIO_USB_DP_PIN2=2, PICO_DEFAULT_UART_TX_PIN=16,
               PICO_DEFAULT_UART_RX_PIN=17, PICO_DEFAULT_LED_PIN=25,
               GPIO_VALID_PINS_BASE="0b00011100011111111111111111111111",
               CFG_TUSB_MCU="OPT_MCU_NONE", CFG_TUSB_OS="OPT_OS_NONE")
BUILDS = {"stock": [], "general": ["GENERAL"], "box": ["ACCESS_BOX", "WATCHDOG_MS=250"]}
# Stock firmware passes only these. Most are there so that the changes don't break what already works. If it passes
# another one, that check no longer shows the fault it was written for.
STOCK_PASSES = """
case 3: pull a switch's plug while it is pressed
case 9: box pulled out during a held drag
unplugged: a MIDI knob leaves the stick where it is
short dropouts are not a lost mouse, asked every 1 ms
short dropouts are not a lost mouse, asked every 2 ms
short dropouts are not a lost mouse, asked every 4 ms
short dropouts are not a lost mouse, asked every 8 ms
short dropouts are not a lost mouse, asked every 16 ms
short dropouts are not a lost mouse, asked every 32 ms
a BIOS can use the keyboard of device type 0
a BIOS can use the keyboard of device type 1
an empty answer is not a lost mouse
a computer that stops listening still gets the release
a button held as the computer falls asleep does not wake it
an absolute pointer stays where it is over sleep
an absolute pointer that was never used stays where it is too
a gamepad says where its sticks are, before and after sleep
a gamepad at rest says so when it is plugged in
a macro that wakes the computer goes on
an unplug is not a tap
a switch held while the box starts does nothing until let go
the computer's Caps Lock light is not a button
a sticky switch that isn't for the computer stays on over sleep
a macro ends although no computer is there
ordinary use: drag, double-click and fast taps
ordinary use: nothing resets the box
""".strip().splitlines()


def require(condition, message):
    if not condition:
        raise SystemExit(f"verify_box: {message}")


def run(cmd, **kwargs):
    done = subprocess.run([str(c) for c in cmd], text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **kwargs)
    require(done.returncode == 0, f"{' '.join(map(str, cmd[:4]))} failed\n{done.stdout[-6000:]}")
    return done.stdout


def preflight(source):
    require(source.is_dir(), f"no HID Remapper source at {source}. See the top of this file, or use --source")
    for folder, revision in PINS.items():
        path = source / folder
        require((path / ".git").exists(), f"{path} is missing. Run git submodule update --init")
        head = run(["git", "-C", path, "rev-parse", "HEAD"]).strip()
        dirty = run(["git", "-C", path, "status", "--porcelain", "--ignore-submodules=untracked"]).strip()
        require(head.startswith(revision) and not dirty, f"expected clean {path} at {revision}")


def unpack(source, folder, patches):
    """A copy of the source with the patches applied. The clone itself is never changed."""
    folder.mkdir()
    archive = subprocess.run(["git", "-C", str(source), "archive", "HEAD", "firmware", "config-tool-web"], check=True, stdout=subprocess.PIPE).stdout
    subprocess.run(["tar", "-x", "-C", str(folder)], input=archive, check=True)
    for module in list(PINS)[1:]:
        (folder / module).rmdir()
        (folder / module).symlink_to(source / module)
    for patch in patches:
        run(["git", "apply", "--whitespace=error-all", patch], cwd=folder, env={**os.environ, "GIT_CEILING_DIRECTORIES": str(folder.parent)})


def write_settings(folder):
    """Turn release-test.json into the bytes the settings tool sends."""
    settings = json.loads((BOX / "release-test.json").read_text())
    require(settings["version"] == 18 and not any(settings["macros"]) and not any(settings["expressions"]) and
            not settings["quirks"], "release-test.json has something the test does not send")

    def mask(layers):
        return sum(1 << layer for layer in layers)
    flags = (settings["ignore_auth_dev_inputs"] << 4 | bool(settings["gpio_output_mode"]) << 5 |
             settings["normalize_gamepad_inputs"] << 6)
    (folder / "settings.inc").write_text(", ".join(str(int(value)) for value in (
        flags, mask(settings["unmapped_passthrough_layers"]), settings["partial_scroll_timeout"],
        settings["interval_override"], settings["tap_hold_threshold"], settings["gpio_debounce_time_ms"],
        settings["our_descriptor_number"], settings["macro_entry_duration"] - 1)) + "\n")
    (folder / "mappings.inc").write_text("".join(
        "{%s, %s, %d, %d, %d, %d},\n" % (m["target_usage"], m["source_usage"], m["scaling"], mask(m["layers"]),
                                       m["sticky"] | m["tap"] << 1 | m["hold"] << 2,
                                       m["target_port"] << 4 | m["source_port"])
        for m in settings["mappings"]))


def compile_test(tree, folder, defines, pool, sanitize):
    folder.mkdir()
    write_settings(folder)
    firmware, test = tree / "firmware", BOX / "test"
    flags = ["-std=gnu++17", "-g", "-O1", "-w", "-fno-strict-aliasing", "-pthread",
             *(f"-D{key}={value}" for key, value in DEFINES.items()), *(f"-D{define}" for define in defines),
             *(f"-I{path}" for path in (test / "fake", test, folder, firmware / "src",
                                        firmware / "src/tusb_config_both", firmware / "tinyusb/src"))]
    if sanitize:
        flags += ["-fsanitize=address,undefined", "-fno-sanitize=shift,alignment", "-fno-sanitize-recover=all"]
    sources = [firmware / "src" / f"{name}.cc" for name in FILES] + [test / "fakes.cc", test / "release_test.cc"]
    jobs = [pool.submit(run, ["g++", *flags, *(["-Dmain=firmware_main"] if source.name == "main.cc" else []),
                              "-c", source, "-o", folder / f"{source.stem}.o"]) for source in sources]
    return lambda: ([job.result() for job in jobs],
                    run(["g++", *flags, *sorted(folder.glob("*.o")), "-o", folder / "release_test"]))


def start_checks(folder, pool):
    """Each check is a process of its own, so they can all run at the same time."""
    program = str(folder / "release_test")

    def one(name):
        done = subprocess.run([program, name], text=True, capture_output=True, timeout=300)
        rows = [line.split("\t") for line in done.stdout.splitlines()]
        return rows[0] if len(rows) == 1 else ["FAIL", name, f"did not finish: {done.stderr[-2000:]}"]
    return [pool.submit(one, name) for name in run([program, "--list"]).splitlines()]


def show(name, results):
    print(f"\n{name}: {sum(r[0] == 'pass' for r in results)} of {len(results)} pass")
    for result, check, why in results:
        if result != "pass":
            print(f"  fails  {check}\n         {why}")


def build_pico(tree, folder, box):
    require(shutil.which("arm-none-eabi-g++"), "--pico needs arm-none-eabi-g++")
    build = folder / "pico"
    run(["cmake", "-S", tree / "firmware", "-B", build, "-DPICO_BOARD=pico", f"-DACCESS_BOX={'ON' if box else 'OFF'}"],
        env={**os.environ, "PICO_BOARD": "pico"})
    run(["make", "-C", build, f"-j{os.cpu_count()}", "remapper"])
    # The tests set these themselves, so make sure that the image has the same ones.
    flags = (build / "CMakeFiles/remapper.dir/flags.make").read_text().split()
    defined = dict(flag[2:].partition("=")[::2] for flag in flags if flag.startswith("-D"))
    expected = {key: str(value) for key, value in DEFINES.items() if key in defined and not key.startswith("CFG_TUSB")}
    expected["WATCHDOG_MS"] = "250" if box else "0"
    for key, value in expected.items():
        require(defined.get(key) == value, f"the image has {key}={defined.get(key)}, the test {value}")
    require(("ACCESS_BOX" in defined) == box, "ACCESS_BOX is not what it should be in the image")
    return build / "remapper.uf2"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--source", type=Path, default=SOURCE, help=f"HID Remapper clone (default {SOURCE})")
    parser.add_argument("--sanitize", action="store_true", help="also look for memory errors while testing (slower)")
    parser.add_argument("--pico", type=Path, metavar="FOLDER", help="also build the firmware for a Pico into FOLDER")
    args = parser.parse_args()
    source = args.source.resolve()
    preflight(source)
    patches = sorted((BOX / "patches").glob("0*.patch"))
    require(patches, "no patches")

    with tempfile.TemporaryDirectory(prefix="pf-box-") as temporary, ThreadPoolExecutor(os.cpu_count()) as pool:
        work = Path(temporary)
        unpack(source, work / "stock-source", [])
        unpack(source, work / "changed-source", patches)
        finish = {name: compile_test(work / ("stock-source" if name == "stock" else "changed-source"),
                                     work / name, defines, pool, args.sanitize) for name, defines in BUILDS.items()}
        for link in finish.values():
            link()
        running = {name: start_checks(work / name, pool) for name in BUILDS}

        ok = True
        for name, jobs in running.items():
            checks = [job.result() for job in jobs]
            require(checks, f"the {name} test has no checks")
            show(name, checks)
            failed = {check for result, check, _ in checks if result != "pass"}
            if name == "stock":
                passed = {check for _, check, _ in checks} - failed
                if passed != set(STOCK_PASSES):
                    ok = False
                    print(f"  should fail but passed: {sorted(passed - set(STOCK_PASSES))}")
                    print(f"  should pass but failed: {sorted(set(STOCK_PASSES) - passed)}")
            else:
                ok &= not failed

        if args.pico and ok:
            args.pico.mkdir(parents=True, exist_ok=True)
            bench = work / "bench-source"
            bench_patches = sorted((BOX / "patches").glob("bench-*.patch"))
            require(bench_patches, "no bench patch")
            unpack(source, bench, [*patches, *bench_patches])
            images = {"access-box.uf2": (work / "changed-source", True),
                      "general.uf2": (work / "changed-source", False),
                      "bench-only.uf2": (bench, True)}
            print()
            for name, (tree, box) in images.items():
                folder = work / f"build-{name}"
                folder.mkdir()
                image = args.pico / name
                shutil.copyfile(build_pico(tree, folder, box), image)
                print(f"built {image}  sha256 {hashlib.sha256(image.read_bytes()).hexdigest()}")
            print("None of these has been run on a board.")

    print("\nPASS: every button is let go of in the changed firmware. The stock failures are the reason for the changes."
          if ok else "\nFAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
