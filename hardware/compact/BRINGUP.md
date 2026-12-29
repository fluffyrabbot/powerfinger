<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# C2 decision record · HOLD

> **Held.** The [access box and forearm cuff](../../docs/ACTIVE-LANE-CHECKLIST.md) lead.
> Everything below applies only if a C2 form is reopened.

No board has been fabricated or energized. No qualification, purchase,
body use or external submission is approved. These are proposals for
independent review. Advancing a form requires a named reviewer, actual
configuration, outcome and evidence. Keep every failed and skipped result.
Separately record changes to the electrode finish, adhesive, spring,
contact, pack, firmware, mounting, calibration or surface.

## What could be decided if C2 is reopened

1. Compare the [paper outlines](README.md#paper-fit) beside a familiar
   pointer without fastening anything to a person. Ask which position,
   angle and click method they would choose. Stop when asked or if an
   arrangement asks for uncomfortable reach, force or posture. Accept
   rejection of all three. A helper can change the page or enter results.
2. Try the [offline tasks](../../companion/web/comparison/index.html)
   with working equipment. Call this practice. Use the [P1 instrument](../shared/P1/README.md)
   only for controlled comparison of support, height or switch placement.
   Never substitute the fixture's mass, price or results for C2.
3. Validate one supply chain for the **actual** ring first. A positive
   calculation is provisional. The packaged imager and complete protected
   pack together must fit **$6.1339** at the remaining one-device assumptions.
   Collect alternate supply evidence and actual minimums. Recompute the
   [entire fitted BOM](SOURCING.md) when any assumption changes.

## Before authorizing even an unpowered board

| Evidence | Acceptance | State |
| --- | --- | --- |
| Native CAD and independent plots | Clean strict ERC, DRC and schematic parity, pin and placement checks, no unexplained plotted opens or shorts, review polarity, drill and mask dimensions | Local screen only |
| Mechanical screening | No invalid solids or collisions in the sampled configurations and assembly paths, intentional interference controls detected, no hidden external base | Local screen only |
| Radio | Manufacturer resolves U1 row order, antenna and SWD discrepancy for the exact order code, identifies flash, clocks, reset and programming access. Independent schematic and footprint review agrees | Open |
| Optics | Supplier confirms EL-TKIT lifecycle, no-connect pad 9 datum, approved lands, cleaning, emitter limits, surface reference, field of view, ambient conditions, read sequence, supply pulses and power timing | Open |
| Power | Independent review of polarity, cut-off/restart hysteresis, startup and off paths, connector, short exposure, thermal limits and fault shutdown. Safe simulator and independent isolation plan | Open |
| Process | Written stack including finished thickness and mask registration, edge integrity on the 9 mm disc, contact finish, reflow, joint inspection, double-sided support, panel, tab and depanel process | Open |
| Service | Toleranced drawings for loom, protected pack, removable restraint, grip and dry key. Demonstrate access and strain relief without live handling or pouch force | Open |
| Funding | Actual sourced pack, sensor, PCB, dry contacts, retention, cable and enclosure costs within each inclusive fitted ceiling. Show total cash cost and alternatives separately | Open |
| Review | Owner accepts the exact intended experiment and separate spend after review of the remaining risks | Open |

Avoid a speculative three-board order. If the above closes, the ring controller
and point together exercise the tightest budget and separate optics without
buying a hub. If the ring fit is rejected or quotes fail, retain that result.
A separately qualified puck can still address unretained use. A pen can
remain viable even when a ring source is over budget.

## Future bench progression

**Stop at the first unresolved prerequisite.** No release is inferred from a
check mark in a report. Use a qualified lab, a current-limited simulator
and a physical emergency disconnect independent of software. The
[electrical notes](ELECTRICAL.md) explain the assumptions. No pack, skin,
USB feed or charging connection belongs in these tests.

1. **Cold.** Inspect the bare board and orientation against the schematic
   and actual top and bottom views. Measure matching nets, isolation of
   adjacent nets, factory-site clearance, rails, J1 polarity, SWD reference,
   contact returns, resistance of each loom leg, mask and insulation.
   Ensure test fixtures cannot touch two pads or load the sensor.
2. **Inert mechanical fit.** Record actual thickness, electrode height,
   gap, travel, release, spring and contact load curves. Reject pressure
   on the pack gauge, tight exits, trapped fingers, blocked windows,
   sharp edges, loosened keepers, deformed liners or missing service access.
   Confirm open release under off-axis lift, drag, grime, wear and creep.
   Verify the switch stays open at rest even as the seat closes. Retain
   the failed-force and travel bounds for the next iteration.
3. **No imager.** Only with electrical review, verify isolation and
   shutdown with U5 absent first. Review the open board on an insulating
   fixture. Verify V3 startup, sleep, faults, controlled load steps, reverse
   isolation, repeated slow ramps, rebound and temperature. Confirm J4.1
   is sense only and J4.3/.4 follow the verified module. The
   [locked image](../../firmware/compact/README.md) must keep HEAD inactive
   at boot, on switch edges, in idle, on BLE events and after reset.
4. **Dummy load.** With optical power physically excluded, qualify the
   switched rail and both contacts at tolerance. Measure current, actual
   inrush, R2 heat and protection against expected faults under an
   independently limited test plan. Verify HEAD discharge, no back-power
   through IO, interruption during a transfer, rapid reseat, key bounce,
   cable movement, sustained closure, watchdog recovery and off-body
   contact loss. Stop for any unexpected voltage, repeated restart or heat.
5. **Enclosed optical review.** An independent optical safety review must
   establish accessible emission under normal use, lift, case opening
   and single faults before any illuminated trial. Treat 850 nm as invisible.
   Keep the apparatus enclosed and interlocked. Do not rely on the rim,
   a software check or a component label for protection. Consult the
   [FDA laser product guidance](https://www.fda.gov/radiation-emitting-products/home-business-and-entertainment-products/laser-products-and-instruments)
   and applicable local requirements with a qualified reviewer.
6. **Capture only.** Verify the supplier limits at the package, including
   noise, peak and average current, logic levels, bus rise and orientation
   across the intended environment. Confirm the first sample is discarded
   on each seat. Require idle interruption to stop acquisition. Measure
   a stationary interval, straight and diagonal motion, slow strokes,
   reversals, dropout and restarts on a controlled stage with independent
   displacement and timing. Record actual angle, speed, surface and light.
   Verify glass, glossy media and fabrics inside the reviewed setup.
7. **Calibrated host experiment.** Only after an accepted capture record,
   test on an isolated, disposable host context with an independent way
   to disconnect and release input. The [profile](../../firmware/compact/README.md#calibration)
   is required at each session. Confirm the correct device, axes, calibrated
   distance, rest noise, hold over reposition, no false presses, no stuck
   release, no startup motion and recovery across suspend and link loss.
   Record end-to-end latency during active tracking against the under-20 ms
   goal, separate from startup delay, and distinguish suppression from lost
   frames. The continuous-closure timeout is a bench restriction.
8. **Still separate.** Pack and external charger review, protection margins,
   temperature, safe disconnection, enclosure and strain tests, biocompatibility,
   RF compliance, secure onboarding, OS interoperability and human-study
   consent all remain independent. Do not progress to wear on a bench pass.
   Never charge a fitted pack or bypass pack protection.

## Record format

Keep one evidence folder per physical configuration. Identify the board,
revision, measured stack, material lots, firmware hash, session, surface and
instrument calibration. Use anonymous condition IDs. Record outcome as pass,
fail, skipped or unmeasured. Link each conclusion to raw evidence. Preserve
misses, help, early stops and unwanted actions. For controlled experiments
compare primary location, contact force, stable pointing, lift, drag,
orientation recovery and removal. Include fatigue and participant preference
only after independent approval for human work. A faster time cannot
override reported pain or loss of control.
