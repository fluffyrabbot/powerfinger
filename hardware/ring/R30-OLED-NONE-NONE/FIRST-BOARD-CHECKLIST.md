<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# R30-OLED-NONE-NONE First Board Checklist

**Disposition.** Engineering review only. Start with a current-limited bench supply and a dummy cell or battery simulator. Keep charging and actual cells disconnected. Use [P1](../../shared/P1/README.md) for new input electronics. Use a separate donor fixture for participant work.

- [ ] With power removed, verify SW1.1 to U1.19 and U2.3 to U1.20. Reject the GPIO8 dome wiring for this firmware.
- [ ] Compare simulated battery voltage, TP4 and reported battery millivolts at boot and during operation. A 3.70 V input should give about 1.85 V on the pad and 3700 mV in diagnostics. Record measured error.
- [ ] With VBUS disconnected and the simulator supplying normal voltage, let a connected ring idle through the 45 s timeout. Measure sleep current. Press and release SW1, verify GPIO wake and reconnection, then verify one deliberate click and release without stuck buttons. Repeat after the advertising window expires. Hold SW1 through reconnection. Require zero button reports for that hold and release, then exactly one press and release for the next deliberate tap.
- [ ] Capture HID traces on the bench with the sensor moving at startup and then held still. Check for sustained drift. At 1× and 2× pointer speed, compare steady taps, small reversals and deliberate drags. Verify that the same physical movement starts a drag at both speeds and that releasing during sensor loss clears the button.
- [ ] Verify the actual U2 marking, staggered lead drawing, pin-one orientation, lens datum and IR emitter assembly with the supplier. Overlay a dimensioned drawing or measured sample on the pad and drill plot.
- [ ] With power removed, inspect isolation between U2 pins 7 and 8. Bring up VDD and measure VDDA separately. Verify emitter polarity and pulsed current. Read register 0x00 = 0x30 and the high nibble of 0x01 = 0xD, then capture signed motion on both axes.
- [ ] Scope U1 EN and the regulated supply during startup, radio transmission and supply removal. With VBUS inserted and removed, verify U5 input and GPIO3 output, including absence of back-power when the board is off. The PCB thermistor is in the electronics pod. Attach an independent fixture probe to the cell and demonstrate that the fixture removes VBUS on overtemperature or sensor failure before using a real cell.
- [ ] Fit the RCG05200N sample and retainer, measure actuator force and travel, check vent clearance and access to release the click. Request separate quotes for populated board, off-board cell/harness and fixture. Record a quantity-specific BOM below the project ceiling before release.


This checklist is the execution contract for the active ring hardware lane.

## PCB Capture And Layout

- [x] Lock the first-board footprint classes for the active lane in
  `kicad/CAPTURE-BINDINGS.md`
- [x] Complete the first routed rigid P0 source at
  `kicad/r30_oled_none_none.kicad_pcb`
- [x] Preserve the module antenna keep-out in the PCB pass and document the
  no-copper/no-component zones
- [x] Validate the charge path around `RT9080-33GJ5`, `20 kohm` charge resistor,
  NTC divider, and fixture-fed VBUS service jumper against
  `docs/BATTERY-SAFETY.md`
- [x] Validate the PAW3204-class sensor placement against the aperture datum in
  the PCB pass
- [x] Backfill schematic symbols to match the PCB pass and clear KiCad DRC
  (current snapshot in `kicad/CURRENT-VIOLATIONS.md`: ERC=0, DRC=0,
  unconnected=0, parity=0 — regenerate with
  `scripts/verify-firmware-local.sh --kicad-only`)
- [x] Generate and review local R30 fabrication outputs from the DRC-clean KiCad
  source; current commands, hashes, archive path, and active-BOM/POS review
  result live in
  `kicad/FABRICATION-OUTPUTS.md`
- [x] Add a board-house output-constraints checklist for the R30 annex so the
  remaining pre-fab blocker is concrete prototype-house intake feedback rather
  than a generic fabrication concern
- [x] Add project-local `PowerFinger` symbols and `PowerFinger_Ring`
  footprints, then wire the sheet-interface labels enough to clear schematic
  ERC
- [x] Populate the MCU/radio and sensor/click sub-sheets with first-pass
  symbol counterparts for `U1`, `U2`, `SW1`, `R5`, `C8`, `C9`, `TP4`,
  `TP5`, `TP3`, and `TP2`; see the sensor sheet for the illuminated optical head
- [x] Reconcile the first-two-sheet electrical parity leftovers: `J2`,
  `TP1`, `R13`/`R14`, and stale schematic-only `C1`/`C3`/`R2`/`R12`
- [x] Model the `J2` `MP1`/`MP2` mounting pads in the local schematic /
  footprint contract so the final schematic-parity rows close cleanly
