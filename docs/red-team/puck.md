<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->
# Refined puck: draft specification and corrections

Read [the decision document](../DESIGN-RED-TEAM.md) first.

> **This is a draft plus its corrections, not a build file.** Three reviewers checked it after it was
> written. **Where the draft and a correction disagree, the correction wins.** Nothing here has been built,
> powered or used by a person. Prices are public listings and allowances, not quotes.

Working names in this record: CORE is the box, RING is the ring decision and the cuff sled, SLIDE is the tablet
insert, MICRO is the micro stick, LAMP is the dot tracker and PUCK is the refined puck.

## Corrections that override the draft

### PUCK spec 'Inputs' and behaviour RIGHT CLICK / DRAG / FREEZE / RE-AIM

**Fatal, confidence 0.95.** One S2 tap has two or three meanings at once. It sends a right click AND arms the drag latch, and can also be the freeze toggle. The ordinary sequence 'right click, then click a menu item' therefore latches the primary button down. That is the stuck button CORE calls the main hazard. A long hold also starts re-aim, so slow pressers lose right click by timing, which CORE removed on purpose.

**Use this instead.** S1 = click. S2 = right click if released before 2 mm of travel, scroll if the sled moves 2 mm or more while held. Hold time never matters. S2 never arms anything. HOLD (drag latch) and PAUSE (freeze) are separate inputs on jacks 3 and 4 of the garage. They share the S2 conductor through two resistor values read by one analogue pin, so the lead stays at three wires. If only two switches exist, the helper chooses ONE job for S2, either RIGHT/SCROLL or HOLD, never both. Re-aim starts only while docked: dock, tap S2, undock, push 'up' once. Host test: S2 tap followed by any S1 press gives a right click then an ordinary left click, with the button up at the end, for every order and overlap.

*Basis:* PUCK behaviour text: 'RIGHT CLICK: tap S2 and release without sliding.' and 'DRAG: ... tap S2 then click S1 to latch.' and 'FREEZE: optional S2 action'. CORE: 'Decided by movement, not by how long it is held, so slow pressers are not penalised.' Inherited from ATTACK root cause 6 (RIV-4 plus HUM-5), where the two proposals were alternatives.

### PUCK spec 'Charging contacts dead unless docked' and safety 'Clone boards'

**Fatal, confidence 0.9.** The design says the dock pads are 'the INPUT of the charger already on the controller board'. The clone boards it buys have no header pin for that. The pin marked RAW is the battery terminal. A builder who wires the garage's 5 V to RAW puts 5 V straight onto the lithium cell, and pads wired there are live at cell voltage when undocked. The 0.02 V pad figure also uses only the leakage of a MCP73831, which is not the part reported on these boards.

**Use this instead.** The dock pads connect to the board's USB 5 V node (the anode of the USB isolation diode, or the VBUS leg of the USB-C socket), never to RAW, B+ or VCC. On the clones checked, RAW is the battery terminal and 5 V there can overcharge the cell. Before soldering, plug in USB with no cell fitted: the right node reads about 5 V, RAW reads about 4.2 V. Add a series P-channel or ideal-diode blocker at the pads, because board leakage is reported at 4 to 60 uA by batch. Accept only if undocked pads stay under 0.1 V across 10 kohm on every board used. Publish a list of tested board revisions, not a board format.

*Basis:* https://done.land/components/microcontroller/families/nordic/nrf52840/developmentboards/promicroclone/powersupply/ (two samples measured): 'RAW is on the battery / charger output side, not directly on the USB bus' and 'Never inject USB 5 V into RAW, B+ or VCC.' 5 V needs the 'anode of NBD1'. Charger is marked LTH7R (TP4054 type). https://raw.githubusercontent.com/wiki/joric/nrfmicro/Alternatives.md: 'Some late batches use regular silicon diodes instead of schottky diodes (60 uA leak instead of 4 uA)'. Calculation: 60 uA x 10 kohm = 0.60 V, against the spec's own 0.1 V pass limit.

### PUCK spec 'Charge rate and limits', 'Battery reading' and FIX 10

**Major, confidence 0.9.** The 4.1 V charge stop cannot work as written. While 5 V is present the chip's internal divider reads the USB rail, not the cell. The spec also says no parts are needed for battery reading.

**Use this instead.** Firmware cannot read the cell while the garage supplies 5 V. To measure, open the third contact, wait until the chip's USB-power flag clears, sample VDDH with the radio idle, then close the contact again. Report the level as 'charging' in between, never as a percentage. Do this at intervals set by the battery review. The end-of-charge limit is then the charger chip's own 4.2 V unless the pause reading shows 4.1 V. Alternative: a high-value divider from the cell to P0.02, P0.29 or P0.31. The default-to-charge state of a flat sled has no working temperature veto, because the firmware is not running. The battery reviewer must accept that case or it must be blocked in hardware. Host tests: 5 V present never produces a battery percentage. The veto still works when the pause reading is missing or stale.

*Basis:* joric wiki, SuperMini issues: 'VDDH switches to 5V so there's no way to measure battery on charging'. done.land table: USB connected, 'No, VDDH represents USB-derived system voltage'. The wiki says the nice!nano's BQ24072 instead shows cell voltage +0.2 V, so behaviour differs by board.

### PUCK FIX 3 (one read per radio event) with FIX 6 (quality mute, 'leaks at most 2 counts')

**Major, confidence 0.88.** The two fixes contradict each other. The lift result (1 count in 800) came from a model that reads quality every 1 ms. FIX 3 reads once about 1.5 ms before each radio event. One quality byte then judges up to 15 ms of accumulated motion, so return-stroke motion leaks at touchdown.

**Use this instead.** Read motion and quality once per sensor frame (4 ms), not once per radio event. Compose the report from accumulated frames 1.5 ms before the event. After a loss longer than 30 ms, discard the whole first good read, as pf_fetch() does today. Host test, at every read phase and at 7.5, 11.25 and 15 ms: lift, 20 mm return and touchdown move the cursor by no more than 0.3 mm of travel. Budget about 0.14 mA extra while tracking (0.16 ms of bus and processor time per 4 ms at 3.3 mA, estimate).

*Basis:* My harness on the author's unmodified core2.c with the same lift test (scratch calculation, not kept). Worst error over 40 phases: 1 count at 1 ms reads, 53 at 7.5, 89 at 11.25, 121 at 15 (1.92 mm at 1600 cpi). Reading every 4 ms and discarding the first read after a real loss gives 17 counts (0.27 mm), with the oldest count unchanged at 12.8 / 16.5 / 20.2 ms (read4.c, core3.c). The current code already drains the first sample (input.c:95-102). The sketch lost that step. Assumes the sensor still reports motion while lifted, as the author's model does.

### PUCK repo_changes FIX 3, FIX 7, FIX 8 (missing fix)

**Major, confidence 0.93.** No fix covers radio stalls, although the spec's own safety line and BLD-5 demand stall recovery before anyone relies on the device. Today a stall over 500 ms, a send queued for 120 ms, or any refused send makes run() return, and the watchdog then resets the device. FIX 8 raises the link timeout to 6 s, so the device would reboot during fades the link itself survives. Two reports in flight add more chances of a refused send.

**Use this instead.** FIX 3b, stall recovery. Files: link.c notify(), pf_offer(), pf_link_service(); input.c pf_tick() lines 154-157; main.c run(). A refused or late send never leaves run(). Keep the newest button state, drop queued motion older than 100 ms, keep trying, and send a neutral report first if a release is unconfirmed after 500 ms. Give each of the two slots its own time, generation and contact stamp. The watchdog resets only on a hung loop. Host test: radio silence of 50, 200, 600 and 3000 ms, during rest, motion and a held button, ends with correct motion, no button left down, no reset and no need to release both contacts.

*Basis:* firmware/compact/src/link.c:206-212 and 229-233 set 'rejected'. link.c:340-345 returns it, or -ETIMEDOUT after 500U. main.c:283-287 breaks the loop, and main.c:308 says 'A configured watchdog resets into the unarmed state'. input.c:154-157 also faults the pointer if an edge waits PF_BACKLOG_MS (120).

### PUCK behaviour UNPLUG, 'USB-C ... wired use', cheapest_useful_version, open question on the receiver

**Major, confidence 0.95.** The puck cannot plug into the shared box as specified. CORE's reference build has no Bluetooth, and no firmware fix gives the puck a USB mouse interface. The cheapest version also pairs 'a slim Bluetooth mouse' with the box, which that box cannot read.

