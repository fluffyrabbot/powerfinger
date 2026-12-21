# Local Verification

PowerFinger verification runs locally. SDK installation and initial dependency
retrieval require network access; device operation remains fully offline. The
public entrypoint is `scripts/verify-firmware-local.sh`; it delegates to the
standard-library orchestrator in `scripts/verify_firmware_local.py`. Every
run writes a JSON report and per-stage log files under an ignored build directory.
Commands and tests have timeouts; output is streamed to disk rather than
accumulated in the agent's context.

## Compact devices

The verifier includes C2 host logic, quote and calibration regressions,
and the four KiCad projects. To compile C2 Bluetooth firmware use the
[Zephyr build verifier](../firmware/compact/README.md#local-builds). Run
[mechanical, native and optional CAM checks](../hardware/compact/README.md#verification)
separately. ESP profiles called pen, puck or ring do not run on C2.

## Default

```bash
scripts/verify-firmware-local.sh
```

The default selection is verifier regression tests, host CTests, Ruby contract
checks, Python operator and P1 self-tests, the companion protocol and comparison
tests, a separate ASan+UBSan host CTest build, R30, `ring-p1`, `hub`,
and strict KiCad 10 ERC/DRC for all ten boards. Failures are collected across
independent stages; missing prerequisites fail explicitly and dependent checks
are recorded as skipped. Such a run cannot pass.

The report records source revision/dirty state, declared and observed tool
versions, selections, statuses, reasons, and artifact paths. A dirty source
tree is recorded for review and does not by itself turn green checks red.
Each invocation replaces any previous report with a `running` result before
checking anything, then atomically writes the final result. Interrupted or
unfinished runs must not be treated as passes.

## Modes

```bash
scripts/verify-firmware-local.sh --fast
scripts/verify-firmware-local.sh --firmware-only ring-p1 pen puck
scripts/verify-firmware-local.sh --firmware-only light-bench pen-axis pen-bench
scripts/verify-firmware-local.sh --all
scripts/verify-firmware-local.sh --doctor
scripts/verify-firmware-local.sh --hardware-only
scripts/verify-firmware-local.sh --hardware-report-only
```

`--fast` (also the compatibility alias `--host-tests-only`) runs verifier tests,
host, contracts, operator, and companion checks only. `--firmware-only` excludes all
host and hardware checks. `--all` adds generic ring, pen, puck and three P1
UART-only measurement profiles. `ring` selects the earlier R30 electrical map.
For P1 builds the verifier also checks the linked ELF with the SDK's `nm`.
It requires the sensor, switch and supply entry points, checks for the pen's
I²C transport and rejects BLE, HID or NVS initialization symbols in capture
images. This catches a wrong runtime at link time. Radio silence still needs a bench check.
Use `ring-generic` explicitly for simulated input. See [P1 profile selection](../hardware/shared/P1/BRINGUP.md).
`--doctor` performs prerequisite and pinned-SDK checks without builds.
`--hardware-only` requires KiCad and passes only when all packets have valid
zero-finding JSON reports and `scripts/check_p1.py` succeeds on native exports.
`--hardware-report-only` records findings for
inspection but always returns nonzero and never reports `pass`; it is not
verification. `--with-kicad` and `--kicad-strict` are retained aliases for
adding strict hardware checks, and `--kicad-only` aliases `--hardware-only`.
Contradictory modes are rejected.

Use `--report PATH` to choose the JSON report location. Use
`POWERFINGER_IDF_BUILD_ROOT` to relocate ESP-IDF build outputs; SDKCONFIG files
remain inside the selected private `build-idf/<sdk-commit>/verify/<profile>/` directory and are resolved
from committed defaults, so an ignored `firmware/<project>/sdkconfig` cannot
silently select a previous session's configuration.

## SDK build candidate

`toolchains/esp-idf-local.json` is authoritative: ESP-IDF `v6.1`, commit
`fff9895c82d744c7237be8847347bdd1b07c6643`, with `esp32c3` and `esp32s3`
targets. The verifier and setup script consume that same manifest. The committed
hub `dependencies.lock` records the resolved component versions; its hash is
checked against the manifest before and after firmware builds. Update the lock
and manifest together only when deliberately changing dependencies.

ESP-IDF 6.1 is a build candidate with [hardware qualification pending](ESP-IDF-6.1-QUALIFICATION.md).
Build success does not establish physical BLE, USB, power, or wake behavior.

Setup never updates an existing installation automatically; it validates HEAD, tracked or
untracked modifications, and submodule state before export or build.

```bash
scripts/setup-esp-idf-local.sh
scripts/setup-esp-idf-local.sh --check
eval "$(scripts/setup-esp-idf-local.sh --export)"
```

A fresh checkout may use the setup script, then the verifier. If the SDK is
absent, host-only and fast checks remain usable while required firmware stages
fail explicitly.

## KiCad and host prerequisites

The strict hardware path requires `kicad-cli` 10.x (P1 tested with 10.0.8)
and uses `--severity-all --format json --exit-code-violations`; it does not parse English
console summaries or modify source boards. Reports must exist and contain the
required ERC `sheets[*].violations` or DRC `violations`, `unconnected_items`,
and `schematic_parity` arrays. Host prerequisites are CMake 3.16 or newer,
a C11 compiler with ASan/UBSan support (Clang or GCC), Ruby with YAML and CSV,
Python 3.10 or newer, Node.js 18 or newer, Git, and Bash. Exact host patch
versions are not pinned. OpenSCAD is recorded when available for CAD provenance;
these checks do not render mechanical models. Run `python3 scripts/p1_review.py`
with OpenSCAD for the additional [review package](../hardware/shared/P1/README.md).
KiCad XML netlists and IPC-2581 geometry check C2 and P1 pin order, assembly datums,
critical land patterns and paste apertures. The older R30 and hub have selected
land and via checks. No export establishes vendor fit, yield or safe operation.

## Profile and all-target builds

The active optical profile is selected automatically. To request the profile
explicitly with a ring build:

```bash
scripts/verify-firmware-local.sh --firmware-only --ring-profile r30-oled-none-none ring
```

No flashing, hardware-in-the-loop, SDK migration, or CAD mutation is part of
this verifier. Those activities require separate review and evidence.
