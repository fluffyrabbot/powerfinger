<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->
# Forearm cuff, mouse insert and tablet insert: draft specification and corrections

Read [the decision document](../DESIGN-RED-TEAM.md) first.

> **This is a draft plus its corrections, not a build file.** Three reviewers checked it after it was
> written. **Where the draft and a correction disagree, the correction wins.** Nothing here has been built,
> powered or used by a person. Prices are public listings and allowances, not quotes.

Working names in this record: CORE is the box, RING is the ring decision and the cuff sled, SLIDE is the tablet
insert, MICRO is the micro stick, LAMP is the dot tracker and PUCK is the refined puck.

## Corrections that override the draft

### SLIDE.behaviour (Enter, Re-centre, Right click, Scroll, Freeze) and the head rules on ending a latched drag

**Major, confidence 0.94.** SLIDE gives a tap on input 2 two jobs, right click and freeze. Both cannot work. CORE already puts freeze on jack 4. SLIDE, and MICRO in its box latch line, also say that any later press ends a latched drag. That would drop the item each time the person taps freeze to re-centre, which a 20 mm field needs.

**Use this instead.** Jack 2: tap for right click, press and slide to scroll. Jack 4 (PAUSE): tap to hold the pointer, slide or move back, tap again to go on. The box may start paused, and one tap on jack 4 starts it. While a drag is latched, PAUSE never drops it. Only HOLD, jack 1, jack 2 or the pointer's own button drops it. Every head uses these same words.

*Basis:* SLIDE text: 'Right click: tap input 2.' and 'Freeze: tap input 2.' and 'Any later press releases.' CORE pin plan: jack 2 RIGHT or SCROLL, jack 4 PAUSE. Calculation: at 25 counts per mm a 20 mm stroke gives 500 px, so a 1,500 px drag needs three strokes with two re-centres.

### SLIDE.behaviour 'Pen out of range or lost' and SLIDE.safety latch line

**Major, confidence 0.88.** Lifting the sled is offered as a way to re-centre, yet going out of range drops the latch. A person who lifts in the middle of a drag would drop the file somewhere unintended. CORE forbids that kind of surprise drop.

**Use this instead.** Pen out of range: the pointer holds still, and a latched drag stays latched with its lamp and tick. Motion starts afresh on return with no jump. The latch drops only when the person drops it, or when the tablet is unplugged, the link fails, the box restarts or the computer sleeps.

*Basis:* SLIDE: 'People who can lift may raise the sled ... the box then holds the pointer and starts afresh on return' against 'Pen out of range or lost: pointer holds still, latch releases with a tone'. CORE: 'It does not drop by itself, because a surprise drop could put a file in the wrong place.'

### SLIDE.tests[2] and RING.tests[1]

**Major, confidence 0.88.** SLIDE and the RING sled serve almost the same people (C5 to C6 and C5 to C7, closed fist or splint). SLIDE never compares the tablet with the obvious cheap rival, the person's own mouse in the same trough. A mouse also ignores a resting hand. Its version costs USD 5.91 against 43.89 and avoids the tablet's axis scaling, unknown smoothing and box parsing fault.

**Use this instead.** One shared test for both. Arms: (a) the person's best present pointer with best settings; (b) their own small mouse fixed beside the hand in a cardboard trough; (c) a borrowed tablet pen held upright in the same trough; (d) the pen tip on one finger; (e) a touchpad strapped to the tray. Same switch, supports and tasks, order swapped, repeated on another day. Default is (b). Fund the tablet version only if (c) beats (b) for a named person, for example because the field must be about 20 mm, the tray is steep or the mouse is too tall or heavy.

*Basis:* SLIDE test 2 compares only 'their best touchpad, trackball or phone pad'. RING parts: USD 5.91 with a mouse already owned. SLIDE parts: USD 43.89 (both sums re-added). SLIDE spec: 'If any connected device also declares a relative X or Y ... an absolute pen would jump'.

### RING verdict_reason (1), and repo change to docs/COMBINATORICS.md 159-162

**Major, confidence 0.95.** The main evidence against the ring is weaker than stated. The finger condition was an UNSUPPORTED index finger moving sideways about one joint, at 6 times the cursor gain of the forearm condition. The authors blame lack of support for the poor result. A ring's foot rests on the desk. The spec quotes the numbers without this.

**Use this instead.** (1) Unproven strap site. In one study of 10 non-disabled people an unsupported index finger moving sideways, at six times the cursor gain, scored 2.96 bits/s and 8.8% errors against 4.14 and 4.0% for a splinted forearm. Without the smallest target its time matched the forearm (754 against 741 ms), with 6.1% errors. The authors suspect the lack of finger support. A ring's foot rests on the desk, so this does not measure a ring. It shows only that nobody has shown an advantage for the finger. Test 1 arm (d) must therefore let the pen tip rest on the tablet, not hang from the finger.

*Basis:* scratch file, not kept lines 304-319: gain 1.0 forearm, 2.0 wrist, 6.0 finger. Lines 335-342: 'points to the possibility that the lack of stability in the unsupported finger was the cause'. Without the 3 mm targets, time was 754 ms and errors 6.1%, against 741 ms and 4.0% for the forearm. The paper adds that 'C-D gain are potentially confounding factors'.

### RING reopening conditions 1 to 5

**Major, confidence 0.88.** The conditions are stricter than those applied to the devices kept, and as a set they shut out the very people the spec says are left unserved. Condition 3 asks for a stocked sensor with a public price at two sellers, which the puck's sensor fails. Condition 1 asks for two people who have already tried the sled, although bed, lap and narrow-tray users cannot use the sled at all.

**Use this instead.** The C2 ring and the pair are retired. A finger-worn pointing head is PARKED, not rejected. Reopen a paper design if EITHER (a) one or more named people cannot use the sled, a strapped touchpad or the cuffed pen for a stated reason that a finger-worn part would solve, OR (b) test 1 shows a finger-mounted, desk-supported tip beating the forearm tip for one or more people. Conditions 3 to 5 become design requirements for that work, not entry conditions: the same sensor supply rule as every other head, at least 1.75 mm height and +/-12 degree tilt tolerance or a tested joint, 3 g on the finger, left and right versions, put on and taken off alone in 5 of 5 tries, and no click on the finger by default. First step on reopening: borrow a commercial finger-worn optical mouse before drawing anything.

*Basis:* PUCK open question: 'PMW3610 life cycle and a dependable source. The authorised distributor showed no stock.' RING who_not: 'Trays narrower than about 300 mm', 'a quilt or bare lap'. RING open question: 'people who need the wearable on the finger with a bare palm remain unserved'.

### SLIDE / behaviour: input 2

**Major, confidence 0.92.** One gesture has two meanings. 'Right click: tap input 2' and 'Freeze: tap input 2' are both specified, and re-centring uses freeze. With a 20 x 12 mm field re-centring is constant, so each one would open a context menu. 'Any later press releases' the latch, so re-centring during a drag also drops the item. MICRO has the same clash: its second input is both right click and 'slow range'.

**Use this instead.** Head specs define no switch actions. All use CORE's table. Jack 1 CLICK. Jack 2 tap = right click, press and move = scroll. Jack 3 HOLD = start or drop a drag. Jack 4 PAUSE = stop or resume movement. Jacks 5 and 6 = scroll up and down. To re-centre a sled: PAUSE, slide back, PAUSE. PAUSE never clicks and never drops a drag. Only HOLD, CLICK, right click or a fault drops one. The first SLIDE and MICRO trials therefore need a CLICK switch and a PAUSE switch. The slow range is a stored setting, not a switch action.

*Basis:* SLIDE behaviour lines 'Right click', 'Freeze', 'Re-centre', 'Drag'. MICRO lines 'Fine aim: a slow range on the second input' and 'Right click: second input'. CORE jacks: 2 is RIGHT or SCROLL, 4 is PAUSE. SLIDE's own gain gives 300 to 1,200 counts for a 12 mm stroke.

### SLIDE / 'Pen out of range or lost: pointer holds still, latch releases with a tone'

**Major, confidence 0.88.** The same spec invites people to lift the sled to re-centre. A lift in the middle of a latched drag would drop the item. CORE forbids exactly this: 'It does not drop by itself, because a surprise drop could put a file in the wrong place'.

**Use this instead.** Pen out of range: the pointer holds still and the latch stays on, with its lamp and tick. When the pen returns, motion starts from the new place with no jump. The latch drops only when the tablet is unplugged, the box faults, the computer sleeps, or the person presses HOLD or CLICK.

*Basis:* SLIDE behaviours 'Re-centre: ... People who can lift may raise the sled so the nib is more than about 10 mm up' and 'Pen out of range'. CORE behaviour 'Latch left on'.

### CORE, SLIDE and MICRO / safety: calling for help

**Major, confidence 0.86.** Only LAMP covers this. MICRO is aimed at people with one or two usable movements, and a trial may take over the finger or switch that now works their call bell. A latched, frozen or crashed box then leaves no way to call.

**Use this instead.** Same line in all specs: 'Before starting, the person shows that they can call for help by a route that does not use this device, the box or the computer, and shows it again with the device in place. If their call switch uses the same movement, keep the call switch and do not fit this device to that movement. In trials the helper stays within hearing.'

*Basis:* MICRO safety asks only that 'someone else must be able to unplug the pod quickly'. CORE and SLIDE safety lists do not mention calling. LAMP: 'NEVER THE ONLY CALL'.

### SLIDE / Skin, who_first and test 2

**Major, confidence 0.68.** The first user group is likely to be the group with no feeling where the load falls. In C5 to C6 injury the little-finger edge (C8, general knowledge) may be numb. SLIDE lists 'insensate skin without a carer's skin checks' under who it is not for, yet its tests contain no skin check and no pressure figure.

**Use this instead.** Fist trough: a forearm rest at deck height is part of the kit, so the trough carries no more than about 6 N, checked with a kitchen scale. Use at least 10 mm of soft liner under the fist edge, not 4 mm, and lower the floor to match. Check the skin before and after every session, including tests 1 to 3. A mark that has not faded after 30 minutes stops use until the trough is changed. Numb skin needs a therapist's agreement first.

*Basis:* SLIDE's load of 6 to 11 N. Over 110 x 25 mm this is 17 to 30 mmHg mean, over 80 x 25 mm 23 to 41, over 60 x 20 mm 38 to 69. The RING spec quotes skin capillary pressure of 20 to 40 mmHg (PMC10014985). Contact areas are my assumption; peaks at bone are higher.