**Use this instead.** Add FIX 12, USB mouse. Same report map and same input core on the chip's USB port, chosen when a USB host enumerates it. A garage or charger that gives only 5 V keeps Bluetooth active. Host test: switching transport releases every button and never sends motion twice. Until FIX 12 passes, the puck is a stand-alone Bluetooth pointer and not a head for the box. Cheapest version: a slim mouse with a cable or USB receiver, its buttons covered, a printed dish, cup or dome on top, plus the box (USD 18.20). Phone-only users do not get this version.

*Basis:* CORE who_not: 'People whose only pointer is Bluetooth, until a build without the restricted Bluetooth licence exists' and 'keep Bluetooth out of the reference build'. PUCK: 'a USB-C lead into the tail makes it an ordinary wired mouse', but FIX 0 to 11 contain no USB item. firmware/compact/src/main.c:2: 'No console, flash settings, USB or charger.'

### PUCK spec 'Tops' T2 (60 to 70 mm dome) and T4 (cuff or splint post)

**Major, confidence 0.86.** Both bring back faults the attack stage proved. T2 puts a 60 to 70 mm palm load on a 26 mm wide base, so a small sideways offset tips it. T4 bolts a limb that pitches and rolls to a flat optical foot, which is root cause 3. The focus budget allows less than 1 degree.

**Use this instead.** Rail tops for the 26 mm core are T1 dish, T3 open cup and T5 jointed stem only. Anything that carries a palm, fist, splint or cuff does not mount on the core. For those users the hand rests on a separate skate at least 80 mm wide, either the forearm sled or the tablet trough, and the core or a mouse floats in a pocket so limb weight and tilt never reach its lens. Remove '60 to 70 mm dome' and 'cuff post' from the tops row, the disclosure and the parts text. T3 must let the finger pitch at least 10 degrees each way before it touches a wall.

*Basis:* Calculation: band centreline is 12 mm from centre, so allowed offset = 12 - mu x h. At 30 mm grip height it is 6.0 mm (mu 0.20) or 4.5 mm (0.25). At 40 mm it is 4.0 or 2.0 mm. The spec's own tilt limit is 0.84 to 0.95 degrees. ATTACK root cause 3 gives a median 9.9 degrees pitch and 9.6 degrees roll within one stroke for a finger. The spec gives a joint only to T5.

### PUCK FIX 4 (press on first edge) and FIX 5 (freeze and slack in micrometres)

**Major, confidence 0.92.** Both fixes name too few functions to work. FIX 4 asks for two samples less than 1 ms apart, but the input clock counts whole milliseconds and the active poll is 2 ms. FIX 5 stores slack in micrometres, but the slack state is a signed 8-bit count capped at 32. At 1600 counts per inch that is only 0.51 mm, against the 4 mm resting tremor needs. The calibration tool and the 12-byte profile also have to change.

**Use this instead.** FIX 4 adds: main.c changed() records the key edge time in microseconds in the interrupt, run() re-samples 300 to 800 us later, and pf_tick() receives microsecond time for the key. FIX 5 adds: input.h offset_x/offset_y become int32_t in micrometres, PF_MAX_SLACK becomes 4000 um, and the profile gets version 2 with 16-bit freeze, slack and resolution fields. Update pf_decode(), excursion(), scripts/compact_calibrate.py, firmware/compact/README.md:155-168 and the profile tests together. Reject version 1 profiles. Host test: 4 mm of slack behaves the same at 800, 1600 and 3200 counts per inch.

*Basis:* main.c:56 POLL_ACTIVE_MS = 2. main.c:284 passes k_uptime_get_32() to cycle(). input.h:20 PF_MAX_SLACK = 32. input.h:39 int8_t offset_x, offset_y. 32/1600 x 25.4 = 0.51 mm, and 4 mm = 252 counts. scripts/compact_calibrate.py:93-94 and :143 pack the same limits. HUM-6's refinement asked for '0-4 mm, 16-bit state'.

### PUCK FIX 7 and FIX 8 (function lists)

**Major, confidence 0.88.** FIX 7 lists disconnected(), security_changed() and write_profile() but not the other callers of invalidate(). control() runs when a host suspends and wakes. ccc() runs when Zephyr restores a bonded subscription. Both clear 'tuned', so a stored profile is wiped again after sleep or reconnect and the pointer stays dead. FIX 8 has no way to learn whether a request was accepted.

**Use this instead.** FIX 7: split invalidate() in two. new_session() raises the revision, zeroes the sent button and forces a neutral report. forget_tuning() runs only on an explicit stop write or when a bond is deleted. connected(), ccc(), control(), security_changed() and disconnected() call only new_session(). Extra host tests: host suspend and resume, a restored subscription in either order with encryption, and a changed host all resume pointing with the stored profile and no button down. FIX 8: turn off Zephyr's automatic parameter update, register the parameter-updated callback, and drive pf_next_params() from the granted values.

*Basis:* link.c:135-143 ccc() and :145-161 control() both call invalidate(), which sets tuned=false (:31). link.c:47 allows capture only if subscribed && tuned. In Zephyr v4.4.3 gatt.c, update_ccc() calls gatt_ccc_changed(), which calls cfg_changed(). link.c:326-331 registers four callbacks, none for parameter updates.

### PUCK.verdict_reason and PUCK.repo_changes (FIX 0 to FIX 11, new puck2 boards)

**Moderate, confidence 0.85.** The order is wrong and the device works against the family plan. Eleven firmware fixes start with 'FIX 0, first', yet the spec's own deciding tests need none of them. The puck also builds freeze, latch, scroll, cues, jacks, radio, cell and charger again in a second codebase.

**Use this instead.** HOLD. Allowed now: tests 1 to 3 with a borrowed slim Bluetooth mouse, printed tops, inert blocks and an unpowered garage. Do not change firmware/compact, order sensors or draw puck2. If someone clearly needs the low form, run test 6 on stock ZMK. Port only the fixes that session shows are needed. Keep the list of eleven faults as a record.

*Basis:* PUCK: 'An inert-block test can settle it before any board is ordered' (tests 1 to 3 use borrowed or inert parts), and test 6 uses 'stock ZMK firmware (MIT)'. Its cheapest useful version is a slim Bluetooth mouse with a printed top and the box. Working rule: heads carry no radio, cell, charging or click logic unless they must.

### All specs: comparison of parts cost with shop prices

**Moderate, confidence 0.88.** Fitted parts are compared directly with retail prices. No one can buy a box for USD 18. The specs give no figure for assembly, set-up, delivery and support, which decide whether a disabled person gets the thing.

**Use this instead.** Add to every spec: 'Cost to the person: not yet known. Parts are USD x. Assembly, small-order fees, delivery, tax, set-up and support come on top. For scale, one small seller asks GBP 95 plus postage for an assembled adapter from the same open project.' Do not write 'one twentieth of the price' or similar.

*Basis:* https://oneswitch.org.uk/art.php?id=369 (opened): an assembled HID Remapper v7 with cables sells at 'GBP 95 (plus postage)', custom programming extra. It is a controller converter, not the switch-jack box. AMAneo MX is GBP 249 before VAT. The parts cost of v7 is not known here.

### PUCK spec 'Battery reading' and repo_changes boards row ('present in the pinned v4.4.3')

**Moderate, confidence 0.97.** The battery and fuel-gauge nodes are not in the Zephyr version the project pins. They exist only on Zephyr's main branch.

**Use this instead.** The promicro_nrf52840 board exists in the pinned v4.4.3, but its battery nodes do not. Add vbatt (voltage-divider, VDDHDIV5, full-ohms 5), the fuel gauge and the ADC channel in this project's own overlay, copied with credit from Zephyr main. Do not move the pinned toolchain for this. Check in the build report that the resolved devicetree contains both nodes.

*Basis:* I fetched boards/others/promicro_nrf52840/promicro_nrf52840_nrf52840_common.dts at tag v4.4.3 and at main. The diff shows 'vbatt: vbatt', 'fuel_gauge: fuel-gauge' and 'NRF_SAADC_VDDHDIV5' only in main. scripts/verify_compact.py:22-24 pins zephyr-4.4.3.

### PUCK spec 'Focus tolerance', 'Outline' and 'Glide band'

**Moderate, confidence 0.9.** (1) The worst-case focus error is understated. The author's script has four terms, the spec prints three. (2) The glide band was calculated for a 26 x 56 mm outline with 12.5 mm corners. The sensor board drawn in the other script cannot fit inside that nose.

**Use this instead.** Worst case before shimming is +/-0.25 mm (band 0.05, floor 0.10, lens seat 0.05, board flatness 0.05), which is MORE than the +/-0.20 allowed. Shimming is therefore required on every unit. Measure lens-to-desk distance on each finished shell and choose the shim that lands it at 2.35 to 2.45 mm. The remaining 0.15 mm covers wear and sink, so firm surfaces only. Shape: either square the nose to 2 mm corners (band about 163 mm, 326 mm2) or clip the sensor board's front corners and redraw it. Recalculate the garage funnel for the chosen nose.

