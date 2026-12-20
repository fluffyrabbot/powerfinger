<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# P1 acceptance record

[Design choices and cost](README.md) · [Drawings and service](ELECTRICAL.md) · [Fixture](fixture/README.md)

**Current decision — hold.** No hardware results have been entered. Copy this record for each specimen. Record revision, board ID, assembly and lot, head, harness, instruments and calibration, build profile and hash, operator, date, raw evidence location, result, exceptions and disposition. Record fail, unknown and skipped outcomes. Never treat an empty box as success. A change of suffix, package, cable, geometry, cell or process reopens affected checks.

## Before spending

- [ ] Run `scripts/verify-firmware-local.sh --all` and [the independent plot review](README.md#reproduce-locally) with `--cam` on the same clean revision. Keep the reports, source revision and checksums. Confirm no unreviewed files, approvals or participant data are in the packet. The review ZIP is not an order.
- [ ] Establish whether a supported hand position, independent switch site and ready escape are feasible with known equipment. A donor or even an ordinary mouse can identify a failed task setup. Preserve those observations independently of product evidence.
- [ ] Reconcile all supplier drawings, pin-one marks, body and lead tolerances, reel rotation, paste reduction, polarity and allowed reflow. Confirm 1.0 mm finished stack and tolerance, copper weight, mask alignment, minimum webs, solderability, via tenting, hole and outline tolerances, edge quality, panel rails and depaneling forces. The board has no integral handling rails. Add fiducials and tooling to a reviewed panel when required. Establish safe test access and verified J4 alignment.
- [ ] Check [the two-board brief](BENCH-DFM.md) against the [process limits](SOURCING.md#process-checks-before-quoting). Get a routed panel or carrier proposal with clearance for U1's overhang. Require a contact finish specification, retainer drawing and a clear, inspected Ø0.41 plated vent. Check [stroke and independent stop clearances](fixture/README.md#thickness-and-hard-stops) per switch. Verify the Ø0.25 circuit vias are tented and the six J4 service pads are bare.
- [ ] Inspect top and bottom plots, copper returns, unloaded pads, paste, edge cuts and drill coordinates in an independent viewer. Verify no implicit drill merging. Confirm 40, 27, 7 and 5 plated holes respectively for core, light, axis and contact. All four have zero nonplated drill hits. LIGHT additionally needs the optical window and two circular clip openings routed from Edge.Cuts. Check the module overhang and keep-out, real assembled dimensions and cable paths. Check the CONTACT flat finish, vent and actual force/retainer drawing.
- [ ] **LIGHT hold.** Complete the [optical geometry and source records](SOURCING.md) and retain the results. Obtain the exact TJ3L pin and mounting drawing, serial timing, lens/clip stack, optical reference, through-cut drawing if required, emitter bin and pulse limits. Compare an actual matched kit to the 1:1 sheet after measuring both 50 mm references. A print is a gross check only. Resolve orientation, clearances, standoff, working distance, shielding and current before a PCB run. If the kit remains unavailable use the donor for comparison and leave LIGHT on hold.
- [ ] **AXIS hold.** Confirm distinct A2 and B2 order codes and addresses, physical die location, diametric magnet and retention, nonmagnetic shaft, torque and clearance. Verify no nearby medical-device risk before allowing magnets into the test area. No loose magnets or hand-mounted experiment.
- [ ] Verify two acceptable sources or record the unresolved dependency for every line, including the optical kit and matched mechanics. Enter actual per-variant quotes with minimums, fixtures, freight and assembly separated. Require complete fitted cost ≤ $15 for the lowest-cost ring and ≤ $25 per other variant. If a route fails, keep it on hold. No sharing or salvage assumption removes a cost from a complete wireless-device claim.
- [ ] Record a specific release decision per coupon. If approved later, start with **one** shared core and passive contact, use a switch in place of the contact if already available, and add only a verified head. Do not make three complete boards or duplicate unproven modules.

## After an explicit fabrication decision, off body only

### 1. Cold inspection

- [ ] Compare population to `parts.csv` and the correct assembly CSV, including X versus Y. Inspect hidden joints, adjacent pads and solder balls with appropriate equipment. Confirm polarity and the bare antenna region. Verify every J1–J4 pad and tail with the unpowered continuity sheet, then strain-test each cable. Check insulation against neighbouring conductors and exposed surfaces.
- [ ] Confirm no hard short across PACK, VIN, V3, VHEAD or VDDA to GND, accounting for capacitors. Verify gate pull-down, divider, strap resistances, input polarity, head-off state and dry switches with a meter. Check LIGHT 7 and 8 are separate. Check neither switch carries a foreign voltage. Connect one primary path at a time.
- [ ] Confirm core U1.18 → R4 → J2.3 and U1.21 → R5 → J2.4, each through 47 Ω. U1.20 must be open. Check the module has default debug routing before using GPIO4 and GPIO7.
- [ ] Measure both dry-contact loops, open leakage and cable capacitance.
- [ ] Keep the enclosure open, supported and accessible to the disconnect. No person, battery, charger, hub power, USB power or powered programming output connected.

### 2. Current-limited simulator and service

- [ ] With the head and UART absent, hold EN low at J4.2. Use the isolated 4.00 V simulator on J1 with a low inspection limit (start at 20 mA while reset is held). If current limit persists beyond inrush, polarity is wrong, or parts heat, disconnect immediately. Check Q1 drop from J1.1 to C1+, regulator input, V3 at C2/C4, VSENSE at C5 and VHEAD at J2.1. Verify V3 near 3.3 V and VSENSE near half VIN. VHEAD should be off.
- [ ] Release EN only after cold and reset checks. Use a documented current limit suitable for startup, constrained by verified wiring, simulator and component capabilities. Allow for a 500 mA-capable module supply, transient demand and the head. Stop on brownout, abnormal heating or rail violations. Scope the module at the decoupler and the head simultaneously during startup, radio bursts, load steps, shutdown and recovery. Require V3 within 3.0–3.6 V and each live peripheral within its own range. Check strapping, signal voltages and discharge independently of firmware readings.
- [ ] Verify UART0 idle level, boot and reset access per [J4](ELECTRICAL.md). Only a 3.3 V logic interface gets connected. Do not drive into an unpowered board. Label each controller by loaded image. Power off before fitting/changing any head. Resolve the head type before applying power.
- [ ] On the powered simulator check low ≤0.25 V3 and high ≥0.75 V3 at the GPIO sides of R6 and R7, including cable flex, slow release, hold, sleep and wake. Record margin and release time. Check for false clicks during RF operation. Require separate system-level ESD testing.
- [ ] Use the simulator to characterize the calibrated divided reading at multiple VIN values up to 4.20 V, including the cutoff region. Compare VIN at C1 against logged VIN, verify measured uncertainty and rail margin against the [model](ELECTRICAL.md). Check the low/failed ADC path with safe controlled inputs or host faults. The **reported** threshold is 3.70 V. Stop a sweep before any actual rail violates its limit even if firmware still runs. Never apply an overvoltage to test rejection.
- [ ] Confirm low or unreadable supply inhibits activity, the head turns off, there is no repeated wake loop or persistent back-power through data and UART, and a deliberate restart on normal supply recovers. Verify current separately for disconnected, advertising, connected idle, active, failed head, held switch, sleep and cutoff. Record current peaks, average, duty and temperatures. A percentage display or elapsed run is insufficient for a battery decision.

### 3. Run one head at a time

| Build name in the verifier | Actual load | Expected behaviour |
|---|---|---|
| `light-bench` | LIGHT, or no head to inspect primary | UART0 trace. No BLE |
| `pen-axis` | AXIS A2 only | UART0, X-only movement. No BLE |
| `pen-bench` | AXIS A2 **and** B2 | UART0, both shafts. No BLE |
| `ring-p1` | LIGHT | BLE mouse, GPIO5 wakes, primary button |
| `puck` | LIGHT | BLE puck, GPIO5 wakes, primary button |
| `pen` | Parallel A2/B2 | BLE pen, GPIO5 primary, GPIO1 secondary, either wakes |
| `ring`, `ring-generic`, `hub` | Different hardware | R30, simulated generic ring, separate S3 receiver. Never load on P1 |

For the three service builds the runtime emits `P1T1` records on UART0 at 460800 8N1. Connect only receiver and reference ground. Start a local raw capture before reset, do one marked exercise, release, let it settle and end immediately after a complete line. Retain the original. Repeat from frame zero for each exercise. Data are counts **before** user gain and suppression. Console timing changes the sample cadence.

```sh
scripts/verify-firmware-local.sh --firmware-only light-bench pen-axis pen-bench
python3 scripts/p1_trace.py stationary.log --head light --test idle
python3 scripts/p1_trace.py clockwise.log --head x --test x+
python3 scripts/p1_trace.py reverse-y.log --head xy --test y-
python3 scripts/p1_trace.py tip.log --head xy --test secondary
```

Tests are `inspect`, `idle`, `x+`, `x-`, `y+`, `y-`, `primary`, `secondary` and `stroke`. Use the marked positive direction, which may differ from clockwise. Take at least 50 consecutive records. The strict idle check requests zero raw counts and presses as a noise diagnostic. It is independent of the host jitter threshold. Button tests count one debounced down and one up. An unplugged or faulty head still permits switch inspection, with sensor issues preserved and a nonzero overall result. Interruptions, reset or corrupt records invalidate continuity. Keep the file and investigate. A clean log cannot prove a complete human task, actual direction, elapsed latency, absence of analogue faults or end-of-file completeness.

Record order is `P1T1, head (0 optical / 1 X / 2 XY), frame, sample ms, last VIN mV, pressed mask, settling mask, HAL status, dx, dy, quality` then two groups of `raw X, raw Y, angle ×16, status, device error`. Bit 0 of switch masks is primary and bit 1 secondary. Optical uses the first group's motion byte and signed deltas. Unused fields are zero. The decoder checks the default mapping, 64 MiB maximum file size and a 1,024-byte line limit.

- [ ] **LIGHT.** Shield the optic and verify VDDA, emitter polarity and current waveform against actual component limits. Confirm ID 0x30, revision high nibble 0xD, register access and reset. Check stationary noise, surface quality, lift, set-down, diagonal strokes and both signs of each axis with a marked guide. Default horizontal equals minus raw Y and vertical equals minus raw X. Check up, right, down and left in turn. Verify physical mapping before adjusting orientation flags. Explicitly check small deliberate motion, fast overflow and sensor resets.
- [ ] **AXIS X.** Verify TI manufacturer 0x5449, device version 2 and address 0x35. Check changing conversion count, ready, diagnostics, 400 kHz levels and rise ≤ 300 ns. At several measured gaps, check all 24 indexed positions, rest and slow rotation both ways. Verify that the counter advances exactly one set per trigger including 7 to 0. Compare reported angle change with the independent atan2 of the raw XY field. The decoder takes the better of the two consistent axis orientations over the sweep and flags a maximum residual over 2° as a provisional data-coherence screen. Measure absolute mechanical angle independently. Require field radius between 4,096 and 30,000 raw units, no diagnostic, unexpected reset, missed sequence or gap over 12 ms. One **physical** turn should yield ±240 counts within one count at default gain. Recheck at slower movement, through rollover, reversal and after lifting away. No jump on reacquisition.
- [ ] **Both shafts.** Repeat with Y at 0x22. Move each shaft alone in both directions with the other fixed. Check the stationary axis stays within one count of total travel for the single-turn screen. Test simultaneous rotation and cross-coupling. No movement from a stationary field. Require correct stops on bad frames, then a fresh baseline for both axes. Keep the ball mechanism out until these results repeat. For a later coupled test measure shaft angle against actual travel, diagonal error, reversal slip, required force, return, contamination and cleaning.

**Closed carriage, later experiment only.** Follow [the guarded assembly](fixture/README.md#coupled-ball-carriage) only after individual and paired shaft measurements pass. For each straight stroke enter independent guide displacement, both measured sleeve diameters, the signs observed for positive physical motion in X and Y, and an endpoint tolerance chosen **before** the capture. The example specifies a 40 mm +X stroke with X decreasing and Y increasing under their respective positive calibration movements. Its 1 mm limit is illustrative.

```sh
python3 scripts/p1_trace.py stroke.log --head xy --test stroke --move-mm 40 0 \
  --sleeves-mm 6 6 --directions -1 1 --tolerance-mm 1
```

Repeat for both directions on both axes and diagonals, including slow starts. Preserve the signed error along the guide, lateral error, travel against the net direction, measured breakaway force, sleeve runout and surface. Check individual samples and paired reversals. A matching endpoint can hide intermittent slip. Compare the six surface specimens separately. Stop on binding, escape risk, interference or unexplained counts. No assembly is authorized by these examples.

### 4. Radio, access and recovery

- [ ] Switch to the matching non-capture image. Check pairing, button-only operation with the head absent at boot, motion at small and large gain, rapid taps, long holds, both-button combinations on pen, sustained drag, lift and deliberate release. Pressing and holding during reset, sleep wake or reconnection must never create a click on the new link. Require the **next** intentional press and release to work. Disconnect while held and verify a released host state.
- [ ] Log 15 ms normal and requested 7.5 ms active BLE intervals, actual negotiated result, host settings, radio orientation and interference. Measure end-to-end latency on real hosts, including click-only operation during failed-head retries. The 4 ms optical and 2 ms magnetic delay settings exclude transfer and conversion times. They are not latency guarantees. Initial startup waits for the rail and sensor. During retries the switch loop runs between both settling steps. Check for lost or delayed clicks while the head is absent and during reprobes. Verify the watchdog and the 1, 2, 4, 8, 16 second delay sequence capped at 16 until a normal read succeeds.
- [ ] Observe sleep entry, head shutdown, wake and reconnect after the advertising window and idle timeout. GPIO5 wakes optical forms, both physical switches wake the pen. There is no motion wake device. For [wake on a switch change](ELECTRICAL.md#wake-from-a-switch) try every open and held combination through advertising expiry. A steady hold must stay asleep. Release one held switch or press the other open switch and expect one wake with no inherited click. Repeat near the entry boundary, with noisy contacts, long holds and an unplugged switch. Confirm cutoff ignores both inputs. Reject unbounded retries or oscillating wake/sleep.
- [ ] Qualify the complete passive comparison fixture independently using the [operator protocol](../../../docs/BENCH-INPUT-COMPARISON.md). Require voluntary release, no sharp edges, pinch points or pressure marks, accessible stop and recorded adjustments. Report each participant's preferred alternative and any incomplete tasks. For a product decision apply the [unchanged gates](../../../docs/GO-NO-GO-RUBRIC.md) to that exact build, with the [surface protocol](../../../docs/SURFACE-TEST-PROTOCOL.md). The demo, donor, unpowered support and wired monitor never qualify a wearable.

## Separate future power decision

No cell is approved by this packet. Require a verified removable protected pack and matching **external** charger, specified peak and continuous current, cold and hot limits, independent fault protection, insulated keyed connections, strain relief, accessible removal and verified temperatures and discharge curves at the real duty cycle. Resolve removal with the user's available assistance. For any later approved configuration, disconnect and remove the pack from the device for supervised charging in accordance with the manufacturer's instructions. Never charge on a person or via the service pins. Reject damaged, swollen or abnormally hot parts and follow local handling guidance. See [Health Canada lithium-ion safety](https://www.canada.ca/en/health-canada/services/household-products/battery-safety/lithium-ion.html). A simulator result, a protected label, or a software threshold alone cannot qualify that system.
