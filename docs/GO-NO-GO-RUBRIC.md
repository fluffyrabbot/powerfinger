# Go / No-Go Validation Rubric

Concept-soundness and productization gates for PowerFinger. This document turns
the existing design, firmware, safety, and regulatory docs into a blocking
validation sequence.

References:
- Active lane checklist: [ACTIVE-LANE-CHECKLIST.md](ACTIVE-LANE-CHECKLIST.md)
- First round of trials: [FIRST-ROUND.md](FIRST-ROUND.md)
- Access box: [hardware/box](../hardware/box/README.md)
- Forearm cuff: [hardware/cuff](../hardware/cuff/README.md)
- Why these two: [DESIGN-RED-TEAM.md](DESIGN-RED-TEAM.md)
- Surface test protocol: [SURFACE-TEST-PROTOCOL.md](SURFACE-TEST-PROTOCOL.md)
- Battery safety: [BATTERY-SAFETY.md](BATTERY-SAFETY.md)
- Regulatory pre-scan: [REGULATORY-PRESCAN.md](REGULATORY-PRESCAN.md)
- Vendor verification: [VENDOR-VERIFICATION.md](VENDOR-VERIFICATION.md)
- Multi-ring protocol, held: [MULTI-RING-PROTOCOL.md](MULTI-RING-PROTOCOL.md)

---

## How to Use This Rubric

- Work gates in order. Gates 1 and 2 may run side by side. Do not spend
  meaningful time on downstream scope while the current gate is red.
- A gate is **GO** only when every "Must prove" item is satisfied.
- A single **red flag** is enough to pause and re-scope, even if other items
  look good.
- "Nice to prove" items increase confidence but do not unblock the next gate.
- "Deferred" items do not count as progress until Gate 6.

---

## Scope Freeze

The [access box](../hardware/box/README.md) and the
[forearm cuff](../hardware/cuff/README.md) lead together and are tested side by side. The owner chose this
after the [design red team](DESIGN-RED-TEAM.md).