*Basis:* scratch file, not kept: tol=[0.05,0.10,0.05,0.05], output 'focus stack worst +- 0.25'. The allowed range is +/-0.2 mm (PMW3610 Table 2). calc.py uses L=56, R=12.5 for '136 mm, 273 mm2'. With a 23.0 mm wide board reaching 12.3 mm and the nose at 13.7 mm, my check needs outer corner radius 2.0 mm or less. At 12.5 mm the board corner is 15.6 mm from the arc centre against 11.3 allowed. A 60.4 mm outline with 2 mm corners gives 163 mm and 326 mm2.

### PUCK title, verdict_reason ('Open or stock parts now cover most of the electronics') and test 6 loaner

**Moderate, confidence 0.88.** The open and ready-made sensor boards do not fit this shell, so the 60 mm body needs a new custom sensor board. The loaner cannot be the shape under test.

**Use this instead.** Title: 'finger sled built from a stock radio board and one new small sensor board'. The loaner in test 6 is about 70 x 27 mm and tests pointing, lift and reconnection, not the 60 mm shape. Only the inert blocks in test 2 test shape, so add a 70 x 27 x 12 mm block to link the two results. Draw the 23.0 x 22.8 mm board only after tests 1, 2, 5 and 6 pass.

*Basis:* I measured the board outline in the author's downloaded siderakb KiCad file: 23.5 x 31.5 mm. The Tindie page states 'Board dimensions: 23.5mm x 31.5mm'. The spec draws 23.0 x 22.8 mm. End to end with the 34.1 mm controller, the 0.5 mm board gap, the 0.4 mm tail gap and two 1.2 mm walls, the loaner is about 69 mm long, with 0.05 mm side clearance in a 23.6 mm interior.

### PUCK parts 'PMW3610DM-SUDU with LM18-LSI lens' and disclosure 'at public one-off prices'

**Moderate, confidence 0.9.** USD 8 is a bulk listing for 10 to 99 pieces, not a one-off price. The full-set total is therefore not a one-off price either.

**Use this instead.** Parts: USD 39.24 for the full set if ten or more sensors are bought together at USD 8. For one person buying one, about USD 55.50 (pointer alone about USD 49), using an assembled sensor board at USD 25. No shop with confirmed stock of a single bare sensor with lens was found.

*Basis:* PUCK's own basis: 'bulk listing at USD 8 with lens for 10 to 99 pieces. Authorised distributor EPS showed stock 0.' Tindie page data: 'price: 25.00' for an assembled board. Calculation: 39.24 - 8.00 - 0.70 + 25.00 = 55.54, and pointer alone 32.60 - 8.70 + 25.00 = 48.90.

### PUCK behaviour CLICK and spec 'Freeze on click'

**Moderate, confidence 0.92.** 'A double click stays on target because the freeze restarts on each press' is not true of the sketch. The freeze ends at release, so the cursor moves in the gap between presses. The 1.5 mm start is also below the distance the sister spec found useful.

**Use this instead.** The freeze starts at the first contact edge and ends when the straight-line movement passes the set distance, or 200 ms after release. A new press inside that time restarts the distance, so both presses of a double click land on the same spot. Use the same steps as the box: 0, 1, 2, 4 or 8 mm. Choose by measuring 20 presses and taking the first step above the largest wobble. Start at 2 mm if nothing has been measured. Host test: press, 80 ms gap with 0.5 mm of drift, press gives zero motion between the two presses.

*Basis:* scratch file, not kept c2_key(): on release 's->frozen=false'. My run with a slow 4 mm/s drift moved the cursor 21 counts before the second press. CORE's model: clicks kept within 12 px are 5% at 1 mm, 29% at 2 mm and 100% at 4 mm, with 'Too small a distance does not help'. CORE holds 200 ms after release.

### PUCK safety 'Cord', behaviour LOST, spec 'Switch lead that is also the tray cord'

**Moderate, confidence 0.8.** One lead is asked to hold the sled when it falls and to pull free under 2 N. It cannot do both. A 0.7 mm wire dragged behind a sled with a 0.5 mm high band can also get under the edge and lift the lens out of focus.

**Use this instead.** The lead is a signal wire, not a fall arrest. It parts under 2 N so it cannot hold a hand or neck. The tray lip and garage keep the sled on the tray, and the slack is cut so the sled reaches the lip but not over it. Lead exit: at least 5 mm above the desk through a short soft boot that points up and back. Test: 100 circles with the lead slack, no lift of the band over 0.05 mm and no wire under the edge.

*Basis:* Calculation for 20 g: a 250 mm fall stopped over 5 mm averages 10 N, and over 20 mm it averages 2.6 N. Both exceed 2 N, so the lead lets go in the fall it is meant to stop. calc.py uses an outer wire diameter of 0.7 mm. The focus allowance is 0.2 mm.

### PUCK behaviour RECOVER and spec 'Bonding' (hold S2 while docking)

**Moderate, confidence 0.88.** Choosing a host, pairing and restarting all need a switch held while the sled is pushed into the garage, with three outcomes told apart by hold time. A person with one usable site cannot do it. The spec still says 'one hand or one switch is enough'. S2's place on the sled is not in the stack-up.

**Use this instead.** Dock first, then act. While docked, nothing points or clicks. Each S2 press steps to the next choice and speaks it by tone count: host 1, host 2, host 3, pair new, restart. Any S1 press accepts. Undocking without accepting changes nothing. No choice depends on hold time or on two actions at once. Give S2's position on the sled, or state that S2 exists only as a remote switch.

*Basis:* PUCK: 'hold S2 while docking for the next host, longer to pair a new one, longest to restart'. ATTACK HUM-5: 'Do not rely on tapping the second switch while the primary is held, since that needs two simultaneous reliable movements.'

### PUCK and RING, attack findings not addressed or declined

**Moderate, confidence 0.88.** Several accepted findings disappear without a decision. HUM-7 (wrong citations in the accessibility file) is cited by none of the six specs. HUM-6's instruction to remove the fixed smoothing profiles is in no repo change. RIV-7's two active grants on finger-operated optical mice are named by no spec, although the puck stays in that field. RIV-8's speed-dependent gain is called 'off until chosen' but no fix creates it. HUM-M2's level hand rest for finger-only users is missing. BLD-5's stall recovery has no fix. Open holes on wipe-down cleaning and radio certification get no answer, and the puck moves to bare-chip boards.

**Use this instead.** Add to repo_changes. (1) docs/ACCESSIBILITY-RESEARCH.md: correct the HUM-7 citations, delete the fixed-alpha profiles at 291-299 and 334-360, replace with slack in millimetres plus an optional speed-adaptive filter shown with its lag. (2) docs/PATENT-CLAIM-MAP.md: record US12439511B2 and US12493364B2 as active, and record as fact that the puck's key does not report surface contact and no part of the optics moves. No clearance opinion. (3) firmware FIX 9b: speed-dependent gain, off by default, with a host test that slow strokes keep unity gain. (4) Accessory: a palm rest level with the 11.5 mm pad for finger-only users. (5) Cleaning: lens closes the aperture, seams gasketed, wipe test with the sled off. (6) State that the radio board is an uncertified development board and what that means for giving units away.

*Basis:* Search of the six specs for HUM-7, 12439511 and 12493364: no hit. docs/ACCESSIBILITY-RESEARCH.md:291-299 and :334-360 still give alpha 0.6, 0.3 and 0.15. INDEX.md records US12439511B2 as active. PUCK: 'No patent search was done for this combination.' The clone wiki notes that even a certified module 'doesn't make the whole product FCC certified'.

### Box prices in SLIDE, MICRO, LAMP, PUCK and RING

**Minor, confidence 0.97.** The heads add the old box prices (14.17, 15.77 or 'about 14 to 16'). The CORE spec now costs USD 18.20.

**Use this instead.** With the USD 18.20 box: cuff with own mouse 24.11; cuff with new mouse 37.10; cuff with tablet 62.09; micro stick on hand plate 34.97, or 60.96 on the arm; lamp 125.18. Take off 2.69 from the micro totals if one of the box's two switches serves as its stop switch.

*Basis:* Parts re-added: CORE 18.20, SLIDE 43.89, MICRO 16.77, LAMP 106.98, PUCK 39.24, sled 18.90 or 5.91 with a mouse already owned.

### PUCK spec 'Battery life' and 'Power budget, resting'

