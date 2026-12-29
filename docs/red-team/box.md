<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->
# Access box: draft specification and corrections

Read [the decision document](../DESIGN-RED-TEAM.md) first.

> **This is a draft plus its corrections, not a build file.** Three reviewers checked it after it was
> written. **Where the draft and a correction disagree, the correction wins.** Nothing here has been built,
> powered or used by a person. Prices are public listings and allowances, not quotes.

Working names in this record: CORE is the box, RING is the ring decision and the cuff sled, SLIDE is the tablet
insert, MICRO is the micro stick, LAMP is the dot tracker and PUCK is the refined puck.

## Corrections that override the draft

### CORE.who_first, 'Why it beats what they can buy today'; CORE.evidence 'Closest commercial box'; CORE.open_questions (AMAneo item)

**Major, confidence 0.93.** The main market gap claimed for the box is wrong. The spec says the AMAneo names no click freeze. The maker's manual for AMAneo USB says movement stops while clicking, and two dealers repeat it. The MX manual lists a latched mouse stop. No CORE test includes an AMAneo.

**Use this instead.** What they can buy today: the AMAneo USB adapter already stops the pointer while clicking, filters tremor, clicks automatically and takes two switches. The BTi model does this for iPad and iPhone. The AMAneo MX (GBP 249 before VAT) adds eight jacks and a latched mouse stop. The manual pages read do not explain how a drag starts while the pointer is held. CORE does not invent click freeze. It aims to add four things: a hold set by distance, so an ordinary drag still works; a drag latch that can be seen and heard; release of every button on unplug or fault; and an open, repairable design at a lower price. A borrowed AMAneo is a required arm in tests 1 and 6. If it does as well, CORE continues only if it reaches people who cannot get an AMAneo.

*Basis:* Opened https://brussels.autonomia.org/pdf/docs/1005/AMAneo-USB_DE-EN-EU-_V2-0.pdf, section 2: 'A dwell function is integrated as well as a movement stop while clicking.' Opened https://assistive.co.nz/product/amaneo-assistive-mouse-adapter/: 'Includes a click delay (the mouse pointer stops at the mouse click)'. Opened https://specialneedscomputers.ca/products/amaneo-bti-assistive-mouse-adaptor-for-ios (iPad and iPhone model): 'the touch pointer is held at the current position corresponding to the click'. MX manual at https://www.manualslib.de/manual/1602001/Css-Amaneo-Mx.html, read through a page-fetch summary: 'Mausstopp rastend'.

### CORE.spec 'Analogue input' and MICRO.spec 'Plug'

**Major, confidence 0.93.** The two specs do not work together. CORE feeds the head through 100 ohm. MICRO needs 22 ohm. With 100 ohm the sensors run below their minimum voltage.

**Use this instead.** Both specs: one 4-contact 3.5 mm jack. Tip X, first ring Y, second ring ground, sleeve 3.3 V through 22 ohm. The head may draw up to 8 mA and then sees at least 3.12 V. A wrong plug or a plug sliding in can draw about 150 mA for a moment, so add a current-limited switch or resettable fuse ahead of the resistor and prove the box does not restart in 50 hot plugs. Put 100 kohm pull-downs on X and Y. A signal outside 0.7 to 2.6 V means no head: send no motion, drop the latch and give a cue.

