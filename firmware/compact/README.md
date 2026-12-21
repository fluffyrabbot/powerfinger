<!-- SPDX-License-Identifier: MIT -->
# C2 firmware · isolated bench work

**No flashing, power or person testing is cleared.** This target is for the
[standalone C2 boards](../../hardware/compact/README.md). It does not run on
the P1 fixture or ESP development boards. Inspect the [preconditions](../../hardware/compact/BRINGUP.md)
first. Each form has one imager, one primary contact and one independent
surface-presence contact. The radio connects directly to a single test host.

## Local builds

The portable C core runs with the existing host suite. The Zephyr builds use
a separate workspace. Initial retrieval requires access to the open-source
dependencies. Operation and subsequent builds can be offline.

```sh
scripts/verify-firmware-local.sh --fast
python3 scripts/verify_compact.py
python3 scripts/verify_compact.py --all
python3 scripts/verify_compact.py --all --also-small
```

Prepare the workspace once, outside this repository. Use Git, Python 3.12,
CMake, Ninja and the native prerequisites for [Zephyr 4.4.3](https://github.com/zephyrproject-rtos/zephyr/releases/tag/v4.4.3).
For example, in an empty workspace on a Unix host with Python 3.12 installed,

```sh
mkdir -p "$HOME/.powerfinger-sdk/zephyr-4.4.3"
cd "$HOME/.powerfinger-sdk/zephyr-4.4.3"
git clone --branch v4.4.3 --depth 1 https://github.com/zephyrproject-rtos/zephyr.git zephyr
python3.12 -m venv .venv
.venv/bin/python -m pip install -r zephyr/scripts/requirements-base.txt west==1.5.0
.venv/bin/west init -l zephyr
.venv/bin/west update --narrow -o=--depth=1 cmsis cmsis_6 hal_nordic mbedtls tf-psa-crypto
```

Install the official [Zephyr SDK 1.0.1](https://github.com/zephyrproject-rtos/sdk-ng/releases/tag/v1.0.1)
for the host, including the GNU `arm-zephyr-eabi` toolchain, under
`zephyr-sdk-1.0.1` in that workspace. Check the release checksums. The
minimal archive and its `setup.sh -t arm-zephyr-eabi` option are sufficient
for this compiler selection. Return to the PowerFinger repository.
Override locations with `--workspace` and `--sdk` if needed.

[The verifier](../../scripts/verify_compact.py) checks clean, pinned revisions
of Zephyr and six modules, West and SDK versions, compiles each profile in a
distinct directory, reads its final configuration, checks the linked symbols
and records sizes and binary hashes in `build-verification/compact/builds.json`.
No flash command is issued. Check the form, mode and chip in the report.
The default builds **only locked** images. The full primary matrix is three
forms × three modes on nRF52832. An optional nRF52810 build is a memory study.
It uses fewer buffers, with only 168 bytes of unallocated static RAM in the
pointer image in the reviewed build. It needs measured stack watermarks,
connection stress and supplier confirmation. Keep it out of the costed design.

## What each image can do

| Mode | Sensor supply | Radio and output |
| --- | --- | --- |
| locked | Cannot request ON. The optical reader is absent from the linked image | Encrypted diagnostic reads of raw contacts. No mouse service |
| capture | After encryption, both contacts released together and stable seat | Diagnostic reads only. No HID output. Use an enclosed bench with a separate source disconnect |
| pointer | Additionally requires HID notifications enabled and an explicit valid profile for each session | Relative HID reports to a disposable test context. No permanent tuning or unattended input |

[Kconfig](Kconfig) defaults both experimental options off. [main.c](src/main.c)
checks the resolved pin mapping. The seat ISR requests the rail off on either
edge. Only the acquisition owner may request it on. A connection, encryption,
subscription, suspend or profile change invalidates prior state. A 2 s
watchdog, a 6 ms I²C transfer timeout and a 500 ms notification stall
check limit failure exposure. The session uses LE Secure Connections, a
single transient encrypted peer, no saved bonds and **no authenticated user
identity**. Restrict physical and radio access on the bench. There is no
consumer onboarding or proof of OS interoperability. The default does not
require UART, USB, host software or a network account to stay locked.

[The state machine](src/input.c) requires both contacts open for 12 ms,
stable seating for 6 ms and a separate 16 ms minimum off interval. After
requesting power it allows 25 ms for startup, checks ID and orientation and
discards the initial frame. It samples a low MOTION pin with an interrupt
and an 8 ms active fallback. Identity is rechecked at 100 ms intervals even
if motion goes quiet. These are trial values. Confirm supply edges, timing,
IRQ behavior and sensor configuration on the bench. The preferred connection
interval is 7.5–15 ms. Protocol settings do not prove end-to-end latency.
Measure first motion after contact separately from sustained active latency.

A lift clears all pending motion and fractional offsets. A primary press
can be held over a lift for repositioning. The **30 s bench limits** apply
separately to the powered stroke and the debounced key hold. A stuck key
cannot extend the hold by lifting or briefly bouncing. A fault drops
the rail and requests neutral. Both contacts must open to recover. The
guard can interrupt a drag. Do not use this for daily input.

While the radio is busy, retain at most two debounced transitions in order.
This preserves a short press and release. Discard ambiguous motion across
the two edges. A third pending edge or a local backlog reaching 120 ms
forces a neutral reset. The radio worker also rejects stale submissions.
An already accepted packet cannot be recalled. A lost link cannot guarantee
delivery of a release. Test host cleanup, actual latency, backpressure,
suspend/resume, restart and stuck contacts independently.

[pat.c](src/pat.c) performs register reads only. It expects 31 91 hex at
00–01, 04 at 19, motion bit 7 at 02 and signed 12-bit counts assembled
from 03, 04 and 12. The [public register table](https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PAT9125EL-TKITPAT9125EL-TKMT.pdf?ext=.pdf)
and [independent implementation precedent](https://github.com/prusa3d/Prusa-Firmware/blob/MK3/Firmware/pat9125.cpp)
inform the interpretation. The manufacturer still needs to confirm startup,
latching, read order and sufficiency of reset defaults. No undocumented bank,
laser drive or surface-tuning sequence is assumed.

## Diagnostics

[link.c](src/link.c) exposes service `50463200-6d33-478a-8143-775740ed6192`.
Change the first group to `50463201` for a read-only 20-byte snapshot and
`50463202` for the pointer-only write with response. Values are little-endian.
The first read after a session change can fail until the new snapshot
is available. Do not reuse data from an earlier connection or tuning.
The diagnostic layout is `<BBBBIiiHBB` in Python struct notation.

| Bytes | Meaning |
| --- | --- |
| 0 | Version 1 |
| 1 | Mode 0 locked, 1 capture, 2 pointer |
| 2 | Phase 0 locked, 1 release, 2 ready, 3 warming, 4 tracking, 5 fault |
| 3 | Bits 0–5 are seated, raw primary, debounced primary, acquisition permitted, HID subscribed and primary sampled during this closure |
| 4–7 | Stroke counter incremented per power request, local to a boot |
| 8–15 | Signed raw X and Y sums for the stroke, before output mapping |
| 16–17 | Complete motion frames this stroke |
| 18–19 | Session faults and stroke samples suppressed or clipped in pointer mode, saturating at 255 |

The optional pointer uses the [shared four-byte HID map](../shared/hid_mouse.h).
Only primary, signed relative X and Y are generated. Wheel and other
buttons stay zero. An encrypted one-byte zero command disables tuning.
A new stream starts with neutral. Only one notification can be outstanding.
Check real host subscription and pairing behavior before judging usability.

## Calibration

Use [compact_calibrate.py](../../scripts/compact_calibrate.py) offline. The
tool does not connect, arm or write. Do not reuse a mapping across surfaces,
orientations, boards, users or boot sessions. Only a controlled, approved
bench should generate physical samples.

1. Start a blank sheet for one device, surface, orientation, measured height
   and uninterrupted capture session. Keep the setup and raw recordings
   with it. An observed reconnect, reset or power loss invalidates the sheet.
2. Use a guided straight stage. Right and down are positive screen axes.
   For each row start a new closure, wait for phase 4 and complete the
   startup drain. Read before and after the stroke while seated, primary
   untouched. Enter the exact 20-byte readings as hex and the positive
   measured distance. Keep the stationary row at zero travel. Log failed
   surfaces and dropouts separately. Never replace missing movement with
   synthetic counts.
3. A and B estimate two response columns from both directions. The tool
   inverts that matrix for a consistent diagonal grip, scales each axis to
   the chosen output counts per inch and checks a held-out run. The 10%
   maximum vector endpoint error is a guided bench screen. It cannot measure
   path shape, jitter in the middle, latency or a person's ability.
4. Enter output gains, key quiet interval and measured per-axis slack
   explicitly. Slack follows signed excursion, preserving a series of tiny
   movements. Too much makes reversals harder. Prefer zero when rest is
   already stable. A nonzero quiet interval rejects motion near key edges
   and can suppress a deliberate drag. Record both effects.

```sh
python3 scripts/compact_calibrate.py --templates build-kicad/c2-measure
python3 scripts/compact_calibrate.py --decode "$STATUS_HEX"
python3 scripts/compact_calibrate.py --fit "$COMPLETE_CSV" --cpi "$X_CPI" "$Y_CPI" --quiet-ms "$QUIET" --slack "$X_SLACK" "$Y_SLACK"
```

The 12-byte candidate is `<BBBBhhhh`. It contains version 1, a quiet
interval of 0–150 ms, X/Y slack of 0–32 raw counts, then four signed Q8.8
coefficients in row order XX, XY, YX, YY. Each output row magnitude must
be 1/16–16 and the angle between rows must lie within 60–120°. The firmware
checks those bounds, not the provenance of a write. Independently verify
axes, speed, switch rejection and stopping behavior on a guarded host.
There is no automatic profile transfer or release approval.
