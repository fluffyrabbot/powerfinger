<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# R30-OLED-NONE-NONE Manifest

**P0 reference.** Keep cells and charging disconnected. For new electronics,
use the [P1 design](../../shared/P1/README.md) and the matching firmware.
The later service-footprint and numbering changes preserve this packet's
pin connectivity. Regenerate plots and assembly worksheets together.

**Current disposition.** R30 is an off-body DFM and fit fixture. The exact optical assembly, cell/harness, switch actuation, USB service, RF behavior and quantity-specific cost require physical evidence. Earlier routing notes below describe previous revisions. Use [capture bindings](kicad/CAPTURE-BINDINGS.md) and the [first-board checklist](FIRST-BOARD-CHECKLIST.md) for the current build.


**Wiring revision.** The [pin assignments](kicad/INTERFACE-CONTRACT.md) put the dome on GPIO5 and sensor data on GPIO6. The previous GPIO8 dome image and plots are incompatible. The PCB thickness target is 1.0 mm. Confirm the actual stackup with the board house.

## Status

- Variant ID: `R30-OLED-NONE-NONE`
- Form factor: ring
- Lane: active validation lane
- Publication state: BOM-backed hardware packet plus first routed rigid P0 PCB pass
- BOM source: [hardware/bom/R30-OLED-NONE-NONE.csv](../../bom/R30-OLED-NONE-NONE.csv)
- BOM target: `~$9` at prototype scale
- Source skeletons:
  - `kicad/` — KiCad-oriented schematic/layout inputs, hierarchy scaffolds, placement notes, and first routed PCB pass
  - `cad/` — OpenSCAD lower-shell plus service-lid packet for the first-board ring pass
  - `FIRST-BOARD-CHECKLIST.md` — concrete first-board outputs required before secondary variants
  - `STACKUP-VERIFY.md` — measured package-closure template for height, focal distance, battery, and RF evidence
  - `COUPON-RESULTS.md` — source-controlled ledger for ingested real R30
    physical coupon observations

This packet documents the minimum repairability and assembly expectations for
the first optical ring hardware drop. It does not claim the package geometry,
focal distance, RF behavior, or click ergonomics are already proven in hardware.

## Intended Use

- Primary use case: one of the two identical rings in the default cursor +
  scroll pair
- Accessibility claim under evaluation: a user with limited wrist mobility can
  point and click on common opaque surfaces without host-side remapping
- Surface claim today: best-case on opaque rigid surfaces only; not glass

## Key Physical Assumptions

- Sensor angle: `30 deg`
- Shell sizing: parametric for finger circumference, not one fixed ring size
- Focal-distance strategy: raised rim and glide pads maintain the optical gap
- Shell closure stays non-hermetic and reopenable through a top service lid,
  nested seam skirt, pry relief, and four commodity service screws (two per
  lateral pod)
- The current CAD keeps the rim and glide-pad geometry on the lower shell so
  battery service does not require disturbing the focal-distance features
- The current seam assumption should remain inside the existing `~$9` ring BOM
  target; if the fasteners stay required after fit validation, lock them into
  the BOM rather than treating them as invisible hardware

## Replaceable Subassemblies

- PCB or module assembly
- PAW3204 optical sensor plus matched lens/emitter stack
- LiPo cell
- Service lid and closure screws
- Off-board USB service/charge fixture interface
- Off-board replaceable battery service harness or fixture interface
- Shell body and structural rim
- UHMWPE glide pads
- Dome click element

## Tracked First-Board Outputs

- [FIRST-BOARD-CHECKLIST.md](FIRST-BOARD-CHECKLIST.md) — active capture / routing / CAD closure checklist
- [STACKUP-VERIFY.md](STACKUP-VERIFY.md) — package-closure evidence template
- `kicad/r30_oled_none_none.kicad_pcb` — first routed rigid P0 PCB source
- `kicad/FABRICATION-OUTPUTS.md` — local Gerber/drill/POS/BOM review commands,
  output hashes, and caveats for the DRC-clean KiCad source
- `kicad/BOARD-HOUSE-OUTPUT-CONSTRAINTS.md` — explicit prototype-house intake
  questions for the generated Gerber/drill/POS/BOM review state
- Printable lower-shell and service-lid exports derived from `cad/r30_oled_none_none_shell_blank.scad`
- Quick-print fit coupons exported from the same OpenSCAD file with
  `export_mode` values for service-pad access, board retention, lid pads,
  battery harness routing, and service-lid removal
- Local generated coupon bundle from `scripts/generate-r30-ring-fit-coupons.sh`
  under `build/r30-oled-none-none-mechanical/`; this includes STL/PNG/hash
  scaffolding and a blank worksheet only, not physical fit evidence
- `COUPON-RESULTS.md` — checked-in result ingress for real R30 coupon
  worksheet rows, updated with `scripts/ingest-r30-ring-coupon-results.py`
  after physical checks are run

## Current PCB Packet Scope

- Locks the P0 rigid board as a `43 x 18 mm` validation pass split into
  power/service, sensor/click, and MCU/radio zones
- Preserves an ESP32-C3 antenna copper/component keep-out at the outward edge
- Maps the final ESP32-C3 radio anchor at KiCad `(133.70, 100)` / board-local
  `(+13.20, 0)`, including the populated `16.6 x 13.2 x 2.4 mm` body and
  copper void `x=136.60..142.00` across the complete board width
  before any routing convenience
- Places the PAW3204 on the bottom side at the optical aperture datum and keeps
  the sensor lane P0-specific rather than adding PMW3360 copper
- Treats ADNS-2080 as a sourcing fallback that needs a future evaluated board
  profile, not a drop-in substitution for this PAW3204 first-board packet
- Replaces the onboard JST-SH `J2` body with same-net off-board battery
  service pads for `VBAT+`, `VBAT-`, and grounded `MP1`/`MP2`; battery service
  must remain replaceable through a harness or fixture, not direct cell solder
- Replaces the onboard USB-C receptacle with a same-net off-board service-pad
  interface for USB2 data, VBUS, CC pulldowns, GND, and shield continuity; a
  fixture or pogo harness is now required for charge/program service
- Locks D1 to a rail-less TPD2E2U06DCK-class SC-70/SOT-323 USB data ESD shunt
  so the constrained service-edge pocket no longer needs a VBUS clamp branch
- Routes the charge path with TP4054, `20 kohm` RPROG, RT9080, NTC divider, and
  a non-BOM `Q1` copper service jumper from fixture-fed `VBUS_5V` to TP4054
  `VCC`; no onboard MCU charge-enable switch is claimed in this P0
- Uses a source-controlled compact RT9080-33GJ5 SOT-23-5 land pattern for `U4`
  to relieve the first-board regulator/click corridor without changing the
  regulator, pinout, or BOM line
- Recommends `R7`/`R8` = `100k`/`100k` for `VBAT_SENSE` to ESP32-C3 `GPIO0`;
  this accepts an always-on ~21 µA cell draw for first-board ADC reliability
- Recommends `R9`/`R10` = `10k`/`100k` for `VBUS_DETECT` to ESP32-C3 `GPIO3`;
  the divider draws about 45 µA from a 5 V fixture and feeds U5, which drives GPIO3 at the MCU rail
