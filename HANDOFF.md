# PowerFinger integration status

The [active checklist](docs/ACTIVE-LANE-CHECKLIST.md) defines the validation
order. Use [P1](hardware/shared/P1/README.md) for new input experiments.
Hold fabrication, orders, cells and wear. The older R30 is an off-body
reference. No physical gate is closed by a firmware build or PCB check.

## P1 first

- Open the [offline comparison](companion/web/comparison/index.html) with a
  working pointer. Compare click placement and support using the
  [same tracking system](docs/BENCH-INPUT-COMPARISON.md).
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