### RING.spec 'Force to move the arm'

**Moderate, confidence 0.7.** The figure of 1.9 N covers only the load on the sled with the elbow resting beside it. It fits swinging the hand from side to side about a still elbow. Moving forward and back also drags the elbow and part of the upper arm, which is hardest for people with C5 to C6 injury.

**Use this instead.** About 1.9 N (70 kg person, friction 0.15) is for swinging the hand about a resting elbow. Moving forward and back can need roughly 3 to 7 N if the bare elbow drags too, and less with a glide pad under the elbow or an arm support. These are estimates. In test 2 measure both directions, with the elbow on the tray, on a glide pad and off the tray. If only the side-to-side swing is easy, use the box's separate X and Y gain or a second pad under the elbow.

*Basis:* Calculation for 70 kg with the spec's ratios: forearm and hand 15.1 N, sled 12.9 N, so 2.2 N stays at the elbow. The upper arm (0.028 x body weight, centre of mass 0.436 from the shoulder; standard ratios recalled, not opened) can add up to 8.4 N. Skin friction 0.46 adds 1.0 to 4.9 N.

### All specs: comparison of parts cost with shop prices

**Moderate, confidence 0.88.** Fitted parts are compared directly with retail prices. No one can buy a box for USD 18. The specs give no figure for assembly, set-up, delivery and support, which decide whether a disabled person gets the thing.

**Use this instead.** Add to every spec: 'Cost to the person: not yet known. Parts are USD x. Assembly, small-order fees, delivery, tax, set-up and support come on top. For scale, one small seller asks GBP 95 plus postage for an assembled adapter from the same open project.' Do not write 'one twentieth of the price' or similar.

*Basis:* https://oneswitch.org.uk/art.php?id=369 (opened): an assembled HID Remapper v7 with cables sells at 'GBP 95 (plus postage)', custom programming extra. It is a controller converter, not the switch-jack box. AMAneo MX is GBP 249 before VAT. The parts cost of v7 is not known here.

### CORE.repo_changes 'No edit needed' and RING.repo_changes 'drop the base-ring ceiling' (hardware/contracts/prototype-bom.json)

**Moderate, confidence 0.96.** Neither works. No edit leaves a hard ceiling the owner has lifted. Deleting the keys breaks the repository's checks.

**Use this instead.** Replace the file with the version in budget_policy. It keeps the two old keys, states that they apply only to archived P1, R30 and C2 work, and adds reference figures for the new forms. Remove the old keys later, together with check_p1.py, contract_schema_validator.rb, self_test_fixtures.rb and test_p1.py.

*Basis:* Run in a scratch copy. Without base_ring_max_usd, scripts/compact_cost.py stops with KeyError 'base_ring_max_usd' (scripts/check_p1.py:79) and the contract check fails (scripts/contract_check/contract_schema_validator.rb:37). With the replacement file in budget_policy, contract check, test_compact (17 tests), test_p1 (36 tests) and compact_cost.py all pass.

### PUCK and RING, attack findings not addressed or declined

**Moderate, confidence 0.88.** Several accepted findings disappear without a decision. HUM-7 (wrong citations in the accessibility file) is cited by none of the six specs. HUM-6's instruction to remove the fixed smoothing profiles is in no repo change. RIV-7's two active grants on finger-operated optical mice are named by no spec, although the puck stays in that field. RIV-8's speed-dependent gain is called 'off until chosen' but no fix creates it. HUM-M2's level hand rest for finger-only users is missing. BLD-5's stall recovery has no fix. Open holes on wipe-down cleaning and radio certification get no answer, and the puck moves to bare-chip boards.

**Use this instead.** Add to repo_changes. (1) docs/ACCESSIBILITY-RESEARCH.md: correct the HUM-7 citations, delete the fixed-alpha profiles at 291-299 and 334-360, replace with slack in millimetres plus an optional speed-adaptive filter shown with its lag. (2) docs/PATENT-CLAIM-MAP.md: record US12439511B2 and US12493364B2 as active, and record as fact that the puck's key does not report surface contact and no part of the optics moves. No clearance opinion. (3) firmware FIX 9b: speed-dependent gain, off by default, with a host test that slow strokes keep unity gain. (4) Accessory: a palm rest level with the 11.5 mm pad for finger-only users. (5) Cleaning: lens closes the aperture, seams gasketed, wipe test with the sled off. (6) State that the radio board is an uncertified development board and what that means for giving units away.

*Basis:* Search of the six specs for HUM-7, 12439511 and 12493364: no hit. docs/ACCESSIBILITY-RESEARCH.md:291-299 and :334-360 still give alpha 0.6, 0.3 and 0.15. INDEX.md records US12439511B2 as active. PUCK: 'No patent search was done for this combination.' The clone wiki notes that even a certified module 'doesn't make the whole product FCC certified'.

### RING verdict_reason (2) and (4)

**Moderate, confidence 0.9.** Two of the four reasons do not count against the ring in particular. Arm drag exists with every pointer when the forearm rests on skin, and a separate forearm glide removes it for a ring, mouse or touchpad. Reason (4) is partly a price argument, which the owner removed. A quote-only sensor with a stated minimum order can be bought.

**Use this instead.** (2) A forearm glide removes most of the drag whatever holds the sensor, so this supports building the glide. It is not evidence against a ring. (4) The ring's best sensor is quote-only from one maker, with a USD 300 minimum order at one seller. That is a purchasing step, not a reason to reject. The engineering obstacle is real: +/-0.2 mm of height allowed against 1.75 mm of movement in a median stroke, so it needs a two-axis joint that nobody has drawn. State the reasons that remain: no user shown to benefit, a powered part to put on and charge each day, an undrawn joint, and one-sided wear.

*Basis:* RING (2): 5.9 N on skin against 1.9 N on pads. This is the forearm's weight times friction and contains no ring term. HUM-4's refinement already kept a 'heel or forearm glide' for the ring. RING evidence: Precision Logic, 'request a quote, $300 minimum order per line item'. Owner decision: cost limits no longer reject a concept.

### RING sled spec 'Taking the slack out of the pocket'

**Moderate, confidence 0.87.** The spring force was set only to beat foot drag at constant speed. It ignores the mouse's own inertia, so the mouse leaves its pads on ordinary brisk strokes and the lost motion returns. One spring against two pads also controls only one axis.

**Use this instead.** Use two leaf springs, one for each direction, each pressing the mouse against a fixed low-friction pad: 0.35 N for mice up to about 55 g, 0.50 N for mice up to about 75 g. Low-friction tape on all four contacts (friction 0.2 or less) leaves 0.23 and 0.34 N to seat the mouse on its feet. Not for heavier mice. Bench pass: 0.3 mm or less lost at 20 reversals in BOTH directions, for slow 5 mm strokes and for 60 mm strokes at the person's fastest comfortable speed.

*Basis:* Calculation: preload of 1.5 x drag leaves 0.5 x mu x g = 0.98 to 1.47 m/s2. A smooth 60 mm stroke in 400 ms peaks at 5.77 x 0.06/0.16 = 2.17 m/s2, and 30 mm in 300 ms at 1.92. Force needed at friction 0.3 is 0.27 N (52 g mouse) and 0.38 N (75 g), against 0.23 and 0.33 N specified. Script: scratch calculation, not kept

### RING sled spec 'Sled base' (front 90 mm)

**Moderate, confidence 0.9.** The front section is shorter than most palms, so an open or limp hand drags its fingers on the tray, the friction the sled is meant to remove. It works only for a closed fist.

**Use this instead.** Two front sections, chosen by hand posture. FIST: 90 mm. OPEN OR LIMP HAND: hand length from wrist crease plus 10 mm, usually 175 to 210 mm, with a rounded, slightly raised front edge. The total plate is then 285 to 320 mm, printed in two bolted halves or cut from sheet. Check tray depth before printing, and re-run pull and tipping with the longer plate.

*Basis:* PMC10308009 table (opened through NCBI, Colombian adults): palm length median 9.23 cm women, 10.28 cm men. Hand length median 16.60 and 18.30 cm, 95th percentile 17.95 and 19.90 cm. The spec says the front 90 mm 'carries the palm and relaxed fingers so they do not drag'.

### SLIDE / Edge glide on a sloping tray

**Moderate, confidence 0.72.** If the hand leaves on a slope, the sled can slide to the rail and stay there. Glide then moves the pointer until someone acts. SLIDE has no limit; MICRO's distance cap covers only sticks.

**Use this instead.** Edge glide starts only when the sled reaches the rail under steady movement, and ends when it leaves the rail, after 3,000 counts, on PAUSE, or when no change in position has been seen for 1 s. A sled that slides in after the hand has gone therefore stops the pointer within 1 s. It is disabled with UHMWPE glides on trays that tilt past 5 degrees.

*Basis:* SLIDE: a released sled slides past 7 degrees at friction 0.12, and 'while the sled rests against a rail the pointer keeps moving that way'. Its cited median chair tilt is 8 degrees.

### SLIDE / 'Two parser traps', remedy for a mouse on the same box

**Moderate, confidence 0.74.** Keeping the last non-zero reading is weak: zero is a valid position at the pad edge. Stock firmware already separates devices by socket, which removes the mouse case. The G430S case remains, because that tablet declares relative and absolute X in one device.

**Use this instead.** Read the tablet through its own socket ('port 1' or 'port 2' before every input_state), never port 0. A mouse in the other socket then cannot disturb it. List the G430S as not supported until the shared-state fix is accepted upstream, and use another tablet with its own standard pen report as the second maker for test 4.

*Basis:* hid-remapper remapper.cc update_their_descriptor_derivates keeps input_state_0 (all ports) and input_state_n (one port), and marks each as relative separately. EXPRESSIONS.md: 'port ... determines which input state is fetched'. Read, not run.

### Box prices in SLIDE, MICRO, LAMP, PUCK and RING

**Minor, confidence 0.97.** The heads add the old box prices (14.17, 15.77 or 'about 14 to 16'). The CORE spec now costs USD 18.20.

**Use this instead.** With the USD 18.20 box: cuff with own mouse 24.11; cuff with new mouse 37.10; cuff with tablet 62.09; micro stick on hand plate 34.97, or 60.96 on the arm; lamp 125.18. Take off 2.69 from the micro totals if one of the box's two switches serves as its stop switch.

*Basis:* Parts re-added: CORE 18.20, SLIDE 43.89, MICRO 16.77, LAMP 106.98, PUCK 39.24, sled 18.90 or 5.91 with a mouse already owned.