- Keeps `TP1` as a TP4054 `CHRG_STAT` fixture status pad without an onboard
  pull-up; no firmware consumer or MCU GPIO is claimed for this board pass
- Keeps PAW3204 `SENSOR_NRESET` and `SENSOR_MOTION_N` as local bring-up pads
  only. The first optical board spends no MCU GPIOs on sensor reset or optical
  motion wake; firmware polls the PAW3204 and uses dome-only wake until real
  hardware evidence justifies a board-contract change.

## Current CAD Packet Scope

- Models a lower shell that retains the structural rim, angled sensor tunnel,
  and four discrete glide-pad pockets
- Models the routed board as a `43 x 18 mm` PCB in a lateral `46.6 x 26.6 mm`
  electronics pod centered at `(0, 23.4)` instead of a generic module pocket.
  This split-pod geometry is a non-wearable validation fixture, not a wearable
  ring profile;
  the PCB datum remains KiCad board center `(120.5, 100)`. The protected cell
  is in a separate `24.0 x 26.6 mm` pod centered at `(-36.0, 23.4)`, joined by
  a service bridge with positive nominal clearance from the PCB and finger
  passage. The resulting profile is a known accessibility gate, not a comfort
  claim.
- Adds first-pass left-edge access for the off-board service-pad interface
  instead of an onboard USB-C receptacle body or shell-stake footprint
- Adds a non-USB board retention path: molded side rails, two side stop lugs,
  and small lid compression pads in board-edge keep-out zones
- Adds a first-pass pocket over the `SW1` 5 mm dome at the current relieved
  board coordinate and a top relief for an accessible actuator; click force,
  cap material, and dome replacement are still unproven
- Adds a battery harness channel from the actual `J2` service-pad area plus
  a service-loop relief and top lift window for a protected `80-100 mAh` cell
- Models a removable top service lid with a nested locating skirt, pry notch,
  and two top-access screw paths per lateral pod kept away from the antenna
  keep-out
- Reserves service volume for a protected `80-100 mAh` cell, a battery harness
  channel, and a small service-loop relief so battery removal is not forced to
  start at the service connector
- Adds quick-print validation coupons for the remaining fit unknowns:
  `service_access_coupon` for off-board service-pad access,
  `board_retention_coupon`, `lid_pad_coupon`,
  `battery_harness_coupon`, `service_lid_coupon`, and a combined `fit_coupons`
  sheet
- Keeps this as a first-board fit pass only; it does not prove comfort, RF,
  screw clearance, dome actuation, or printable tolerances
- The CAD packet now asserts the nominal `10.0 mm` top-to-installed-pad height,
  the nominal `2.9 mm` optical gap, the KiCad U2 datum `(-4.0, 0.0)`, positive
  board/cell/passage intervals, and screw clearance outside the PCB. These are
  geometry regressions against stated first-board assumptions, not physical
  evidence.
- `scripts/verify-r30-enclosure-geometry.sh` also exports a CSG
  `collision_probe` (required empty) and `contact_probe` (required non-empty),
  and rejects any OpenSCAD `ERROR:` or empty normal STL. This verifies posed
  mesh relationships while leaving wearability and printed tolerance gates
  open.

## Missing Artifacts

- Board-house response to
  `kicad/BOARD-HOUSE-OUTPUT-CONSTRAINTS.md`, including accepted file set,
  layer order, stackup options, drill/mask/paste constraints, panelization, and
  BOM/POS handling for the DRC-clean KiCad source; this must stay separate from
  physical fit and stackup proof
- Physical inspection of the local fabrication-output packet generated from
  the DRC-clean KiCad source; `kicad/FABRICATION-OUTPUTS.md` records Gerber,
  drill, POS, active-BOM/POS review, and archive hashes; the current assembly
  review has no open rows, but this remains generated file evidence only
- Printed/measured results from the new CAD coupons and full-shell export
  (STLs, previews, worksheet scaffolding, and the combined `FIRST-SWEEP/`
  packet can be regenerated locally; no physical fit evidence is recorded yet
  in [COUPON-RESULTS.md](COUPON-RESULTS.md))
- Completed physical-check worksheet ingested from the local
  `build/r30-oled-none-none-mechanical/PHYSICAL-CHECK-WORKSHEET.md` scaffold
  into [COUPON-RESULTS.md](COUPON-RESULTS.md) after real coupon or board checks
- Measured ring stackup with focal-distance verification
- Assembly photos, torque values, and validated fit tolerances
- Test notes tied to [docs/GO-NO-GO-RUBRIC.md](../../../docs/GO-NO-GO-RUBRIC.md)
- Measured validation for the first-pass off-board service-pad access, board
  rails/stops/lid pads, dome pocket, battery harness channel, and service-lid
  removal path; the coupon modes make these quick to print, but the rows remain
  red until tested

## Required First-Hardware Evidence

- Quick-print coupon results are recorded before committing to a full shell
  print; use [COUPON-RESULTS.md](COUPON-RESULTS.md) as the source-controlled
  result ledger rather than copying from generated build worksheets by hand
- Record R30 coupon observations in
  [COUPON-RESULTS.md](COUPON-RESULTS.md) first, then mirror closure-relevant
  outcomes into [STACKUP-VERIFY.md](STACKUP-VERIFY.md) before starting
  secondary ring or puck hardware

## Current Electrical Closure Notes

- BDFL accepted the packet recommendation for the first rigid P0:
  fixture-controlled charge VBUS, `R7`/`R8` = `100k`/`100k`, and
  `R9`/`R10` = `10k`/`100k`. Reintroducing an onboard charge-enable switch,
  onboard `CHRG_STAT` pull-up, or production firmware status consumer remains
  an explicit later board-contract substitution, not a silent equivalent