**Minor, confidence 0.85.** The 20-day figure leaves out the design's own rule that the sensor stays fully awake for 60 s after each movement, and the higher standby current reported on some clone batches.

**Use this instead.** About 11 days with 4 h of movement spread through a 12 h day, about 20 days only if the movement is in one block, and about 10 days on boards with the higher leak. Ten minutes in the garage returns roughly 8 mAh, a little under one spread-out day. All figures are calculated, none measured.

*Basis:* calc.py uses 4 h tracking and 20 h at 0.072 mA. Adding 8 h of awake-but-still use at about 0.64 mA gives 10.5 mAh a day, 11 days from 120 mAh. With an extra 56 uA from the batch fault it is 10 days. Clone wiki: '60 uA leak instead of 4 uA'.

## Draft: Refined puck: 26 x 60 x 12 mm finger sled built from open and stock boards, parked and charged in a slide-in garage. The C2 pen is retired in favour of a printed cuff on a battery-free tablet.

This is a very light, slim sled, about the size of a thick stick of gum, that you slide with one finger, a knuckle, a splint or the side of the hand. It moves the cursor on a phone, tablet or computer over ordinary Bluetooth, with no app. The click can be a light press on the sled or a separate switch anywhere on the body. The cursor holds still while you click, and dragging can be locked on with a light and a tick you can hear. When you finish, you push it forward into a small garage on the tray. That parks it, charges it and marks where to find it. People who hold a pen or need a cuff are better served by a drawing tablet with a battery-free pen and a printed cuff, so the separate pen device is dropped.

**Drafted verdict: test with borrowed parts first.** The puck stays, but as the portable wireless head and third in line, after the access box and the cuffed tablet. Retire the C2 board, moving rim, seat switch, round 28 mm shell and nRF52832 module. Open or stock parts now cover most of the electronics: a CERN-OHL-P breakout for a lensed mouse sensor, its driver in Zephyr, and a multi-vendor nRF52840 board format with charger, USB and battery reading. The new design work is the shell, tops, garage and click logic. With the arbitrary limits lifted, the finger pad can sit at 11.5 mm instead of 14.2 mm. Whether that low height and the slide-in garage beat a borrowed slim Bluetooth mouse with a printed top is unproven. An inert-block test can settle it before any board is ordered. If height makes no difference to anyone, stop and publish only the tops. PEN: retire it as a device and as a board. A stock battery-free tablet pen in a printed cuff does the job with no focus gap, cell or lean limit. Keep a jointed stem only as an optional print-only top for hosts that cannot take a tablet.

**First user.** Someone who can slide a resting finger, knuckle or splinted hand at least 10 mm and back, but cannot lift or grip a mouse. A touchpad misses their contact or reads extra ones (splint, curled fingers, glove). They mainly use a phone or tablet on a tray, and have one other body site for a switch. A slim Bluetooth mouse is taller, puts its buttons on the moving body, takes no remote switch and needs a plug to charge. A touchpad needs clean bare-skin contact. A battery-free tablet needs a USB host and the access box, so it is awkward on a phone. This is inference from task analysis. No disabled user has tried any version.

**Not for.** Anyone who can use their present mouse once the click is steadied (use the access box). Anyone who cannot slide 10 mm (micro stick or dot lamp). People who rest a fist or heavy arm on soft bedding (cuffed tablet or fixed deck). People with nobody to assemble it. Clear glass or mirror surfaces without the supplied card. People whose tray is often tilted past about 8 degrees and who cannot use the garage or the cord.

**Cheapest useful version.** A slim Bluetooth mouse the person or project already has, with its buttons covered, a printed dish, cup or dome stuck on top, and the open access box (about USD 14 to 16) supplying the remote switch, freeze, latch and scroll. Added cost is a few dollars of printing. It loses the 11.5 mm finger height, the light body, the slide-in charging and use on a phone without the box. Next step up is the sled alone at about USD 32.60, or roughly USD 22 at the lowest listings seen, charged by a USB-C lead with no garage. The extra money buys independence (park, charge and find it with one weak hand) and a lower finger position. Best product today for the same person: AMAneo MX at GBP 249 before VAT plus an ordinary mouse, which steadies the click but does not lower, lighten or park the pointer.

### Specification

