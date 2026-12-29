<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# USB-HUB Manifest

## Status

- Variant ID: `USB-HUB`
- Form factor: shared accessory / hub dongle
- Lane: held with the two-ring pair. It cannot host a USB pointer and is not the
  [access box](../../box/README.md)
- Publication state: BOM-backed hardware packet plus footprint-backed KiCad
  first-board pass and first mechanical enclosure packet for the direct-plug
  native-USB hub, now with quick-print host-fit and serviceability validation
  coupons
- BOM source: [hardware/bom/USB-HUB.csv](../../bom/USB-HUB.csv)
- BOM target: `~$5-6` at prototype scale
- Source skeletons:
  - `kicad/` — KiCad-oriented schematic/layout inputs, hierarchy scaffolds, and placement notes
  - `cad/` — OpenSCAD enclosure packet for the first serviceable hub pass
  - `FIRST-BOARD-CHECKLIST.md` — concrete first-board outputs required before secondary variants
  - `CONNECTOR-RETENTION-VERIFY.md` — mechanical evidence template for direct-plug safety and serviceability
  - `COUPON-RESULTS.md` — source-controlled ledger for ingested real
    USB-HUB physical coupon observations
  - `kicad/FABRICATION-OUTPUTS.md` — local Gerber/drill/POS/BOM review
    commands, output hashes, and review caveats for the earlier quote path, now held
  - `kicad/BOARD-HOUSE-OUTPUT-CONSTRAINTS.md` — prototype-house intake
    questions for the generated Gerber/drill/POS/BOM review state

This packet documents the intended repair and assembly baseline for the hub
dongle that composes multiple PowerFinger devices into one USB HID mouse.

## Intended Use

- BLE central for the held optical ring pair, with future-safe room for other
  PowerFinger device classes later
- USB HID mouse bridge to the host OS
- Optional local companion control port over the same USB connection

## Key Physical Assumptions

- Native USB comes from the ESP32-S3 module, not an external USB bridge
- The enclosure should be reopenable for button and connector service
- The USB connector must be mechanically supported by the PCB and enclosure
- The current direct-plug board is a stepped USB-A dongle, not an earlier
  compact placeholder: a host-side USB-A nose, a wider `54 x 26 mm`
  module/service body, rear antenna keep-out, and probeable service pads along
  the reopenable seam. The nose is widened to carry the SOFNG USB-05 shell-tab
  pads, so adjacent-port clearance is an open mechanical check.
- The enclosure packet uses the board's `MH1` / `MH2` shell-clamp holes as the
  explicit load path between the printed shell and PCB. Keep this reversible
  and low-cost; do not pivot to adhesive, potting, brass inserts near the
  antenna, or a cable-only topology without updating the active-lane decision.

## Replaceable Subassemblies

- PCB or module assembly
- USB connector
- Status LED
- Boot/reset switch
- Enclosure shell

## Tracked First-Board Outputs

- [FIRST-BOARD-CHECKLIST.md](FIRST-BOARD-CHECKLIST.md) — active capture / routing / enclosure closure checklist
- [CONNECTOR-RETENTION-VERIFY.md](CONNECTOR-RETENTION-VERIFY.md) — connector strain and serviceability evidence template
- `kicad/usb_hub.kicad_pcb` — first routed PCB source with connector, ESD,
  regulator, ESP32-S3 module, 22R USB series resistors, service pads, and
  antenna keep-out represented
- `cad/usb_hub_enclosure_blank.scad` — first reopenable enclosure packet with
  stepped outline, `MH1` / `MH2` clamp bosses, removable service hatch, rear
  antenna reference volume, host-clearance gauges, and quick-print export modes
  for the host-fit coupon, clamp alignment gauge, service-hatch reach gauge,
  and combined validation set
- `scripts/generate-usb-hub-validation-coupons.sh` — local regeneration command
  for the USB-HUB validation coupon STLs, preview PNGs, hash manifest, render
  logs, bundle README, blank physical-check worksheet, and `FIRST-PRINT/`
  proof-capture packet under `build/usb-hub-mechanical/`
- `COUPON-RESULTS.md` — checked-in result ingress for real USB-HUB coupon
  worksheet rows, updated with `scripts/ingest-usb-hub-coupon-results.py`
  after physical checks are run
- `scripts/generate-usb-hub-fabrication-review.py` — local regeneration
  command for USB-HUB Gerbers, split drill files, POS export,
  active-BOM/POS review, and review archive under `build-kicad/USB-HUB/`

## Missing Artifacts

- Printed fit validation for the full enclosure packet
- Physical quick-coupon observations for the USB-A shoulder, wider-body
  adjacent-port envelope, `MH1` / `MH2` alignment, and service-hatch reach
  (STLs, previews, worksheet scaffolding, and the `FIRST-PRINT/` proof-capture
  packet can be regenerated locally with
  `scripts/generate-usb-hub-validation-coupons.sh`; no physical fit evidence is
  recorded yet in [COUPON-RESULTS.md](COUPON-RESULTS.md))
- Measured host-port clearance for the stepped USB-A direct-plug body
- Measured connector strain and enclosure-retention observations
- Current KiCad snapshot lives in
  [kicad/CURRENT-VIOLATIONS.md](kicad/CURRENT-VIOLATIONS.md) and is
  regenerated by `scripts/verify-firmware-local.sh --kicad-only` (current
  state: ERC=0, PCB DRC=0, unconnected=0, parity=0)
- Board-house intake answers for the generated hub fabrication-review packet
  are not recorded yet; use
  [kicad/BOARD-HOUSE-OUTPUT-CONSTRAINTS.md](kicad/BOARD-HOUSE-OUTPUT-CONSTRAINTS.md)
  with [kicad/FABRICATION-OUTPUTS.md](kicad/FABRICATION-OUTPUTS.md) before
  treating vendor file-set, layer, drill, mask, paste, panelization, and
  connector-retention DFM questions as closed

## Required First-Hardware Evidence

- Connector strain does not rely solely on solder joints
- Enclosure can be reopened without sacrificing the PCB
- Boot/reset access does not interfere with normal use
- Service hatch exposes `EN`, `BOOT_N`, UART, power, ground, and trace access
  pads without pulling on the USB connector
- KiCad CLI ERC and PCB DRC remain clean at error severity after local symbol
  and footprint library loading; all-severity ERC and PCB DRC are also clean
  with 0 schematic parity issues
- ESP32-S3 antenna zone remains clear of copper and metal enclosure features
- Adjacent-port clearance is checked with the stepped USB-A nose and wider body,
  not assumed from the schematic
- Quick-print coupon results are recorded before committing to a full enclosure
  print; use [COUPON-RESULTS.md](COUPON-RESULTS.md) as the source-controlled
  result ledger rather than copying from generated build worksheets by hand
- Record direct-plug mechanical evidence in
  [COUPON-RESULTS.md](COUPON-RESULTS.md) first, then mirror closure-relevant
  outcomes into [CONNECTOR-RETENTION-VERIFY.md](CONNECTOR-RETENTION-VERIFY.md)
  before starting secondary hardware work