- DRC-clean routed-board source after full schematic/PCB parity; `R7`-`R10`, `U1`,
  `U2`, `SW1`, sensor support parts, bring-up pads, sheet-level routed nets,
  USB ESD labels, charge-service jumper mapping, service shield pads, and
  `J2` `MP1`/`MP2` mounting pads now have first-pass schematic counterparts,
  and schematic ERC is clean with project-local `PowerFinger` libraries loaded.
  The first routing cleanup fixed the USB-C contact pad geometry, snap-dome
  contact geometry, and the first batch of wrong power/USB endpoint
  coordinates. The second routing cleanup removed the bad SDIO-to-motion tie,
  normalized routed traces to the board minimum width, doglegged the
  sensor/VBUS-detect fanout, and moved the long VBUS detector feed out of the
  board middle. This pass moved the `SW1` dome left of the MCU pad column and
  moved the matching shell pocket with it. The next cleanup corrected the
  charge-service endpoints for `Q1`/`R4` `CHARGE_GATE` and `U3`/`R1` `PROG_R`.
  This pass moved `R4` away from J1's `A5`/CC1 crowding, added an explicit
  `A4`-to-`R4` `VBUS_5V` feed, and corrected `VBUS_CHG_SW` onto U3's VCC pad,
  leaving the remaining USB-edge shorts as real routing/placement work rather
  than wrong-pad connectivity. This pass rotates `Q1` off the J1 `A7` row,
  moves `R4` into the same charger cluster, and keeps J1 `A9` disconnected
  until the broader USB/D1 fanout can be rerouted cleanly. This pass moves
  `D1` slightly upward, doglegs the J1 `A6`/`A7` data escapes, and separates
  the long `USB_D+`/`USB_D-` lanes into U1 without reconnecting the still-red
  VBUS branch. This pass extends the left service edge to contain the fixed
  USB-C B-row contacts, updates the shell CAD to the new `43 x 18 mm` board
  datum, and ties J1 `A4`/`A9`/`B4`/`B9` as a single VBUS contact group. This
  pass moves `R14` next to J1 `B5`, shifts the local VBUS trunk inward, and
  moves the `NTC1`/`R3` pair down out of D1's immediate `USB_D+` corridor.
  This pass reroutes the J1 `A6`/`A7` to D1 data escape onto `B.Cu` under the
  charger cluster, then re-enters beside D1 with the `USB_D-` entry via shifted
  left for clearance. This pass routes the mirrored J1 `B6`/`B7` USB data pads
  into that escape with a separated `B.Cu` fanout and front-layer `USB_D-`
  overpass, while leaving direct D1 VBUS out because it still regresses total
  DRC. Route-only D1 GND/VBUS service-island attempts were also tested and
  rejected because they reduced unconnected rows only by increasing total DRC
  debt, so no D1 stitch is retained. This pass replaces the rail-clamped USBLC6
  D1 island with a rail-less TPD2E2U06DCK-class SC-70/SOT-323 data shunt,
  removing the D1 VBUS branch while keeping ERC and schematic-parity clean.
  This pass adds a service-edge GND/shield spine across the J1 ground contacts
  and service shield pads, ties nearby `R14`, `R1`, and `J2` `MP1` into that
  return, and drops D1/NTC ground through a B-side via without reintroducing
  VBUS-clamped ESD protection. This pass reroutes the battery-side GND fanout:
  `R8`/`J2` `MP2` now dogleg away from `VBAT_SENSE`, `J2` pad 2 joins
  that local return, `J2` `MP1` uses a B-side via return, and
  `R13`/left `SW1`/`Q2` source share one local ground chain. This pass also
  normalizes the six remaining sub-minimum first-board vias to the board-rule
  minimum `0.50` mm diameter / `0.30` mm drill, then moves the `VREG_3V3`
  sensor feed off the PAW3204 LED/GND pad column through a right-side B-side
  trunk with a short `C9` branch. This pass also moves `R6` onto the existing
  local GND run, first shifts `TP_LEDKIT` out of the `C9` / GND pinch, and
  doglegs the U3 `VBAT_PROTECTED` escape around the TP4054 GND/CHRG pad row
  before it rejoins U4 VIN. This pass then moves C2 closer to U4 VIN and
  retargets the C2 `VBAT_PROTECTED` leg while keeping the C2 GND pad as an
  explicit blocker rather than accepting a bad stitch. This follow-on
  micro-retargets C2 again inside the U4 input-cap pocket, preserves the U3
  dogleg and shell-bound footprints, and leaves the rejected direct
  `SW1`/`U1`/`C8` stitches out because they still increase total debt. This
  follow-on also reroutes the `C9` ground return around the PAW3204 LED pad
  column without moving the shell-bound PAW3204 aperture, then the retained
  contract cleanup deletes the non-BOM `TP_LEDKIT` pad/stub and leaves the
  PAW3204 LED-kit pin as an explicit local no-connect. This follow-on
  moves non-shell-bound `C8` into the MCU-side decoupling pocket and ties it to
  U1 `3V3` / `GND1`. This follow-on then moves non-shell-bound `TP4`,
  reroutes `VBAT_SENSE` below the top `SW1` GND pad, and ties the right `SW1`
  ring pad into the local U1/C8 ground leg. This follow-on then reroutes
  `CLICK_PRIMARY_N` through a B-side via pair so the click trace no longer runs
  through the lower `SW1` GND pad. This follow-on also reroutes the C9/U2
  B-side GND leg around the PAW3204 LED pad column. KiCad CLI `10.0.1` still
  reports DRC=161 and unconnected=9, with schematic-parity=0. This follow-on
  then moves non-shell-bound `R1` into a horizontal charger-programming pocket
  and returns its GND pad through the accepted B-side GND trunk; KiCad CLI
  `10.0.1` then reported DRC=158 and unconnected=9, with schematic-parity=0.
  This follow-on nudges non-shell-bound U4 inside the regulator pocket while
  preserving the accepted C2 placement and U3 dogleg; KiCad CLI `10.0.1` now
  reports DRC=156 and unconnected=9, with schematic-parity=0. This follow-on
  then moves the local D1/NTC ground return to a short B-side dogleg, removing
  the `GND`/`NTC_SENSE` short while preserving shell-bound footprints, the
  accepted C2 placement, and the accepted U3 dogleg. This follow-on also
  micro-retargets non-shell-bound `TP4` upward to clear the upper
  `SW1`/`VBAT_SENSE` short; KiCad CLI `10.0.1` then reported DRC=153 and
  unconnected=9, with schematic-parity=0. This pass moves the PAW3204 optical
  aperture datum circle from `Edge.Cuts` to `Cmts.User` so it remains a
  package/shell alignment datum instead of a false fabrication cutout, and
  detours the long `VBUS_5V` feed to the `R9`/`R10` detect divider farther
  right of the bring-up pads. This pass also keeps the ESP32-C3 external antenna
  keep-out strict for tracks, vias, pads, and copper pour while allowing the
  owning module footprint whose antenna courtyard extends to the board edge.
  This follow-on moves the dense left-service reference fields for `J2`,
  `Q1`, `R8`, and `R13` from `F.SilkS` to `F.Fab`, keeping the bring-up labels
  in the source file without printing clipped silkscreen in the service pocket.
  KiCad CLI `10.0.2` then reported DRC=105 and unconnected=9, with
  schematic-parity=0. This follow-on moves non-shell-bound `R13` to
  `(111.650, 95.000)` and retargets its `USB_CC1_RD` plus local GND endpoints,
  clearing the `USB_CC1_RD` / `CHARGE_GATE` short while keeping ERC,
  unconnected count, and schematic/PCB parity unchanged. KiCad CLI `10.0.2`
  then reported DRC=104 and unconnected=9, with schematic-parity=0. This
  follow-on retargets the `VBAT_SENSE` divider junction to `(113.000, 91.900)`,
  pulling the `R7`/`R8`/`TP4` sense trunk above the upper `SW1` ground ring
  without moving shell-bound `SW1` or its CAD dome pocket. KiCad CLI `10.0.2`
  then reported DRC=102 and unconnected=9, with schematic-parity=0. This
  follow-on retargets the top-edge `VBUS_5V` trunk start to
  `(105.600, 91.600)`, clearing the `J2` `MP1` short without moving the
  then-shell-bound battery connector or adding a via. KiCad CLI `10.0.2` then reported
  DRC=101 and unconnected=9, with schematic-parity=0. This follow-on flips the
  non-polar `R9` divider resistor in place so the right-side `VBUS_5V` trunk
  lands on the VBUS pad and `VBUS_DETECT` leaves from the opposite pad into the
  existing top node, while moving `R9`'s source reference field to `F.Fab` to
  avoid printed copper overlap in that dense pocket. KiCad CLI `10.0.2` then
  reported DRC=98 and unconnected=9, with schematic-parity=0. This follow-on
  moves non-shell-bound `R11` and `TP1` down into the charger-status pocket
  at `y=105.000`, retargets their `CHRG_STAT` and `VREG_3V3` local segments,
  and moves their source reference fields to `F.Fab` so the dense regulator
  pocket is not burdened with printed labels. KiCad CLI `10.0.2` then reported
  DRC=95 and unconnected=9, with schematic-parity=0. This follow-on keeps the
  accepted top-edge `VBUS_5V` and `VBAT_SENSE` copper after scratch retargets
  introduced shorting, copper-edge, or unconnected debt, and instead moves the
  source-only `R7`, `TP4`, and `SW1` reference fields to `F.Fab`. KiCad CLI
  `10.0.2` then reported DRC=90 and unconnected=9, with schematic-parity=0.
  This follow-on keeps the accepted `CHARGE_EN`, `VREG_3V3`, and
  `VBAT_PROTECTED` copper after scratch `CHARGE_EN` route and `R6` placement
  variants reintroduced shorting or unconnected debt, and instead moves the
  source-only `Q2`, `U4`, and `R6` reference fields to `F.Fab`. KiCad CLI
  `10.0.2` then reported DRC=86 and unconnected=9, with schematic-parity=0.
  This follow-on keeps the accepted `USB_CC1_RD`, `VBUS_5V`, and `CHARGE_GATE`
  copper after scratch CC1 and gate route variants reintroduced shorting or
  unconnected drift, and instead moves the source-only `R4` and `R1` reference
  fields to `F.Fab`. KiCad CLI `10.0.2` then reported DRC=83 and unconnected=9,
  with schematic-parity=0. This follow-on keeps the accepted `NTC_SENSE`,
  `VREG_3V3`, and `CHRG_STAT` copper after scratch variants reintroduced
  shorting or raised total DRC, and instead moves the remaining source-only
  silkscreen marks to `F.Fab`/`B.Fab`. KiCad CLI `10.0.2` then reported DRC=60
  and unconnected=9, with schematic-parity=0. This follow-on keeps
  `solder_mask_min_width=0.05` but changes the first-board pad mask expansion
  from `0.05` to `0`, reducing mask-bridge rows without relaxing the minimum
  mask-web rule. KiCad CLI `10.0.2` then reported DRC=57 and unconnected=9, with
  schematic-parity=0. This follow-on keeps U4 and C2 placement fixed after
  scratch placement variants either held total DRC or reintroduced shorts, and
  instead narrows the two `VBAT_PROTECTED` regulator/C2 spokes from `0.32` to
  `0.24`. KiCad CLI `10.0.2` then reported DRC=56 and unconnected=9, with
  schematic-parity=0. This follow-on rejects R4 orientation and CC1 dogleg
  variants that added unconnected drift or shorting risk, and instead nudges
  non-shell-bound Q1 upward by `0.20` mm while retargeting its three local
  service endpoints. KiCad CLI `10.0.2` then reported DRC=55 and unconnected=9,
  with schematic-parity=0. This follow-on rejects top-edge
  `VBUS_5V`/`VBAT_SENSE` variants that introduced shorting or copper-edge debt,
  and instead nudges Q1 upward by another `0.10` mm while retargeting its three
  local service endpoints. KiCad CLI `10.0.2` then reported DRC=54 and
  unconnected=9, with schematic-parity=0. This follow-on rejects
  regulator/power-pocket width, R11/TP1, U4, R6, C2 GND, C8, and layer-hop
  probes that held total DRC or traded the target row for new debt, and instead
  nudges non-shell-bound `TP4` right by `0.10` mm while retargeting its two
  local `VBAT_SENSE` endpoints. KiCad CLI `10.0.2` then reported DRC=53 and
  unconnected=9, with schematic-parity=0. This follow-on rejects direct SCLK,
  top-dogleg SCLK, `VBUS_DETECT`, and `SENSOR_MOTION_N` route variants that
  introduced shorts or clearance debt, and instead raises the local
  `SENSOR_SCLK` jog from `y=99.900` to `y=99.980`. KiCad CLI `10.0.2` then
  reported DRC=51 and unconnected=9, with schematic-parity=0. This follow-on
  rejects VBUS spine, VBUS dogleg, B-side motion-hop, and right-of-VBUS
  `TP2` variants that held total DRC or added dangling vias, shorts, mask, or
  clearance debt, and instead moves non-shell-bound `TP2` from
  `(122.050, 97.900)` to `(121.250, 99.500)` while retargeting its local
  `SENSOR_MOTION_N` endpoint. KiCad CLI `10.0.2` now reports DRC=48 and
  unconnected=9, with schematic-parity=0. This follow-on rejects left-service
  Q1/R13/R4/CC1 micro-nudges plus via/layer-hop trunk moves that held total DRC
  or introduced shorts, dangling vias, clearance, mask, or unconnected debt, and
  instead lowers the `VBAT_SENSE` divider junction to `(113.000, 92.100)` while
  moving `SW1` and the CAD dome pocket from `(114.200, 95.000)` to
  `(114.200, 95.300)`. KiCad CLI `10.0.2` now reports DRC=46 and unconnected=9,
  with schematic-parity=0. This follow-on rejects USB data-pair and broad
  `NTC_SENSE` trunk/layer-hop variants that held total DRC or added shorts,
  clearance, mask, or track-width debt, and instead moves only the local
  `NTC_SENSE` junction from `(110.420, 106.700)` to `(109.900, 106.700)`. KiCad
  CLI `10.0.2` now reports DRC=45 and unconnected=9, with schematic-parity=0.
  This follow-on rejects left-service VBUS doglegs, VBUS junction moves, and
  broad R14/CC2 shifts that held total DRC or added shorts, copper-edge,
  hole-clearance, mask, or extra clearance debt, and instead moves only `R14`
  from `(100.500, 101.500)` to `(100.400, 101.500)` while retargeting its local
  `USB_CC2_RD` and GND endpoints. KiCad CLI `10.0.2` now reports DRC=44 and
  unconnected=9, with schematic-parity=0. This follow-on rejects
  `VBUS_5V`/`CHARGE_GATE`/`J2` pocket doglegs and Q1/R13 micro-nudges that
  held total DRC or opened shorting, clearance, mask, or courtyard debt, and
  instead moves shell-bound `SW1` from `(114.200, 95.300)` to
  `(114.350, 95.780)` while moving the CAD dome pocket with it. KiCad CLI
  `10.0.2` repeat runs later reported DRC=43; the next courtyard-only cleanup
  narrows the source-controlled `J1`, `J2`, `U1`, and `SW1` first-board
  courtyards without moving pads, copper, placements, or shell CAD bindings.
  A follow-up scratch pass then tested `J2` upward moves to create real
  service-edge courtyard separation, but each candidate raised total DRC to
  `47..49` and reintroduced shorting rows, so no placement move is retained.
  This pass then narrows the `J1` service-edge courtyard to the actual USB-C
  pad row, clearing the remaining `J1`/`J2` courtyard row without moving
  shell-bound pads, copper, placements, or CAD bindings. Same-slice C2
  ground-return and R8 divider placement probes were rejected because they
  raised total DRC. This follow-up rejects a via-assisted `NTC_SENSE` B-side
  reroute and local GND-via move that reintroduced shorting or unconnected
  drift, then rotates non-polar C2 so `VBAT_PROTECTED` reaches the near pad
  without crossing through the C2 ground pad column. This follow-up rejects a
  rotated-`U4` power/status topology: the best repaired variant reached
  `DRC=38` with `unconnected=9`, but still introduced current shorting rows,
  and the right-shifted correction rose to `DRC=44`. This follow-up also
  rejects a broader left power-switch corridor scratch redraw: moving
  `R11`/`TP1` beside `U3` raised DRC to `55`, a B-side `CHARGE_EN` hop
  raised DRC to `46`, and a right-shifted `Q2` placement raised DRC to `43`
  with `unconnected=10`. A true grouped placement translation that shifted
  `Q1`/`Q2`/`U3` left and `U4` right raised DRC to `72` with
  `unconnected=13`, so that topology is also rejected. Splitting `U4`/`C2` out
  as a separate regulator island above the charge/switch corridor raised DRC to
  `49` with `unconnected=10`, so that topology is rejected as well. This
  follow-on then keeps the broader corridor placement intact and normalizes the
  long `VREG_3V3` rail plus the short C2 `VBAT_PROTECTED` spoke to the
  board-rule minimum `0.20 mm`; KiCad CLI `10.0.2` wrapper reruns now
  conservatively reported DRC=39 with unconnected=9, schematic-parity=0, no
  courtyard rows, and no current shorting bucket, because the board is still
  hand-routed. This follow-on closes six GND-continuity rows through a lower
  `SW1` local stitch plus via-assisted U3, C2, `J2`, left-trunk, and
  U1-side C2 returns. Direct `J1` A12 and top-`SW1` closure variants were
  rejected because they reintroduced current shorting rows. KiCad CLI `10.0.2`
  then reported DRC=39 with unconnected=3, schematic-parity=0, no courtyard
  rows, and no current shorting bucket. This follow-on closes the `J1` A12
  service-ground row through the existing lower GND rail instead of adding a
  pad-local via that collides with `USB_D-`. Top-`SW1` closure remains rejected
  as a four-contact footprint because the latent U4, U1, and Q2 power/sense
  shorts are still exposed by direct top-ring closure. This follow-on instead
  removes the top `SW1` dome-ring contact from the board and source footprint,
  keeps the left/right/lower ring contacts, and ties the remaining right/lower
  contacts together. KiCad CLI `10.0.2` then reported DRC=40 with unconnected=0,
  schematic-parity=0, no courtyard rows, and no current shorting bucket.
  A follow-on clearance-only scratch pass tested B-side and doglegged `SW1`
  returns, `VREG_3V3` rail moves, remaining `0.24 mm` power-spoke
  normalization, and small `VBAT_SENSE`/`NTC_SENSE`/`USB_CC1_RD`/
  `CHARGE_GATE`/`CHARGE_EN`/`CHRG_STAT` doglegs; no candidate beat the live
  `DRC=40` baseline without reopening shorting, so no additional PCB topology
  is retained. A placement-level follow-up then tested bounded
  `Q2`/`U4`/`C2`/`R11`/`TP1` moves with connected endpoint retargets rather
  than detached components; the only below-40 scratch result introduced a
  `VBAT_PROTECTED`/`CHARGE_EN` short, and the clean variants failed to beat
  `DRC=40`, so no placement topology is retained either. A controlled corridor
  rip-up then removed and redrew the local power/status spokes in scratch;
  frozen-placement rewrites returned `DRC=48..50`, and grouped regulator-island
  sketches returned `DRC=57..72` with shorting, hole-clearance, or unconnected
  debt, so no rip-up topology is retained. A fuller blank-slate local-spine
  scratch pass then removed and redrew all local `VBUS_CHG_SW`,
  `VBAT_PROTECTED`, `VREG_3V3`, `PROG_R`, `CHARGE_GATE`, `CHARGE_EN`, and
  `CHRG_STAT` copper in the active corridor; it returned raw `DRC=89..98` with
  real shorting, dangling-track, and unconnected rows, so no local-spine
  topology is retained. The follow-on left-service USB/charge fanout
  repartition is rejected too: `J1` translations returned non-library
  `DRC=75..81`, coupled service-pocket spreads returned non-library
  `DRC=111..156`, and route-only USB/CC/VBUS fanout rewrites either reopened
  shorting or unconnected rows or merely matched the retained `DRC=40` board.
  No left-service fanout topology is retained. The right-side regulator/click
  density follow-up is rejected as well: direct `SW1` moves returned
  non-library `DRC=49..65`, `SW1`+`C8` moves returned `DRC=62..66`,
  `U4`/`C2`/`R11`/`TP1` island moves returned `DRC=78..90`, and
  island-plus-`SW1`/VREG-branch variants returned `DRC=89..103`, all with
  reopened shorting, dangling, or unconnected debt. No right-side density
  topology is retained.
  The clean-room active-R30 scratch-board follow-up is rejected too. The
  no-placement-change all-pad lane sketch returned non-library `DRC=564` with
  `unconnected_items=10`; the corresponding support-placement sketch returned
  non-library `DRC=560` with `unconnected_items=9`. The safer function-lane
  reroute still returned non-library `DRC=405` on existing placements and
  `DRC=416` after support-placement moves, both with `unconnected_items=10`.
  All of those scratch candidates reopened shorting and other fabrication
  buckets, so no clean-room lane topology is retained.
  The first broad four-layer architecture scratch is also not retained. A KiCad
  10-format stackup-only scratch stayed effectively tied with the retained
  board at non-library `DRC=41` in the upgraded scratch-report context. Moving
  the worst `VREG_3V3` and `VBAT_PROTECTED` diagonals onto inner layers returned
  non-library `DRC=58` with `unconnected_items=8` and `shorting_items=13`;
  extending the VREG inner bus returned non-library `DRC=74` with
  `unconnected_items=11`; and the VREG bus rewrite returned non-library
  `DRC=76` with `unconnected_items=7`. No broad route-migration four-layer
  topology is retained; the later retained stackup cut is limited to one
  existing via-to-via `VREG_3V3` support span.
  The retained component-class USB service cut replaces the
  through-hole-staked USB-C receptacle with source-controlled off-board
  same-net service pads, adds the GND continuity via formerly supplied by the
  lower shell-stake return, and moves `USB_CC1_RD` onto a B-side jog. The live
  packet then verified with KiCad CLI `10.0.2` at `DRC=38`, `unconnected=0`,
  schematic-parity `0`, with no current shorting or courtyard bucket.
  The regulator/input-cap component-class follow-up is rejected: same-center
  `U4` pad-shrink and `C2` 0402 substitutions failed to beat the retained
  state, tiny same-pin DFN regulator sketches reopened unconnected/shorting
  buckets, diagonal route-migration sketches reopened shorting/unconnected
  buckets, and the connected C2 placement sweep only tied non-library
  `DRC=38`.
  The retained battery-service component-class cut then replaces the onboard
  JST-SH body with source-controlled off-board same-net battery service pads,
  preserving `VBAT+`, `VBAT-`, `MP1`, and `MP2` parity. KiCad CLI `10.0.2`
  then verified at `DRC=36`, `unconnected=0`,
  schematic-parity `0`, with no current shorting or courtyard bucket.
  This follow-on keeps the regulator choice and BOM fixed while moving
  non-shell-bound `U4` by `(+0.05, -0.05) mm` and switching only that regulator
  to the source-controlled `PowerFinger_P1:RT9080_J5` footprint.
  Shell-bound `J1`, `J2`, `SW1`, the shell CAD openings, and `C2` stay fixed.
  KiCad CLI `10.0.2` then verified at `DRC=34`, `unconnected=0`,
  schematic-parity `0`, with no current shorting or courtyard bucket.
  This follow-on moves only non-shell-bound `R8` from `(111.800, 93.200)` to
  `(112.100, 93.400)` and retargets its local `VBAT_SENSE` and GND endpoints,
  closing the divider-pocket clearance row plus two nearby mask rows without
  touching shell-bound placements, the U4 land-pattern cut, BOM values, or
  schematic parity. KiCad CLI `10.0.2` then verified at `DRC=33`,
  `unconnected=0`, schematic-parity `0`, with no current shorting or courtyard
  bucket.
  This follow-on keeps the RT9080 part, pinout, `U4` placement, and
  source-controlled footprint name fixed while shrinking that local U4 land
  pattern from `0.45 x 0.80 mm` pads to `0.40 x 0.78 mm` pads. KiCad CLI
  `10.0.2` then verified at `ERC=0`, `DRC=32`, `unconnected=0`,
  schematic-parity `0`, with no current shorting or courtyard bucket.
  This follow-on removes the onboard `R11` `CHRG_STAT` pull-up and its local
  `VREG_3V3` spoke while keeping `TP1` as a fixture-observed TP4054 status
  pad. A fixture must provide a pull-up if charger status is measured.
  This follow-on moves only `TP1` and its local `CHRG_STAT` segment from
  `(116.100, 105.000)` to `(116.000, 104.000)`, keeping the fixture-observed
  status contract while removing one net DRC row. KiCad CLI `10.0.2` now
  verifies at `ERC=0`, `DRC=30`, `unconnected=0`, schematic-parity `0`, with
  no current shorting or courtyard bucket.
  This follow-on removes the active onboard charge-gate island from this first
  P0: `Q1` becomes a non-BOM copper VBUS service jumper, `R4`/`Q2`/`R6` drop
  from the active BOM and schematic, `GPIO10` is marked no-connect, and
  TP4054 `VCC` is fed directly from fixture `VBUS_5V`. The local U4 GND via is
  moved to `(112.000, 102.700)` so the cut does not reopen shorting. KiCad CLI
  `10.0.2` now verifies at `ERC=0`, `DRC=27`, `unconnected=0`,
  schematic-parity `0`, with no current shorting, dangling, or courtyard
  bucket.
  This follow-on moves the `R14` / lower service-shield GND leg from F.Cu to a
  B-side via pair between `(100.880, 101.500)` and `(100.650, 104.100)`. That
  clears the local `VBUS_5V` crossing without moving `J1`, `R13`, `R14`, `SW1`,
  the fixture-fed service jumper, or shell CAD anchors. KiCad CLI `10.0.2` now
  verifies at `ERC=0`, `DRC=26`, `unconnected=0`, schematic-parity `0`, with no
  current shorting, dangling, or courtyard bucket.
  This follow-on moves only the fixture-observed `TP1` pad and its local
  `CHRG_STAT` endpoint from `(116.000, 104.000)` to `(109.800, 101.600)`,
  shortening the charger-status spur beside `U3` without adding an onboard
  pull-up, MCU consumer, shell change, service-anchor move, or BOM change.
  KiCad CLI `10.0.2` now verifies at `ERC=0`, `DRC=23`, `unconnected=0`,
  schematic-parity `0`, with no current shorting, dangling, or courtyard
  bucket.
  This follow-on replaces the direct `R7`-to-`J2` `VBAT_PROTECTED` diagonal
  with a front-layer battery-service dogleg through `(107.500, 92.400)` and
  `(107.500, 95.300)`, keeping `J2`, `R7`/`R8`, the fixture-fed service
  jumper, shell CAD anchors, BOM, and schematic netlist fixed. KiCad CLI
  `10.0.2` now verifies at `ERC=0`, `DRC=21`, `unconnected=0`,
  schematic-parity `0`, with no current shorting, dangling, hole-clearance, or
  courtyard bucket.
  This follow-on moves C8, the MCU `VREG_3V3` decoupler, from
  `(118.450, 94.950)` to `(118.450, 94.700)` and retargets only its local
  `VREG_3V3` and GND endpoints. U1, SW1, J2, the battery-service dogleg,
  shell CAD anchors, BOM, and schematic netlist stay fixed. KiCad CLI `10.0.2`
  now verifies at `ERC=0`, `DRC=20`, `unconnected=0`, schematic-parity `0`,
  with no current shorting, dangling, hole-clearance, or courtyard bucket.
  This follow-on then moves only the long `VBAT_SENSE` ADC leg onto a
  via-assisted B-side escape between `(116.600, 93.250)` and
  `(118.550, 96.850)`, and bends the local C8 GND return through
  `(119.200, 95.300)` before U1 `GND1`. U1, SW1's shell-bound click coordinate,
  C8, J2, the off-board service anchors, PAW3204 aperture, antenna
  keep-out, active BOM contract, and schematic netlist stay fixed. KiCad CLI
  `10.0.2` now verifies at `ERC=0`, `DRC=17`, `unconnected=0`,
  schematic-parity `0`, with no current shorting, dangling, hole-clearance, or
  courtyard bucket.
  This follow-on then removes the long front-layer U4-to-U1/C8 `VREG_3V3`
  diagonal, reuses the existing sensor-rail via at `(114.900, 102.900)`, adds
  one U1-side via at `(118.000, 94.550)`, and lands back at U1 `3V3` with a
  short F.Cu hop. U1, SW1's shell-bound click coordinate, C8, J2, the
  off-board service anchors, PAW3204 aperture, antenna keep-out, active BOM
  contract, and schematic netlist stay fixed. KiCad CLI `10.0.2` now verifies
  at `ERC=0`, `DRC=15`, `unconnected=0`, schematic-parity `0`, with no current
  shorting, dangling, hole-clearance, or courtyard bucket.
  This follow-on then moves only the B-side `SENSOR_LED_KIT` return column from
  `x=115.600` to `x=116.000`, clearing the local `VREG_3V3` clearance row. U1,
  U2, SW1's shell-bound click coordinate, C8, J2, the off-board service
  anchors, PAW3204 aperture, antenna keep-out, active BOM contract, and
  schematic netlist stay fixed. KiCad CLI `10.0.2` now verifies at `ERC=0`,
  `DRC=14`, `unconnected=0`, schematic-parity `0`, with no current shorting,
  dangling, hole-clearance, or courtyard bucket.
  This follow-on then re-probes the live `DRC=14` U4/power/sense/service
  corridor without moving `J1`, `J2`, `SW1`, `U2`, the antenna keep-out,
  off-board service anchors, the fixture-fed charge-service jumper, shell-bound
  placements, or the active BOM contract. USB data-pair doglegs, U4 GND
  doglegs, `SENSOR_LED_KIT` column moves, and `NTC_SENSE` via/dogleg escapes
  either tie the current count or reopen shorting, extra clearance, solder-mask,
  dangling, or hole-clearance debt, so no PCB geometry or footprint change is
  retained.
  This follow-on then removes the non-BOM `TP_LEDKIT` test pad and its B-side
  `SENSOR_LED_KIT` spur instead of moving that spur again. U2, the PAW3204
  aperture, `J1`, `J2`, `SW1`, off-board service anchors, fixture-fed
  charge-service jumper, antenna keep-out, active BOM contract, and shell-bound
  placements stay fixed; U2 pin 5 is now an explicit schematic no-connect and
  no-net PCB/source-footprint pad. KiCad CLI `10.0.2` now verifies at `ERC=0`,
  `DRC=13`, `unconnected=0`, schematic-parity `0`, with no current shorting,
  dangling, hole-clearance, or courtyard bucket.
  This follow-on then promotes the board to a documented four-layer stackup and
  moves only the long via-to-via `VREG_3V3` support span from `B.Cu` to
  `In1.Cu`. `J1`, `J2`, `SW1`, `U2`, the PAW3204 aperture, off-board service
  anchors, fixture-fed charge-service jumper, antenna keep-out, active BOM
  contract, shell-bound placements, and schematic netlist stay fixed. KiCad CLI
  `10.0.2` now verifies at `ERC=0`, `DRC=11`, `unconnected=0`,
  schematic-parity `0`, with no current shorting, dangling, hole-clearance, or
  courtyard bucket.
  This follow-on then moves only the local `USB_D+` service span from
  `(109.200, 105.650)` to `(120.800, 105.650)` onto `In2.Cu` with two
  board-rule vias. `J1`, U1, U4, C2, NTC1/R3, shell-bound placements, off-board
  service anchors, fixture-fed charge-service jumper, antenna keep-out, active
  BOM contract, and schematic netlist stay fixed. KiCad CLI `10.0.2` now
  verifies at `ERC=0`, `DRC=10`, `unconnected=0`, schematic-parity `0`, with no
  current shorting, dangling, hole-clearance, or courtyard bucket.
  This follow-on then reuses the existing `USB_D-` endpoint vias and moves only
  their via-to-via span from `B.Cu` to `In1.Cu`. `J1`, D1, U1, service anchors,
  shell-bound placements, antenna keep-out, active BOM contract, schematic
  netlist, and the retained U4/C2/NTC pocket stay fixed. KiCad CLI `10.0.2` now
  verifies at `ERC=0`, `DRC=9`, `unconnected=0`, schematic-parity `0`, with no
  current shorting, dangling, hole-clearance, track-width, or courtyard bucket.
  This follow-on then keeps the local `NTC_SENSE` divider junction on `F.Cu`,
  moves the long U1 ADC span to `In2.Cu` through board-rule vias at
  `(110.600, 106.700)` and `(117.450, 98.450)`, and moves the existing local
  `USB_D+` service span from `In2.Cu` to `In1.Cu`. The service anchors,
  fixture-fed charge-service jumper, shell-bound placements, antenna keep-out,
  active BOM contract, and schematic netlist stay fixed. KiCad CLI `10.0.2` now
  verifies at `ERC=0`, `DRC=6`, `unconnected=0`, schematic-parity `0`, with no
  current shorting, dangling, hole-clearance, track-width, or courtyard bucket.
  This follow-on then replaces the direct U4 VIN-to-EN
  `VBAT_PROTECTED` tie with a widened right-side dogleg around the U4 GND pad
  and away from the local `VREG_3V3` diagonal.
  Inner-layer VBAT diagonals, U4 GND pad-vias, U4 NC/GND pad shrinks, and
  inner/via VIN-to-EN ties were rejected because they reopened shorting,
  hole-clearance, rear-mask, or U2 no-connect-pad debt. The retained dogleg
  keeps the service anchors, fixture-fed charge-service jumper, shell-bound
  placements, antenna keep-out, active BOM contract, and schematic netlist
  fixed. KiCad CLI `10.0.2` now verifies at `ERC=0`, `DRC=4`, `unconnected=0`,
  schematic-parity `0`, with no current shorting, dangling, hole-clearance,
  track-width, solder-mask-bridge, or courtyard bucket.
  This follow-on then re-tests the remaining left regulator-feed cluster and
  retains no geometry. Lower `VBAT_PROTECTED` doglegs, right-side or lower U4
  GND returns, U4 VOUT doglegs, upper-junction VREG inner-layer feeds, and
  small U4 left/right micro-nudges all raise the live board to `DRC=5..19` or
  reopen unconnected, shorting, clearance, mask, or inner-span crossing debt.
  The retained packet therefore stays at `ERC=0`, `DRC=4`, `unconnected=0`,
  schematic-parity `0`.
  This follow-on then executes the recommended two-net layer-partition scratch
  and still retains no PCB geometry. Non-pad U4 VOUT-to-`In1.Cu` hops, U3
  BAT-to-U4 VIN `In1.Cu` hops, and extended `VBAT_PROTECTED` service-span inner
  doglegs either tie the live board at `DRC=4` without improving the retained
  state or raise it to `DRC=5..7` with shorting, clearance, hole-clearance, or
  retained-inner-span debt. The retained packet remains `ERC=0`, `DRC=4`,
  `unconnected=0`, schematic-parity `0`.
  This follow-on then executes the recommended U4 pad-mask/support-footprint
  scratch and rejects it. U4 pad-2 solder-mask-margin and land-shrink probes
  held the live board at `DRC=10`; a custom U4 pad-2 mask/paste aperture raised
  the live board to `DRC=12` by adding solder-mask bridge rows; and a tiny
  extra-via left-service `USB_D-` inner-layer hop raised the live board to
  `DRC=11`. No U4 copper, footprint, or rule change is retained from that
  scratch because none beat the then-retained `DRC=10` state without new debt.
  This follow-on then executes the coupled C2/NTC/R3 support-topology scratch
  and rejects it. A lower `NTC_SENSE` dogleg raised the live board to `DRC=13`,
  an offset inner-layer `NTC_SENSE` hop tied the count but reopened current
  shorting, a rotated C2 support placement raised the live board to `DRC=11`,
  a right-shifted NTC/R3 junction raised the live board to `DRC=15` with
  shorting rows, and narrowing the C2 VBAT spur raised the live board to
  `DRC=11` by violating the `0.20 mm` track-width rule. No C2, NTC, R3, trace,
  footprint, or rule change is retained.
  This follow-on then executes the coupled U4/C2/NTC/R3 micro-placement scratch
  and rejects it. Isolated U4 right/up/down nudges raised live DRC to
  `13..14`, the coupled U4+C2/VBAT/GND upward retarget raised live DRC to
  `13`, and the full U4+C2+NTC/R3 upward support shift raised live DRC to `15`.
  No U4, C2, NTC1, R3, endpoint, or footprint-placement change is retained.
  The U4/C2 core follow-on scratch is not retained. C2-only endpoint moves and
  C2 pad-size probes held `DRC=20` or traded the C2/`USB_D+` clearance row for
  a new `NTC_SENSE`/`USB_D+` crossing. Coupled U4 VIN/EN/VOUT/GND moves, C2
  moves, U4 NC/GND pad refinements, and U4 GND-via relocations either held
  `DRC=20` or reopened shorting, hole-clearance, unconnected, or extra mask
  debt.
  The coupled C2/`NTC_SENSE`/`USB_D+` follow-on scratch is also rejected.
  C2-lowered variants, C2 pad-1 and paired-land shrink variants, local
  `NTC_SENSE` junction sweeps, local `USB_D+` front/B-side lane retargets, and
  via-assisted `NTC_SENSE` escapes either tied `DRC=20`, rose to clean
  `DRC=21+`, or reopened current shorting rows; no `DRC<20` topology is
  retained.
  This follow-on then keeps the fixed service anchors, fixture-fed
  charge-service jumper, shell-bound placements, antenna keep-out, active BOM
  contract, schematic netlist, retained NTC/USB inner spans, and C2 placement,
  while rerouting U4 VOUT through the existing R3/VREG upper lane and
  shortening the paired U4 VIN/EN dogleg from `x=115.500` to `x=114.250`.
  A right-shifted VREG-via continuation rose to `DRC=10`, and a lower U4
  GND-via move rose to `DRC=7`; both reopened shorting, hole-clearance, sliver,
  click, NTC, or extra clearance debt. The retained board verifies at `ERC=0`,
  `DRC=3`, `unconnected=0`, schematic-parity `0`, with no current shorting,
  dangling, hole-clearance, track-width, solder-mask-bridge, or courtyard
  bucket.
  This follow-on then moves the long `VBAT_PROTECTED` service-feed diagonal
  from the U4 VIN junction onto `In1.Cu` from the C2 VBAT node. The retained
  dogleg uses board-rule vias at `(113.400, 105.100)` and `(108.100, 95.300)`
  plus an inner bend at `(110.600, 104.900)`, keeping the fixed service anchors,
  fixture-fed charge-service jumper, shell-bound placements, antenna keep-out,
  active BOM contract, schematic netlist, C2 placement, top-lane U4 VOUT escape,
  and `x=114.250` VIN/EN dogleg fixed. Front-layer and straight inner-layer
  variants reopened shorting, mask, or extra clearance debt. This follow-on then
  finishes the local `VBAT_PROTECTED` corridor by bending the U3-to-U4/C2 front
  leg through `(111.200, 103.050)` and reshaping the C2-node `In1.Cu`
  service-feed leg through `(111.000, 105.000)` / `(109.800, 101.000)`, clearing
  the U4-side and U3-side GND-via clearance rows without moving `J1`, `J2`,
  `SW1`, `U2`, the antenna keep-out, service anchors, shell-bound placements,
  or the active BOM contract. The retained board verifies at `ERC=0`, `DRC=0`,
  `unconnected=0`, schematic-parity `0`, with no current shorting, dangling,
  hole-clearance, track-width, solder-mask-bridge, clearance, crossing, or
  courtyard bucket.
  The earlier local reducer scratch remains rejected for broad C8 rotation,
  pad-shape, front-layer dogleg, and B-side GND-return variants; the retained
  C8 results in this lane are the coordinate nudge above plus the local
  GND-return dogleg paired with the `VBAT_SENSE` via-pair escape. U4
  NC/GND pad and GND-via variants; `VREG_3V3`, `VBAT_PROTECTED`, and
  `NTC_SENSE` endpoint-junction moves; `SW1` dome-ring pad-shape variants; and
  a USB service-pair sanity check either held `DRC=23` or reopened shorting,
  dangling, hole-clearance, unconnected, or extra clearance/mask debt.
  The placement-level four-layer scratch is rejected too. Moving only
  non-shell-bound support parts while keeping `J1`, `J2`, `U1`, `U2`, `SW1`,
  the PAW3204 aperture, antenna keep-out, outline, and first-board BOM/netlist
  fixed returned non-library `DRC=127` with `unconnected_items=32` when the old
  route geometry was retained, and non-library `DRC=137` with
  `unconnected_items=36` when the worst power diagonals were replaced on inner
  layers. Full via-per-pad four-layer reroutes across three support-placement
  variants returned non-library `DRC=549..573` with `unconnected_items=74..75`.
  No fixed-anchor placement-level four-layer topology is retained.
  The first envelope scratch is rejected too. Coordinated scratch moves for the
  service edge, `J1`, `J2`, `SW1`, and support parts returned non-library
  `DRC=149..157` with `unconnected_items=49..50`, `shorting_items=17..21`, and
  a reopened courtyard row when the old route geometry was retained. Generated
  bus reroutes for the same envelope candidates returned non-library
  `DRC=307..317` with `unconnected_items=18`, `shorting_items=88..92`, and the
  same courtyard debt. No same-BOM/netlist envelope topology is retained.