### RING.behaviour 'RECOVER'

**Minor, confidence 0.97.** It tells the user to hold a profile key. CORE replaced that key with a lever.

**Use this instead.** RECOVER: turn the lever to PLAIN, or plug the mouse receiver straight into the computer. The sled still works as an ordinary mouse.

*Basis:* RING: 'hold the box profile key for plain pass-through'. CORE changes: 'Replace counted ticks and the profile key with one labelled lever, PLAIN at one end.'

### RING cheapest_useful_version 'FULL SYSTEM', and the same line in SLIDE and MICRO

**Minor, confidence 0.98.** The totals use an older box price. The current box is USD 18.20 with two switches.

**Use this instead.** Totals with the box and two switches at USD 18.20: sled 37.10 with a new mouse, 24.11 with a mouse already owned. Tablet slide head 62.09. Micro stick 34.97. Puck stand-alone 39.24 (it does not use the box). Lamp 125.18.

*Basis:* CORE fitted_usd 18.2, two switches included. RING uses 15.77 (total 34.67), SLIDE 15.77 (59.66), MICRO 14.17 (30.94), PUCK 'about USD 14 to 16'.

### SLIDE, MICRO and LAMP / system totals

**Minor, confidence 0.97.** Totals use old box prices, and MICRO counts a switch twice.

**Use this instead.** With the 18.20 box: SLIDE 62.09 (not 59.66). MICRO 34.97, or 32.28 without its own switch (not 30.94). LAMP 125.18. The fixes in this review may add a few dollars to the box (speaker and driver, isolated contact, protected sockets). They are not priced here.

*Basis:* All four parts lists add up: CORE 18.20, SLIDE 43.89, MICRO 16.77, LAMP 106.98. SLIDE adds 15.77 and MICRO 14.17 for the box. CORE now includes two switches; MICRO includes a third at 2.69.

## Draft: Ring and pair retired as products. The "cannot be dropped" job passes to an open cuff sled that carries the forearm and holds any small mouse

This is a light, open tray that your forearm and hand rest in. The tray slides easily over a table or lap tray, and an ordinary small wireless mouse rides in a pocket beside your hand, so moving your arm moves the pointer. You do not grip anything, and a cord keeps the tray within reach. You click with a separate switch, or with a wide paddle beside the thumb. It replaces the fingertip ring, which had to be put on, charged and tilted correctly, and gave no clear benefit over strapping the sensor to the arm.

**Drafted verdict: test with borrowed parts first.** SCOPE: this verdict is for the cuff sled. RING: RETIRE. PAIR: RETIRE. Reopening conditions are in the spec. RING, judged without cost or height limits: (1) Wrong strap site. If the arm drives it, the sensor gains nothing by being on the finger. If the finger drives it, the finger was the weakest of five conditions tested on one apparatus: 2.96 bits/s and 8.8% errors against 4.14 bits/s and 4.0% for a splint strapped to the forearm (10 non-disabled people). (2) A ring leaves the heaviest load alone. A 70 kg person's forearm puts about 13 N on the table. Dragging it on skin (friction 0.46) needs about 5.9 N. On sled pads (0.15) it needs about 1.9 N. (3) With the switches in the shared box, the ring loses its one-piece advantage and keeps donning, charging and skin checks. (4) Its best sensor still has no public price. That sensor allows only +/-0.2 mm, or about +/-1.2 deg of finger pitch when mounted 10 mm ahead of the pulp. One stroke spans about 10 deg. SLED: the form already has use by disabled people. A mouse embedded in an arm skate was used at home by 13 chronic stroke survivors, with no withdrawal for adverse effects. The closest product for C5 to C7 users is sold out and no longer made. It needs no new electronics, radio, cell chemistry or firmware. It is not build_next because nobody has shown that C5 to C7 users can put it on alone, click well with it, or prefer it to a trackball.

**First user.** Adults with C5 to C7 spinal cord injury who can move the shoulder and elbow, have no finger grasp, work at a desk or firm wheelchair tray, and have one other switch site (other hand, elbow or head). WHY IT COULD BEAT WHAT THEY CAN BUY: the NoGrip bundle was made for exactly this group. It is now "Sold out" and "NO LONGER MANUFACTURED" (listed at AED 1,856, about USD 505). An ordinary mouse gives no support to a hand that cannot hold it. A trackball needs repeated fine hand contact, although both spinal-injury participants in the 2008 study had chosen trackballs, so a trackball is the rival to beat. An Ergo Arm Skate costs USD 271.71 and has no pointer. HeadMouse Nano costs USD 995 to 1,286 (INDEX.md, not re-opened). SECOND: chronic stroke with a weak dominant arm, the group with direct evidence for a strapped skate and mouse.

**Not for.** - People who cannot slide the resting forearm about 5 cm ten times. Send them to the micro stick (COM-5) or dot lamp (OPN-2). - Anyone with normal fingertip contact and a tray. A touchpad fixed to the tray is cheaper and simpler. - People working on a quilt or bare lap with no board. - Trays narrower than about 300 mm, or tilted past about 14 deg. - Strong flexor spasm that jams the arm against the tray walls, or open skin on the forearm. - People who do not want anything on the arm. - People who want the ring for a bare palm. No current form serves them, and that gap is reopening condition 1.

**Cheapest useful version.** USD 5.91 for someone who already owns a mouse (print, pads, foam, strap, bolts, cord and tape). About USD 2 with no printing: the person's own splint or a foam-topped board, felt underneath, and their own mouse held to the end or side with hook-and-loop. The no-print version loses the floating pocket, so arm weight can rock the mouse, and it loses the left-right swap and the relief under the wrist bone. FULL SYSTEM: the shared box with two switches adds about USD 15.77, for about USD 34.67. That buys freeze on click, a drag latch with cues, scroll without fingers, and a click at another body site. BEST PRODUCTS TODAY: the NoGrip bundle (sold out) at about USD 505, an Ergo Arm Skate at USD 271.71 without a pointer, HandShoe mice at about GBP 127 to USD 329 (snippets only) that support the hand but still need a finger click, and the Microsoft Adaptive Mouse at USD 69.99, a closed 57 mm core with free printable tops that must still be pushed by a hand.

### Specification

