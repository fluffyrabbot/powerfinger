#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build and check the three C2 devices with an offline Zephyr workspace. Never flashes."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

if __package__:
    from .check_compact import FORMS, ROOT, require
else:
    from check_compact import FORMS, ROOT, require

APP = ROOT / "firmware/compact"
WORKSPACE = Path.home() / ".powerfinger-sdk/zephyr-4.4.3"
PINS = {
    "zephyr": "ccb1311ba005f33b66cba15da2a20c74a33feb07",
    "modules/hal/cmsis": "512cc7e895e8491696b61f7ba8066b4a182569b8",
    "modules/hal/cmsis_6": "30a859f44ef8ab4dc8f84b03ed586fd16ccf9d74",
    "modules/hal/nordic": "44fd3d44b15cb75f80a25b4679f91d2787e28664",
    "modules/crypto/mbedtls": "098e120afb51877ed814bdc04443890ae12e0642",
    "modules/crypto/tf-psa-crypto": "fa92349590a54959ee2efc21b668e5afdb144726",
}
SDK = "1.0.1"
CHIPS = {"nrf52832": (512, 64), "nrf52810": (192, 24)}
MODES = ("locked", "capture", "pointer")


def read(cmd, cwd):
    return subprocess.check_output(cmd, cwd=cwd, text=True, timeout=60).strip()


def preflight(workspace, sdk):
    for relative, revision in PINS.items():
        folder = workspace / relative
        require(read(["git", "rev-parse", "HEAD"], folder) == revision and
                not read(["git", "status", "--porcelain"], folder),
                f"expected clean {folder} at {revision}")
    require((sdk / "sdk_version").read_text().strip() == SDK, f"use Zephyr SDK {SDK}")
    west = workspace / ".venv/bin/west"
    require(read([west, "--version"], workspace) == "West version: v1.5.0", "use west 1.5.0")
    return west


def verify_config(values, form, chip, mode):
    flash, ram = CHIPS[chip]
    expected = dict(BOARD='"pf_c2"', SOC=f'"{chip}"', FLASH_SIZE=str(flash), SRAM_SIZE=str(ram),
                    BT_DEVICE_NAME=f'"Power{form.title()} C2"', BT_MAX_CONN="1",
                    I2C_NRFX_TRANSFER_TIMEOUT="6", BT_PERIPHERAL_PREF_MIN_INT="6",
                    BT_PERIPHERAL_PREF_MAX_INT="12", BT_SMP_MIN_ENC_KEY_SIZE="16")
    for symbol in ("WATCHDOG", "HW_STACK_PROTECTION", "INIT_STACKS", "THREAD_STACK_INFO",
                   "I2C_NRFX_TWIM", "BT_LL_SW_SPLIT", "BT_SMP", "BT_SMP_SC_PAIR_ONLY",
                   "BT_GATT_ENFORCE_SUBSCRIPTION", "CLOCK_CONTROL_NRF_K32SRC_RC",
                   "CLOCK_CONTROL_NRF_K32SRC_500PPM"):
        expected[symbol] = "y"
    for symbol in ("BT_BONDABLE", "BT_SETTINGS", "SERIAL", "CONSOLE", "USB_DEVICE_STACK"):
        expected[symbol] = "n"
    expected["PF_HEAD_TEST"] = "n" if mode == "locked" else "y"
    expected["PF_POINTER_TEST"] = "y" if mode == "pointer" else "n"
    for name, value in expected.items():
        require(values.get("CONFIG_"+name, "n") == value, f"{name} expected {value}")


