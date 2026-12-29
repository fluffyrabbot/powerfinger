<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->
# Design red team: what survived, and what to build instead

**The owner accepted these recommendations on 2026-12-29.** The access box and
forearm cuff now lead, and the [active checklist](ACTIVE-LANE-CHECKLIST.md) and
[gates](GO-NO-GO-RUBRIC.md) follow them. This is desk research. Nothing was built,
bought, powered or tried by a person.

## Recommendation

**Lead with a small box, not a pointer.** The person keeps the mouse, trackball
or joystick they already use and plugs it into the box. The box holds the
cursor still during a click, holds a drag with a light and a tone, scrolls, and
takes switches placed anywhere on the body. If something is unplugged or
fails, it must let go of every button.

**Test a forearm cuff in the same first round.** An open holder carries the
forearm and the person's own small mouse. It is for people who can move the arm
but cannot hold anything. This group must not wait for the box to be finished.

**Hold the C2 ring, pen, puck and two-ring boards.** Each fails for reasons
that extra budget does not fix.

| What the person can do | Option | Parts, USD | Next step | Best product found today |
| --- | --- | ---: | --- | --- |
| Moves a pointer, but slips on clicks or cannot hold a drag | [Access box](#access-box) | 18.20 | Bench test the safety release | AMAneo adapters. The MX is GBP 249 before VAT |
| Moves the arm, cannot grip | [Forearm cuff](#forearm-cuff), own mouse | 5.91 | Cardboard trial | NoGrip bundle, about USD 505, sold out and discontinued |
| Moves the arm a little, or needs a very small field | Cuff with a battery-free pen tablet | 43.89 | Borrow a tablet first | Bare tablet, USD 24 to 32 |
| Moves a few millimetres with a few grams | [Micro stick](#micro-stick) | 16.77 | Try existing sticks first | mo-vis Micro, about USD 865 (search snippet only) |
| Moves visibly, with no usable force | [Dot tracker](#dot-tracker) | 106.98 | Phone video and free software first | HeadMouse Nano, USD 1,285.99 |
| Uses mainly a phone or tablet | [Refined puck](#refined-puck) | 39.24 | Held. Inert blocks only | Slim Bluetooth mouse with a printed top |

Parts figures are single-unit estimates with allowances. They are **not
prices**. Assembly, delivery, tax, set-up and support come on top. The box is
extra for the cuff, stick and dot tracker.

## Owner decisions

All five were made on 2026-12-29. The [checklist](ACTIVE-LANE-CHECKLIST.md#owner-decisions)
and [AGENTS.md](../AGENTS.md) carry them.

1. **Lead.** The box and cuff replace the ring as the first product goal. No evidence
   favours the ring for any named group.
2. **Cost rule.** The [new wording](#cost-rule) replaces the USD 15 and USD 25
   ceilings for active work.
3. **Existing devices.** An ordinary mouse, trackball, tablet or switch counts as the
   person's own replaceable device if unmodified products from at least two makers
   work with no vendor software or account. Tablets stay conditional until that is
   shown.
4. **Board work.** The C2, P1, R30 and USB hub boards are frozen, apart from factual
   corrections, safety notes and keeping the checks passing. Nothing is moved or
   deleted.
5. **People first.** A small paid [guiding group](GUIDING-GROUP.md) of disabled users
   and a therapist or loan-service person is formed before any case or board is drawn.

## What happened to the standing designs

Four red-team lenses raised 35 findings. A separate checker tried to refute
each one. None was refuted outright. Most were narrowed, and eight ratings of
"fatal" fell to one. [Every finding, source and correction](red-team/findings.md)
is recorded.

### Faults all three share

| Fault | Why it matters | Refinement |
| --- | --- | --- |
| The sensor is outside its rating | PixArt lists the PAT9125EL for a ["Glossy surface"](https://www.pixart.com/products-detail/72/PAT9125EL-TKIT___TKMT). No published result on wood, paper or cloth was found, good or bad (PHY-1) | Use a lensed mouse sensor rated for diffuse surfaces. Mark the surface table "outside maker rating", not "untested" |
| Charging needs two good hands | The case must be opened and a 1.2 mm pitch plug pulled, about every 2 to 7 days, with no low-battery warning (HUM-2, the one finding still rated fatal) | Drop-in cradle with contacts that are dead unless docked, after an independent battery review |
| The sliding rim switch does harm | It earns no safety credit, needs tolerances finer than grit, and blinds the pointer for roughly 35 to 60 ms after every lift (PHY-4, PHY-9, BLD-1) | Delete it when the sensor changes. Use the new sensor's quality reading |
| Firmware never sets resolution | `pat.c` has no write path, so the sensor stays at its reset value of about 100 counts per inch (PHY-6, BLD-3) | Set and read back the resolution. Fix the next row at the same time |
| Fast movement is thrown away | Reports are 8-bit with one in flight. By simulation a 25 mm stroke in 400 ms at a 15 ms interval delivers 63% at 2000 counts per inch and 36% at 4000 (BLD-M1) | 16-bit motion, carry the remainder, two reports in flight |
| One button is not a pointer | No right click, scroll or drag latch. Dragging is the task motor-impaired users rated hardest (HUM-5, RIV-4) | Second input, and a latch only with a visible or audible cue |
| Nothing tells the project to stop | No gate compares C2 with a USD 25 touchpad or trackball (RIV-1) | Put borrowed rivals in every trial |

### Verdicts

**Ring: retire the C2 layout and park the form.** It was judged again with no
cost or height limit and still scored 3.8 of 10, against 5 for the refined puck.
A finger tilts about 10 degrees in pitch and roll within one ordinary stroke.
The best side-looking sensor allows only 0.2 mm of height error, so the ring
needs a two-axis joint nobody has drawn. It must also be put on and charged
every day. With the switches in the box, it loses its one-piece advantage.

This is not proof that a finger-worn pointer can never work. Reopen it if
**either** a named person cannot use the cuff, a fixed touchpad or a cuffed pen for
a reason a finger-worn part would solve, **or** the first round shows a fingertip
resting on the tablet beating the forearm for anyone on both days.

**Pen: retire.** The C2 nose loses its nominal switch margin at about 1 degree
of extra lean. A battery-free tablet pen in a printed cuff keeps the grip and
has no focus gap, battery or lean limit.

**Puck: refine and hold.** It is the best of the C2 forms and the only one that
suits a phone without a box. See [the revision](#refined-puck).

**Two rings and a hub: retire.** A second switch gives the same functions for
under USD 0.50. The hub also cannot host a USB pointer and ignores ordinary
Bluetooth mice. Keep its tested rule that a disconnect releases every button.

## The proposed family

Each linked record holds a full draft **plus the review corrections that
override it**. The summaries below already include those corrections.

### Access box

[Full record](red-team/box.md)

- **Base.** Contribute to [HID Remapper](https://github.com/jfedor2/hid-remapper),
  whose software is MIT licensed. It already has switch jacks, drag lock,
  scroll by moving, axis rotation and printed cases. Draw no new board yet.
- **Steady click.** Starts at first contact and ends when the pointer has
  travelled a set distance, so an ordinary drag still works. A lever offers
  0, 1, 2, 4 and 8 mm. Zero is plain pass-through and also releases everything.
- **Held drag.** Shown by lamp and tone. Not offered to anyone who can neither
  see nor hear the cue.
- **Sockets.** Click, right click or scroll, drag, pause, scroll up, scroll down.
  Every head uses these meanings and adds none of its own.
- **Release rules.** Unplug, fault, computer sleep and the plain setting all
  let go of every button. A release that failed to send is never dropped.

**The main hazard is a stuck button.** From reading the current source, a
pointer unplugged with a button down leaves that button down. The code was
read, not run. This is the first thing to prove or disprove.

**What is not new.** The AMAneo USB adapter's
[manual](https://brussels.autonomia.org/pdf/docs/1005/AMAneo-USB_DE-EN-EU-_V2-0.pdf)
already lists "a movement stop while clicking". A lapsed patent, US8704766B1,
describes an inline cursor hold with a distance limit. The box has to earn its
place through safe release, drags that still work, a cue people notice, open
repair and cost.

**Evidence.** A [2008 trial](https://doi.org/10.1080/17483100701273128) of a
related method had 11 participants with motor impairments. Five needed
significantly fewer attempts, and nine preferred it. It also filtered
overlapping and high-speed clicks, so it supports a trial of this box and does
not predict the result.

**Limits.** It needs a USB port, and it cannot steady clicks on a built-in
touchpad. It must identify itself as a mouse only, or an iPad may hide the
on-screen keyboard. Bluetooth pointers need a different build.

### Forearm cuff

[Full record](red-team/cuff.md)

- **Form.** An open holder, flat to the desk and sized from a trace of the arm, with
  low walls beside the forearm. The arm lowers in from above and nothing closes
  round it.
- **Mouse insert, the default.** The person's own small mouse stands on its own
  feet in a floating pocket beside the hand, so arm weight never reaches it.
  Two light springs take up the slack in both directions.
- **Tablet insert.** A battery-free pen stands upright in the trough over a
  covered pen tablet. The tablet senses the pen and not the resting hand. Build
  it only if a named person needs it: a field near 20 mm, or a mouse that is
  too tall or heavy.
- **Click.** A switch elsewhere through the box, or a paddle that presses the
  mouse's own button.

A 70 kg person's forearm needs an estimated 5.9 N to drag on bare skin and
1.9 N on glide pads. That covers swinging about a resting elbow. Pushing forward
and back may need 3 to 7 N if the elbow drags too.

**Evidence.** [Thirteen people](https://pubmed.ncbi.nlm.nih.gov/24662811/) with
chronic stroke used a mouse built into an arm skate, with no withdrawals for
adverse effects. That was supervised exercise, not computer access. The nearest
product for C5 to C7 spinal cord injury is
[no longer made](https://inclusiveinc.org/products/nogrip-mouse-package).

**Risk.** Numb skin under load. The [cuff packet](../hardware/cuff/README.md#fit)
sets out who should not try it, the skin checks and the stop signs.

### Micro stick

[Full record](red-team/micro-stick.md)

- **Form.** A 20 mm cap moves 3.3 mm in any direction and stands upright or at
  any angle. It hangs on four thin steel wires, so nothing rubs and resting
  weight makes it firmer. By calculation it takes about 7 grams at full travel.
- **Why the first idea changed.** A cap sliding on a deck has more friction than
  its spring has return force, so the cursor would creep.
- **Stopping matters more than the spring.** Pause switch, limit on distance
  travelled without a stop, optional stop on partial release, and zero output if
  a wire breaks. Publish these rules for every stick now.
- **Do not build it yet.** Try a borrowed FLipMouse, Willow or similar first.
  Build only for someone who needs less than about 8 grams, or rests finger
  weight on the cap, and is failed by all of them.

### Dot tracker

[Full record](red-team/dot-tracker.md)

- **Form.** A stationary camera and infrared lamp follow a reflective dot on a
  finger, toe or cheek from about 365 to 450 mm. A second strip on a still part
  cancels bed and chair movement.
- **Who is left.** Phones and computers now include free head and eye pointing.
  This is only for people those fail. Nobody has counted them, and no source was
  found of anyone steering in two directions with a finger or toe dot.
- **Start free.** Film the movement beside a ruler. Then try free webcam
  software. Then borrow a commercial tracker.
- **Never the only way to call for help.** The drafted call-for-help output
  failed in the dangerous direction and was removed.

### Refined puck

[Full record](red-team/puck.md). **Held.** This is the revision to use if the
puck proceeds.

- Low finger sled, about 26 × 60 × 12 mm and about 20 g, with the sensor
  directly under the finger. The long shape gives the heading cue a round
  puck lacks.
- PMW3610 class sensor with its lens at 2.4 mm. No rim and no surface switch.
  Focus tolerance is tight enough that every unit needs a measured shim.
- One continuous glide band in place of three small feet.
- Second input for right click or scroll. Latch and pause are separate inputs.
- Slides into a tray-mounted garage that parks and charges it. **Do not wire
  this from the draft.** On the radio boards checked, the pin marked RAW is the
  battery itself.
- Finger dish, open cup and jointed stem tops only. Palm and fist tops tip it.

The cheapest test needs no electronics: does a 12 mm block help anyone more than
a slim Bluetooth mouse with a printed top? If not, publish the tops and stop.

### Set aside

[All twelve concepts, scores and objections](red-team/concepts.md) are recorded.

- **Sealed magnet deck.** A pen tablet does most of this for similar money and
  without a magnet hazard. Reopen for a very low top or an all-open device.
- **Open touch slab that ignores a resting palm.** Useful as software first.
- **Elastic cord pointer.** Promising for limb difference, with thin evidence.
- **Forearm-bearing arm, and a damped or motorised arm.** The support is useful.
  The pointing is unproven, and weak users on tilting chairs are poorly served.
- **Hovering ring or cuff sensor.** The only suitable sensor board is out of
  stock or discontinued at nearly every shop checked.
- **Two motion sensors on finger and hand.** No user with two separate, steady
  finger movements was found.
- **Button-only wireless pad.** Android can cancel a drag split across two
  devices. Its useful parts move into the box.

## Order of work

Each step can end the programme. Steps 2 and 3 can run side by side. The
[gates](GO-NO-GO-RUBRIC.md) now carry these rules and win if they differ.

| Step | Continue if | Stop if |
| --- | --- | --- |
| 1. Form the [guiding group](GUIDING-GROUP.md). They advise on the tasks and can veto what is tried on them | People from each access profile agree to take part | Nobody with real need is interested. Publish a settings guide |
| 2. Free and borrowed trial: best system settings, a second mouse as the button, a borrowed AMAneo, own mouse in a cardboard cuff, tablet pen in the same cuff, desk-supported fingertip, strapped touchpad | Someone still slips on 10% of clicks or fails drags with every option, or the cuff lets someone do a task they could not | Free or borrowed options serve everyone |
| 3. [Release test](../hardware/box/README.md#release-test) on stock parts with no person | No button is left down on that type of computer | An ordinary press sticks, apart from a lost wireless mouse that the lever clears: nobody uses the box. Only the held drag sticks: offer the box there without it |
| 4. Patched box with people, against a borrowed AMAneo | The same person gains in two separate sessions, or chooses to keep it, **and** someone with no usable pointer completes tasks through it | It ties with free settings and nobody prefers it |
| 5. Let users choose: box plus cuff, or a one-piece tray with the box inside | One form is clearly preferred | Both are unacceptable |
| 6. Reference kit, then home loans through existing equipment loan services | Borrowers still use it for a task they chose | Most kits come back unused |
| 7. Micro stick, dot tracker or puck | A named person is failed by every borrowed option | A borrowed option works. Help them get that one |

Before any trial, the person shows they can call for help by a route that does
not use the device.

## The case against this conclusion

One reviewer was assigned to attack it. The strongest points:

- **It helps people who already cope.** The box suits someone who can already
  move a mouse. Steps 2 and 4 therefore require people who cannot.
- **It is weak on phones and tablets.** If most participants use those, the
  self-contained puck should move up.
- **It adds parts where people already report trouble.** The one-piece tray in
  step 5 is a named rival for this reason.
- **It may duplicate a sold product.** The AMAneo is a required trial arm. If it
  does as well, the box matters only for people who cannot get one.
- **Its base depends on one maintainer**, who wrote 48 of 50 commits in 2026.
  Keep the tested source and a ready firmware file here.

## Errors to correct in existing documents

These hold whatever the owner decides. The last two rows are done. The first
three are not yet changed.

| File | Correction |
| --- | --- |
| [ACCESSIBILITY-RESEARCH.md](ACCESSIBILITY-RESEARCH.md) | The paper cited as Wangdell & Friden 2012 is Harvey and others, *Spinal Cord* 2001. At least four more entries point to the wrong study. The 15 to 20 N "ring use" threshold is unsupported (HUM-7). The fixed smoothing profiles leave most tremor in and break the latency goal (HUM-6) |
| [IP-STRATEGY.md](IP-STRATEGY.md) | US8648805B2, the main concern, now shows as lapsed for unpaid fees. US8125448B2 is a Microsoft gyroscope patent, not an individual's optical one. US12439511B2 and US12493364B2, granted to Quanta Computer in 2025, are missing (RIV-7). Facts only, for counsel |
| [WAND-COMPETITIVE.md](WAND-COMPETITIVE.md) | Still claims glass, fabric and any-angle use, which the optical pen does not have (RIV-3) |
| [GO-NO-GO-RUBRIC.md](GO-NO-GO-RUBRIC.md) | **Done.** The old ball-and-Hall wand is no longer the automatic fallback |
| [COMBINATORICS.md](COMBINATORICS.md) | **Done.** The surface table reads "outside maker rating" for the PAT9125EL, and the hub claim is corrected |

## Cost rule

Adopted by the owner. It replaces the "Prototype BOM" bullet in
[AGENTS.md](../AGENTS.md).

> **Cost serves access.** There is no fixed ceiling on parts cost. Spend more
> only when it gives a named access profile a clearly better form: an ability,
> comfort or independence the cheaper form did not give. Better finish, extra
> features and nicer materials do not count. Every form states what the money
> buys and for whom, the cheapest version that keeps the main benefit, the best
> product that does the same job today at any price, and what a person would pay
> to have it assembled, delivered, set up and supported. Never present parts
> cost as a price. Never remove a safety part, a cue or skin protection to save
> money. A quote more than 25% above its reference means the value case is
> written again. It does not stop the work.

[prototype-bom.json](../hardware/contracts/prototype-bom.json) holds the reference
estimates. It keeps the USD 15 and 25 keys for the held designs only, because
their checks read them.

## Method and limits

Three stages ran in sequence: attack, adjacent concepts, convergence. Each used
separate agents to propose and to refute. The [reusable workflow](../.claude/workflows/design-redteam.js)
repeats them.

- Scores are judgement. No number here was measured on hardware.
- Firmware findings come from reading source and running host simulations.
- Some sources could only be seen as search snippets and are marked so.
- Patent notes are facts from public pages, not legal advice.
- Studies on people without disabilities are labelled in the records and should
  carry little weight.
- The same kind of agent wrote and checked this work, so shared blind spots are
  likely. Disabled users and a therapist are the check that matters.
