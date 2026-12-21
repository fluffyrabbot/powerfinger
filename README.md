# PowerFinger

A small Bluetooth pointer for people who find a conventional mouse hard to
hold or move. Choose what moves with you. Slide a fingertip ring, the tip of
a pen or a small disc across a surface. Lift to reposition. Press a separate
switch to click or hold it to drag.

**C2 is a design for review. Hold fabrication, purchases, power and wear.**
These are the intended gestures. We have not observed them on working
hardware. The device reports relative movement. It does not require a
digitizer tablet, assign absolute screen positions or track in the air.

| What moves | Where it senses | Prototype fitted materials, USD | Ceiling |
| --- | --- | ---: | ---: |
| [PowerFinger](hardware/compact/ring/ring.kicad_pro) · open band, 30° reference | 9 mm board beneath the fingertip. Radio and removable pack above the finger | 14.32 | 15 |
| [PowerPen](hardware/compact/pen/pen.kicad_pro) · 50° reference | The same small optical circuit in the pen point. Choose grip and nose angle independently | 15.71 | 25 |
| [PowerPuck](hardware/compact/puck/puck.kicad_pro) · flat | One board inside the sliding 28 mm disc | 13.86 | 25 |

These are single-unit **estimates**, including allowances. Minimum purchases
make a difference. For example, the ring's modeled material outlay is
$23.35 before labor, tools, delivery and tax. See [price evidence and limits](hardware/compact/SOURCING.md).
There is no onboard charger. A future qualified pack must be removed for
supervised charging in matched equipment. No cell has been qualified.

## Start here

- [Inspect the compact designs](hardware/compact/README.md). The boards share a
  circuit, sensor and offline firmware. Each product carries its own hardware.
  Read the [power and signal definitions](hardware/compact/ELECTRICAL.md),
  [mechanical drawings and service sequence](hardware/compact/MECHANICAL.md)
  and [checks before any build](hardware/compact/BRINGUP.md).
- [Generate the offline design review](hardware/compact/README.md#offline-review)
  for rotatable models, paper outlines, cost comparisons, circuit tracing and blank test records.
- [Try the offline tasks](companion/web/comparison/index.html) with an existing
  pointer. Use **Practice only**. The [P1 comparison fixture](hardware/shared/P1/README.md)
  isolates a change of grip or switch location. P1 stays on the bench.
  Its [paper fit sheet](companion/web/comparison/fit.html), mounts and prices
  belong to that comparison. [Print the compact forms separately](hardware/compact/README.md#paper-fit).
- [Review the firmware](firmware/compact/README.md). Each C2 device has a direct
  BLE path. The default image keeps the optical rail and HID output disabled.
  Capture and calibrated pointer images are guarded bench experiments.
  There is no account, cloud, external base or hub requirement.

## Verify locally

```sh
scripts/verify-firmware-local.sh --fast
python3 scripts/compact_cost.py
python3 scripts/compact_limits.py
```

With [KiCad and the pinned ESP-IDF setup](docs/FIRMWARE-VERIFY-LOCAL.md),
`scripts/verify-firmware-local.sh --all` checks the ten KiCad projects,
host software, comparison tasks and ESP profiles. It also tests the portable
C2 motion code. Build the C2 radio images separately using
`python3 scripts/verify_compact.py --all` and the
[pinned Zephyr setup](firmware/compact/README.md#local-builds).
The verifiers do not flash hardware.

The ESP32-C3 [R30](hardware/ring/R30-OLED-NONE-NONE/MANIFEST.md), ESP P1
instruments and [USB hub](hardware/shared/USB-HUB/MANIFEST.md) remain separate
research hardware. Do not interchange their images, wiring, packs or serial
contracts with C2. The [Web Serial companion](companion/README.md) configures
that hub. Pairing multiple working controls, scrolling, runtime and performance
remain [questions to test](docs/ACTIVE-LANE-CHECKLIST.md).

## Licenses

- Hardware designs, including schematics, boards, mechanical sources, BOMs
  and hardware assembly instructions, use [CERN-OHL-S 2.0](LICENSE-HARDWARE).
- Firmware and software use [MIT](LICENSE-SOFTWARE).
- General documentation uses [CC BY-SA 4.0](LICENSE-DOCS). See individual
  file headers for specific terms.

The maintainers use PowerFinger descriptively and assert no trademark.
See the [naming guide](docs/NAMING-AND-COMPATIBILITY.md) and
[publication strategy](docs/IP-STRATEGY.md).
