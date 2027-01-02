# PowerFinger integration status

The [active checklist](docs/ACTIVE-LANE-CHECKLIST.md) defines the validation
order. [C2](hardware/compact/README.md) is the standalone compact pointer design
for review (ring, pen and puck). Use [P1](hardware/shared/P1/README.md) only for
interchangeable bench input comparisons. Hold fabrication, orders, cells and
wear. The older R30 and USB hub remain off-body research hardware. No physical
gate is closed by a firmware build or PCB check.

## C2 compact review first

- Inspect [hardware/compact/README.md](hardware/compact/README.md),
  [ELECTRICAL.md](hardware/compact/ELECTRICAL.md),
  [MECHANICAL.md](hardware/compact/MECHANICAL.md),
  [SOURCING.md](hardware/compact/SOURCING.md) and
  [BRINGUP.md](hardware/compact/BRINGUP.md).
- Run `scripts/verify-firmware-local.sh --fast`, `python3 scripts/compact_cost.py`
  and `python3 scripts/compact_limits.py` for local software, cost and power
  limit checks. With KiCad and OpenSCAD, run `python3 scripts/compact_review.py`
  for rotatable models, paper outlines, copper tracing and cost sheets.
- Review [firmware/compact/README.md](firmware/compact/README.md). Each C2
  device has a direct BLE path with the optical rail and HID output disabled in
  the default image. Build radio images separately with
  `python3 scripts/verify_compact.py --all` and the pinned Zephyr toolchain. Do
  not interchange C2 firmware, wiring, packs or contracts with R30, P1 or the
  USB hub.

## P1 comparison bench

- Open the [offline comparison](companion/web/comparison/index.html) with a
  working pointer and **Practice only**. Compare click placement and support
  using the [same tracking system](docs/BENCH-INPUT-COMPARISON.md). Use the
  [P1 paper fit sheet](companion/web/comparison/fit.html) only for P1 donor
  mounts; print C2 outlines separately.
- Check the [controller and three plug-in modules](hardware/shared/P1/ELECTRICAL.md).
  Use external supervised charging only after a separate pack decision.
  No charger, USB power or cell belongs on the P1 bench.
- Run `scripts/verify-firmware-local.sh --all` then `python3 scripts/p1_review.py`
  with KiCad and OpenSCAD. Follow the [board-specific gates](hardware/shared/P1/BRINGUP.md).
  Confirm matched optics, actual clearances, repair access, wiring and full
  quotes. Start with one controller and a dry switch if fabrication is cleared.

## R30 wiring and power

Use the [current module pads](hardware/ring/R30-OLED-NONE-NONE/kicad/INTERFACE-CONTRACT.md)
and [matching profile](docs/R30-OLED-FIRMWARE-CONFIG.md). Before applying
power, confirm SW1.1 reaches U1.19 and U2.3 reaches U1.20. Recreate review
outputs from the same revision. Older plots and firmware use different wiring.

The battery divider reports half the input voltage at TP4. The firmware
converts the calibrated reading back to battery millivolts. The onboard NTC
measures the pod. Leave cells and charging disconnected. This board cannot
disconnect the charger in software.

## Input behavior to verify

- Start with the [first-board checklist](hardware/ring/R30-OLED-NONE-NONE/FIRST-BOARD-CHECKLIST.md).
  Capture voltages, sensor identity, wake cause, reconnection and sleep current.
  Verify that a wake press and release cannot leave a host button down.
- Follow the [BLE and USB qualification procedure](docs/ESP-IDF-6.1-QUALIFICATION.md).
  Check slow movement, click-only operation during recalibration and drag
  release after a disconnect or role change. Compare input at the ring and
  host to distinguish sensor, BLE and USB failures.
- Use the [local companion](companion/README.md) for diagnostics. After a
  timeout, reconnect and read the hub state before repeating a change.

Run `scripts/verify-firmware-local.sh --all` for the complete local build and
`scripts/generate-r30-assembly-review.py` for electrical endpoints and BOM
placement. Keep measured results in the linked hardware ledgers. The
[validation rubric](docs/GO-NO-GO-RUBRIC.md) governs progression to other
form factors.
