# PowerFinger

PowerFinger is an open hardware project for people who find a conventional
mouse difficult to grip or move. The first design uses a fingertip ring to
point, click and drag. A second ring can control scrolling through a USB hub.
The goal is everyday computer use with limited wrist movement and no host
remapping software. That goal still needs user testing.

**Pre-prototype.** The [R30 optical ring](hardware/ring/R30-OLED-NONE-NONE/MANIFEST.md)
and [USB hub](hardware/shared/USB-HUB/MANIFEST.md) have routed boards, editable
enclosures and firmware. The R30 is an off-body engineering fixture. Its optics,
wake behavior, click force, fit and battery safety require physical evidence.
Use the [first-test equipment guide](docs/FIRST-TEST-SHOPPING-LIST.md) and
[bench comparison](docs/BENCH-INPUT-COMPARISON.md) before ordering boards.

## How input reaches the computer

1. The ESP32-C3 ring reads relative motion from a PAW3204 optical sensor and an
   active-low snap dome. During sensor recovery the dome can still send clicks.
   The ring presents a Bluetooth Low Energy HID mouse.
2. The ESP32-S3 hub assigns each connected ring a cursor, scroll or modifier
   role and combines their input into one USB mouse. The host uses standard HID.
3. The optional [companion](companion/README.md) uses the hub's USB serial
   interface to change roles, pointer speed and click filtering, or read battery
   and sensor diagnostics. Input works independently of the browser. Operation
   requires no account, network service or cloud API.

**Check wiring before flashing.** The current R30 uses GPIO5 for dome wake,
GPIO6 for sensor data and GPIO4 for the clock. The old GPIO8 dome wiring is
incompatible. Compare the [module pads](hardware/ring/R30-OLED-NONE-NONE/kicad/INTERFACE-CONTRACT.md)
with the [firmware profile](docs/R30-OLED-FIRMWARE-CONFIG.md). The generic
ring profile generates simulated motion.

## Verify locally

Start with a C compiler, CMake, Python, Ruby and Node.js. The fast checks
exercise the host firmware, board contracts, operator tools and companion.

```sh
scripts/verify-firmware-local.sh --fast
```

For the full build, install KiCad CLI and the pinned ESP-IDF toolchain using
the [local setup guide](docs/FIRMWARE-VERIFY-LOCAL.md). Initial setup needs
network access. The verifier writes logs and a report under
`build-verification/` without flashing a device.

```sh
scripts/setup-esp-idf-local.sh
scripts/verify-firmware-local.sh --doctor
scripts/verify-firmware-local.sh --all
```

The default run builds the R30 and hub and includes host sanitizers and strict
KiCad checks. `--all` adds generic ring, pen and puck builds. Firmware build
success and [physical qualification](docs/ESP-IDF-6.1-QUALIFICATION.md) are
tracked separately.

To configure a connected hub, run `scripts/serve-companion-local.sh` and open
[the local companion](http://127.0.0.1:4173) in Chrome or Edge. Choose
**Connect Hub** and select its serial port.

## Design and validation

| Area | What to inspect |
| --- | --- |
| Hardware | [Board sources and service instructions](hardware/README.md), [parts lists](hardware/bom/README.md), [battery requirements](docs/BATTERY-SAFETY.md) |
| Firmware | [Ring runtime](firmware/ring/components/app_runtime/app_runtime.c), [hub composition](firmware/hub/components/event_composer/event_composer.c), [protocol](docs/MULTI-RING-PROTOCOL.md) |
| Physical evidence | [R30 bring-up](hardware/ring/R30-OLED-NONE-NONE/FIRST-BOARD-CHECKLIST.md), [surface tests](docs/SURFACE-TEST-PROTOCOL.md), [acceptance criteria](docs/GO-NO-GO-RUBRIC.md) |
| Other designs | [Variant matrix](docs/COMBINATORICS.md), [wand](hardware/wand/WSTD-BALL-NONE-NONE/MANIFEST.md), [active scope](docs/ACTIVE-LANE-CHECKLIST.md) |

The prototype parts budget is at most $25 per variant. The lowest-cost ring
must stay below $10. The R30 targets about $9, pending supplier quotes for the
actual assembly. Parts must be replaceable and shells reopenable. Direct
optical sensing does not cover clear glass. Ball and Hall sensor alternatives
remain experimental.

## Licenses

- Hardware designs, including schematics, boards, mechanical sources, BOMs
  and hardware assembly instructions, use [CERN-OHL-S 2.0](LICENSE-HARDWARE).
- Firmware and software use [MIT](LICENSE-SOFTWARE).
- General documentation uses [CC BY-SA 4.0](LICENSE-DOCS). See individual
  file headers for specific terms.

The maintainers use PowerFinger descriptively and assert no trademark.
See the [naming guide](docs/NAMING-AND-COMPATIBILITY.md) and
[publication strategy](docs/IP-STRATEGY.md).
