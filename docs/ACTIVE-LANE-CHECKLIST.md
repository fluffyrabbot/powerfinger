<!-- SPDX-License-Identifier: MIT -->
# Active Lane Checklist

This is the canonical checklist for the current PowerFinger program.

## Scope

- Test whether someone with limited wrist mobility can point, click, hold,
  release and reposition a single compact device. Keep evidence for each form.
  A usable ring remains the first product goal. Add scrolling, pairing and hub
  composition only after there is evidence for one working control.
- C2 contains the sliding ring, self-contained pen and free puck. P1 is a
  separate test fixture for changes of support or switch site. R30 stays off
  body. Keep any roller or magnetic measurements separate.
- Continue to defer camera, OCR, IMU hybrids, piezo haptics, advanced gesture
  sets, production tooling and remote updates.

## Source Of Truth

- [Compact product design](../hardware/compact/README.md), [wiring](../hardware/compact/ELECTRICAL.md),
  [guarded firmware](../firmware/compact/README.md) and [release checks](../hardware/compact/BRINGUP.md)
- [P1 fixture](../hardware/shared/P1/README.md) and [fixture-specific checks](../hardware/shared/P1/BRINGUP.md)
- [Interchangeable comparison fixture](../hardware/shared/P1/fixture/README.md) and [operator protocol](BENCH-INPUT-COMPARISON.md)

- First-test purchasing: [FIRST-TEST-SHOPPING-LIST.md](FIRST-TEST-SHOPPING-LIST.md)
- Ring packet: [hardware/ring/R30-OLED-NONE-NONE/MANIFEST.md](../hardware/ring/R30-OLED-NONE-NONE/MANIFEST.md)
- Ring physical coupon ledger: [hardware/ring/R30-OLED-NONE-NONE/COUPON-RESULTS.md](../hardware/ring/R30-OLED-NONE-NONE/COUPON-RESULTS.md)
- Hub packet: [hardware/shared/USB-HUB/MANIFEST.md](../hardware/shared/USB-HUB/MANIFEST.md)
- Hub physical coupon ledger: [hardware/shared/USB-HUB/COUPON-RESULTS.md](../hardware/shared/USB-HUB/COUPON-RESULTS.md)
- Driver/hardware contract: [DRIVER-HARDWARE-CONTRACT.md](DRIVER-HARDWARE-CONTRACT.md)
- R30 board firmware config: [R30-OLED-FIRMWARE-CONFIG.md](R30-OLED-FIRMWARE-CONFIG.md)
- Local verification flow: [FIRMWARE-VERIFY-LOCAL.md](FIRMWARE-VERIFY-LOCAL.md)
- Gate order and pass/fail rules: [GO-NO-GO-RUBRIC.md](GO-NO-GO-RUBRIC.md)

If a repo change conflicts with this checklist, the change should be rewritten
or deferred unless the checklist itself is being updated deliberately.

## Verification Contract

Run the [C2 checks](../hardware/compact/README.md#verification) on compact work.
The ESP and hub procedures below cover the existing bench equipment.

Run `scripts/verify-firmware-local.sh` for the active-lane verification contract:

1. Verifier regression tests, host unit tests, contract checks, operator
   self-tests, and companion protocol tests pass.
2. Host tests also pass under AddressSanitizer and UndefinedBehaviorSanitizer.
3. The R30 optical, P1 optical and hub profiles build from committed defaults.
4. All ten boards pass strict KiCad ERC/DRC, schematic parity and export checks.
5. For P1 changes use `--all` to cover puck, pen, the three UART measurement
   profiles and the generic development build. Regenerate the P1 review to
   verify the mechanical fixtures, pin registration and placement variants.

Inspect `build-verification/verification.json` for the selected checks and their
results. A fast, firmware-only, hardware-only, or report-only run does not
establish the full contract. These checks do not replace the measured physical
and accessibility evidence required by the gates below. See
[local verification](FIRMWARE-VERIFY-LOCAL.md) for prerequisites and modes.

## Gate Execution Order

### Gate 0 — Claim Freeze

- Prove the optical ring control loop before duplicating a controller or adding the hub
- Use the puck and adjustable grip to compare access. Keep the roller test separate
- Keep deferred features documented as backlog or defensive publication, not as
  active implementation promises

### Gate 1 — Single-Ring Human Control Loop

- Prove browse, click, double-click, drag, and text-selection tasks with one ring
- Review the [optical geometry, contact travel and power records](../hardware/compact/BRINGUP.md)
  before attributing a tracking failure to firmware. Independent safety and
  access review must precede any body contact or human control loop.
- Run the surfaces and metrics defined in [SURFACE-TEST-PROTOCOL.md](SURFACE-TEST-PROTOCOL.md)
- Use the [ring, remote, puck and pen comparison](BENCH-INPUT-COMPARISON.md)
  to distinguish click-placement effects from wearing the ring.
- Publish measured outcomes back into the relevant test/rubric docs rather than
  separate ad hoc notes

### Gate 2 — Ring Package Closure

- Check the [assembled stack](../hardware/compact/MECHANICAL.md) including
  the entire case over the finger, peel release, loom strain, primary force
  and resting height. Verify both lift and click across positions.
- Require measured parts and dimensions for every C2 board. An R30 or P1
  coupon cannot close these checks. Retain those records with their own packets.

### Gate 3 — Safety, Power, And RF Reality

- Replace the [conditional limits](../hardware/compact/ELECTRICAL.md) with
  measurements of the reviewed build, including emitter safety, brownout,
  fault temperatures, active and idle current, and radio use near a hand.
- No C2 charging circuit is fitted. Qualify a removable protected pack and its
  matched, supervised external charging arrangement independently. A failed
  earlier gate precludes wear, regardless of this checklist's section order.

### Gate 4 — Two-Ring Composition

- Prove cursor, left-click, right-click, scroll, and click-drag through the hub
- Verify reconnect, bond-loss recovery, and no stuck-button failures
- Check the hub contract rows in
  [DRIVER-HARDWARE-CONTRACT.md](DRIVER-HARDWARE-CONTRACT.md) before treating USB,
  BLE, or role-state failures as purely software defects
- Close the hub packet using
  [hardware/shared/USB-HUB/FIRST-BOARD-CHECKLIST.md](../hardware/shared/USB-HUB/FIRST-BOARD-CHECKLIST.md)
  and
  [hardware/shared/USB-HUB/CONNECTOR-RETENTION-VERIFY.md](../hardware/shared/USB-HUB/CONNECTOR-RETENTION-VERIFY.md);
  ingest printed-coupon observations into
  [hardware/shared/USB-HUB/COUPON-RESULTS.md](../hardware/shared/USB-HUB/COUPON-RESULTS.md)
  before turning generated worksheet rows into closure state

## Evidence Publishing Rules

- Update existing governing docs with measured values and pass/fail outcomes
- Keep the ring and hub manifests synchronized with the current first-board
  status and linked evidence templates
- Do not turn deferred work into active scope until the current gate order is
  explicitly cleared