| Item | Value | Basis |
|---|---|---|
| OPTION A, side-looking sensor ring (best ring with today's parts) | GEOMETRY: PMT9123QS with LST0-M30 lens (6.0 x 6.0 x 3.6 mm) standing upright 9 to 12 mm ahead of the pulp, 16 x 17 x 1.5 mm low-friction shoe, 3.5 to 4.5 mm under the pulp, two-axis joint required. MASS: about 2.7 g on the finger, about 19 g on the back of the hand. STANCE: flat shoe, arm driven. DONNING: hand loop plus an open cup pushed on against a table edge, one tail to route. PRESS: none on the finger, box switches only. POWER: about 1.75 mA, so 150 mAh gives about 86 h. SUPPLY: sensor quote-only. RESULT: physically possible, no user benefit found over B or D. | PMT9123 data sheet Table 3 (1.3 / 1.5 / 1.7 mm, 0.45 mA run) in scratch calculation, not kept Masses, radio current and joint are my estimates in scratch calculation, not kept |
| Why A must have a joint | A rigid head 10 mm ahead of the pulp stays in focus only within +/-1.15 deg of finger pitch. A median stroke spans 9.9 deg, which moves the sensor 1.75 mm against a 0.4 mm total window. | calculation: atan(0.2/10) and 10*tan(9.9 deg). Stroke span from ATTACK.md root cause 3 |
| OPTION B, weight moved to hand or wrist with a stand-off eye (OPN-1 mount A) | GEOMETRY: 8 x 14 mm head 17 mm beside the finger, lens 15 to 35 mm above the surface. MASS: 2 to 3 g on the finger, 15 to 25 g on the hand. DONNING: loop plus saddle. PRESS: thumb pad or remote switch. POWER: about 17 mA, so 8.8 h on 150 mAh, below the 12.1 h median day in the chair. SUPPLY: breakout out of stock at Pimoroni and The Pi Hut and marked Discontinued at Electrokit when I re-checked. RESULT: hold, for supply and charging. | OPN-1.md lines 13 to 16. Shop availability markup re-read. Occupancy figure from scratch calculation, not kept line 38 |
| OPTION C, puck core strapped or cupped to a finger | GEOMETRY: 28 mm disc under an 18 mm finger pushes each neighbouring finger 5 mm aside. The 15 mm height raises the pulp and changes finger pitch about 10 deg with the palm planted. MASS: about 7 g. PRESS: the strap pulls the finger onto the key. DONNING: an open cup is easy to enter but falls off when lifted, which removes the only reason for wearing it. RESULT: rejected. Keep the finger cup only as a loose top for the puck. | calculation: (28-18)/2 and asin(15/85). Key and strap conflict from ATTACK.md RIV-2 refinement |
| OPTION D, forearm cuff sled holding a small mouse (CARRIED FORWARD) | MASS: 165 to 188 g, carried by the table, not the person. STANCE: flat at 0 deg, forearm about 5 mm above the tray. DONNING: lower the arm in from above, no closed loop. PRESS: remote switch, or a paddle on the mouse that stands on the table. POWER: one AA cell, no charging. SUPPLY: any small mouse from any maker. RESULT: best match to moving the arm without holding, dropping or losing the device. | calculation in calc.py. Mouse data in evidence |
| OPTION E, passive tag or pen read by a fixed pad | A battery-free tablet pen on a splint is proven in principle: the 1997 study used a tablet's cordless sensor on a finger thimble and on a forearm splint. Flat home-wound finger tags are unproven on stock pads. RESULT: the best partner. The sled pocket takes a pen insert, so nothing on the body has a cell. It needs a fixed pad about 172 x 110 mm on the tray and a pen within about 10 mm of it. Flat finger tags stay parked. | https://www.yorku.ca/mack/CHI97.html and WRN-1.md lines 13 to 16 |
| Sled base | One flat printed plate 200 x 85 x 3 mm. The rear 110 mm is an open trough for the lower forearm, 45 to 75 mm wide by foam choice, walls 22 mm high. The front 90 mm carries the palm and relaxed fingers so they do not drag. Relief hole under the bony bump at the wrist. Prints whole or in two bolted halves. One 50 mm wide strap with a large pull loop is optional. | choice, sized to an ordinary 220 mm printer bed |
| Mouse pocket | Open frame up to 100 x 62 mm inside, bolted to either long edge, so one print serves left and right. The mouse stands on its own feet on the table and floats up and down 4 mm, so arm weight never reaches it and its factory lens height is unchanged. | choice. Fits M187 (81.9 x 49.4 x 31.8 mm) and M185 (99 x 60 x 39 mm) |
| Taking the slack out of the pocket | A printed leaf spring presses the mouse against two fixed pads with 0.15 to 0.33 N. That exceeds its foot drag (0.10 to 0.22 N), so there is no lost motion on reversal, yet leaves 0.37 to 0.65 N to seat it. A plain loose pocket with 1 mm clearance each side would lose 2 mm at every reversal. | calculation in calc.py: mouse weight 0.51 and 0.74 N, friction 0.2 to 0.3, preload 1.5 times foot drag |
| Force to move the arm | Load on the sled 9.2, 11.0, 12.9 and 16.6 N for a 50, 60, 70 and 90 kg person. Drive force at 70 kg is 1.9 N at friction 0.15, 3.2 N at 0.25, and 5.9 N for bare skin at 0.46. | calculation: 0.022 x body weight x 0.682/0.80, elbow supported. Segment ratios from the BMC notebook, skin friction from PMID 10493141. Healthy-body ratios, so wasted limbs are lighter. BOD-3's 16.5 N for 60 kg appears to use 0.028 instead of 0.022 |
| Tilted trays and choice of pads | The loaded sled stays put up to 8.5 deg at friction 0.15 and 14.0 deg at 0.25. At 8 deg of tilt the arm pulls downhill with about 1.8 N. Fit slippery PTFE or UHMWPE pads for weak users on level trays and felt pads for tilting trays. | calculation atan(friction) and 12.9 x sin(8 deg) |
| Tipping | Four pads, two of them under the pocket's outer edge, so the support base is 137 mm wide and the pocket cannot rise unless the arm tips the whole sled. Moment needed is about 0.48 N m away from the mouse and 1.29 N m toward it. | calculation: 12.9 N x 37 mm and x 100 mm |
| Pointer scale | At 1000 counts per inch, 60 mm of arm travel is 2362 counts, so a gain of 0.81 crosses 1920 px and a 24 px target is 0.75 mm of travel. At 100 mm of travel the target is 1.25 mm. | calculation in calc.py. M185 resolution from its specification page |
| Heading | Axes stay fixed to the forearm, so there is no puck-style spin. Swinging about the elbow gives a constant oblique direction of about 13 to 16 deg because the mouse sits 70 mm to one side. The box corrects it once with its stored axis rotation. | calculation atan(70/250) and atan(70/300). HID Remapper README says it can rotate mouse axes by arbitrary angles |
| Latency | The sled adds none. The box is quoted at 0.85 ms by its maintainer. The wireless mouse itself is unmeasured, and no published figure was found. The rule stays under 20 ms end to end, with a wired mouse as fallback. | COM-1.md evidence for 0.85 ms (not re-opened). Search for M185 latency returned nothing usable |
| RING REOPENING CONDITION 1, need | At least two people who have tried the sled, a strapped touchpad, a cuffed tablet pen and a commercial thumb ring still have no pointer they would keep, and their reason is that the wearable must be on the finger. | choice |
| RING REOPENING CONDITION 2, motor evidence | For those same people, a tablet pen tip strapped to the finger beats the same tip on a forearm splint, on the same tablet: more tasks completed, or 10% faster with no more errors. This needs only a borrowed tablet and tape. | choice, copying the 1997 method. The non-disabled result points the other way |
| RING REOPENING CONDITION 3, sensor | A sensor in stock with a public price at two sellers. Coupon error 5% or less on matte laminate, wood, white paper and cotton at 5 mm/s and faster. It tolerates 1.75 mm of height change and +/-12 deg of tilt, or comes with a dimensioned, tested two-axis joint. | calculation above plus ATTACK.md CRT-2 and root causes 1 and 3 |
| RING REOPENING CONDITION 4, wearing | 3 g or less on the finger, 5 mm or less under the pulp, cell off the finger, 16 h or more of use between drop-in charges, left and right versions, and put on and taken off alone with one hand in 5 of 5 tries. | choice. 16 h covers the 12.1 h median day in the chair with margin |
| RING REOPENING CONDITION 5, scope | It returns only as a pointing head for the shared box, with no click on the finger and no paired second ring. | choice, from ATTACK.md root causes 5 and 6 |
| TWO-RING HUB | Retire the pair and the ESP32-S3 hub board as a product. Merging a pointer with switches is still right, but the box does it with one pointer and jacks. HID Remapper already merges several Bluetooth or USB devices into one mouse. The present hub cannot do that because it ignores any device without the PowerFinger marker. | firmware/hub/components/ble_central/ble_central.c:279-285 and :693. HID Remapper BLUETOOTH.md: 'You can connect multiple Bluetooth devices at the same time' |
| HUB FIRMWARE TO REUSE | KEEP event_composer.c (353 lines) and its 23 host tests as the merge and safe-release rules: a disconnect releases buttons and clears motion, a held button is ignored after a role change until released, and motion is restored if USB refuses a report. Its only hub dependency is HUB_MAX_RINGS from ble_central.h. CHANGE: rename ring to source, widen motion input from 8 to 16 bits, add wheel and latch state. PARK ble_central.c, role_engine and the companion protocol. DROP two-button chords as defaults because they need simultaneous presses. | repo: firmware/hub/components/event_composer/event_composer.c, include/event_composer.h, firmware/test/test_event_composer.c |
| Software scope | No firmware in the sled. The box needs a named sled profile: axis rotation, gain, freeze distance in millimetres, and the mouse's own buttons disabled unless the paddle is fitted. The safe-release rules are offered upstream to HID Remapper as test cases. Both projects are MIT. | HID Remapper README and LICENSE |

### Behaviour

- FIND: the sled lives on the tray on a 400 mm soft cord with a break-away link. It cannot roll and cannot be lost.
- PUT ON: lower the forearm into the open trough from above. The strap is optional and closes by sweeping one large loop with the other hand or the mouth. No buckle and no closed ring.
- MOVE: slide the arm from shoulder and elbow. The hand can be open, fisted, splinted or limp.
- STOP: stop pushing. Pad friction holds the arm still on trays up to about 8 deg with slippery pads or 14 deg with felt.
- CLICK: press a switch plugged into the box, or the paddle beside the thumb if fitted. The box holds the cursor still from first contact until a set distance is exceeded.
- RIGHT CLICK: tap switch 2.
- DRAG: press the latch switch, move, then press it again. The box shows a light and sounds a tone while the button is held.
- SCROLL: hold switch 2 and slide fore and aft.
- FREEZE: tap the freeze switch, move the arm back to a comfortable place, tap again. No lifting is needed.
- LATCH: only the box can latch, never the sled. The latch releases if the mouse or box is unplugged.
- CUE: all lights and sounds are on the box, in view and within hearing. The mouse needs none.
- REST: leave the arm in the trough and tap freeze, or raise the arm straight out.
- TAKE OFF: lift the arm. If strapped, pull the loop once.
- BATTERY: one ordinary AA cell, changed by whoever helps with batteries. The box should warn when the mouse goes silent (still to be written).
- SLEEP: some wireless mice may need a click to wake (my inference). A mouse is accepted only if sliding the sled wakes it.
- UNPLUG: pulling the mouse receiver or losing its signal must release every button within the box's safe-release rule.
- RECOVER: hold the box profile key for plain pass-through, or plug the mouse receiver straight into the computer. The sled then still works as an ordinary mouse.
- WITHOUT THE BOX: the paddle and the mouse still give move and left click on any host that accepts a mouse.

### Parts

| Part | USD | Basis | Second source |
|---|---:|---|---|
| Small wireless mouse, one AA cell, USB receiver (Logitech M185 as reference) | 12.99 | https://www.logitech.com/en-us/shop/p/m185-wireless-mouse, sale price, list 17.99, in stock | Any mouse up to 100 x 62 mm, for example M187 at 17.99, or the person's own |
| Printed base, trough walls, pocket, leaf spring and paddle, about 96 g plus 15% waste | 2.21 | calculation at USD 20/kg filament (allowance) | Any PETG or PLA supplier, or cut from 3 mm plastic sheet or plywood |
| Glide pads, slippery set and felt set | 0.60 | allowance | UHMWPE tape, PTFE mouse feet or furniture felt |
| Closed-cell foam and washable cover | 1.00 | allowance | Craft foam, splint padding or towelling |
| 50 mm hook-and-loop strap with pull loop | 1.20 | allowance | Any haberdashery |
| Bolts and nuts for the reversible pocket | 0.30 | allowance | Standard M3 or M4 |
| Soft cord with break-away link | 0.40 | allowance | Any cord and a hook-and-loop tab |
| Low-friction tape inside the pocket | 0.20 | allowance | UHMWPE or PTFE tape |
| **Total** | **18.90** | | |

### Safety

- Skin: mean pressure under the arm is about 14 to 25 mmHg for 50 to 90 kg users over 110 x 45 mm. That already overlaps the 20 to 40 mmHg range quoted for skin capillaries, and bony points will be higher. People without feeling in the arm need a relief hole at the wrist bone, soft foam and skin checks agreed with their therapist. Stop at any mark that does not fade.
- No closed loop is the default. The strap must open with one pull and must never be needed to keep the arm on a level tray.
- Spasm: the arm must be able to leave upward at any moment. Walls stay at 22 mm, with no hooks or finger holes.
- The cord must break away and must not reach the neck, breathing tubes, wheels or a joystick. Do not fit the sled beside a live drive joystick unless the chair is locked.
- Pinch: cover the gap between pocket and plate, and keep the leaf spring below 0.5 N.
- Power is one AA primary cell inside a finished commercial mouse. There is no lithium pack or charger on the body.
- A latched drag must never exist without the box's light and tone, and must drop on unplug.
- Do not leave a hot laptop, a drink or a sharp tray edge inside the sled's travel.
- This is a computer access aid. The stroke studies were supervised exercise, so no therapy benefit may be claimed.
- Factual patent note only: forearm supports that travel with a mouse are described in US5265835 (1992 filing, lapsed). No clearance opinion is given.

### Tests, cheapest first

**1. Tape-and-tablet strap-site test, which also decides the ring** Needs: A borrowed battery-free pen tablet, tape, the person's own splint or a foam-topped board, felt, their own mouse and best current pointer, and one switch. No custom hardware. Method: With people who fit the first profile, compare in rotated order: (a) their own best device, (b) their mouse fixed to the end or side of the splint, (c) the pen tip on the splint, (d) the pen tip strapped to one finger, (e) a touchpad strapped to the tray. Use the repo's offline click, select and drag tasks, the same click method in every arm, on level and tilted trays. Repeat in later sessions. Record completions, slips, help needed, fatigue and choice. Pass: SLED: at least one person completes 3 of 3 rounds with (b) or (c) and either beats their own device, tires less, or clearly prefers it. RING CONDITION 2: at least two people do better with (d) than (c). If it fails: If (a) or (e) is as good for everyone, publish the result and stop the sled. If (d) never beats (c), the ring stays retired.

**2. Printed sled on the bench** Needs: One printed sled, two mouse models, a 13 N dummy arm (about 1.3 kg), a luggage scale, a ruler, a hinged tray, and laminate, wood and tablecloth. Method: Measure steady pull and break-away pull, slide angle with each pad set, cursor travel lost at 20 reversals of 5 mm, re-seating after 20 lifts, tracking with the arm load rolled to each edge, waking from sleep by sliding, and drop from table height. Pass: Pull 2.0 N or less on laminate with slippery pads. Holds at 12 deg with felt pads. 0.3 mm or less lost per reversal. 20 of 20 lifts re-seat. Wakes within 5 mm of travel. No button left down after 20 receiver removals. If it fails: High pull: change pads or add rolling balls. Lost motion: raise the spring preload or fix the mouse to a hinged flap. No wake on movement: remove that mouse from the tested list.

**3. Delay check** Needs: A second, wired mouse taped to the same sled and one computer that logs both. Method: Slide the sled in quick strokes, line up the two motion records, and read how far the wireless mouse lags, directly and through the box. Pass: The wireless path adds no more than 10 ms over wired, and the full path measured by high-speed video stays under 20 ms. If it fails: Use a wired mouse with a slack loop, or list only mice that pass.

**4. Alone, one-handed and day-long use** Needs: The printed sled, the shared box, and people from the first profile with their therapist. Method: Enter, start, freeze, click, drag, scroll and leave without help, five times. Then use it for ordinary computer work across their usual day with agreed skin checks. Change the chair tilt during use. Pass: 5 of 5 entries and exits without help, no lasting skin mark, no loss of the device, and the person chooses to keep it. If it fails: If entry needs a helper, say so and compare it with devices that also need one. A skin mark stops use until the trough is changed.

**5. Click-site comparison** Needs: The box, one remote switch and the thumb paddle. Method: 50 cued clicks and ten latched drags with the switch at the other hand or elbow, at the head, and with the paddle. Pass: At least one site gives 95% first-try clicks with cursor movement inside the person's limit. If it fails: If the paddle always loses, remove it. If a head or chin switch slows work badly, as the 2009 combined-body-part results suggest, prefer another arm site.

### Repository changes this would need

- `hardware/sled/ (new)`: Parametric OpenSCAD source, print files, parts list, assembly and disassembly, pad choices, tested-mouse table, and a tablet-pen insert for the same pocket. CERN-OHL-S 2.0.
- `hardware/compact/README.md and hardware/compact/ring/`: Mark the ring as archived and not to be built, with the five reopening conditions. Leave the files in place as a defensive publication.
- `README.md`: Lines 3 to 17: lead with the shared box and chosen heads. Remove the ring as the first form and state that it was retired, and why.
- `docs/ACTIVE-LANE-CHECKLIST.md`: Lines 9 to 13: replace 'A usable ring remains the first product goal' with the box plus heads chosen by ability. Remove Gate 4 two-ring composition. Needs the owner's sign-off.
- `docs/GO-NO-GO-RUBRIC.md`: Gate 0 (lines 61 to 69), Gates 1 and 2, Gate 4 (line 235 onward) and the first-product rule in Gate 6: remove the ring pair and hub as the lead claim. Add a gate that names the person's own device and a strapped touchpad as rivals.
- `docs/COMBINATORICS.md`: Lines 159 to 162: correct the claim that forearm movement is 'insufficient for precision pointing', since the 1997 study measured 4.14 bits/s for the forearm against 2.96 for the finger. Mark 'The Universal Ring' (653) and 'Canonical Setup' (789) as retired.
- `docs/ACCESSIBILITY-RESEARCH.md`: Lines 501 to 504: withdraw the statement that a fingertip ring needs no wrist movement. Add the arm-skate, 2009 quadriplegia and 1997 limb studies with their limits.
- `docs/BENCH-INPUT-COMPARISON.md`: Add the strap-site arms: mouse on splint, pen on splint, pen on finger, strapped touchpad.
- `firmware/hub/components/event_composer/ and firmware/test/test_event_composer.c`: Extract as a board-neutral merge module: ring becomes source, 16-bit motion input, wheel, latch state, no dependency on ble_central.h. Keep the 23 tests and add receiver-removed-during-latch.
- `firmware/hub/README.md (new), docs/MULTI-RING-PROTOCOL.md, hardware/shared/USB-HUB/`: Mark the ring hub as archived. Point to HID Remapper for merging ordinary USB and Bluetooth devices, and keep the disconnect and stuck-button rules as the box's requirements.
- `docs/IP-STRATEGY.md and docs/PATENT-CLAIM-MAP.md`: Record as prior art, fact only: the 1997 finger, wrist and forearm devices, the 2010 to 2014 mouse-in-arm-skate papers, and US5265835.
- `hardware/contracts/prototype-bom.json and AGENTS.md`: Propose to the owner: drop the base-ring ceiling and the 10 mm ring height line, and record the owner's budget decision.

### Evidence

- On one apparatus, a forearm-strapped sensor beat a finger-worn sensor. https://www.yorku.ca/mack/CHI97.html and the paper text in scratch calculation, not kept, lines 318 to 390. Finger 927 ms, 8.8% errors, 2.96 bits/s (3.15 without the 3 mm target). Forearm 741 ms, 4.0%, 4.14 bits/s. Subjects 'wore the thimble on their index finger'. The forearm device 'is strapped onto the forearm with the palm and the middle finger resting on the upper portion of the splint'. Ten non-disabled people, one axis
- A mouse built into a strapped arm skate has been used at home by disabled people. https://pubmed.ncbi.nlm.nih.gov/24662811/ (abstract opened through NCBI). 'exergaming with a computer mouse embedded within an arm skate', N=13 chronic stroke, 9 or 16 hours of game play. 'No participants withdrew as a result of adverse effects.' Upper limb score rose 4.9 points. Uncontrolled exercise study, not a computer-access trial
- Construction of that device, and that sessions were supervised. https://anzctr.org.au/Trial/Registration/TrialReview.aspx?id=365054 and https://www.resna.org/sites/default/files/legacy/conference/proceedings/2013/CAC/Jordan.html. 'a tray that supports the lower arm, with Velcro straps to hold the arm on the tray. Embedded within the support, beneath the hand, is a standard computer mouse that controls a cursor'. Used 'in their own homes, generally using their kitchen table'. 'Sessions were supervised by one of the three authors'
- The product made for this group is gone. https://inclusiveinc.org/products/nogrip-mouse-package. 'For C5, C6, and C7 quadriplegics with arm movement but no finger function or grasp'. 'Rest hand passively in optical USB mouse, move with bicep & shoulder muscles.' 'NO LONGER MANUFACTURED'. Dhs. 1,856.00, 'Sold out'
- Wrist or hand mousing with rotated axes works for people with cervical injury, and clicking with a second body part lowers efficiency. PMID 19423450 (abstract opened). 30 splinted volunteers and 15 people with cervical injury. Unilateral hand 69 to 100, wrist/hand 65 to 73, bilateral or limb with chin 45 to 53 %AP. The rotated mouse was 'equivalent to that for operating a trackball using the dominant hand'
- The best ring sensor has a narrow window and no public price. PMT9123 data sheet Table 3 in scratch calculation, not kept, plus https://www.epsglobal.com/products/semiconductors/sensing-and-haptics/optical-tracking/low-power,-right-angle-optical-track-sensor-(ots) and https://precisionlogicinc.net/parts/pmt9123qstvit. Distance from package edge 1.3 / 1.5 / 1.7 mm, 0.45 mA run, VDD 1.7 to 2.0 V. EPS shows 'Price $0.00, Quantity breaks available'. Precision Logic: request a quote, '$300 minimum order per line item'
- The stand-off flow sensor is still not a safe supply. https://shop.pimoroni.com/en-us/products/paa5100je-optical-tracking-spi-breakout, https://thepihut.com/products/paa5100je-near-optical-flow-spi-breakout, https://electrokit.com/en/rorelsesensor-optisk-15-35mm-paa5100je. Page availability markup read again: OutOfStock, OutOfStock, Discontinued
- Skin drags much harder than a glide pad. PMID 10493141 (abstract opened). 'The average coefficient of friction for all measurements is 0.46+/-0.15', palm 0.62, nylon lowest at 0.37. The pad values of 0.15 to 0.25 are my assumption, to be measured in test 2
- Weight of the forearm and hand. https://raw.githubusercontent.com/demotu/BMC/master/notebooks/BodySegmentParameters.ipynb. 'Forearm hand EJC-STYL 0.0220 0.682 0.318'. At 70 kg the segment weighs 15.1 N, about 12.9 N of it on a sled with the elbow supported
- Commodity mouse size, battery, resolution and price. https://support.logi.com/hc/en-ca/articles/360023302074-M185-Technical-Specifications and https://www.logitech.com/en-us/shop/p/m185-wireless-mouse. 39.0 x 60.0 x 99.0 mm, 75.2 g, 1 x AA, 12 months, 1000 DPI. USD 12.99 (list 17.99), 'In stock. Ready to ship'. M187 is USD 17.99, and its 81.9 x 49.4 x 31.8 mm and 51.9 g were seen as a snippet only
- The open box firmware already does rotation, drag lock, scroll, wireless receivers and merging. https://raw.githubusercontent.com/jfedor2/hid-remapper/master/README.md, BLUETOOTH.md, custom-boards/README.md and LICENSE. 'rotate mouse axes by arbitrary (non-90 degree) angles, drag-lock for mouse buttons, scroll by moving the mouse'. 'Wireless receivers are supported'. 'You can connect multiple Bluetooth devices at the same time.' The v4 board has 'eight 3.5mm connectors'. The MIT License applies to the software
- The hub cannot be reused as a general receiver, but its merge logic can. firmware/hub/components/ble_central/ble_central.c:279-285, :693 and firmware/hub/components/event_composer/event_composer.c. Devices without the PowerFinger service-data marker are skipped. The composer holds the rule 'on disconnect, immediately release all buttons', with 23 RUN_TEST entries in firmware/test/test_event_composer.c
- A closed core with printable tops already exists, and commercial arm skates cost far more than the print. https://www.microsoft.com/en-us/d/microsoft-adaptive-mouse/8pjx197lnqd7 and https://www.alimed.com/products/ergo-arm-skate. Microsoft Adaptive Mouse 57.3 x 57.3 x 20.6 mm, 44.3 g, USD 69.99, 'download 3D-printable designs'. The CDW Canada page says discontinued on August 06, 2025, while Microsoft's page is still marked in stock. Ergo Arm Skate USD 271.71, 'Wide straps keep arm secure and comfortable', 'Four casters'
- Pressure range that makes skin checks necessary. PMC10014985 (text opened through NCBI). 'healthy capillary pressure in human skin ranges from 20 to 40 mmHg, with 32 mmHg being considered the average'. Not specific to the forearm or to spinal injury
- A forearm support travelling with a mouse is old, lapsed art. https://patents.google.com/patent/US5265835. Filed April 13, 1992. Lapsed for unpaid fees effective December 3, 1997. The page read does not describe the mouse being attached to the support

### Open questions

- Do C5 to C7 users prefer the sled to a trackball? Both spinal-injury participants in the 2008 study had chosen trackballs, and all direct sled evidence is from stroke.
- Can they get in and out alone? The arm-skate studies were supervised and do not report independent set-up.
- What are the real friction and break-away force of pads under a limb on laminate, wood and tablecloth? Jerky starts could spoil 0.75 mm corrections.
- Is any low-cost wireless mouse fast enough end to end, and which ones wake on movement alone? No published figure was found.
- How much force does the thumb paddle need, and does pressing it disturb the cursor before the box freezes it?
- Does the 13 to 16 deg oblique direction from side mounting bother users once a single rotation is applied, or should the mouse sit under the palm as in the stroke device?
- Should the default insert be the mouse or the battery-free tablet pen for people whose tray can hold a fixed pad? Test 1 compares them.
- Is there an existing open print file for an arm skate or forearm mouse cradle that this should join? Limited searching found none.
- Bed users without a firm board and people who need the wearable on the finger with a bare palm remain unserved. Is that group large enough to meet ring reopening condition 1?
- The owner must approve retiring the ring as the first product goal, because AGENTS.md, the active checklist and the rubric all name it.

## Draft: Slide head: a stock battery-free pen tablet under a plain lid, moved by an unpowered fist trough or finger dish

A thin drawing tablet lies on the tray under a smooth plastic sheet. Your closed fist rests in an open plastic trough, or your fingertip rests in a small dish, and you slide it a coin's width or more to move the pointer. The tablet feels only the pen clipped to the trough, so your hand, sleeve and forearm can rest anywhere. Nothing on your hand is powered, charged or strapped on, and you leave by pulling back. Clicking, freezing, dragging and scrolling come from switches on the separate access box.

**Drafted verdict: test with borrowed parts first.** The physics is ordinary and the parts are on sale, so nothing needs a circuit board. Three things are still unknown, and a borrowed tablet and a cardboard sled can settle them: whether a named person does better than with their best touchpad or trackball, what delay the tablet's own smoothing adds (makers publish none), and whether the box reads real tablets without a firmware change. If the bare tablet and a sled serve everyone, publish the prints and settings and stop. Hold the open magnet deck: it wins only when the top must be low and small.

**First user.** An adult with C5 to C6 tetraplegia whose hand rests as a closed fist or in a splint, who can slide the propped forearm at least 20 mm ten times on a tray, has a second switch site and no implanted device. What they can buy today: a touchpad at about USD 25 that misreads a fist, a trackball that needs a free finger, a bare tablet at USD 24 to 32 that needs a pinch grip, or a head tracker at USD 995 to 1,286 (figures from WRN-1). The trough removes the pinch, the tablet cannot register the resting hand, and rails give a physical stop. The closest evidence is one C5 tetraplegic stylus user whose errors fell from 37.5% to 12.5% when he could push against a physical edge.

**Not for.** People who cannot slide any part 10 mm (use COM-5, the micro stick). People with late muscular dystrophy using the fist trough: a 70 kg person needs roughly 1.0 to 1.7 N to slide it, so offer only the dish. Anyone with clean one-finger contact, who should buy a touchpad. Anyone with an implanted device until its maker or their clinician agrees. Steel trays until tested. Fragile or insensate skin without a carer's skin checks. iPhone and iPad only through the box.

**Cheapest useful version.** About USD 25.3 bought new, or about USD 1.3 for someone who already has a tablet: XP-Pen Star G430S (23.99) plus a printed dish, glide tape, rails and cord stuck straight onto the pad. The free OpenTabletDriver (LGPL-3) on Windows, macOS or Linux supplies any field size and relative mode, and a switch the person already owns supplies the click. It loses use before log-in and on locked-down or mobile hosts, the light and tone, the measured freeze, the closed lid and the apron a fist trough needs. The full head with the box is 43.89 + 15.77 (COM-1's corrected figure) = USD 59.66. The extra buys closed-fist use, any host and clicks that hold still.

### Specification

| Item | Value | Basis |
|---|---|---|
| Reference tablet | Huion H420X: 106 x 66 mm active, 172 x 109.6 x 7 mm, 105 g, no buttons, detachable USB-C, nib sensing height 10 mm, over 300 reports/s, no tilt output. ChromeOS 88+ and Android 6+ listed, iOS not. | https://www.huion.com/products/inspiroy-h420x opened |
| Second maker | XP-Pen Star G430S: 4 x 3 in active, 2 mm thick, 233 reports/s on the product page, no buttons, fixed cable. Reading height 10 mm. | https://www.xp-pen.com/product/star-g430s.html opened. Reading height from the community sheet https://docs.google.com/spreadsheets/d/17_chn3Zog4bxLH_cSqKT9q8AUgtjvStt_ejzvz2UckM |
| Third maker | Wacom One S CTC4110WL: 152 x 95 mm active, 188 x 141 x 8 mm, 200 g, USB-C, accepts third-party EMR pens. It is a wireless model with an internal battery, so run it wired. Reading height 10 mm is snippet only. | Wacom factsheet PDF at estore.wacom.com/media/sebwite/productdownloads//6/6/661399_wacomone_factsheet_en_tablet.pdf opened; battery from the nahkd123 review of the M size |
| Tablets that do not count or do not fit | Gaomon is described as a Huion budget brand and a Gaomon M106K uses Huion's USB vendor ID 256C, so it is not a separate maker. Wacom Intuos S (056A:0374) exposes only vendor-page usages, so the box cannot read it as is. Avoid Huion H640P and H430P (smoothing rated Very Bad). | wacom-hid-descriptors repository parsed by scratch calculation, not kept; Kuuube buying guide; kw0.gitbook.io Huion page |
| Deck | 300 x 240 mm: 4 mm plywood or HDF base, tablet, foam filler of the tablet's thickness, and one continuous 1.5 mm PETG lid. Top is 12.5 mm above the tray, or 8.5 mm without the base. One closed wipe-clean surface, no tablet edge under the hand, and a replaceable wear face. Add a forearm rest of equal height. | choice; 4 + 7 + 1.5 mm. Lid flatness and wear untested |
| Coil height | Nib held 1.0 +/-0.5 mm above the lid by a socket shoulder, set with a 1 mm card and locked by a nylon screw. Nib to tablet is 2.5 mm against 10 mm rated, leaving about 7 mm of lift. Coil centre is then about 11 to 13.5 mm above the tablet. | calculation. Coil position inferred from PetaPixel's report that Huion moved the pen sensor from 6 mm to 3.5 mm, plus an assumed 10 mm coil |
| Lean | Pen upright, 0 +/-2 degrees, in both sleds. Leaning gains nothing once a sled holds it, and a full pen at 45 degrees puts its mass about 57 mm ahead of the nib. | calculation, half of 163 mm x sin 45 |
| Lean error if someone uses a free cuff instead | My loop model gives a net shift of 0.1 to 0.6 mm per 10 degrees, up to 2.6 mm at 60 degrees, with no signal loss. The field pattern offsets much of the geometric 1.5 to 1.9 mm. Real loop sizes are unknown. | calculation scratch calculation, not kept, three assumed loop layouts |
| Signal against height | Relative to a 1 mm nib gap: 0.8 at 2 mm, 0.5 to 0.6 at 4 mm, about 0.2 at 10 mm. The working point keeps roughly three to four times the signal at the rated limit. | same calculation |
| Fist trough | Floor 110 mm long, 8 mm above the lid, 4 mm washable liner. Inside width 70, 85 or 100 mm, or the person's fist plus 10 mm. Side walls 30 and 22 mm high, front wall 25 mm and padded, rear fully open. Pen axis 14 mm ahead of the front wall, 45 to 55 mm ahead of the hand centre. About 110 g. | choice, to be sized from a cardboard mock-up. No sourced closed-fist percentile table was found |
| Finger dish | 48 long x 44 wide mm base, oval dish 18 x 24 x 3 mm with an open rear edge to hold heading, pen axis 18 mm ahead of the finger pad. The finger cannot sit over an upright pen, so the pen goes just ahead of it. About 25 g with a 13 g pen, tipping at about 25 degrees forward and sideways. | calculation scratch calculation, not kept; side angle recomputed for a 22 mm half-width |
| Short-pen option | A Samsung S Pen (107.3 x 5.8 x 4.35 mm, 3.04 g) on a Wacom One cuts the post by a third and the dish sled to about 15 g, tipping only past 49 degrees. One owner reports it works on the M size. Use a version without Bluetooth. | https://nahkd123.github.io/posts/2024-08-09_tablet_ctc-6110wl_review.html opened; S Pen size and weight snippet only (samsung.com/id) |
| Pen offset effect | 18 mm offset moves the reading 1.6 mm per 5 degrees of slip, 50 mm about 4.4 mm. This is error only if the sled turns against the hand. When the trough turns with the arm it adds about 17% sideways gain (350 against 300 mm from the elbow). | calculation. Hence the keyed trough and oval dish |
| Fist dome | Not in the first set. A dome needs the hand to open and drape over it. For a closed fist the trough replaces it. | choice from the entry task; no user data |
| Print orientation | PETG. Trough and dish print floor-down without support, so the pen bore stands vertical and round. Split collets print standing for 10.8 mm round, 10 mm round and 5.8 x 4.35 mm pens. Rails print flat. Nylon fasteners only within 30 mm of the coil. | choice; pen sizes from the community tablet sheet |
| Glides | Four 12 x 30 mm UHMWPE pads at the trough corners, a continuous 5 mm band on the dish. Swap to felt for sloping trays or spasm. | docs/GLIDE-SYSTEM.md:51-64 prefers UHMWPE and avoids PTFE |
| Force to slide | Dish: 0.07 to 0.15 N at friction 0.2 with 0.1 to 0.5 N of finger load. Trough with the elbow propped: about 6 to 11 N of load for 50 to 90 kg people, so 0.8 to 1.4 N at friction 0.12 and 1.3 to 2.2 N at 0.2. | calculation, order of magnitude. Body-segment fractions recalled, not re-opened. Friction assumed |
| Tray slope | A released sled slides past about 7 degrees at friction 0.12, 11 at 0.2 and 17 at 0.3. Reported median chair tilt is 8 degrees, so felt or a freeze before letting go is needed. | calculation; 8 degrees from the SCIRE table as opened by the access judge in LAY-1 |
| Field per person | Start at 20 x 12 mm. Then 30 x 17, 45 x 26 or 66 x 38. Rule: ask for ten comfortable slides, take the shortest, set the rails to 80% of it. Below 10 mm use COM-5. | choice; the 2008 client needed an area 'roughly the size of a nickel' (Wisconsin report p. 13, opened) |
| Rails | Removable 4 mm high foam D-strip on front and sides at sled outline plus field, rear open. They are the felt edge, the spasm stop and the backstop for entering the trough. | choice; edge evidence from Froehlich, Wobbrock and Kane 2007 |
| Relative or absolute | Relative by default. Mapping 1920 px onto 20 mm is 96 px per mm, so a 24 px target is 0.25 mm and tremor goes straight through. Relative also works on Android. Absolute stays a per-host option for people who want a fixed map. | calculation; https://docs.gl-inet.com/kvm/en/user_guide/gl-rmq1/faqs/ opened |
| Speed gain | About 25 counts per mm when slow and up to 100 when fast, set per person in millimetres. Host acceleration off where possible. | choice |
| Default-mode report | Huion pen interface: 10-byte report ID 10 with tip, in-range, 16-bit X and Y, pressure. X and Y each run 0 to 32767 whatever the pad size, seen on five Huion models. If the H420X matches, that is 309 counts/mm in X and 496 in Y, so each axis needs its own scale or circles become ellipses 1.6 times too tall. | udev-hid-bpf Huion Inspiroy-2-S source and wacom-hid-descriptors; H420X itself is inference |
| Other default reports | XP-Pen G430S: report ID 7, in-range, X and Y 0 to 32767. Deco Mini 4: 20320 x 15240, 200 counts/mm. Wacom One S in both PC and Android modes: report ID 6, in-range, 15200 x 9500, a true 100 counts/mm. | wacom-hid-descriptors repository, parsed |
| How the box reads it | USB host port, standard pen interface, no vendor command. Each millisecond the preset takes X minus previous X only if in-range is set now and was set before, scales each axis to millimetres, applies slack, spasm hold and gain, then sends one relative mouse. Tablet keys are not passed through. | HID Remapper EXPRESSIONS.md operations input_state, prev_input_state, store and recall. Read from source, not run |
| Two parser traps | (1) If any connected device also declares a relative X or Y, upstream clears the shared X state every pass, so an absolute pen would jump. The G430S declares both, and so does any mouse on the same box. Remedy: keep the last non-zero reading in a register, or patch upstream. (2) The parser ignores HID Push and Pop. X and Y survive because the first definition wins, but pressure on XP-Pen is lost. It is not needed. | hid-remapper commit ccc5e06, firmware/src/remapper.cc:1464-1466 and update_their_descriptor_derivates; descriptor_parser.cc:45. Code reading only |
| Latency | 3.3 to 4.3 ms worst wait for a report, about 1 ms in the box, 1 ms for the host. That leaves about 14 ms of the 20 for the tablet's internal smoothing, which no maker states. A community guide rates it Minimal on Gaomon S620 and Wacom One S, Decent on H420X and G430S. | calculation; https://docs.google.com/spreadsheets/d/1DYVfiSpQqdpa4sWWYUALPmliOIuGyKog7B7LJJdmlhE opened. Ratings carry no millisecond values |
| Tether | 150 mm of 2 mm cord from the front of the sled to a post at the far edge, long enough for the whole field and short enough that the sled cannot leave the deck. No loop at the hand. | choice |
| Open magnet deck, corrected | Build it only if (a) the top must stay under about 15 mm high with the reading point under the contact (chin, lip, toe, light finger, under a cover), (b) more than about 7 mm must lie between hand and sensor, or (c) closed tablets are unacceptable or gone. A 5 x 2 mm N35 disc needs its centre 18.5 mm above the sensors, not 15: 11.7 G at rest, 13.4 G with a 0.8 mm press, under the 16 G limit. Noise is then 21 um median and 34 um worst over 70 x 50 mm, 18 and 22 over 24 x 24. A 4 x 2 mm disc works at 16 mm (24 and 40 um). | calculation, my re-run of lay/code/slab.py with Br 1.19 T; MMC5603NJ data sheet note 1 |
| Magnet mismatch in LAY-1 | The priced magnet is 6 x 3 mm, the designed one 5 x 2. At 15 mm the 6 x 3 gives about 48 G, beyond the sensor's +/-30 G range. It needs about 23.5 mm. | calculation against LAY-1.md parts line |

### Behaviour

- Enter: the sled parks against the front rail on its cord. Push the closed fist forward into the open rear of the trough until the padded front wall stops it. The sled cannot run away because the rail holds it. The box may start frozen, so nothing moves until input 2 is tapped.
- Move: slide the hand. Motion is relative, slow for fine work and faster for long moves.
- Stop: stop sliding. No spring pushes back. Palm, sleeve and forearm create no events because the pad senses only the pen.
- Re-centre: tap freeze, slide back, tap again. People who can lift may raise the sled so the nib is more than about 10 mm up; the box then holds the pointer and starts afresh on return.
- Edge glide, off until asked for: while the sled rests against a rail the pointer keeps moving that way, and stops as soon as the sled leaves the rail.
- Click: any switch in the box. The pointer holds from the first press until a set number of millimetres has been moved.
- Right click: tap input 2. Scroll: hold input 2 and slide.
- Drag: arm, then latch, with light and tone. Any later press releases.
- Freeze: tap input 2. A light shows it.
- Rest tremor: a slack band of 0 to 4 mm, set just above the person's resting shake, takes it out without delay. Shake during movement needs the box's slower filter, which adds the lag shown on the box.
- Spasm: above a personal speed (start at 300 mm/s) the box stops output, waits for calm, then starts from the new place. About 2.4 mm at 300 mm/s and 8 mm at 1,000 mm/s can pass first, before gain. Rails stop the sled at the field edge and the hand can leave through the open rear.
- Released on a slope: felt pads hold to about 17 degrees if friction is 0.3. Otherwise freeze first, because a sliding sled still moves the pointer until a rail stops it.
- Pen out of range or lost: pointer holds still, latch releases with a tone, nothing jumps on return.
- Unplug the tablet: motion stops and any held button is released. This must be tested in the box.
- Recover: replug the tablet. It returns to its plain pen mode because the box never sends the vendor mode command.
- Leave: pull the hand back. The cord and the open rear let it go without help.

### Parts

| Part | USD | Basis | Second source |
|---|---:|---|---|
| Battery-free tablet with pen (H420X) | 31.99 | https://www.tradeinn.com/techinn/en/huion-h420x-graphics-tablet/142276023/p page data opened: 31.99 USD, InStock | XP-Pen Star G430S 23.99 USD, InStock, https://www.xp-pen.com/store/buy/star-g430s.html. Wacom One S GBP 86.99 snippet only |
| Base board 300 x 240 x 4 mm | 2.00 | allowance | any plywood, HDF or HDPE sheet |
| 1.5 mm PETG lid and foam filler | 3.50 | allowance | polycarbonate or HDPE sheet, craft foam |
| Printed trough, about 110 g (dish is about 0.30) | 2.20 | allowance at USD 20/kg, rate from hardware/shared/P1/fixture/README.md | any printer. Cardboard or cut foam for trials |
| UHMWPE glide tape and felt pads | 0.80 | allowance | furniture glides |
| Washable foam liner | 0.60 | allowance | splint padding |
| Foam D-strip rails | 0.70 | allowance | weather strip or printed rails |
| Tether cord and post | 0.25 | allowance | any cord |
| Nylon screws and printed collet | 0.35 | allowance | any nylon M4 hardware |
| Non-slip feet and tray straps | 1.50 | allowance | any hook-and-loop strap and rubber feet |
| **Total** | **43.89** | | |

### Safety

- Electromagnetic field: the pad radiates near 500 kHz. One Wacom product notice warns of possible interference with medical devices. People with pacemakers, defibrillators, shunts or pumps ask their clinician or device maker first. The general advice found for display styluses is 15 cm.
- Keep the magnet deck and any magnetic mount away from the tablet. Wacom tells users to keep the pad away from magnets and off metallic tables.
- Skin: the little-finger edge and knuckles carry the hand's weight. Round every edge, use the washable liner, start with short sessions and check insensate skin.
- No strap over the hand in the first version. If a clinician adds one, it must peel open under a pull the wearer can make or a spasm would cause.
- Cord: 150 mm, no loop at the hand, clear of wheels and joystick. Route the USB lead off the far side.
- Do not mount where a slide could strike the chair joystick. Strap the deck so a spasm cannot throw it.
- Upright pen: 107 to 163 mm tall. Cap its top with a soft ball and never use this version near the face. Use the low magnet top or COM-5 there.
- A latch must show light and tone and release when the pen leaves range or the tablet is unplugged.
- The Wacom One contains a battery that a user cannot easily replace. Prefer the models without one.
- Small nylon parts and spare nibs stay out of reach of people who mouth objects.

### Tests, cheapest first

**1. Bare tablet, no driver** Needs: Any borrowed battery-free tablet, a computer, playing cards Method: Plug in with no driver installed. Raise the nib on cards to 1, 3, 5, 8 and 10 mm. Lay the whole bare hand and forearm on the pad for 5 minutes. Repeat on the steel tray and with 4 mm of wood between. Pass: The cursor follows at 5 mm or more, there are 0 events from the hand, and the tray does not change the reading by more than 1 mm. If it fails: No motion: that model has no plain pen mode, so drop it. Tray trouble: thicker base or another pad.

**2. Cardboard sled with the person** Needs: The same tablet, cardboard, tape, foam strip, the person's own switch and their best present pointer Method: Make a trough and a dish holding the pen upright 1 mm up. Field 20 x 12 mm first, then wider. Use the maker's or the free driver, relative. Twenty 32 px targets and three rounds of the repository comparison tasks, against their best touchpad, trackball or phone pad, order swapped. Pass: At least one named person completes 18 of 20 with the sled and 15 or fewer with every rival, or matches the best rival within 10% in time and prefers the sled. They also enter and leave the trough 5 of 5 times without help. If it fails: No one gains: publish the prints as an accessory and stop.

**3. Rails on and off** Needs: Test 2 set-up Method: Same tasks with and without rails, counting overshoots and lost sleds. Pass: Fewer errors or a clear preference with rails. If it fails: Drop rails for that person and keep only the front backstop.

**4. Box reads three makers** Needs: One Raspberry Pi Pico, the HID Remapper build, one tablet from each maker Method: Record default reports, load the preset, move exactly 20 mm along each axis, lift, return elsewhere, unplug mid-latch. Repeat with a mouse on the same box. Pass: Both axes within 2% after scaling, no output on lift or return, no jump with the mouse present, no button left down in 20 unplugs. If it fails: The shared-state fault is real: use the register remedy or send a fix upstream. If one maker still fails, remove it from the table.

**5. Delay** Needs: High-frame-rate phone camera, tablet and box Method: Start and stop the sled against a hard stop, hovering, 20 times per model. Compare with a wired mouse. Pass: End to end under 20 ms with filters off. If it fails: Use a model rated with less smoothing, or label the figure honestly.

**6. Lid, slope and wear** Needs: The finished deck and a tilting board Method: Measure static jitter through the lid, sled release at 5 to 20 degrees, friction new and after wiping and 5,000 strokes. Pass: Jitter under 0.05 mm, sled holds at 12 degrees on felt, no visible track in the lid. If it fails: Change lid or pad material. Heavy jitter means a thinner lid.

**7. Decide on the magnet deck** Needs: Notes from tests 2 to 6 Method: List people who failed only because the pen post was too tall, too heavy or off-centre, or who needed more than 7 mm of cover. Pass: At least one such person exists. Build the single-sensor, 24 mm travel version first. If it fails: Nobody needs it, so leave it as a published drawing.

### Repository changes this would need

- `hardware/slide/README.md (new, CERN-OHL-S 2.0)`: Deck, sleds, rails, tether, fitting steps, the reach-to-field rule, safety notes and the choice between tablet and magnet deck.
- `hardware/slide/slide.scad (new)`: Parametric trough, dish, collets, rails and card gauge. Parameters: fist width, pen diameter, nib gap, tablet outline, field.
- `hardware/slide/tablets.csv (new)`: One row per tested tablet: maker, USB IDs, active size, sensing height, report ID, counts per mm in X and Y, in-range bit, extra relative axes, smoothing result, measured delay, date tested. Mark untested rows.
- `firmware/access-box/presets/ (new, MIT)`: HID Remapper settings per tablet: gated difference, axis scale, slack, spasm hold, freeze. Offer upstream a fix for shared relative and absolute state. If eight expressions are too few, scope one small native module.
- `docs/BENCH-INPUT-COMPARISON.md`: Add 'battery-free tablet with sled' as a separate rival arm, not one of A to G.
- `docs/WAND-COMPETITIVE.md`: Add battery-free tablets at USD 24 to 45 with 10 mm sensing height. Correct lines 251-263, which claim the wand meets the tablet need.
- `docs/POWERPEN-SPEC.md`: State that a tablet pen in a sled covers most pen-grip users who can use a fixed deck.
- `docs/DEFENSIVE-PUBLICATION.md`: Add the disclosure paragraph below.

### Evidence

- The reference tablet senses the nib at 10 mm and has no buttons. https://www.huion.com/products/inspiroy-h420x. 106 x 66 mm; 172.01 x 109.6 x 7 mm; 105 g; sensing height 10 mm; more than 300 PPS; press keys none; iOS not supported
- Out of the box a Huion tablet sends a standard pen report, and only a special string request changes that. https://github.com/whot/huion-switcher README; udev-hid-bpf src/bpf/stable/0010-Huion__Inspiroy-2-S.bpf.c. 'the second one will be Usage Page (Digitizer), i.e. the pen. Pen events are sent via this device.' Pen descriptor: report ID 10, In Range, X and Y logical maximum 32767
- Huion default mode uses 0 to 32767 on both axes regardless of size. https://github.com/linuxwacom/wacom-hid-descriptors (H640P, H580X, H950P, HS64, Inspiroy 2 S), parsed locally. All show X 32767 and Y 32767. The active-area ratio is 1.6, so Y has 1.6 times the counts per mm
- Wacom One S is readable as a standard pen in both of its modes, and Intuos S is not. same repository: 0531:0100, 0531:0104, 056A:0374. One S: report ID 6, In Range, X 15200, Y 9500 in 0.01 mm. Intuos S descriptor: usage page FF0Dh only
- The G430S also declares a relative mouse axis. same repository, 28BD:0913, 177-byte descriptor. Report ID 1: Usage X, Usage Y, Input (Variable, Relative), beside report ID 7 with absolute pen X and Y
- The box firmware clears state shared by relative axes every pass and does not handle Push or Pop. https://github.com/jfedor2/hid-remapper commit ccc5e06, firmware/src/remapper.cc:1464-1466, descriptor_parser.cc:45. 'for (auto state : relative_usages) { *state = 0; }'. A usage joins that set if any interface declares it relative. The parser has no case for Push or Pop, and try_emplace keeps the first definition. Read, not run
- The box can compute relative motion from absolute input. hid-remapper EXPRESSIONS.md. input_state, prev_input_state, input_state_binary, store, recall, clamp; 'All expressions are evaluated once per millisecond'; 32 registers. Software under the MIT License
- Third-party pens work on the Wacom One, which reduces pen lock-in. Wacom One factsheet PDF; https://nahkd123.github.io/posts/2024-08-09_tablet_ctc-6110wl_review.html. 'compatible with third party pens (LAMY, Staedtler, …)'. Owner of the M size: 'It works with S-pen!!!'
- Internal smoothing differs widely between cheap tablets. https://docs.google.com/spreadsheets/d/1DYVfiSpQqdpa4sWWYUALPmliOIuGyKog7B7LJJdmlhE. S620 Minimal; CTC-4110WL Minimal; H420X Decent; G430S Decent; H640P and H430P Very Bad; CTL-4100 'Bad (Hover) - None (Drag)'. One enthusiast's ratings
- A physical edge greatly helped two motor-impaired stylus users, one with C5 tetraplegia. https://faculty.washington.edu/wobbrock/pubs/assets-07.02.pdf. 'error rates were reduced for these two users from 37.5% to 12.5% and 22.2% to 6.7%'; times '1.6s to 1.0s and 4.2s to 3.1s'. They were picked for analysis from 9 because the method suited them, on phone-sized touch screens
- The field must shrink to about 20 mm for some users. Wisconsin Final_Report.pdf p. 13. 'shrink down the active area on the tablet to roughly the size of a nickel'; the makers' minimum of a credit card was 'far too large for the client'
- Some people who lose the mouse keep useful stylus control, but reach is tiny and pen mass matters. https://www.cs.cmu.edu/~pebbles/papers/pebblesassetshtml/pebblesassets.html. 'they can often still use their fingers to control a pencil or stylus'; 'The provided metal Palm stylus is too short and heavy'; stylus users who still had a mouse were 24 to 40% slower
- The sensing coil sits a few millimetres above the nib. https://petapixel.com/2022/08/15/huion-inspiroy-dial-2-pen-tablet-review-perfect-price-to-performance. 'the sensor in the battery-free pen has been lowered from 6mm to 3.5mm'
- Metal tables and magnets are warned against, and medical-device interference is possible. https://cdn.wacom.com/f/ipi/0x0100/ipi-en.pdf and https://cdn.wacom.com/f/ipi/0x03cb/ipi-en.pdf. 'do not use the product on top of metallic tables, etc. Keep the device away from magnets and magnetic' fields; 'components or radio devices that emit electromagnetic fields, which have the potential to interfere with medical' devices
- Absolute pointers fail on Android. https://docs.gl-inet.com/kvm/en/user_guide/gl-rmq1/faqs/. 'Android devices can only be controlled in relative mouse mode'
- The magnet deck must be raised. MMC5603NJ data sheet, scratch calculation, not kept; my run of slide/code/mech.py and deck.py. 'External magnetic field on each axis not continuously higher than 16G.' 5 x 2 N35: 22.0 G at 15 mm, 11.7 G at 18.5 mm, 13.4 G at 17.7 mm. Noise 21.4 median and 33.6 um worst
- An open reader exists but is not ready to replace the tablet. https://patchouli.readthedocs.io/en/latest/. 'compatible with most commercial pens from different vendors'; hardware CERN-OHL-S, code GPLv3. No kit or price found

### Open questions

- I prepared a check that would compile the unmodified HID Remapper core on this computer and feed it the recorded tablet descriptors. The session's permission system declined it, so I did not run it. All box statements come from reading the source. Test 4 must confirm them.
- No descriptor for the H420X itself was found. Its default report is inferred from five sibling models.
- Real loop sizes, coil position and hover jitter are unpublished. The lean and height figures are from a simple model.
- Does any tablet drop into a slow or sleep state when the pen sits still for a long time, and how fast does it wake?
- Owner ruling: is a closed commodity tablet acceptable if it is recorded as the person's own replaceable pointer, with three makers tested and Project Patchouli named as the open path?
- Patchouli's code is GPLv3, not MIT, and no parts cost or finished reader was found.
- Do COM-1's freeze, latch and scroll plus this preset fit in eight expressions?
- Do people accept a 107 to 163 mm pen standing in front of the hand? If not, does the S Pen or a shortened pen module solve it before a magnet deck is considered?
- How much of the forearm's weight reaches the trough in a real chair with the person's own supports? The force figures use a propped elbow.
- No study of disabled people using a sled or cuff on an electromagnetic tablet was found.