The C2 ring, pen and puck, the two-ring pair, the USB hub, R30 and P1 are held.
The ring and pair gates are kept [below](#held-ring-gates) as the terms for
reopening them. The pen, puck and hub have a
[recorded verdict](DESIGN-RED-TEAM.md#verdicts). P1 stays a test fixture.

Deferred until Gate 6:

- Micro stick and dot tracker, apart from trying borrowed equipment
- Refined puck, apart from inert blocks and a borrowed mouse
- Any lithium cell, charger, radio, camera or light source
- OCR, haptics, motion sensors and rich companion-app work

Not before Gate 4 shows which form people choose: a new circuit board, a printed
lever or a case for the box. A stock rotary switch stands in for the lever on the
bench.

---

## Gate 0 — Product Claim Freeze

**Question:** What exact claim is being validated first?

**Pass criteria**

- The claim is: "A person who can move a USB mouse or trackball, or slide a
  supported forearm, can point, click, drag and scroll, and every button lets go when
  something fails."
- The README, this rubric, the checklist and the hardware index say the same.
- The box and the cuff are the only active products.
- Existing products that already freeze a click or support a mouse are named.

**Red flags**

- The story drifts between a box, a ring, a pen and an air mouse.
- The box is described as new because it steadies clicks. It is not.
- Parts cost is presented as a price.

**If this gate fails**

- Rewrite the scope documents before more hardware or firmware work.

---

## Gate 1 — Is Anything New Needed

**Question:** After the best free and borrowed options, does anyone still need
this?

Gates 1 and 2 may run side by side. Any Gate 3 trial that uses the box needs both.
The cuff with a plain mouse needs only Gate 1.

**Must prove**

- The [first round](FIRST-ROUND.md) ran with people from both groups: some who
  slip on clicks, and some who can use no ordinary pointer.
- The trial plan was independently reviewed, and the [guiding group](GUIDING-GROUP.md)
  did not veto it. Their veto over what is tried on them and published about them
  applies at every gate.
- They chose the tasks and what counts as better, and consented to someone who does
  not treat them or lend to them.

**Pass criteria**

- For the box: at least one person who can already move a pointer to a target still,
  in their best free or borrowed setup, slips on 10% or more of clicks or completes 7
  or fewer of 10 drags.
- For the cuff: at least one person completes three of three rounds with it. With
  the same way of clicking it does better than both what they use now and a
  touchpad or trackball fixed to the table, tires them less, is clearly preferred,
  or lets them do a task they could not.
- The result holds on a second day.
- Everyone tested is counted, including those who gained nothing. Results are
  published only with that person's agreement, and the number who withheld or
  withdrew is stated.

**Red flags**

- Only people who already cope were recruited.
- The borrowed adapter was left out for people who slip, or the touchpad or
  trackball for people who tried the cuff.
- A helper's press was counted as the person's click.
- People are averaged together instead of judged one by one.

**If this gate fails**

- Publish the settings and products that worked. Help people get them.
- If only the box fails, keep its safe release work and offer it upstream.
- If only the cuff fails, stop the cuff.

---

## Gate 2 — Every Button Lets Go

**Question:** Can any fault leave a button down?

**Must prove**

- The [release test](../hardware/box/README.md#release-test) ran on stock and then
  changed firmware, with no person using it.

**Pass criteria**

- No button is left down in any try of cases 1 to 6, 9 and 10 on every type of
  computer the box is offered for, or of cases 11 to 13 and 15 on Linux: 20 tries
  each, and 50 for the cases that depend on timing. The box never restarts itself in
  case 14.
- Cases 7 and 8, a lost wireless mouse, let go by themselves, or the lever at 0
  releases the button every time and the limit is published.
- On Linux, release comes within 100 ms of an unplug, 200 ms of an open data wire and
  500 ms of a firmware stop.
- Every switch still works after a save is cut off.
- Any case the box cannot detect is published, and the lever clears it every
  time.

**Red flags**

- A failed query is counted as a pass, or nobody checked the button was down before
  the fault.
- A case was skipped because it seemed unlikely.
- A person used the box before this gate passed.

**If this gate fails**

- If case 1, 3, 6, 13, 14 or 15 fails, nobody uses the box on any computer.
- If another case fails, apart from 7 and 8, repeat it with the click switch held down in place of the
  drag. If that fails too, nobody uses the box on that type of computer.
- If only the held drag fails there, the box may be offered there without it.

---

## Gate 3 — Human Control

**Question:** Does the box or cuff help a real person, more than once?

Requires independent review and consent. Judge the box and the cuff separately. One
can pass while the other is held, but the box also needs one person with no usable
pointer, who may use the cuff.

**Pass criteria for the box**

- For someone who slips on at least 10% of clicks: with steady click off, on, then
  off, slips at least halve in **each** of two sessions of 50 clicks per block. Use
  100 where the slip rate is near 10%. Or completed drags rise by 3 of 10 in each
  session. Or, **after using it at home**, the person chooses to keep it and gives
  their reason to someone who did not build or lend it.
- At least one person with no usable pointer completes tasks through the box.
- The same people try a borrowed adapter on the same tasks, and its result is
  recorded beside the box's.
- No button is ever left down.
- The delay the box adds is measured and stated. The whole path, from moving the
  pointer to the computer receiving it, stays under 20 ms.

**Pass criteria for the cuff**

- The person can leave the cuff alone in 5 of 5 tries. They can enter it alone, or
  the help needed is stated and compared with other devices that also need help.
- No skin change lasts 30 minutes, and none appears over the next three days.
- At least one person chooses to keep it after using it at home.

**Red flags**

- The held drag is missed by the person using it.
- Ordinary drags feel stuck, so people turn steady click off.
- Nobody with greater need benefits.

**If this gate fails**

- If the box only ties with free settings, keep the switch sockets and the safe
  release, and drop the steady click claim.
- If the borrowed adapter does as well as the box, go on only for named people who
  cannot get that adapter or need something it does not do. Otherwise help people
  get the adapter.
- If someone cannot get out of the cuff alone, or a skin change lasts, stop the cuff
  until its shape is changed and checked again.
- If it helps people who slip and nobody else, limit the claim to them and move
  effort to the cuff.

---

## Gate 4 — Form And Independent Use

**Question:** Which form would people choose, and can they run it alone?

**Pass criteria**

- People compared a box with a separate cuff against a one-piece tray with the
  box inside, using card and dummy leads. One is clearly preferred.
- A person with weak grip can set the lever and notices the held drag every time.
- Set up, use, rest, clean and recover all work without help, or the help needed
  is stated.
- A volunteer builds one from the instructions alone.
- Kits lent through an equipment loan service are still in use for a task the
  person chose.

**If this gate fails**

- Fix the named cause or withdraw it. Any stuck button recalls every kit.

---

## Gate 5 — Buildability and Supply-Chain Resilience

**Question:** Can this be built twice without surprise respins or unbuyable
parts?

**Must prove**

- Every line item is either multi-source or has an explicit accepted-risk
  note plus an evaluated fallback path.
- Known BOM caveats are corrected before schematic freeze.
- The assembly path matches the realities of low-volume builds.

**Pass criteria**

- The parts list for the form being built is reviewed against
  [VENDOR-VERIFICATION.md](VENDOR-VERIFICATION.md) before any board is fixed.
- The tested firmware source and a ready image are kept, so a box can be repaired
  if the upstream project stops.
- At least 18 of 20 borrowed pointers work, and the list is published.
- Every risky part has an explicit answer and a documented second path.
- Boards, switches, sockets and mice are available in prototype quantity from
  named vendors with a second path where needed.
- PCB footprints reflect reality rather than optimistic assumptions about
  pin-compatible substitutes.

**Red flags**

- A blocking part is only buyable through one sketchy channel with no fallback.
- The BOM still claims non-pin-compatible parts are drop-ins.
- A board respin would be required the moment a listed alternate is used.
- The build depends on hand-tuned sourcing luck rather than a repeatable BOM.

**Nice to prove**

- A small pilot assembly quote or mock build confirms manufacturability.

**Deferred**

- Volume cost-down work
- Second-generation board consolidation

**If this gate fails**

- Revise BOMs and footprints before fabrication.
- Do not call the design repairable or multi-source until it actually is.

---

## Gate 6 — First Product Decision and Claim Honesty

**Question:** Which thing is the first product, and what claims are true enough
to publish?

**Must prove**

- Exactly one first product path is chosen.
- User-facing claims match tested surfaces, battery life, and workflow reality.
- Assembly and disassembly are documented, not implied.

**Pass criteria**

- The repo and public-facing copy pick one first product story, taken from Gates
  1 to 4: the box, the cuff, the two used together, both as one tray, or neither.
- The full cost to a person is published: parts, assembly, delivery, set-up and
  support.
- Surface compatibility claims are limited to tested results from
  [SURFACE-TEST-PROTOCOL.md](SURFACE-TEST-PROTOCOL.md).
- Replacement path exists for every wear part.
- README, build spec, and outreach language speak with one voice about what is
  real now versus later.

**Red flags**

- The marketing story still depends on a stick, camera, puck or other deferred work.
- The docs imply glass, skin, or tremor success before those claims are tested.
- Repairability is asserted without actual disassembly instructions.
- The project presents a family vision as if it were a finished first product.

**Nice to prove**

- A person can change every setting on the box without a computer.

**Deferred**

- Everything in the [scope freeze](#scope-freeze) list

**If this gate fails**

- Freeze outward-facing claims and narrow them to what the bench truth supports.

---

## Pivot Rules

- If Gate 1 fails: publish what worked and build nothing for those people.
- If Gate 2 fails: follow the [box page](../hardware/box/README.md#pass-and-fail).
  It says when nobody uses the box and when only the held drag is dropped.
- If Gate 3 fails: drop the claim that failed before changing the hardware.
- If Gate 4 fails: fix the named cause or withdraw the kits.
- If Gate 5 fails: do not freeze a board or claim more than one source.
- If Gate 6 fails: reduce the story until it matches tested reality.

A failed gate does not make the ring, pen, puck or hub the fallback. Each needs
its own case.

The intended outcome is not "prove everything at once." It is to prevent
downstream work from laundering upstream uncertainty into false confidence.

---

## Held Ring Gates

**Not active.** These are the terms the earlier ring and pair must meet if they
are reopened. Numbers here are separate from the gates above. A finger-worn
design is looked at again if a named person cannot use the cuff, a fixed touchpad
or a cuffed pen for a reason it would solve, or if
[setup 7](FIRST-ROUND.md#setups) beats the cuffed pen for anyone on both days. The measured
limits in Ring Gate 1 also apply to any P1 or C2 bench result.

### Ring Gate 1 — Single-Ring Human Control Loop

**Question:** Is one ring actually usable by a real person before composition?

**Must prove**

- One ring can move cursor, single-click, double-click, and click-drag.
- The ring stays indexed on the finger under realistic click and drag force.
- The user can don, doff, and tolerate it for a real session without heroic
  compensation.

**Pass criteria**

- A tester can complete a basic browsing task with one ring: open a link, close
  a tab or window, and select text.
- On at least one best-case rigid surface and one accessibility-relevant rigid
  surface, the ring is **PASS** on the surface protocol's key metrics:
  latency `< 20 ms`, dropout rate `< 2%`, cumulative jitter `< 5 px`, mean click
  displacement `< 2 px`, click failure count `0 / 50`.
- On additional rigid surfaces in the intended use envelope, results are at
  worst **MARGINAL**, not **FAIL**.
- Click suppression works well enough that clicking does not visibly jump the
  cursor off target.

**Red flags**

- The user must press unnaturally hard, flatten the finger unnaturally, or
  consciously counter-rotate the device to use it.
- The ring shifts position during click or drag.
- Filtering is so aggressive that it hides drift only by destroying control.
- The ring is only usable in a demo posture on one ideal surface.

**Nice to prove**

- BLE-configurable DPI and dead-zone tuning materially improve control for
  different users.

**Deferred**

- Second ring workflow
- Gesture system
- Companion app UX

**If this gate fails**

- Rework shell geometry, click mechanics, retention, or sensor mounting before
  doing more hub or app work.

### Ring Gate 2 — Ring Package Closure

**Question:** Can the ring package close without violating geometry, repair, or
RF constraints?

**Must prove**

- The real package fits sensor, battery, BLE module, antenna keep-out, charging
  hardware, and shell structure inside the height budget.
- The optical focal distance or ball contact geometry survives real pressure and
  shell tolerances.
- The shell remains serviceable and non-hermetic.

**Pass criteria**

- A real stackup or physical mockup with representative components fits within
  the documented `~10 mm` finger-to-surface budget.
- The antenna keep-out and module placement work without violating
  [REGULATORY-PRESCAN.md](REGULATORY-PRESCAN.md).
- The shell can be opened for battery replacement and reclosed without
  destructive rework.
- Optical variants maintain focal distance mechanically instead of relying on
  user technique.

**Red flags**

- The package only closes if the antenna keep-out is compromised.
- The design requires glue-sealed, non-serviceable assembly.
- Battery swelling, pressure release, or replacement is not physically
  accommodated.
- Tolerance stack is so tight that sensor performance depends on print luck.

**Nice to prove**

- Parametric CAD covers finger circumference and angle cleanly from one design.

**Deferred**

- Nail-mount miniaturization
- Rigid-flex optimization for future variants

**If this gate fails**

- Do not push ring complexity further.
- Stop. The access box and cuff remain the products.

### Ring Gate 3 — Safety, Power, and RF Reality

**Question:** Does the actual body-worn electrical system survive contact with
physics, skin, and radio constraints?

**Must prove**

- Charging is thermally safe in the real enclosure.
- Measured current draw supports a believable prototype battery life.
- Body-worn BLE connectivity works at the low-power settings needed to stay out
  of expensive SAR trouble.

**Pass criteria**

- Charging at `50 mA` stays below the documented thermal limits:
  cell `< 45 deg C`, skin-contact shell `< 48 deg C`, no reliance on user
  restraint to remain safe.
- Low-voltage cutoff, charge disable, and fault handling work in enclosure-level
  tests.
- Measured active / idle / deep-sleep current is recorded and published.
- Prototype battery life is consistent with the repo's stated expectations, or a
  deliberate architecture change is triggered immediately.
- BLE link is stable ring-to-host and ring-to-hub at `0 dBm`, or there is a
  defensible reason to accept the SAR/cost consequence of higher power.

**Red flags**

- Actual battery life collapses below one workday.
- Charging approaches thermal limits even at the specified `20 kohm` resistor.
- BLE only works reliably by pushing TX power above the easy exemption path.
- Deep-sleep or reconnect behavior is too fragile for a wearable.

**Nice to prove**

- Diagnostic telemetry for battery health, charge faults, and reconnect issues.

**Deferred**

- Formal certification testing
- Consumer-generation MCU migration

**If this gate fails**

- Change the electrical architecture before more compliance, app, or enclosure
  polish.

### Ring Gate 4 — Two-Ring Composition

**Question:** Does the novel part of the concept work as a dependable product,
not just a protocol demo?

**Must prove**

- Two identical rings plus hub complete the core mouse workflow.
- The host sees one standard HID mouse with no host-side remapping software.
- Disconnect, reconnect, and bond-loss paths never strand the user in a broken
  state.

**Pass criteria**

- A tester can complete the full workflow through the hub: move, left-click,
  right-click, scroll, and click-drag.
- The host sees one mouse and requires no input interception or helper app.
- Role assignment persists across reconnects and remains understandable to the
  user.
- Disconnect and bond-reset handling satisfies the accessibility invariants in
  [MULTI-RING-PROTOCOL.md](MULTI-RING-PROTOCOL.md): no stuck buttons, no stale
  resurrection, no unsafe role confusion.

**Red flags**

- The user must think constantly about which ring is which for basic tasks.
- Scroll is technically present but practically worse than keyboard or trackpad
  alternatives.
- Any disconnect can leave a stuck button or broken role state.
- Multi-ring only works in an ideal lab setup and not as a repeatable daily
  workflow.

**Nice to prove**

- Atomic role swapping
- Minimal serial configuration path

**Deferred**

- Third and fourth ring roles
- Rich gesture tables
- Companion app orchestration

**If this gate fails**

- Do not force multi-ring into v1.
- Keep single devices only.