| Item | Value | Basis |
|---|---|---|
| Outline | 26 mm wide x 60.4 mm long x 11.95 mm high at the finger, 10.6 mm at the tail. Sensor directly under the fingertip, 13.7 mm behind the nose. The tail runs back 46.7 mm under the finger and gives the heading cue. | calculation, scratch calculation, not kept Replaces the 28 mm x 15 mm disc. |
| Stack-up at the finger, mm above desk | 0 to 0.50 glide band. 0.50 to 2.40 floor, which is also the lens reference plane. 2.40 to 5.80 lens. 5.80 to 7.40 sensor board (1.6 mm). 7.40 to 9.05 sensor body. 9.05 to 9.20 foam. 9.20 to 10.00 fixed deck that presses the sensor down. 10.00 to 10.75 key travel gap. 10.75 to 11.95 key plate. Dish 0.5 mm deep, so the finger pad sits at 11.45. | 2.4 mm from the PMW3610 sheet, Table 2. The 7.40, 1.60, 3.40 and 9.05 values come from the ADNS-7530 sheet, Fig. 4, whose board cutout matches PMW3610 Fig. 5 dimension for dimension. That the LM18 lens gives the same stack is INFERENCE; no LM18 drawing was found. |
| Stack-up at the tail, mm | 0 to 0.50 band. 0.50 to 1.50 floor. 1.60 to 4.90 nRF52840 board. 5.20 to 9.00 cell. To 9.40 swelling space. 9.40 to 10.60 lid. The cell is 26 mm long over a 34.1 mm board, so the last 8 mm (antenna end) is clear of the cell. | board 34.1 x 18.3 x 3.3 mm, https://mechboards.co.uk/products/supermini-nrf52840-ble-pro-micro ; cell 19.75 x 26.02 x 3.8 mm, 4.65 g, https://www.adafruit.com/product/1317 ; calculation |
| Mass | about 20 g | calculation: shell 7.0, key plate 1.5, sensor board 1.6, sensor and lens 1.2, controller 3 (guess), cell 4.65, rest 1.2 |
| Sensor and lens | PMW3610DM-SUDU with LM18-LSI lens on its own small board. Core 1.7 to 2.1 V, IO up to 3.3 V, so it needs one 1.8 V regulator and no level shifter. 200 to 3200 cpi in steps of 200. Run at 1600 (629 counts per 10 mm). Focus 2.4 +/-0.2 mm. | https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PMW3610DM-SUDU.pdf?ext=.pdf Tables 1, 2 and 4 |
| Second maker for the sensor | Sigma Micro MX8650A has the same 8-pin staggered package type and signal pin order as the repository's PAW3204DB (pin 1 is unused), and the core registers this driver uses match: 0x00 reads 0x30, motion 0x02, X 0x03, Y 0x04, quality 0x07. Focus 2.3 to 2.5 mm. It is an LED part: the assembly is about 14 mm tall and the light path runs about 27 mm, so it fits only a tall palm-top core. Make the sensor board a plug-in 'eye' with one firmware interface so either can be fitted. | MX8650A sheet v1.0 (part C2908845, datasheet link on https://jlcpcb.com/partdetail/C2908845) pages 5, 7, 15, 18; compared with firmware/ring/components/sensors/include/sensor_paw3204.h |
| No moving rim | The rim, wear film, four dots, conductive cap, SW1 and SEAT line are all deleted. The sensor stays on while the person is active. | attack root cause 4; the PMW3610 burst read already returns a quality byte, position 4 in Zephyr input_pmw3610.c (BURST_SQUAL) |
| Lift handling | Quality below a lower threshold mutes motion into a 30 ms hold buffer. If quality returns within 30 ms the buffer is released, otherwise it is discarded. A held key survives a lift. Thresholds are set per surface. PixArt publishes no lift cut-off for this part, so lift height must be measured. | scratch model scratch file, not kept and simnew.c: 8 ms dips at 2 to 10 Hz deliver 100%; a lift with a 200 ms return stroke leaks 1 count in 800. PixArt product page lists 'Lift Cutoff (mm) -'. |
| Glide band | One continuous low-friction band, 2.0 mm wide and 0.5 mm high, around the outline: 136 mm long, 273 mm2. Fit it 0.05 mm over nominal so wear moves toward the centre of focus. | calculation, scratch file, not kept Sink on a 3 mm foam pad (0.14 to 0.5 MPa): under 0.04 mm at 0.5 N, 0.02 to 0.08 mm at 1 N, up to 0.24 mm at 3 N. So a heavy hand needs a firm surface. |
| Focus tolerance | Band +/-0.05, printed floor +/-0.10, lens seat +/-0.05: worst case +/-0.20 mm, equal to the allowed depth. Measure each shell and pick one of three shims. | calculation. Tilt of 0.84 to 0.95 degrees uses all of it, so the band must sit flat. |
| Press stability | The pad edge is 8.4 mm inside the band, against 3.22 mm on C2. A press can carry sideways force up to 0.73 of the downward force before tipping, against 0.22. | calculation; MECHANICAL.md tilt section for the C2 values |
| Local click force | Hinged key plate with 13:5 leverage over an ordinary tact switch. Tacts of 0.98, 1.57 or 2.55 N give 0.38, 0.60 or 0.98 N at the finger, with 0.65 mm of travel. Force is chosen per person by swapping one cheap part. | calculation, frictionless lever |
| Tops | T1 finger dish with key. T2 palm or fist dome, 60 to 70 mm, that locks the key plate so arm weight cannot click. T3 open finger cup with 8 mm side walls. T4 post for a universal cuff or splint. T5 jointed stem (see pen decision). All are print files on one rail with one captive screw, symmetric or mirrored. | choice; HUM-9 and HUM-M3 refinements |
| Inputs | S1 primary and S2 second contact, each also brought out to a socket for a remote switch. S2: tap is right click, hold while sliding is scroll, tap then click latches a drag, long hold starts re-aim. The remote switch is the default for anyone whose press moves the cursor. | HUM-1, HUM-5, RIV-4 |
| Switch lead that is also the tray cord | Three fine-strand 36 AWG silicone wires, 150 to 250 mm of slack, from the tail to the tray-fixed garage, which holds two 3.5 mm jacks. Side pull about 0.0003 N at 100 mm free length. A 20 g sled resists 0.028 to 0.037 N, and an ordinary 3.5 mm switch lead pulls about 0.039 N, so ordinary leads must never plug into the sled. | calculation from strand bending stiffness (EI 0.86 against about 125 N mm2), calc.py |
| Garage (parking and charging) | U-shaped bay clamped to the tray with a 60 mm funnel mouth, so it accepts +/-17 mm of aim error. The sled slides in nose first, flat on the desk, with no lift and no pinch. Three spring contacts and a detent give a target push of about 0.5 N. On a 50 degree tray the sled pulls out with only 0.14 N. | calculation; contact force is a choice to be measured |
| Charging contacts dead unless docked | Sled side: the pads are the INPUT of the charger already on the controller board, which leaks 2 uA at most backwards; a 10 kohm bleed holds the pads at 0.02 V. Garage side: 5 V is switched by a P-channel transistor and appears only when the sled pulls a third contact low. A 2.2 kohm pull-up keeps a damp bridge of 20 kohm from turning it on (0.5 V of gate drive). A 100 to 200 mA resettable fuse covers shorts. | MCP73831 sheet: 'Reverse Discharge Protection', output reverse leakage 0.15 typical, 2 uA maximum (https://cdn.sparkfun.com/assets/2/c/c/5/a/MCP73831.pdf); calculation |
| Charge rate and limits | 50 mA, a third of cell capacity. Firmware can veto charging by opening the third contact: stop at about 4.1 V, after 4 h, or outside 5 to 40 C at a thermistor on the cell. With a flat cell the contact defaults to 'charge'. | Adafruit: charge at '150mA or less'; GO-NO-GO-RUBRIC.md:201 and :215 already use 50 mA and 20 kohm for the ring. USB-C on the tail is the backup for charging and wired use. |
| Battery reading | No added parts. Zephyr's promicro_nrf52840 board file already reads the cell through the chip's internal divide-by-five input and converts it to percent. Expose the standard Bluetooth Battery Service. | zephyr boards/others/promicro_nrf52840/promicro_nrf52840_nrf52840_common.dts (vbatt, fuel_gauge nodes) |
| Cue | One light at the nose, ahead of the finger, and one small piezo. Four states only: latched (steady light and soft tick), low battery, not connected, docked and charging. Each can be turned off, but the latch refuses to arm with both cues off. | HUM-M1; choice |
| Bonding | Stored bond and stored profile, both kept through a flat cell. Reconnects by itself. Three hosts, chosen by holding S2 while docking and counted by tones. | prj.conf:14 has bonding off and link.c:28 invalidate() wipes the profile on every disconnect |
| Re-aim stroke | Hold S2 until a rising tone, then push 'up' once for at least 20 mm. Firmware turns the axes to match and beeps. A bent or short stroke is refused and the old aim kept. | scratch model: 0.00 degrees residual over all headings, bent stroke rejected. It corrects axis turn only, not hand accuracy. |
| Report path | 16-bit relative X and Y with remainder carried, report built 1.5 ms before each radio event, two in flight. A 25 mm stroke in 400 ms delivers 99.9 to 100% at 1000 to 4000 counts per inch and 7.5 to 30 ms intervals. The present code delivers 98, 63, 43 and 36% at 1000, 2000, 3200 and 4000 at 15 ms. | my harness on unmodified input.c (simold.c) and on the sketch (simnew.c); it matches the attack stage at 1000, 2000 and 4000. Ideal link, no radio loss. |
| Motion age on air | Oldest count is at most 12.8, 16.5, 20.2 and 35.0 ms at 7.5, 11.25, 15 and 30 ms intervals with the sensor in 4 ms mode. Add about 4 ms in 8 ms mode. The attack stage's 17.5 ms at 15 ms left out the sensor's own sampling. At 15 ms the honest claim is a mean of about 11 ms and a worst case just over 20 ms, before host and display. | simnew.c; sampling modes from comments in the open badjeff/zmk-pmw3610-driver source; Zephyr sets PERFORMANCE_INIT 0x0d |
| Press latency, contact to air | Mean 5.1, 6.9 and 8.9 ms, maximum 8.8, 12.5 and 16.2 ms at 7.5, 11.25 and 15 ms, moving or still. The present code gives 28.0, 29.9 and 46.8 ms mean while moving. | simnew.c and simold.c |
| Freeze on click | Motion stops at the first contact edge until the sled has moved a personal distance, starting at 1.5 mm (94 counts at 1600 cpi). A latched drag skips it. | choice; scratch model: 30-count wobble gives 0 out, a 1000-count drag delivers 939 |
| Connection request | First ask for 11.25 ms, then fall back to exactly 15/15 ms. Peripheral latency 30 and timeout 6 s in both. | Apple Accessory Design Guidelines R32 section 57.6: latency 'at most 30', 'Supervision Timeout from 6 seconds to 18 seconds', and with HID 'down to 11.25 ms may be accepted by some devices'. The present 4 s timeout breaks the rule. |
| Power budget, tracking | Sensor 0.60 mA, radio and processor 0.51 mA at 15 ms (7.7 uC per event), board 0.02 mA: 1.13 mA. Pessimistic case, 7.5 ms with twice the radio cost: 2.67 mA. | PMW3610 sheet Table 4; nRF52840 brief v2.3 (6.40 mA transmit at 0 dBm, 6.26 mA receive); 1.2 ms of processor time per event is my assumption |
| Power budget, resting but connected | 0.072 mA: sensor rest 0.036, radio every 465 ms 0.016, board 0.020. The sensor is forced awake for 60 s after the last movement, because its first rest mode samples only every 40 ms and would break the first-motion limit. | calculation; 40 ms from the open driver's Kconfig; 20 uA from the nice!nano page. Clone boards are unmeasured. |
| Battery life | 150 mAh cell, 80% used, 4 h of movement a day: about 20 days, or 10 days in the pessimistic case. Ten minutes in the garage at 50 mA returns about 8 mAh, roughly one day of use. An LED sensor would cut it to about 6 days. | calculation, calc.py |
| Tray slip | The sled starts to slide at 8.5, 11.3 and 14.0 degrees for friction 0.15, 0.20 and 0.25. Power-chair users in one study spent 19% of seated time tilted past 15 degrees, so the garage, cord and a 6 mm tray lip are required parts, not accessories. | arctan(friction); pubmed 21561230 abstract (45 users, median position 8 degrees) |
| Surface card | A thin matte card ships with it for glass, gloss and blankets. Wood, paper, laminate and cloth stay marked 'not yet measured'. | choice; the PMW3610 sheet names no surfaces and says '30 ips with certain surface' |
| Pen decision | RETIRE the C2 pen. Use WRN-1 tier 1: a stock battery-free tablet and a printed cuff, fist ball or skid, read by the access box. Keep T5 only as an optional top: a two-axis joint 12 to 15 mm above the desk, +/-30 degrees tilt, twist passed. It is mechanically sound in the hand (joint friction must stay under about 4 N mm at a 0.3 N hold), but let go at 45 degrees a 12 g stem tips the sled (2.3 against 2.2 N mm), so it needs a parking cup. | calculation, calc.py. Users with muscular dystrophy found a stylus 'too short and heavy', and a light plastic one 'works better' (cs.cmu.edu Pebbles page), which counts against a powered barrel. |

### Behaviour

- MOVE: slide the sled. The first count goes on air within the next radio event because the sensor stays awake. Speed-based gain is off until chosen.
- STOP: stop sliding. Slack in micrometres absorbs resting tremor. Tap-to-freeze is an optional S2 action so the hand can rest without lifting.
- CLICK: a press on the dish or a remote switch goes out on the first contact edge. Motion freezes at that edge until the personal distance (start 1.5 mm) is passed. A double click stays on target because the freeze restarts on each press. Motion made before the contact closes cannot be undone.
- RIGHT CLICK: tap S2 and release without sliding.
- DRAG: hold S1 and pass the freeze distance, or tap S2 then click S1 to latch. While latched the light is steady and the piezo ticks softly. Any later press releases it.
- SCROLL: hold S2 and slide. The cursor stands still. Release S2 to point again.
- FREEZE: optional S2 action. The cursor ignores all motion until the next S2 tap, so the sled can be pulled back without a lift.
- LIFT: quality drops and motion mutes within one sensor frame. Dips under 30 ms are bridged. The return stroke is discarded. A held key stays held.
- LATCH SAFETY: released on link loss, docking, fault, low battery or host suspend. A neutral report is sent first whenever the link returns.
- RE-AIM: hold S2 until the rising tone, push 'up' once for 20 mm. Good stroke gives a double beep. A bent stroke gives a low beep and nothing changes.
- CUE: four states only, by light and sound, each switchable. The host can speak battery level through the Battery Service.
- PARK AND CHARGE: push the sled forward into the garage. It clicks into place, motion mutes, the light pulses while charging.
- WAKE: pull it out. It stays connected at rest, so there is no reconnect wait in ordinary use. It powers off fully only in the garage or after a long idle period.
- UNPLUG: if the garage loses USB power the sled runs on its cell. If the cell is flat, a USB-C lead into the tail makes it an ordinary wired mouse.
- RECOVER: hold S2 while docking for the next host, longer to pair a new one, longest to restart. The garage takes the sled's weight, so one hand or one switch is enough.
- LOST: the cord limits how far it can fall and leads back to the garage.

### Parts

| Part | USD | Basis | Second source |
|---|---:|---|---|
| nRF52840 board in Pro Micro format, with charger, USB-C and battery reading | 14.00 | keeb.io listing at 13.99, snippet only. Opened: Mechboards GBP 14.50 including tax. nice!nano USD 25.00 at typeractive.xyz. A maker wiki reports about USD 6 (snippet only). | Yes. nice!nano, SuperMini and other boards share the outline, and Zephyr calls it 'more of a board type than a unique board'. The chip itself has one maker. |
| PMW3610DM-SUDU with LM18-LSI lens | 8.00 | attack stage: bulk listing at USD 8 with lens for 10 to 99 pieces. Authorised distributor EPS showed stock 0. Assembled boards with sensor: Tindie USD 25.00; booth.pm JPY 3,500 with lens, partly to be soldered (both opened). | No second maker for this part. MX8650A (listed near USD 0.15 to 0.17, stock 0) and PAW3204DB form a two-maker LED class for a taller core. |
| Sensor board share | 0.70 | allowance; cut-down copy of the CERN-OHL-P siderakb board | any board house |
| 1.8 V regulator, passives, charge-veto transistor, thermistor | 0.70 | allowance | yes, generic parts; siderakb lists TLV74318 or RT9193-18 |
| 150 mAh protected cell with plug | 5.95 | https://www.adafruit.com/product/1317 (4.76 at 100) | yes, generic 4 x 20 x 26 mm size; polarity must be checked |
| Two tact switches | 0.20 | allowance | yes |
| Piezo sounder | 0.25 | allowance | yes |
| Light and light pipe | 0.10 | allowance | yes |
| Three-way 1.0 mm socket for the switch lead | 0.20 | allowance | yes |
| Fine-strand switch lead and cord | 0.50 | allowance | yes |
| Printed shell | 0.60 | allowance, about 7 g | self-printed |
| Finger dish top with hinged key | 0.40 | allowance | self-printed |
| Glide band and shim set | 0.40 | allowance | yes, sheet or tape stock |
| Dock contact strip | 0.30 | allowance | any board house |
| Screws and gasket | 0.30 | allowance | yes |
| Garage: USB-C socket and resistors | 0.30 | allowance | yes |
| Garage: P-channel transistor and resettable fuse | 0.20 | allowance | yes |
| Garage: board share | 0.50 | allowance | any board house |
| Garage: three spring contacts | 0.75 | allowance | yes |
| Garage: two 3.5 mm jacks | 0.29 | 0.1459 each, price taken from COM-1 parts list, not re-opened | yes |
| Garage: printed bay and tray lip | 0.70 | allowance | self-printed |
| Garage: tray clamp | 0.80 | allowance | yes |
| USB lead | 1.50 | allowance, as in COM-1 | yes |
| One low-force remote switch with plug | 1.60 | allowance, as in COM-1 | yes, any 3.5 mm switch |
| **Total** | **39.24** | | |

### Safety

- Battery: charging a fitted pack reverses hardware/compact/BRINGUP.md:110. Hold all charging until an independent battery review. Require a protected cell, 50 mA limit, temperature veto, time limit and room for swelling. Adafruit's own cell page says 'Never charge or use unattended', so unattended garage charging needs that review to approve it explicitly.
- Clone boards may default to 100 mA and some may back-feed the USB pin. Change the charge resistor and measure pad voltage undocked (target under 0.1 V into 10 kohm) before any use.
- Laser: PMW3610 is an 832 to 865 nm VCSEL rated Class 1 by its maker with on-chip fault detection. Deleting the rim leaves it on when lifted, so the finished assembly needs its own optical check. The LED eye avoids this.
- Latch: never ship or enable it without a working light or sound. It releases on link loss, docking, fault and low battery.
- Garage: 5 V only, fused, off unless the sled is present. Test with a coin, a wet cloth and saline across the contacts.
- Cord: must pull free under about 2 N and be too short to loop a neck or catch a wheelchair control.
- Tilt: a loose sled will slide past about 8 degrees. Fit the lip and cord on any tray that tilts.
- Skin: check for pressure marks under the splint or cuff used to push it.
- No magnets, to avoid implant and swallowing hazards.
- It must never be a person's only pointer until bonding, reconnect after host sleep and stall recovery all pass.

### Tests, cheapest first

**1. Does the person already have something better?** Needs: Nothing custom: their own pointer, a touchpad or phone trackpad app, a borrowed slim Bluetooth mouse with tape over the buttons, and a second mouse whose button acts as the separate switch (Windows, macOS or Linux host). Method: Use the repository's offline comparison tasks. Fifty clicks and three rounds of click, drag and reposition with each, order rotated, with the person's usual supports and settings. Pass: At least one person who slides 10 mm or more fails or tires on the touchpad and does better pushing a loose slider with a separate switch. If it fails: No case for the sled. Give the access box or the cuffed tablet and stop.

**2. Does low height or the long shape matter?** Needs: Four inert blocks of wood or stacked card with felt: 28 mm round x 15, 26 x 60 x 12, 26 x 60 x 18, 26 x 60 x 26 mm, each weighted to 20 g. An overhead phone camera and two dots per block. Method: Twenty 20 mm strokes each, with re-grips, on a level tray and at 10 degrees. Read turning and lost strokes from the video. Ask which could be used all day. Pass: The 12 mm block gives clearly more completed strokes or is preferred over the 26 mm block by at least one person, and turning on the long shape is less than on the disc. If it fails: If 26 mm is as good, a slim donor mouse with a printed top is enough: retire the custom core, publish the tops. If the long shape turns as much as the disc, reopen the motion-chip question with the owner.

**3. Garage by one weak hand** Needs: Printed bay, inert block, kitchen scale. No electronics. Method: Push in and pull out 20 times without help. Tilt the tray to 45 degrees. Pass: At least 19 of 20 parks without lifting or a second hand, push force 0.5 N or less, block stays put at 45 degrees. If it fails: Widen the mouth or cut contact force. If still failing, charging needs a helper and the main advantage is gone.

**4. Firmware on the host** Needs: A computer. No hardware. Method: Run the ordered host tests listed under repo_changes against the C core. Pass: 98% or more of a 25 mm, 400 ms stroke delivered at 4000 counts per inch at 7.5, 11.25 and 15 ms; press on air within one interval plus 3 ms; 8 ms quality dips lose under 1%; no fault in 10 minutes of continuous contact. If it fails: No human session on that image. The form would be judged on its firmware faults.

**5. Surface, focus and lift coupon** Needs: One assembled PMW3610 breakout (USD 25.00 on Tindie or JPY 3,500), any nRF52840 board, feeler gauges, straight edge. Method: Move over wood, matte laminate, white and printed paper, cloth, the supplied card and gloss at gaps of 2.0 to 3.0 mm in 0.1 steps. Log counts, quality and shutter. Lift in 0.25 mm steps to 6 mm. Pass: Scale within 10% from 2.2 to 2.6 mm on wood, laminate, paper and the card, and one quality threshold that stops all cursor motion above 2 mm of lift. If it fails: If lift cannot be separated, try the LED eye. If matte surfaces fail, supply the card only or drop this sensor.

**6. Loaner that really points** Needs: Same boards as test 5, a 150 mAh cell charged outside the device, printed shell and tops, and stock ZMK firmware (MIT) with an open PMW3610 driver. A board with a motion chip (USD 15.90 to 16.99) logs turning. Method: Repeat test 1 with the loaner in place of the borrowed mouse. ZMK already has stored bonds, battery level, sleep, 16-bit motion and a hold-to-scroll layer. Warn tablet users that ZMK also announces a keyboard. Pass: At least one named access profile completes more, tires less or clearly prefers it to their best alternative over repeated sessions. If it fails: Do not draw core boards. Publish the result.

**7. Dead contacts and charging** Needs: Meter, thermometer, one garage. Only after the battery review accepts the plan. Method: Measure pads undocked and docked, with a coin, wet cloth and saline bridge. Charge from flat inside the closed shell. Pass: Sled pads under 0.1 V undocked, garage contacts under 0.1 V empty, cell under 45 C, veto works at both temperature limits, and a flat sled starts charging unaided. If it fails: Remove the pads and charge by USB-C lead with help until redesigned.

**8. A week of independent use** Needs: One finished set per person, with their old pointer kept to hand. Method: The person finds, uses, parks and recovers it alone on their own phone, tablet or computer. Log every request for help. Pass: No helper needed for parking, charging, reconnecting or finding it on at least six days, and no stuck button. If it fails: Fix the named cause or withdraw it as a daily device.

### Repository changes this would need

- `firmware/test/test_compact.c (new radio-link model beside it)`: FIX 0, first. Add a small simulated BLE link so every later fix has a baseline. HOST TEST: reproduce today's numbers on unmodified code (63% and 36% delivered at 15 ms for 2000 and 4000 counts per inch, 41 ms blind after a 1 ms seat opening, moving press about 47 ms). Starting point: scratch calculation, not kept
- `firmware/compact/src/pat.c pf_pat_identify(), pf_pat_sample(); pat.h struct pf_reader; input.c pf_fetch(), pf_decode()`: FIX 1, resolution. Replace with an eye.c interface: probe, set_cpi with read-back, burst returning X, Y and quality. Add a write function to pf_reader. PMW3610 sequence as in Zephyr input_pmw3610.c. If a PAT9125 bench unit is kept, unlock 0x09, write 0x0D and 0x0E, relock. Reject gains above 2 outputs per raw count in pf_decode(). HOST TEST: fake bus checks exact write order, read-back mismatch gives an error and no motion, writes repeat after every power cycle, 10 mm gives 629 +/-1 counts at 1600.
- `firmware/shared/hid_mouse.h s_hid_report_map; input.h PF_REPORT_BYTES; input.c accumulate(), pf_report(), pf_commit(); link.c notify() line 217 and read_hid()`: FIX 2, 16-bit motion with carry. X and Y become 16-bit, remainder stays pending. Move the ring (hal_ble_esp.c) and hub report parser in the same change, since they share the map or format. HOST TEST: at least 98% of a 25 mm, 400 ms stroke at 4000 counts per inch at 7.5, 11.25 and 15 ms; nothing lost when a stroke exceeds one report; map parses to buttons, 16-bit X and Y, wheel.
- `firmware/compact/src/link.c finished(), notify(), pf_offer(); main.c cycle(), acquire()`: FIX 3, late reports and two in flight. Replace the single busy flag with two slots. Read the sensor and build one combined motion and button report about 1.5 ms before the next expected radio event. HOST TEST: oldest count on air is no more than interval + 1.5 ms + one sensor frame + 1 ms; order of button edges preserved for all 14-bit traces already in test_compact.c; stall still ends in neutral.
- `firmware/compact/src/input.c pf_tick() lines 134 to 152`: FIX 4, press on first edge. Accept a press after two agreeing samples under 1 ms apart, then ignore changes for a user-set lockout (start 25 ms). Keep the 12 ms release filter and an optional deliberate-hold filter. HOST TEST: random bounce trains give exactly one press and one release; press reaches air within one interval + 3 ms, moving or still; 200 us spikes give nothing.
- `firmware/compact/src/input.c pf_tick(), pf_move(); input.h struct pf_profile`: FIX 5, freeze in millimetres. Replace quiet_ms with a freeze distance in micrometres that starts at the first contact edge. Skip it for a latched drag. Store slack in micrometres too. HOST TEST: 0.5 mm wobble during a press gives zero motion; a 16 mm drag loses only the set distance; same result at 800, 1600 and 3200 counts per inch.
- `firmware/compact/src/input.c pf_tick() seat branch, pf_fetch(), pf_reset(); main.c changed(), drive(); link.c contact generation check`: FIX 6, only together with the new sensor. Remove SEAT, its interrupt and the 25 ms restart. Add pf_quality() with two thresholds and a 30 ms hold buffer. HOST TEST: 8 ms dips at 2 to 10 Hz deliver at least 99%; lift, 20 mm return and touchdown leaks at most 2 counts; first motion after touchdown is on air within the interval + 6 ms; key held through a lift stays held.
- `firmware/compact/src/link.c invalidate(), disconnected(), security_changed(), write_profile(); input.c pf_tick() lines 154 and 167; prj.conf BT_BONDABLE`: FIX 7, make it survive real use. Store bond and profile in flash, reload on reconnect, drop the 30 s stroke and hold limits from the pointer image (keep them in capture). HOST TEST: disconnect and reconnect with no profile write resumes motion; 10 minutes of continuous contact raises no fault; the first report after reconnect is neutral; a drag held at disconnect is released.
- `firmware/compact/prj.conf lines 15 to 18; link.c connected() with a new pure function pf_next_params()`: FIX 8, connection request. Timeout 6 s, latency 30, try 11.25 ms once then exactly 15/15. Record the granted interval in the diagnostic snapshot. HOST TEST: table test that the fallback rung meets every section 57.6 line, that a refusal moves down one rung, and that it never loops.
- `firmware/compact/src/input.c new pf_action()`: FIX 9, second input, latch, scroll, tap-to-freeze and re-aim. HOST TEST: full state table including both switches together; latch cannot arm with all cues off; it always ends on link loss, dock, fault and low battery; scroll keeps its remainder; re-aim error under 1 degree over all headings and bent strokes refused. Sketch: scratch file, not kept
- `firmware/compact/src new power.c; main.c run(); link.c service list`: FIX 10, battery, dock and cues. Battery Service from Zephyr's fuel-gauge node, dock detection, charge veto, four cues. HOST TEST: a noisy voltage ramp gives one low warning; veto at 4.1 V, 4 h and both temperature limits; default state is 'charge' when unpowered.
- `firmware/compact/src/main.c run() and wait selection`: FIX 11, rest without losing the link. Force the sensor awake for 60 s after motion, then its rest mode, with the radio at latency 30. Full power-off only when docked or after long idle, waking on the motion line. HOST TEST: state table with simulated clock; no path from rest to motion exceeds the stated wake; no power-off while a button is held.
- `firmware/compact/boards and scripts/verify_compact.py`: Add Zephyr's promicro_nrf52840 as the puck target (present in the pinned v4.4.3) with an overlay for the sensor, two inputs, light, piezo and dock. Keep pf_c2 for bench history only.
- `hardware/compact/puck, hardware/compact/tip, hardware/compact/mechanics/puck.scad, optics.scad, parts.csv`: Mark C2 puck, tip and rim as superseded; hold fabrication. Add a new puck2 folder: sensor board derived from siderakb/pmw3610-pcb with its CERN-OHL-P notice kept, dock strip, garage, five tops, inert test blocks first.
- `hardware/compact/pen, docs/POWERPEN-SPEC.md, docs/WAND-COMPETITIVE.md, docs/GO-NO-GO-RUBRIC.md`: Mark the C2 pen retired and remove it as automatic fallback. Point pen-grip users to the tablet cuff files. Keep the stem top as an option.
- `hardware/compact/BRINGUP.md:110, ELECTRICAL.md, SOURCING.md`: Replace 'never charge a fitted pack' with a gated rule: only at 50 mA, in the garage, after the independent review. Record the MX8650A and PAW3204DB match as the first real second source for a sensor class.
- `docs/SURFACE-TEST-PROTOCOL.md and docs/COMBINATORICS.md`: State 'not yet measured' for PMW3610 on every surface, 'outside maker rating' for PAT9125 on matte surfaces, and add a lift-height row.

### Evidence

- PMW3610 suits a low, battery-powered puck and needs only a 1.8 V core supply. https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PMW3610DM-SUDU.pdf?ext=.pdf. VDD 1.7 / 1.8 / 2.1 V, VDDIO up to 3.3 V, 'Distance from lens reference plane to surface' 2.2 / 2.4 / 2.6 mm, IDD_RUN 0.60 mA, Rest1 36 uA, register 0x06 SQUAL, 'Resolution up to 3200 cpi with 200 cpi step', 'Compliance to IEC/EN 60825-1 Eye Safety - Class 1'
- Height stack of the matching package family. https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/ADNS-7530.pdf?ext=.pdf Fig. 4 and 5. Top of PCB to surface 7.40, PCB 1.60, gap between PCB and base plate 3.40, top of sensor to surface 9.05 mm. Board cutout numbers identical to PMW3610 Fig. 5 (14.18, 3.18, 7 x 1.78, 2.31, 10.70)
- An open breakout board already exists. https://raw.githubusercontent.com/siderakb/pmw3610-pcb/main/README.md. 'Available under the CERN-OHL-P v2 permissive license', 'Operates at either 1.8V or 3.3V voltage levels'
- The sensor driver is in the Zephyr version the project pins, but it throws away the quality byte when reporting. https://raw.githubusercontent.com/zephyrproject-rtos/zephyr/v4.4.3/drivers/input/input_pmw3610.c. BURST_SQUAL 4 is defined; the handler reports only X and Y. PERFORMANCE_INIT 0x0d; pmw3610_set_resolution() and pmw3610_force_awake() are provided. Adding quality output is a useful upstream contribution
- The mouse sensor class can have two makers, contrary to the attack stage. MX8650A specification v1.0, reached from https://jlcpcb.com/partdetail/C2908845. Pins: 2 MOTSWK, 3 SDIO, 4 SCLK, 5 LED, 6 GND, 7 VDD, 8 VDDA. 0x00 = 0x30, 0x02 motion, 0x03 X, 0x04 Y, 0x07 quality, 'Distance from Lens Reference Plane to Surface 2.3 2.4 2.5 mm', moving current 2.5 mA. PAW3204DB-TJ3L sheet gives the same order. The second ID byte and resolution codes differ
- The LED kit is too tall and long for a low puck. MX8650A specification, Chart 4. Sensor top 10.65 +/-0.17, clip 13.88 +/-0.2, overall 14.05 mm, light path 27.16 mm
- Controller board is a multi-vendor format with battery reading built in. https://raw.githubusercontent.com/zephyrproject-rtos/zephyr/main/boards/others/promicro_nrf52840/doc/index.rst and promicro_nrf52840_nrf52840_common.dts. 'More of a board type than a unique board'; vbatt voltage-divider full-ohms 5 on VDDHDIV5, fuel-gauge node with lithium-ion-polymer curve
- Open MIT firmware already covers bonding, battery, sleep and pointer layers for trials. https://raw.githubusercontent.com/zmkfirmware/zmk/main/app/Kconfig and docs/docs/keymaps/input-processors/index.md. MIT License; BT_PERIPHERAL_PREF_LATENCY default 30; ZMK_BATTERY_REPORTING; ZMK_SLEEP; 'zip_xy_to_scroll_mapper: Map X/Y values to scroll wheel'; 16-bit mouse X and Y in hid.h
- A device that also announces a keyboard can hide the tablet's on-screen keyboard, so the product must be mouse-only. https://support.apple.com/bn-in/guide/ipad/ipad997d9c9d/ios. 'When it's connected, the onscreen keyboard doesn't appear.' ZMK's report map contains keyboard, consumer and mouse reports. That this applies to a ZMK pointer is inference
- Apple's current rules allow the faster interval for some HID devices, but the C2 timeout is out of range. https://developer.apple.com/accessories/Accessory-Design-Guidelines.pdf section 57.6 (R32 Update 2). 'If Bluetooth Low Energy HID is one of the connected services of an accessory, a connection interval down to 11.25 ms may be accepted by some devices.' 'Supervision Timeout from 6 seconds to 18 seconds.' prj.conf:18 asks for 4 s
- Present code loses motion and delays clicks; the revision fixes both in simulation. calculation: scratch calculation, not kept and simnew.c. 15 ms interval: delivered 63% and 36% at 2000 and 4000 counts per inch before, 100% after. Moving press mean 46.8 ms before, 8.9 ms after. 1 ms seat gap costs 41 ms. Oldest count 20.2 ms on air, so the earlier 17.5 ms figure is too low
- The sensor sleeps in 40 ms steps unless kept awake. https://raw.githubusercontent.com/badjeff/zmk-pmw3610-driver/main/Kconfig. Rest1 sample time default 40 ms; run-to-rest downshift default 128 ms; driver comments give 8 ms default and 4 ms optional run sampling
- The charger input pads are dead when undocked. https://cdn.sparkfun.com/assets/2/c/c/5/a/MCP73831.pdf. 'Reverse Discharge Protection'; output reverse leakage 0.15 typical, 2 uA maximum. 2 uA x 10 kohm = 0.02 V
- Tray tilt makes a loose puck slide often. https://pubmed.ncbi.nlm.nih.gov/21561230/. 45 users: 'median typical position of 8 degrees (0-47)', 'spent 19% of their seated time tilted past 15 degrees'
- The bench limit would cut off people who cannot lift. firmware/compact/src/input.c:167 and input.h:22. pf_powered(s) && now - s->power_at >= PF_LIMIT_MS (30000) calls pf_fault; recovery needs both contacts open
- Sensor boards can be bought ready made for the first trial. https://www.tindie.com/products/randware/pmw3610-breakout-board/ and https://booth.pm/en/items/7066618. $25.00 assembled; JPY 3,500 with sensor and lens, sensor to be soldered. EPS Global, the authorised distributor, showed 'Stock: 0'
- A light, simple stylus suited people with muscular dystrophy better than a short heavy one. https://www.cs.cmu.edu/~pebbles/papers/pebblesassetshtml/pebblesassets.html. 'The provided metal Palm stylus is too short and heavy, and an inexpensive long plastic stylus works better.' Small study, not a tablet-pen trial

### Open questions

- Does 11.5 mm finger height matter to anyone compared with a 26 mm slim mouse? Test 2 decides whether the custom core exists at all.
- Tracking and lift height of PMW3610 on wood, laminate, paper and cloth. The maker gives no surface list and no lift value.
- LM18-LSI outline and height. No drawing was found, so the lens fit inside a 23.6 mm interior and the 13.7 mm nose are unconfirmed.
- How far the long sled turns under one finger, compared with a disc.
- Whether clone boards draw about 20 uA at rest, back-feed their USB pin, or have the DC/DC parts fitted. All three change the power and safety figures.
- Antenna loss with a finger above the nose and a cell close behind it.
- Which interval current iPads, iPhones, Android phones and Windows actually grant. Only 11.25 ms or less keeps the worst case under 20 ms.
- PMW3610 life cycle and a dependable source. The authorised distributor showed no stock. Is the owner content with one maker for the low eye, given a two-maker LED eye for tall tops?
- Can MX8650A be bought singly, and does it work with the PAW3204 lens? It showed zero stock and no lens part number.
- Will a battery reviewer accept unattended charging of a small pouch cell at 50 mA in a printed shell?
- Can the open HID Remapper Bluetooth receiver take this puck unchanged, so the access box can add its jacks? Does the box itself announce a keyboard and hide a tablet's on-screen keyboard? Its preset may need a mouse-only mode.
- Best starting freeze distance. The Steady Clicks paper's threshold could not be opened, so 1.5 mm is a guess to be fitted per person.
- No disabled user, therapist or clinic has asked for or tried this form.