def verify_image(build, sdk, form, chip, mode):
    zephyr = build / "zephyr"
    config = (zephyr / ".config").read_text()
    verify_config(dict(re.findall(r"^(CONFIG_\w+)=(.+)$", config, re.M)), form, chip, mode)
    nm = sdk / "gnu/arm-zephyr-eabi/bin/arm-zephyr-eabi-nm"
    symbols = read([nm, "--defined-only", zephyr / "zephyr.elf"], build)
    addresses = dict((name, int(address, 16)) for address, name in
                     re.findall(r"^([0-9a-f]+) \w (\w+)$", symbols, re.M))
    for name in ("main", "pf_tick", "diagnostics"):
        require(name in addresses, f"missing {name}")
    for name in ("pf_pat_identify", "pf_pat_sample"):
        require((name in addresses) == (mode != "locked"), f"sensor linkage mismatch for {mode}")
    for name in ("mouse", "pf_decode", "write_profile"):
        require((name in addresses) == (mode == "pointer"), f"HID linkage mismatch for {mode}")
    image = (zephyr / "zephyr.bin").read_bytes()
    flash, ram = CHIPS[chip]
    used_ram = addresses["_image_ram_size"]
    require(0 < used_ram <= ram * 1024 and 0 < len(image) <= flash * 1024, "memory overflow")
    return dict(form=form, chip=chip, mode=mode, flash_bytes=len(image), ram_bytes=used_ram,
                flash_limit=flash*1024, ram_limit=ram*1024, sha256=hashlib.sha256(image).hexdigest())


def build_one(workspace, sdk, west, out, form, chip, mode):
    label = f"{chip}-{form}-{mode}"
    log = out / (label + ".log")
    build = out / label
    env = dict(os.environ, ZEPHYR_BASE=str(workspace / "zephyr"), ZEPHYR_SDK_INSTALL_DIR=str(sdk),
               ZEPHYR_TOOLCHAIN_VARIANT="zephyr", VIRTUAL_ENV=str(workspace / ".venv"),
               PATH=str(west.parent) + os.pathsep + os.environ["PATH"])
    command = [west, "build", "--no-sysbuild", "-d", build, "-b", f"pf_c2/{chip}", APP,
               "--", f"-DPF_FORM={form}", "-DEXTRA_CONF_FILE="+("" if mode == "locked" else mode+".conf")]
    with log.open("w") as stream:
        result = subprocess.run(command, cwd=workspace, env=env, stdout=stream,
                                stderr=subprocess.STDOUT, timeout=900)
    require(result.returncode == 0, f"build failed, see {log}")
    require(not re.search(r"(?im)^warning:", log.read_text()), f"configuration warning in {log}")
    row = verify_image(build, sdk, form, chip, mode)
    print(f"{label}  {row['flash_bytes']} B flash  {row['ram_bytes']} B RAM", flush=True)
    return row


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--workspace", type=Path, default=WORKSPACE)
    p.add_argument("--sdk", type=Path)
    p.add_argument("--output", type=Path, default=ROOT / "build-verification/compact")
    p.add_argument("--all", action="store_true", help="also compile capture and calibrated pointer tests")
    p.add_argument("--also-small", action="store_true", help="also compile the nRF52810 memory study")
    args = p.parse_args()
    workspace = args.workspace.resolve()
    sdk = (args.sdk or workspace / ("zephyr-sdk-"+SDK)).resolve()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    report = {"result": "fail", "release": "HOLD", "sdk": SDK, "modules": PINS, "images": []}
    try:
        west = preflight(workspace, sdk)
        for chip in CHIPS if args.also_small else ("nrf52832",):
            for mode in MODES if args.all else ("locked",):
                for form in FORMS:
                    report["images"].append(build_one(workspace, sdk, west, out, form, chip, mode))
        report["result"] = "pass"
        print("Build and linkage checks passed. No board I/O or release authorization.")
        return 0
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as exc:
        report["error"] = str(exc)
        print(f"HOLD. {exc}", file=sys.stderr)
        return 1
    finally:
        with tempfile.NamedTemporaryFile(mode="w", dir=out, delete=False) as tmp:
            json.dump(report, tmp, indent=2)
            tmp.write("\n")
        Path(tmp.name).replace(out / "builds.json")


if __name__ == "__main__":
    sys.exit(main())