*Basis:* DRV5055 data sheet (https://www.ti.com/lit/ds/symlink/drv5055.pdf): supply 3 V to 3.63 V, current 2 mA typical and 4 mA maximum at 3.3 V. Two sensors draw 8 mA maximum. 3.3 - 0.008 x 100 = 2.50 V. Typical: 3.3 - 0.004 x 100 = 2.90 V. With 22 ohm: 3.12 V.

### CORE.spec 'Freeze: start and end' as applied to MICRO, LAMP stick mode and any joystick

**Major, confidence 0.88.** The distance rule fails with a stick, which keeps sending motion while it is held off centre. The box would count that as a long movement and turn a click into a drag. MICRO promises a freeze from first contact, which this rule does not give.

**Use this instead.** The box knows two kinds of pointer. POSITION (mouse, trackball, cuff, tablet, dot in SLIDE mode): freeze by distance as written, measured on raw millimetres before any speed gain. SPEED (stick, dot in STICK mode): freeze for the whole press and until the stick has been near centre once after release. A held press never becomes a drag in SPEED mode. Dragging uses the HOLD latch only. The lever's distances are ignored in SPEED mode, and the card says so.

*Basis:* Calculation: 2 mm at the default 40 counts per mm is 80 counts. MICRO's own speeds are 49, 289 and 900 px/s at 1, 2 and 3.3 mm. The freeze would end after 1.6, 0.28 and 0.09 s.

### LAMP.spec 'Output into the box' (button 5 held while dots are seen) and CORE.spec 'Pin plan'

**Major, confidence 0.82.** A mouse button held for hours is unsafe in a design whose first rule is that nothing sticks. If the box is missing or wrongly set, the computer sees the 'forward' button held down. In CORE it would also start a freeze. CORE's plan has no output for the call contact the lamp relies on.

**Use this instead.** LAMP reports 'dots seen' as a separate vendor-defined input, never as a mouse button. Plugged straight into a computer, it does nothing. In the box this input drives only the call output and the lost-dot tone. It never reaches the host and never starts a freeze. CORE reserves GP28 for one isolated output, contact held closed only while 'dots seen' is fresh, and labels it 'extra signal, not a nurse call'.

*Basis:* LAMP: 'button 5 HELD while the dots are seen'. CORE: freeze 'starts on the first closing edge of any click, from a jack or the pointer's own button'; pin plan lists GP28 as spare and no output jack. That some desktops treat a held button as a continuing drag is inference.

### CORE / Analogue input ('supply through 100 ohm') and MICRO / Plug ('through 22 ohm')

**Major, confidence 0.94.** The two specs disagree, and with CORE's value the stick does not have a valid supply. CORE also omits the pull-downs that MICRO relies on to detect an unplugged head, so an empty analogue jack would float.

**Use this instead.** Analogue socket, one definition for box and heads: tip X, ring 1 Y, ring 2 ground, sleeve 3.3 V. Supply through 22 ohm rated 1 W. Head draws 8 mA at most and must work at 3.1 V. 100 kohm from each signal to ground on the socket side. Signal valid only between 0.7 and 2.6 V, otherwise neutral and a cue. A mono switch plug left in this socket draws 150 mA and must not damage, reset or move anything: test for 10 minutes.

*Basis:* DRV5055 data sheet SBAS640C: VCC 3 V minimum, ICC at 3.3 V 2 mA typical and 4 mA maximum, two chips fitted. Through 100 ohm: 3.3 - 0.4 = 2.90 V typical and 3.3 - 0.8 = 2.50 V worst. Through 22 ohm: 3.21 and 3.12 V. Short with 22 ohm: 150 mA and 0.50 W, which lasts as long as a mono switch plug is left in the wrong socket. The Pico data sheet asks for less than 300 mA from 3V3.

### CORE / Freeze start and end, and MICRO / Click: 'The cursor freezes from first contact'

**Major, confidence 0.88.** CORE's freeze ends when summed movement passes a distance. A stick sends speed, so the sum grows for as long as the button is held. The freeze breaks by itself and becomes an accidental drag. Jack 2 has the same fault: a right click turns into scroll.

**Use this instead.** Two freeze rules, chosen by head type. Position heads (mouse, trackball, tablet, sled): hold until D mm is passed. Speed heads (stick, lamp in STICK mode): motion is zero for the whole press and the settle period, however long, and never turns into a drag. Dragging with a speed head is by the HOLD latch only. For a speed head, jack 2 scrolls only if the stick passes 1 mm of cap travel after returning to its dead zone.

*Basis:* Calculation at CORE's default 40 counts/mm and MICRO's own speeds: a 2 mm hold breaks after 1.63 s at 49 counts/s, 0.28 s at 289 and 0.09 s at 900. Even 8 mm breaks in 0.36 s at full deflection.

### CORE / behaviour 'Computer sleeps: all buttons released and latch dropped'; Software scope

**Major, confidence 0.76.** This is not in stock firmware and is missing from the list of patches. Stock firmware can also lose a release for good: it removes a report from its queue and records it as sent even when sending failed. After waking, the computer may still hold a button the box believes is up.

**Use this instead.** Add two patches ahead of the others. (1) Keep a report until the USB layer accepts it; merge later motion into it, but never drop or overwrite a button release. (2) On USB suspend, clear latch, buttons and motion. After resume, send one all-released report before anything else. Test 2, sleep case: repeat 20 times with the pointer moving at the moment of sleep, and read the computer's own button state after waking, not only the box's.

*Basis:* hid-remapper ccc5e06: remapper.cc send_report, comment 'XXX even if not sent?', then removes the item. main.cc:72-80 do_send_report ignores the result of tud_hid_n_report and returns 'true; // XXX?'. While suspended, a mouse report with a button down only triggers remote wake-up and is not sent. prev_reports is updated when the report is queued (remapper.cc:1505). The loss needs an earlier report still pending when the computer stops polling. Read, not run. This repo's hub already does it correctly: usb_hid_mouse.c usb_hid_mouse_poll keeps s_pending_releases.

### CORE / 'Android and iPadOS: expected where USB mice work'

**Major, confidence 0.85.** The box always announces a keyboard as well as a mouse. On an iPad that hides the on-screen keyboard. A person with no usable keyboard would lose the ability to type.

**Use this instead.** Add a mouse-only USB description (buttons, X, Y, wheel) and make it the default for this box. The keyboard form is an option for people who map switches to keys. Until then the quick card says: on iPad turn on AssistiveTouch > Show Onscreen Keyboard; on Android turn on the setting that keeps the on-screen keyboard while a physical keyboard is connected. Add a host-table column: 'on-screen keyboard still appears'.

*Basis:* hid-remapper our_descriptor.cc:12-50: descriptor 0 begins with 'Usage (Keyboard)'; descriptor 1 is 'Absolute mouse and keyboard' (config-tool-web/index.html:183-184). No mouse-only choice exists. Apple iPad guide on connected keyboards: 'When it's connected, the onscreen keyboard doesn't appear.' Apple 111775 gives a workaround: with 'the pointer while a keyboard is connected, enable Show Onscreen Keyboard from Settings > Accessibility > Touch > AssistiveTouch'. That a remapper triggers this is inference.

### CORE / Lever at PLAIN and 'Recover: lever to PLAIN'

**Major, confidence 0.88.** PLAIN is the recovery action, but the spec does not say it drops a latch. Someone who moves the lever to escape a stuck drag still has the button held. The plain description also says that at the left end 'the box does nothing', while the switches still work there.

**Use this instead.** Moving the lever to PLAIN, or 50 ms of open circuit on the lever, first releases every button and drops the latch with two falling tones. The pointer's own buttons then count again only after each has been seen up. In PLAIN the pointer passes unchanged and the switches still click, without freeze. Description: 'At the left end your mouse works exactly as before, and anything the box was holding is let go.'

*Basis:* CORE behaviours 'Lever at PLAIN', 'Recover' and the latch-release list, none of which joins PLAIN to releasing the latch.

### CORE / 'Pointer unplugged: all its buttons released' (wireless pointers)

**Major, confidence 0.78.** A wireless mouse with a flat battery or out of range leaves its receiver plugged in, so no unplug happens. The box cannot separate a lost link from a button held still, because a held button sends no new reports. The same applies to the wireless mouse in the RING cuff sled.

**Use this instead.** Add to the release rules: 'The box cannot tell when a wireless mouse has died with its button down.' Use a wired pointer for every latch trial and as the reference. Release-all is always available: lever to PLAIN sends all buttons up and ignores the pointer's old button state until a new press. Add to test 2, 20 times each: remove the mouse battery with the button down, and carry the mouse out of range with the button down. Publish which receivers send a release.

*Basis:* USB HID devices normally report only on change (general knowledge). CORE's release conditions are all unplug, suspend, hang or link silence between Picos. CORE test 2 has no wireless case.

### CORE / Freeze: '200 ms after release' and 'a double-click lands twice on the same spot'

**Major, confidence 0.82.** The double-click claim is true only when the second press comes within 200 ms of the release. Slower double-clickers, who are the target group, get movement between the clicks.

**Use this instead.** Settle time after release: 500 ms by default, adjustable from 200 to 900 ms and matched to the computer's double-click time. Moving farther than D ends it at once, so ordinary pointing is not held back. Offer DOUBLE CLICK as an alternative job for jack 5 or 6. Test double-clicks with gaps of 200, 350 and 500 ms.

*Basis:* My run of the author's own rule at 1000 counts per inch, 150 ms press, 5 Hz tremor of 0.25 mm: the second press is within 2 px in 100% of cases at a 150 ms gap, 9% at 250 ms and 7% at 500 ms. With a 900 ms settle it is 100% in all. Script scratch calculation, not kept Microsoft GetSystemMetrics: 'The second click must occur within the rectangle' and within a set time. A longer settle costs little, because passing D still ends it.

### CORE, SLIDE and MICRO / safety: calling for help

**Major, confidence 0.86.** Only LAMP covers this. MICRO is aimed at people with one or two usable movements, and a trial may take over the finger or switch that now works their call bell. A latched, frozen or crashed box then leaves no way to call.

**Use this instead.** Same line in all specs: 'Before starting, the person shows that they can call for help by a route that does not use this device, the box or the computer, and shows it again with the device in place. If their call switch uses the same movement, keep the call switch and do not fit this device to that movement. In trials the helper stays within hearing.'

*Basis:* MICRO safety asks only that 'someone else must be able to unplug the pod quickly'. CORE and SLIDE safety lists do not mention calling. LAMP: 'NEVER THE ONLY CALL'.

### CORE.disclosure, last two sentences; CORE.spec 'Freeze: start and end'

**Moderate, confidence 0.92.** The freeze rule was patented almost element by element for an inline device. The disclosure says patents were not searched and cites only the 2006 study.

**Use this instead.** Not new: freezing the cursor on click with a distance limit (Steady Clicks, 2006); doing it in a device between pointer and computer, holding after release and across a double-click (US8704766B1, priority 2010-10-29, listed as lapsed 2022-04-22); a movement stop while clicking in a sold adapter (AMAneo USB); drag lock, scroll by moving and switch jacks (HID Remapper). Not found in a short search: the bank-card scale, the lever whose open circuit is plain pass-through, and the full set of latch-release conditions. This is not a legal opinion.

*Basis:* Opened https://patents.google.com/patent/US8704766/en. Claim 1: 'An apparatus located between (A) a pointing device having a button ... and (B) a graphical interface'. It outputs the earlier coordinates 'while a difference ... does not exceed a first predetermined distance', again for a second interval after release, and again on a second press. Priority 2010-10-29. Listed 'Expired - Fee Related', lapse effective 2022-04-22. Factual reading only, not legal advice.

### CORE.who_first last sentence; CORE.evidence 'Freezing the cursor on click helped the target group'

**Moderate, confidence 0.9.** The trial tested three functions together. CORE offers one and claims the whole result. The size of the benefit is also overstated: 5 of 11 people improved.

**Use this instead.** A related method was tried with 11 people with motor impairments. It froze the cursor, ignored overlapping button presses and ignored clicks made at high speed. Five of the 11 needed significantly fewer attempts and were faster, nine preferred it, and two slipped further than before. CORE copies only the freeze, so this supports a trial and does not predict the result. If people make stray clicks in test 6, offer the other two filters as options that start switched off.

*Basis:* Abstract, OpenAlex W1991473896 (Trewin, Keates, Moffatt 2008): 'freezing the cursor during mouse clicks, preventing overlapping button presses and suppressing clicks made while the mouse is moving at a high velocity'; 'five of the 11 participants were able to select targets using significantly fewer attempts'; 'Two participants slipped a greater distance'; 'Two were much less fatigued'; 'Nine participants preferred Steady Clicks'.

### CORE.tests[6] pass rule

**Moderate, confidence 0.88.** The pass rule accepts a box that does nothing too often. With 50 clicks per block and one person enough to pass, chance alone gives false passes.

**Use this instead.** Pass: for the same person, slipped clicks are at least halved in EACH of two sessions, with 50 clicks per block, freeze off, on, off, and at least 10% slips with it off. Or completed drags rise by 3 of 10 in each session. Or the person chooses to keep the box after a home loan, with their reason written down. No stuck button in any case. Report every person, including those who gained nothing. For people who slip on about 10% of clicks, use 100 clicks per block spread over rests, or rely on their choice, because 50 clicks cannot show the effect.

*Basis:* Simulation: scratch calculation, not kept and fp2.py. The box has no effect, and each session has two 'off' blocks and one 'on' block of 50 clicks. At a true slip rate of 10%, 21% of eligible people pass in one session, and a group of six gives at least one false pass in 50% of runs. At 15% the group figure is 39%. If both of two sessions must show halving, the figures fall to 7% and 4%.

### All specs: comparison of parts cost with shop prices

**Moderate, confidence 0.88.** Fitted parts are compared directly with retail prices. No one can buy a box for USD 18. The specs give no figure for assembly, set-up, delivery and support, which decide whether a disabled person gets the thing.

**Use this instead.** Add to every spec: 'Cost to the person: not yet known. Parts are USD x. Assembly, small-order fees, delivery, tax, set-up and support come on top. For scale, one small seller asks GBP 95 plus postage for an assembled adapter from the same open project.' Do not write 'one twentieth of the price' or similar.

*Basis:* https://oneswitch.org.uk/art.php?id=369 (opened): an assembled HID Remapper v7 with cables sells at 'GBP 95 (plus postage)', custom programming extra. It is a controller converter, not the switch-jack box. AMAneo MX is GBP 249 before VAT. The parts cost of v7 is not known here.

### CORE.repo_changes 'No edit needed' and RING.repo_changes 'drop the base-ring ceiling' (hardware/contracts/prototype-bom.json)

**Moderate, confidence 0.96.** Neither works. No edit leaves a hard ceiling the owner has lifted. Deleting the keys breaks the repository's checks.

**Use this instead.** Replace the file with the version in budget_policy. It keeps the two old keys, states that they apply only to archived P1, R30 and C2 work, and adds reference figures for the new forms. Remove the old keys later, together with check_p1.py, contract_schema_validator.rb, self_test_fixtures.rb and test_p1.py.

*Basis:* Run in a scratch copy. Without base_ring_max_usd, scripts/compact_cost.py stops with KeyError 'base_ring_max_usd' (scripts/check_p1.py:79) and the contract check fails (scripts/contract_check/contract_schema_validator.rb:37). With the replacement file in budget_policy, contract check, test_compact (17 tests), test_p1 (36 tests) and compact_cost.py all pass.

### CORE / 250 ms watchdog

**Moderate, confidence 0.8.** Saving settings can take longer than the watchdog. A restart in mid-erase wipes the stored setup, and stock firmware then starts with no mappings, so every switch jack goes dead.

**Use this instead.** Watchdog 250 ms in normal running. Before a save, release all buttons, set 1,000 ms, save, restore 250 ms. Keep two copies of the settings and write them alternately. The printed jack jobs are compiled in and work with blank or damaged settings. Test: cut power 50 times during saving; the click jack must still click.

*Basis:* Winbond W25Q16JV: 'Sector Erase Time (4KB) 45 typ 400 max ms', page program 0.4 typ 3 max ms, 16 pages for 4,096 bytes, worst case about 448 ms. main.cc do_persist_config blocks the main loop. config.cc:553: a failed checksum returns without loading anything. That the Pico carries this flash type is general knowledge.

### CORE / Drag latch cue and parts line 'Enclosed piezo element'

**Moderate, confidence 0.62.** The chosen sounder may be too quiet in the band the spec wants. CORE asks for 500 Hz to 2.5 kHz to suit age-related hearing loss, and stock firmware can make only 500 Hz or lower. Small piezos are weak there. The latch is allowed only if its cue works.

**Use this instead.** Sounder: a small magnetic speaker or transducer rated down to 800 Hz, with a transistor driver and volume control. Tones 800 Hz to 2 kHz, hardware-timed. Pass: at least 65 dB(A) at 1 m, noticed over speech and a fan. Trials on stock firmware use the lamp plus an external sounder module, not a bare piezo at 500 Hz.

*Basis:* Adafruit's page for its PS1240 piezo buzzer: 'For the loudest tones, stay around 4 KHz, but works quite well from 2KHz to 10KHz'. The page for the chosen part 1739 gives no frequency response, so applying this to it is inference.

### CORE.verdict_reason (upstream activity as evidence of health)

**Minor, confidence 0.9.** The spec treats recent commits as reassurance. The project has one main author, and the whole family would depend on it.

**Use this instead.** HID Remapper is active but depends mostly on one person (48 of 50 commits in 2026). Offer every change upstream first. Also keep the tested source at a fixed commit, the build tools and a ready firmware file in this repository, so a box can be repaired offline if the project stops.

*Basis:* git log --since=2026-01-01 on the cloned repository: 48 commits by one person and 1 each by two others.

### CORE / Jack protection and cue jack

**Minor, confidence 0.8.** A common 50 V capacitor is over its rating in the stated discharge. A switch plugged into the cue jack shorts a chip output to ground when pressed.

**Use this instead.** Fit an ESD diode array (USBLC6-2SC6 class, already in hardware/bom/USB-HUB.csv) at each jack pair, or 10 nF rated 200 V or more. Put 330 ohm in series with every output contact. The cue lead uses a 2.5 mm jack or is wired in, so a switch cannot be plugged into it.

*Basis:* 8 kV x 150 pF / (150 pF + 10 nF) = 118 V. The cue jack is the same PJ-320A part as the switch jacks. Upstream jacks wire tip to pin and sleeve to ground.

## Draft: CORE: steady-click box on the open HID Remapper engine, with a lever you can see and feel and a drag latch that always lets go

You keep the mouse, trackball or joystick you already use and plug it into this small box, and the box plugs into the computer. When you click, the box holds the pointer still so the click lands where you aimed. A separate switch, placed wherever you can press it, can click, right-click, scroll, or hold a drag for you while a lamp and a tone show that it is holding. One lever sets how firmly the pointer is held, and at the left end the box does nothing, so your mouse works as before. If anything is unplugged or goes wrong, the box is designed to let go of every button.

**Drafted verdict: build next.** Build on HID Remapper, not on this repository's hub. The hub cannot host a USB pointer: Espressif says the ESP32-S3 USB OTG port cannot be host and device at the same time. It also rejects ordinary Bluetooth mice on purpose (ble_central.c:105-108) and has no jacks, sounder or latch. HID Remapper already gives USB in and out, switch jacks, latching, scroll by moving, rotation, two analogue inputs and printed cases. Its software is MIT and its master branch was changed as recently as 2026-11-26. Take one thing from the hub: its tested rule that a disconnect releases every button. What is missing is small but matters for safety: - release on unplug and on fault - freeze on click, set in millimetres - a visible and audible latch cue - a lever for choosing the setting - jack protection Start with stock parts. No person should use the latch until the release fixes pass on a bench. Stop and publish only the free settings guide if operating-system settings do as well for everyone tested.

**First user.** A person who can move an ordinary mouse or trackball to the target, but whose clicks slip off it in at least 1 of 10 tries or who cannot hold a button while moving, and who can press one or two switches with another finger, hand, foot or elbow. Why it beats what they can buy today: - No operating-system page I opened offers a freeze during an ordinary press. ClickLock, PowerToys Mouse Button Lock and iPadOS Drag Lock only hold the button. - The AMAneo MX (GBP 249, GBP 298.80 with VAT) lists eight switch jacks, a tremor filter and on-screen profiles, but its product page names no click freeze. - SteadyMouse (USD 43, Windows) filters tremor and blocks accidental clicks, but must be installed. The freeze idea was tried with 11 people with motor impairments: fewer attempts per target, and 9 preferred it.

**Not for.** People who cannot move any existing pointer (they need a head first). People whose main problem is tremor while travelling to the target: the AMAneo tremor filter or SteadyMouse is the better first try, because this box adds no smoothing by default. People who use only a built-in touchpad get the switches and the latch but no freeze. Tablets without a USB port. Workplaces that block unknown USB devices. People whose only pointer is Bluetooth, until a build without the restricted Bluetooth licence exists. Anyone who can neither see the lamp nor hear the tone must not use the latch until a felt cue exists.

**Cheapest useful version.** First, nothing to buy: the system's own click lock plus a second mouse fixed down as the button. Next, about USD 10.50: one Pico with stock upstream firmware, half a USB extension lead, two jacks, two switches and a preset with one freeze distance and a latch. What it loses against the full box: - the lever and the millimetre scale - a proper tone (500 Hz at most) and the screen-edge pod - discharge protection - release after a firmware hang With the pointer mapping tied to one USB port, stock firmware can tell that the pointer has gone, so the preset can drop the latch on unplug. That comes from source reading and must be bench-tested first. No-solder route: v6 boards ordered assembled. Parts are USD 14.37 each for five, plus about USD 2.60 each for set-up, stencil and joints, then the bare board, part-loading fees, freight and a printed case. Get a live quote.

### Specification

| Item | Value | Basis |
|---|---|---|
| Base chosen | HID Remapper firmware (MIT) at commit ccc5e06, contributed to upstream first. Keep a fork only for what upstream declines. | Read both sources in full. https://github.com/jfedor2/hid-remapper README licence section; firmware/hub and hardware/shared/USB-HUB in this repo |
| What is reused from this repo's hub | The rule and its host tests: disconnect releases all buttons, zeroes motion and rejects late data; a release that could not be sent is never lost. Port the tests, not the ESP32 code. | firmware/test/test_event_composer.c:103-165; firmware/hub/components/usb_hid/usb_hid_mouse.c, usb_hid_mouse_poll |
| Trial hardware, no new board | Upstream v6 board, factory assembled: 18 switch jacks, 4 USB sockets, printed case. Its hub chip is always attached, so its switches should work with no pointer plugged in (from source, not run). Cue lamp and sounder can be plugged into spare jacks as outputs. | custom-boards/README.md; net list extracted from custom-boards/v6/kicad/Remapper.kicad_pcb |
| Reference hardware | One socketed Raspberry Pi Pico on a through-hole carrier with 2 USB-A sockets. An empty second socket takes another Pico only if a person's pointer is not recognised. | Upstream HARDWARE.md: some devices 'will only work with the dual Pico version'. firmware/CMakeLists.txt:76-77 gives the single Pico two USB ports |
| Pin plan (Pico A) | GP0-3 two USB host ports; GP4-7 reserved for the link to the second Pico; GP8-13 six switch jacks; GP14, 15, 18, 19 lever positions 1-4; GP20 SET key; GP21 lamp; GP22 sounder; GP26-27 analogue X and Y; GP28 spare. Needs one new board header of build settings and one added link line. | choice, checked against the upstream valid-pin mask for 'pico' and its UART pins 16-17 (firmware/CMakeLists.txt:54-56, 73-77) |
| Switch jacks | Six 3.5 mm mono jacks with fixed printed jobs: 1 CLICK, 2 RIGHT or SCROLL, 3 HOLD, 4 PAUSE, 5 SCROLL UP, 6 SCROLL DOWN. To give a job to another body part, move the plug. No configuration needed. | choice. Upstream jacks are tip to pin, sleeve to ground, the same as ordinary mono switches (net lists of v4 and v6) |
| Freeze: start and end | Starts on the first closing edge of any click, from a jack or the pointer's own button. The cursor stays still while the sum of movement since the press is within distance D. It ends when the straight-line sum passes D (this becomes a drag, the summed movement is discarded) or 200 ms after release. A new press restarts the sum, so a double-click lands twice on the same spot. | choice, following Steady Clicks as described in https://www.cs.ubc.ca/labs/edapt/papers/moffatt2010.pdf |
| Freeze distance D | Lever positions PLAIN (0), 1, 2, 4 and 8 mm of pointer travel. Begin at 2 mm. In counts at 1000 counts per inch: 39, 79, 157, 315. At 4000: 157, 315, 630, 1260. | calculation. Half of a 24 px target is only 0.30 mm of hand travel at 1000 counts per inch and no system gain. Published pen study used 12 mm, chosen 'to be larger than most of the slips observed' |
| Distance calibration without a computer | Optional. Hold SET, lay any bank card flat, click with the pointer at one end of the short side, slide along it, click at the other end. Box divides counts by 53.98 mm and stores the scale for that pointer. Rising tone means stored, low tone means try again (accepts 200 to 26,000 counts per inch). Default if skipped: 40 counts per mm. | choice. Card size is ISO/IEC 7810 ID-1, general knowledge. Model: scale error -8 to +9% (5th to 95th percentile) with 2 mm end error, about +/-17% with 5 mm tremor added, about +/-33% with 10 mm. Adjacent lever steps differ by 100%, so this is enough |
| Setting it by feel | Turn the lever up until clicks stay put, down if ordinary drags feel stuck. This works for trackballs and joysticks, where a card stroke does not. | choice; steps double, so no scale is needed |
| Lever | One 40 mm bar lever, five detents, raised dots 0 to 4 and large numerals, PLAIN at the left stop. No contact closed also reads as PLAIN, so a broken wire gives a normal mouse. Force target 1.5 N or less at the tip. | calculation: 50 mN m / 40 mm = 1.25 N. Real switch torque not found, must be measured |
| Drag latch cue | Lamp steady while holding, two rising tones on start, two falling on release, a soft tick every 5 s while holding. The lamp and sounder are on a pod that clips to the screen edge, with a second lamp in the box. Tones between 500 Hz and 2.5 kHz. | choice. The 2.5 kHz limit for age-related hearing loss is a catalogue summary of ISO 24500, search snippet only. Stock firmware runs at 1 ms steps, so it can only make 500 Hz or lower |
| Right click or scroll without timing | Press jack 2 and release without moving: right click. Press and move more than 2 mm: motion becomes scroll. Decided by movement, not by how long it is held, so slow pressers are not penalised. | choice; replaces the timed tap or hold in COM-1 |
| Analogue input | One 4-contact 3.5 mm jack, X and Y in the same order as upstream v8 (tip X, first ring Y), 0 to 3.3 V, 12-bit, supply through 100 ohm so a wrong plug draws at most 33 mA. | custom-boards/v8 README and net list; calculation 3.3 V / 100 ohm |
| I2C input | No external I2C socket. An unfitted 4-pin header inside, for sensors in the same case on leads up to 300 mm. A digital head outside the box carries its own USD 4 Pico and plugs in by USB. It then also works alone on any computer. | choice. Upstream I2C code only writes to resistor chips (firmware/src/i2c.cc, mcp4651.cc). USB is made for hot plugging, a 4-contact audio jack shorts supply to ground while it slides in |
| Jack and port protection | Each jack: 10 nF to ground, then 10 kohm to the pin. Each USB port: ESD array and resettable fuse. Total draw held under the 500 mA a USB port supplies. | calculation: 8 kV from 150 pF into 10 nF leaves 118 V, 11.8 mA through 10 kohm. Low level 3.3 x 10/60 = 0.55 V against a 0.8 V limit. No ESD part or fuse appears in the v4 or v6 BOM |
| Added delay | Target 2 ms or less with no smoothing. Upstream states 0.85 ms on one Pico and about 0.5 to 1.5 ms on two. | https://newreleases.io/project/github/jfedor2/hid-remapper/release/r2023-07-19 (maintainer's figure, not measured here) |
| What systems already do free: Windows | ClickLock holds the left button after a set press time. PowerToys Mouse Button Lock does left, right or middle, 200 to 2200 ms, but not over windows running as administrator or on-screen keyboards. No click freeze listed. | https://learn.microsoft.com/en-us/windows/powertoys/mouse-utilities (opened) |
| What systems already do free: macOS | Trackpad drag lock. Alternate pointer actions let a switch or facial expression click, and drag with two presses (one to pick up, one to drop). No click freeze listed. | https://support.apple.com/guide/mac-help/unac899/mac (opened) |
| What systems already do free: Linux | GNOME hover click and hold-for-right-click. X.Org drag lock and scroll-button lock for any mouse. libinput Lua plugins can change events before the desktop sees them, if the desktop loads plugins. | help.gnome.org a11y-dwellclick and a11y-right-click; manpages.debian.org libinput(4); wayland.freedesktop.org lua-plugins.html (all opened) |
| What systems already do free: ChromeOS and Android | Both click automatically when the pointer rests, with a menu for right click, double click, drag and scroll. ChromeOS adds 'Stabilize click location'. Android adds 'Ignore minor cursor movement'. These help dwell clicks, not a pressed button. | https://support.google.com/accessibility/answer/9441453 and https://support.google.com/accessibility/android/answer/7071579 (opened) |
| What systems already do free: iPadOS | With AssistiveTouch on: Drag Lock, Dwell with movement tolerance, and a job for each button of a pointer. | https://support.apple.com/en-us/111775 (opened) |
| Host table: box carries both pointer and switches | Windows, macOS, Linux, ChromeOS: expected to work as one ordinary mouse (upstream manual names all four). Android and iPadOS: expected where USB mice work. Not run on any host by me. Columns to fill for each: move, click, freeze, latch drag, wheel scroll, pull pointer while latched, pull box while latched, sleep while latched. | https://www.remapper.org/manual/ (opened); status = documented by the maker, untested here |
| Host table: box carries switches only, motion from another device | Windows 10 and macOS 10.11: one third-party field test says a second device can move a dragged item. Linux: same. Android: may cancel the drag, depending on a build flag. iPadOS and ChromeOS: unknown. | https://lists.w3.org/Archives/Public/public-pointer-events/2026JanMar/0006.html; Android InputState.cpp:317-372, flag enable_multi_device_same_window_stream |
| Host table: box pulled out while a button is held | Linux releases it: the kernel simulates key-up for all pressed keys on disconnect. Windows, macOS, ChromeOS, Android and iPadOS: must be tested. | https://raw.githubusercontent.com/torvalds/linux/master/drivers/input/input.c, input_disconnect_device (opened) |
| Laptop with only a built-in touchpad | Leave the box's USB sockets empty and use the switches: lift the finger, then press. The cursor is already still, so freeze is not needed for the click. Latch, right click and jacks 5 and 6 work where the system combines two pointers. For a real freeze, plug a separate mouse or USB touchpad into the box, or on Linux use a small libinput plugin with the same rule. | choice; host merging as in the row above |
| Touchpad warning | Plugging in the box can switch the built-in touchpad off, because the box counts as a mouse. Settings to check: Windows 'Leave touchpad on when a mouse is connected', macOS 'Ignore built-in trackpad when mouse or wireless trackpad is present', Linux 'disabled on external mouse'. | Apple page and libinput configuration page opened; Windows wording from search results only |
| Which build for switches only | Use the one-Pico build or v6. On a two-Pico build with nothing plugged in, the engine appears never to run, so switches would be dead. | Source reading: the A side ticks only on the B side's frame message (remapper_dual_a.cc:55-57), and frames start only when a device attaches (hcd_rp2040.c:456-467). One Pico uses its own timer (remapper_single.cc:17-33). Inference, not run |
| Software scope | To offer upstream: release and latch drop on device unplug; watchdog; local clock when the link is silent; stored calibration; freeze as a named feature; sounder tones; analogue on the normal Pico build. Local only: preset, large-print card, labels, case. | gaps found by reading firmware/src |

### Behaviour

- Move: exactly as the person's own pointer moves. No smoothing, no speed change.
- Stop: let the pointer rest. Tap PAUSE to make the box ignore pointer movement. The lamp blinks slowly. Clicks still work while paused. Tap PAUSE again to continue.
- Click: press jack 1 or the pointer's own button. The press is sent at once. The cursor holds still until release plus 200 ms, or until movement passes the lever's distance.
- Double-click: press twice. Both presses land on the same spot.
- Right click: press jack 2 and release without moving more than 2 mm.
- Scroll: press jack 2 and move, or hold jack 5 or 6. The cursor does not move while scrolling.
- Drag by holding: press and move past the lever's distance. The drag begins from the exact place pressed.
- Drag by latch: tap HOLD. The button stays down, the lamp is steady, two rising tones sound. Move freely. Tap HOLD or make any click to drop, two falling tones. The dropping press does not add a click.
- Latch left on: a soft tick every 5 s. It does not drop by itself, because a surprise drop could put a file in the wrong place.
- Lever at PLAIN: movement and buttons pass through unchanged. Switches still work, without freeze. This is also what a broken lever wire gives.
- Pointer unplugged: all its buttons released, latch dropped, motion cleared, two falling tones, fast blink. Target within 100 ms. Plugging it back never restores the latch.
- Switch plug pulled out: an open contact is a release. A press seen in the first 500 ms after a plug goes in should be ignored, which needs a jack with a plug-detect contact, so on ordinary jacks treat it as a known limit.
- Switch already pressed at power-up: ignored until released once.
- Computer sleeps: all buttons released and latch dropped. On waking the box starts neutral.
- Box firmware hangs: a 250 ms watchdog restarts it. The computer sees the device leave and return, which should release its buttons.
- Second Pico stops talking for 50 ms: buttons released, switches keep working from the first Pico's own clock.
- Box unplugged: Linux releases held buttons. Other systems are to be tested.
- Recover: lever to PLAIN, or replug one lead, or take the pointer out of the box and plug it straight into the computer.

### Parts

| Part | USD | Basis | Second source |
|---|---:|---|---|
| Raspberry Pi Pico (RP2040), socketed | 4.00 | https://www.adafruit.com/api/products/4864, 4.00, in stock | Other sellers and pin-compatible RP2040 boards. The chip itself has one maker. Upstream also builds for Pico 2 (6.25, no stock seen) |
| Two USB-A sockets at 0.1939 | 0.39 | https://www.lcsc.com/product-detail/C2904903.html | Generic part, many makers |
| Eight 3.5 mm jacks at 0.1459 (six switch, one analogue, one cue) | 1.17 | https://www.lcsc.com/product-detail/C2884926.html (PJ-320A) | PJ-320A pattern is made by several companies (general knowledge) |
| Rotary switch, one pole | 1.69 | Search snippet only: ALPHA SR2611F at taydaelectronics.com. Page blocked when opened | E-Switch, Grayhill and C&K five-position types listed at DigiKey, dearer |
| Printed case, 40 mm lever, cue pod, clamp slot | 1.50 | allowance | Any printer |
| Enclosed piezo element with leads | 0.95 | https://www.adafruit.com/api/products/1739, 0.95, in stock | Generic piezo discs |
| Two large lamps with resistors | 0.30 | allowance | Generic LEDs |
| Cue pod lead with plug | 1.00 | allowance (a ready pigtail was 1.95 at https://www.adafruit.com/api/products/1700) | Any stereo audio lead |
| Through-hole carrier board, share of a small lot | 1.00 | allowance | Any board house |
| Jack filters, two USB ESD arrays, two resettable fuses | 0.70 | allowance; this repo lists USBLC6-2SC6 at 0.07 to 0.11 (hardware/bom/USB-HUB.csv) | Commodity parts |
| Socket strips for the Pico | 0.40 | allowance | Generic |
| USB cable to the computer | 1.50 | allowance | Generic |
| Screws, feet, tray strap | 0.40 | allowance | Generic |
| Two low-force switches with leads and plugs at 1.60 | 3.20 | allowance carried from COM-1, not checked | Any 3.5 mm assistive switch the person already owns |
| **Total** | **18.20** | | |

### Safety

- Stuck button is the main hazard. It can delete, move or send things, and the person may not be able to clear it. The latch stays off for people until the unplug, sleep, hang and power-loss tests pass on every host used.
- By source reading, stock firmware does not clear a pressed button or a latch when the pointer is unplugged. Upstream's fault handler turns interrupts off and blinks for ever, with no watchdog, so a hang with a button down would probably hold it down until the lead is pulled (inference).
- This repo's own hub watchdog is 10 s (firmware/hub/sdkconfig.defaults:44). That is far too long for a held button. Use 250 ms in this box.
- Never the only pointer until proven: keep the direct lead to hand. Taking the box out must always restore the person's normal pointer.
- The latch must never run without a working cue. Test the lamp and tone at power-up.
- No battery, no charging, no radio, no light source aimed at anyone.
- Jacks are for unpowered switches only. Never connect them to a wheelchair's control wiring.
- The analogue socket looks like a switch socket. Supply is limited to 33 mA, and the socket sits apart with a different raised mark.
- Tie leads down so nothing pulls the pointer, the person's hand or a tray.
- Slow blink about 1 per second and fast blink no more than 3 per second, to stay clear of flicker risk.

### Tests, cheapest first

**1. Free settings and two mice** Needs: The person's own pointer and computer, any second mouse. No custom hardware. Method: Use this repo's offline click task (companion/web/comparison). 50 cued clicks as usual, 50 with the best free system settings, 50 with the second mouse as a fixed button. Then ten drags in each arm. Swap the order. On each system also check whether a button held on one mouse drags with the other. Pass: The person still slips on at least 10% of clicks, or completes fewer than 8 of 10 drags, in their best free arm. If it fails: The box is not needed for this person. Publish the settings that worked. If this happens for everyone, stop CORE.

**2. Unplug and fault bench test, no person** Needs: One Pico, a mouse, one switch, a Linux computer with an event logger. Method: 20 times each: pull the mouse with its button held, pull it while latched, pull a switch plug while pressed, sleep the computer while latched, force a firmware halt, pull the box. Run stock firmware first, then the patched one. Record time to release. Pass: Patched: no button left down in any of 120 events, release within 100 ms (unplug) or 500 ms (halt). Stock result is reported upstream either way. If it fails: No latch is offered to anyone. If stock firmware already passes, the source reading here is wrong and that patch is dropped.

**3. Every host** Needs: Borrowed Windows, macOS, Linux, ChromeOS, Android and iPadOS devices. Method: Fill each cell of the host table: move, click, freeze, latch drag, scroll, pull pointer, pull box, sleep. Once with the pointer in the box, once with switches only and a built-in touchpad. Pass: All cells pass with the pointer in the box. Switches-only cells are published as found. If it fails: That system is listed as unsupported for the failing action. A stuck button on box removal blocks that system.

**4. Freeze distance and card scale** Needs: Test 2 kit, three mice of different resolution, a trackball, a ruler. Method: Five card strokes per pointer. Compare the stored scale with a measured 100 mm stroke. Measure the movement at which a held press breaks free at each lever step. Measure added delay. Pass: Break-free distance within 25% of the label on all mice, added delay 2 ms or less. If it fails: Drop the millimetre labels and keep numbered steps set by feel.

**5. Lever, cue and one-handed use** Needs: Printed case and lever, spring scale. Method: Measure lever force. Ask people with weak grip, low vision or hearing loss to set the lever, say its position with eyes closed, and report when the latch is on while they look at the screen. Pass: 1.5 N or less at the tip. Position named correctly 9 of 10 times. Latch noticed 10 of 10 times by lamp or tone. If it fails: Change the lever, move the pod or add a felt cue before any wider trial.

**6. Does the box help** Needs: Patched box, people matching the first access profile, their own pointer and settings. Method: Freeze off, on, then off again, 50 clicks each, order swapped between people. Ten latched drags. Repeat on another day. Ask which they would keep. Pass: Slipped clicks fall by at least half for at least one person whose slips are 10% or more, or completed drags rise by 3 of 10, or a clear preference on both days, and no stuck button. If it fails: Keep the box only as the switch and head adapter, and remove the freeze claim.

**7. Pointer list** Needs: Twenty borrowed pointers, including assistive trackballs, joysticks and wireless receivers. Method: Plug each into the one-Pico build, then the two-Pico build. Pass: At least 18 of 20 work on one build or the other. Publish the full list. If it fails: Make the two-Pico or v6 build the default.

### Repository changes this would need

- `hardware/shared/CORE/README.md`: New. One-page purpose, who it is for, jack jobs, lever, cues, recovery, host table with status labels, and the free settings guide first.
- `hardware/shared/CORE/ (carrier, case, lever, pod)`: New CERN-OHL-S 2.0 files, added only after tests 1 and 2. Keep the CC BY 4.0 notice for anything adapted from HID Remapper boards.
- `firmware/core/`: New. Preset file for stock HID Remapper, list of patches offered upstream, board settings header, and host tests ported from firmware/test/test_event_composer.c. No vendored copy unless upstream declines.
- `hardware/shared/USB-HUB/MANIFEST.md`: Mark as held. State that it cannot host a USB pointer and is not the family box.
- `firmware/hub/`: Freeze. If it is ever revived, shorten the 10 s watchdog (sdkconfig.defaults:44) for held buttons.
- `docs/COMBINATORICS.md`: At 'USB Hub Dongle' (line 738 on), point to CORE. Correct the claim that any second device must be composed in a hub: some systems merge two mice.
- `docs/ACCESSIBILITY-RESEARCH.md`: Line 224: the AMAneo row describes the older USB model. Add the MX with eight jacks, on-screen profiles and Bluetooth, and its GBP 249 price. Add the Steady Clicks trial.
- `docs/BENCH-INPUT-COMPARISON.md`: Add three arms: best free system settings, second mouse as button, and own pointer through CORE with freeze off and on.
- `docs/ACTIVE-LANE-CHECKLIST.md`: Lines 10-14 defer scrolling and hub work until one control works. Owner decision needed to make CORE the first item, since it needs no new pointer.
- `hardware/contracts/prototype-bom.json`: No edit needed for CORE at 18.20. Note that the owner has lifted the ceilings.

### Evidence

- The repository hub's chip cannot take a USB pointer in and be a USB mouse out at once. https://docs.espressif.com/projects/esp-faq/en/latest/software-framework/peripherals/usb.html. 'The ESP32-S3's USB OTG interface can not be used as USB Host and USB Device at the same time.'
- The hub refuses ordinary Bluetooth mice by design. firmware/hub/components/ble_central/ble_central.c:105-108. 'This lets the hub reject generic BLE HID mice'
- The hub's release-on-disconnect rule exists and has tests. firmware/test/test_event_composer.c:101-117. test_disconnect_releases_buttons: buttons and motion must read 0 after disconnect
- Upstream does not clear a held button when the pointer is unplugged (source reading, not run). https://github.com/jfedor2/hid-remapper commit ccc5e06: firmware/src/remapper.cc:2258-2268, descriptor_parser.cc:391-451, remapper.cc:431-433. device_disconnected_callback erases descriptors and the hub port only. input_state and sticky_state are zeroed only in set_mapping_from_config
- Only mappings tied to a hub port stop when that port goes. same commit, firmware/src/remapper.cc:1311-1314 and 1344-1347. Sources are skipped only if orig_source_port is not 0 and that port is inactive. A directly plugged device on a one-port build gets HUB_PORT_NONE (line 2252)
- Upstream has no watchdog on the computer side and halts on a fault. same commit, firmware/src/fault_led.cc fault_blink_forever; search for 'watchdog' in firmware/src. 'cpsid i' then blinks for ever. watchdog_reboot appears only in the B side restart, flash_b_side and main_bt files
- On a two-Pico build the engine's clock comes from the other Pico. same commit, firmware/src/remapper_dual_a.cc:55-57; https://github.com/jfedor2/tinyusb at 0d34d3c, hcd_rp2040.c:456-467. START_OF_FRAME message sets the tick. SOF_EN is set inside the device-attach branch only. The effect on switches is inference
- Boards v4 and v6 have no discharge protection, fuse, lamp or sounder. same commit, custom-boards/v4/manufacturing and v6/manufacturing BOM files, and net lists I extracted from the .kicad_pcb files. v4 has 16 part types and v6 has 18, none of them ESD, fuse, LED or sounder. Jack tip goes straight to an RP2040 pin
- v6 parts cost. calculation from the v4 and v6 BOM files and live LCSC product pages, quantity for five boards. v4 USD 7.15, v6 USD 14.37 per board. Low stock seen: v6 USB socket 45, v4 USB socket 100
- Assembly fees. https://jlcpcb.com/help/article/pcb-assembly-price. Economic: setup 8.18, stencil 1.53, 0.0016 per joint. (8.18+1.53)/5 + about 400 x 0.0016 = 2.58 per board
- Freezing the cursor on click helped the target group. https://api.openalex.org/works/doi:10.1145/1168987.1168993 (abstract, opened). Eleven target users, 'significantly fewer attempts'. Times improved for the five who slipped most. 'Nine participants preferred Steady Clicks'
- A published freeze distance, on a pen tablet with able-bodied younger and older adults. https://www.cs.ubc.ca/labs/edapt/papers/moffatt2010.pdf. 'filtered movement below a threshold of 60 px (12 mm)' and 'chosen to be larger than most of the slips observed'. It also warns that a missed target is harder to correct because the user must first break the threshold
- What the hold distance must beat. calculation: 12 px / (cpi / 25.4). Half of a 24 px target is 0.38, 0.30, 0.19 and 0.08 mm of hand travel at 800, 1000, 1600 and 4000 counts per inch with no system gain
- Model of the freeze rule. scratch calculation, not kept (my own model, not the upstream engine). Clicks kept within 12 px for 0.5 mm slip plus 1.5 mm tremor at 5 Hz: 6% with no freeze, 5% at 1 mm, 29% at 2 mm, 100% at 4 mm. Too small a distance does not help
- Windows holds buttons but the pages opened list no click freeze. https://learn.microsoft.com/en-us/windows/powertoys/mouse-utilities. 'Windows has a built-in ClickLock feature for the left (primary) mouse button'. Mouse Button Lock 200 to 2200 ms. 'doesn't work over on-screen keyboards or over windows of apps running as administrator'
- macOS already offers a two-press drag from a switch. https://support.apple.com/guide/mac-help/unac899/mac. 'A drag-and-drop action requires you to use a switch twice: once to drag, then again to drop.'
- ChromeOS stabilises automatic clicks only. https://support.google.com/accessibility/answer/9441453. 'Stabilize click location: Keep your ring in one place until your cursor moves outside of it', listed under automatic clicks
- Drag across two devices on Android depends on a build flag, which corrects PAR-3 and COM-1. https://android.googlesource.com/platform/frameworks/native/+/refs/heads/main/services/inputflinger/dispatcher/InputState.cpp lines 317-372. The cancel branch sits inside 'if (!input_flags::enable_multi_device_same_window_stream())'
- Linux releases held buttons when a device leaves. https://raw.githubusercontent.com/torvalds/linux/master/drivers/input/input.c, input_disconnect_device. 'Simulate keyup events for all pressed keys so that handlers are not left with "stuck" keys.'
- Linux could freeze a built-in touchpad in software. https://wayland.freedesktop.org/libinput/doc/latest/lua-plugins.html. A plugin may 'modify the event stream seen by this device'. 'Plugins are not loaded by default, it is up to the compositor'
- Closest commercial box. https://www.inclusive.com/products/amaneo-mx. GBP 249.00, GBP 298.80 with VAT. '8 x 3.5 mm jack sockets', '2 x USB-A', profile choice 'without the need for a computer', tremor filter. No click freeze is named on the page; its manual could not be opened
- The upstream Pico W Bluetooth build has restricted terms. https://raw.githubusercontent.com/raspberrypi/pico-sdk/master/src/rp2_common/pico_btstack/LICENSE.RP. 'All use of BTstack by the Customer is limited to Products or Customer Products', with Product meaning named Raspberry Pi boards
- Bluetooth build gained switch pins. hid-remapper commit f4be297, 2026-11-19. 'GPIO inputs/outputs and a pairing button for the Bluetooth build'

### Open questions

- NOT RUN: I tried to compile the unmodified upstream engine on this computer with a small test harness (scratch calculation, not kept) to confirm the stuck button on unplug. The session's automatic permission check blocked that build and run, giving the reason 'Undermining Oversight', and I did not work around it. The unplug, hang and two-Pico clock findings therefore rest on reading source. To close them, allow that build (g++ on t1.cc with the upstream firmware/src files, output in the same scratch folder), or do test 2 on a real Pico.
- Will upstream accept release on unplug, a watchdog, stored calibration and a named freeze feature? No contact was made.
- Do Windows, macOS, ChromeOS, Android and iPadOS release a held button when the box is pulled out or restarts?
- How far do people's clicks really slip, in millimetres of hand travel? I found no figure for mouse users with motor impairments, and could not open the full Steady Clicks paper to read its threshold.
- A freeze starts only when the contact closes. How much slip happens before that, as the finger bears down? A separate switch avoids it, the pointer's own button does not.
- Moffatt and McGrenere warn that a held cursor makes a near miss harder to correct. Test 6 should count misses as well as slips.
- Which pointers fail on the one-Pico build? Upstream says some do and gives no list in the files read.
- Real torque, price and stop arrangement of the rotary switch. The shop page was blocked.
- Does the AMAneo MX hold the cursor during a click? Its product page does not say and its manual could not be opened.
- Do phones and iPads supply enough power for the box plus a pointer?
- What felt cue, such as a small vibration motor, would let a deafblind person use the latch safely?
- Is the default controller library in upstream's nRF52840 Bluetooth build open? Not checked. An open one would give a licence-clean Bluetooth option.