- Later-board allocation decision for `CHRG_STAT` only if charger status needs
  to become production firmware behavior; this board pass keeps it fixture-only
  with no onboard pull-up, MCU GPIO, or firmware config symbol
- Later-board allocation decision for PAW3204 `SENSOR_NRESET` or
  `SENSOR_MOTION_N` if bench evidence shows the first optical board needs
  firmware reset control or optical motion wake
- Track the live ERC/DRC against the routed PCB; current snapshot lives in
  [kicad/CURRENT-VIOLATIONS.md](kicad/CURRENT-VIOLATIONS.md) and is
  regenerated by `scripts/verify-firmware-local.sh --kicad-only`
- Keep [kicad/FABRICATION-OUTPUTS.md](kicad/FABRICATION-OUTPUTS.md) as the
  local generated-output review note. Its active-BOM/POS review now avoids the
  warning-bearing KiCad schematic BOM export; the source-controlled active BOM
  remains [hardware/bom/R30-OLED-NONE-NONE.csv](../../bom/R30-OLED-NONE-NONE.csv),
  and the current review has no open rows. Keep the ring annex-only until
  physical fit/stackup evidence and
  [kicad/BOARD-HOUSE-OUTPUT-CONSTRAINTS.md](kicad/BOARD-HOUSE-OUTPUT-CONSTRAINTS.md)
  are checked
- Confirmed service fastener size and whether limited-dexterity repair needs a
  captured-hardware follow-up instead of loose screws
- Confirmation that the larger top PCB pod still preserves the active `~$9`
  ring intent after printable wall thickness, fasteners, and service features
  are costed

## Required First-Hardware Evidence

- Real stackup fits the height budget from
  [docs/PROTOTYPE-SPEC.md](../../../docs/PROTOTYPE-SPEC.md)
- Battery selection still satisfies
  [docs/BATTERY-SAFETY.md](../../../docs/BATTERY-SAFETY.md)
- Shell can be opened and reclosed without destroying the battery bay, sensor
  mount, or antenna keep-out
- Battery can actually leave the bay through the service opening without lead
  pinch, shell cracking, or forced service-fixture removal first
- Board can be removed after lid removal without prying on service pads, antenna
  end, or dome-switch contacts
- Record package-closure evidence in [STACKUP-VERIFY.md](STACKUP-VERIFY.md)
  before starting secondary ring or puck hardware
