<!-- SPDX-License-Identifier: MIT -->
# Active Lane Checklist

This is the canonical checklist for the current PowerFinger program.

## Scope

- **Lead with the access box and the forearm cuff.** The owner chose them over the
  ring after the [design red team](DESIGN-RED-TEAM.md). The box steadies clicks,
  holds a drag and takes switches for a pointer the person already owns. The cuff
  lets someone point with the forearm when they cannot grip.
- **Test both in the same round.** People who can use no ordinary pointer must not
  wait for the box to be finished.
- **Use stock parts, cardboard and borrowed equipment.** Draw no new board, case or
  printed lever before Gate 4. A stock rotary switch stands in on the bench.
- **No person uses the box before Gate 2 passes.** No person joins a trial without
  consent and independent review.
- Hold the C2 ring, pen and puck, the two-ring pair, the USB hub, R30 and P1. Keep
  their files. The ring has [terms for reopening](GO-NO-GO-RUBRIC.md#held-ring-gates).
  The others have a [recorded verdict](DESIGN-RED-TEAM.md#verdicts).
- Defer the micro stick and dot tracker apart from trying borrowed equipment.
  Continue to defer OCR, motion sensors, haptics, production tooling and remote
  updates.

## Source Of Truth

- Access box: [packet, behaviour and release test](../hardware/box/README.md),
  [firmware changes and their tests](../firmware/box/README.md)
- Forearm cuff: [cardboard version and limits](../hardware/cuff/README.md)
- Trials: [first round](FIRST-ROUND.md) and the
  [offline tasks](../companion/web/comparison/index.html)
- Gate order and pass/fail rules: [GO-NO-GO-RUBRIC.md](GO-NO-GO-RUBRIC.md)
- Why, and what was rejected: [DESIGN-RED-TEAM.md](DESIGN-RED-TEAM.md)
- Local verification flow: [FIRMWARE-VERIFY-LOCAL.md](FIRMWARE-VERIFY-LOCAL.md)

Held designs keep their own records:

- [C2](../hardware/compact/README.md) and its [release checks](../hardware/compact/BRINGUP.md)
- [P1 fixture](../hardware/shared/P1/README.md) and [its comparison protocol](BENCH-INPUT-COMPARISON.md)
- [R30 packet](../hardware/ring/R30-OLED-NONE-NONE/MANIFEST.md),
  [coupon ledger](../hardware/ring/R30-OLED-NONE-NONE/COUPON-RESULTS.md) and
  [firmware config](R30-OLED-FIRMWARE-CONFIG.md)
- [USB hub packet](../hardware/shared/USB-HUB/MANIFEST.md),
  [coupon ledger](../hardware/shared/USB-HUB/COUPON-RESULTS.md) and
  [driver contract](DRIVER-HARDWARE-CONTRACT.md)

If a repo change conflicts with this checklist, the change should be rewritten
or deferred unless the checklist itself is being updated deliberately.

## Verification Contract

The box and cuff have no board in this repository. For work on them run
`scripts/verify-firmware-local.sh --fast`, which covers the offline tasks, host
tests and contracts. For work on the box firmware also run
`python3 scripts/verify_box.py`. It needs [a copy of HID Remapper](../firmware/box/README.md#test),
so it is not part of the other run.

Run the [C2 checks](../hardware/compact/README.md#verification) on compact work.
Run `scripts/verify-firmware-local.sh` for the held designs and existing bench
equipment:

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

The [rubric](GO-NO-GO-RUBRIC.md) defines each pass and stop rule. This is the
work in order. Gates 1 and 2 may run side by side.

### Gate 0 — Claim Freeze

- [x] Owner chose the box and cuff as the first product goal
- [ ] Every public page says so in the same words

### Gate 1 — Is Anything New Needed

- [ ] Have [one conversation](GUIDING-GROUP.md#first-step) with a therapist or loan
      service, then set the pay and invite the [guiding group](GUIDING-GROUP.md)
- [ ] Agree who reviews the trial plan, how people consent, and how those taking part
      outside the group are paid
- [ ] Recruit from both groups, including people with no usable pointer
- [ ] Borrow an adapter that steadies clicks and a battery-free pen tablet
- [ ] Make one [cardboard cuff](../hardware/cuff/README.md#cardboard-version) and
      [check it empty](../hardware/cuff/README.md#check-it-empty)
- [ ] Run the [first round](FIRST-ROUND.md) and publish what people agree to share

### Gate 2 — Every Button Lets Go

- [ ] Assemble the [bench unit](../hardware/box/README.md#assemble-the-bench-unit)
- [ ] Record stock firmware in every case it can run, 1 to 9 and 12
- [ ] Offer upstream the result, then the release changes
- [ ] Repeat on the changed firmware, then on each type of computer

### Gate 3 — Human Control

- [ ] Box and cuff with people, in two sessions, with a borrowed adapter kept in
      the comparison

### Gate 4 — Form And Independent Use

- [ ] People compare box plus cuff against a one-piece tray
- [ ] Draw the board, lever and case only after they choose
- [ ] Lend finished kits through an equipment loan service

## Owner Decisions

All made on 2026-12-29.

- [x] The access box and forearm cuff lead
- [x] Cost rule adopted. [No fixed ceiling](DESIGN-RED-TEAM.md#cost-rule), and every
      form states what the money buys
- [x] An ordinary mouse, trackball, tablet or switch counts as the person's own
      replaceable device if products from two makers work unmodified, with no vendor
      software or account. Tablets stay conditional until two makers' models are shown to work
- [x] The C2, P1, R30 and hub boards are frozen, apart from corrections, safety notes
      and keeping the checks passing
- [x] A small paid [guiding group](GUIDING-GROUP.md) of disabled users and a therapist or
      loan-service person

Still to set: the guiding group's pay, and who reviews the trial plan.

## Evidence Publishing Rules

- Update the governing docs with measured values and pass or fail outcomes
- Keep failed, unfinished and skipped trials. Never publish only the best person.
  Publish a person's results only with their agreement, and say how many withheld
- Keep names and identifying details out of the repository
- Do not turn deferred work into active scope until the current gate order is
  explicitly cleared