- [x] Cut the active `Q1`/`R4`/`Q2`/`R6` charge-gate from the first P0 and keep
  `Q1` as a non-BOM fixture-fed VBUS service jumper
- [x] Add `VBAT_SENSE` (`R7`/`R8`) and `VBUS_DETECT` (`R9`/`R10`) divider
  lines to the active BOM CSV
- [x] Add the `R7`-`R10` support parts to the local KiCad schematic and
  PCB so `VBAT_SENSE`/`VBUS_DETECT` are no longer pad-only claims
- [x] Record the packet recommendation for the first rigid P0:
  fixture-controlled charge VBUS, `R7`/`R8` = `100k`/`100k`, and
  `R9`/`R10` = `10k`/`100k`
- [x] BDFL accepted that packet recommendation for the first rigid P0:
  reintroducing an onboard charge-enable switch remains an explicit
  substitution, not a silent equivalent
- [x] Cut the onboard `CHRG_STAT` pull-up from this packet; `TP1` remains a
  fixture-observed status pad and needs an external pull-up if used
- [x] Decide the first-board `CHRG_STAT` contract: fixture-only status for this
  board pass, with no onboard pull-up, no MCU GPIO, and no firmware config
  symbol. Adding a production status consumer is a later board-contract change
- [ ] Prove the `43 x 18 mm` rigid board, off-board service-pad access,
  off-board battery service-loop path, and antenna keep-out fit the current
  shell CAD or revise the shell/board
- [ ] Get vendor or board-house answers for
  `kicad/BOARD-HOUSE-OUTPUT-CONSTRAINTS.md` and regenerate/re-hash outputs if
  their intake requires different Gerber, drill, POS, BOM, stackup, mask,
  paste, or panelization settings

## Mechanical Closure

- [x] Keep `cad/r30_oled_none_none_shell_blank.scad` as a printable lower-shell
  plus service-lid packet, not a monolithic shell
- [x] Replace the generic electronics placeholders with the actual `43 x 18 mm`
  routed PCB datum and a board-sized top pod
- [x] Replace the onboard USB-C opening claim with first-pass left-edge
  off-board service-pad access; do not use the service interface as the
  board-retention feature
- [x] Add a first-pass board retention path using molded side rails, side stop
  lugs, and lid compression pads that become accessible when the service lid is
  removed
- [x] Add a first-pass `SW1` 5 mm dome pocket and top actuator relief so the lid
  does not silently crush the click element
- [x] Add battery harness clearance from the actual `J2` service-pad area plus a
  service-loop relief and top lift window
- [x] Keep the seam honest: nested locating skirt, pry relief, and accessible
  top-side closure hardware rather than glue or one-shot snaps
- [x] Add quick-print OpenSCAD coupon/export modes for service-pad access,
  board rails/stops, lid compression pads, battery harness/service loop, and
  service-lid removal
- [x] Preserve glide-pad pockets and structural rim geometry on the lower shell
- [x] Replace the onboard JST-SH `J2` body with same-net off-board battery
  service pads; the battery must still be replaceable through a harness or
  fixture, not direct cell solder
- [ ] Print/measure the off-board service-pad access, board rails/stops/lid
  pads, dome pocket, battery harness path, and lid removal path against the
  assembled first board or the matching quick-print coupon generated with
  `scripts/generate-r30-ring-fit-coupons.sh`
- [x] Expose the R30 off-board service-pad access and board-retention coupons
  in the combined first-sweep packet:
  `scripts/generate-first-board-mechanical-packet.sh --first-sweep`
- [x] Add a source-controlled R30 coupon-result ingest path:
  `hardware/ring/R30-OLED-NONE-NONE/COUPON-RESULTS.md` plus
  `scripts/ingest-r30-ring-coupon-results.py`, so filled generated worksheets
  can be merged into the checked-in ring evidence lane without ad hoc paste-back
- [ ] Ingest real R30 first-sweep coupon observations into
  `COUPON-RESULTS.md` before changing stackup, manifest, or checklist closure
  state from generated worksheet rows
- [ ] Verify the chosen service fastener path still fits inside the current
  `~$9` ring BOM assumptions
- [ ] Confirm the shell still supports battery replacement without destructive
  rework, service-fixture removal, antenna disturbance, or glide-rim
  disturbance
- [ ] Decide whether limited-dexterity repair needs captured screws or another
  no-loose-hardware service-lid follow-up

## Bring-Up Evidence Required Before Secondary Variants

- Complete [STACKUP-VERIFY.md](STACKUP-VERIFY.md)
- Link assembled board / shell observations from `MANIFEST.md`
- Record which seam and battery-service assumptions survived the first build,
  and which did not
- Keep the packet honest if any item remains provisional or fails
