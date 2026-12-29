<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->
# Dot tracker: draft specification and corrections

Read [the decision document](../DESIGN-RED-TEAM.md) first.

> **This is a draft plus its corrections, not a build file.** Three reviewers checked it after it was
> written. **Where the draft and a correction disagree, the correction wins.** Nothing here has been built,
> powered or used by a person. Prices are public listings and allowances, not quotes.

Working names in this record: CORE is the box, RING is the ring decision and the cuff sled, SLIDE is the tablet
insert, MICRO is the micro stick, LAMP is the dot tracker and PUCK is the refined puck.

## Corrections that override the draft

### LAMP / Output into the box; safety 'FAIL-SAFE OUTPUT'; behaviour 'LOST DOT' and 'UNPLUG, CRASH OR POWER LOSS'

**Fatal, confidence 0.88.** The call contact fails in the dangerous direction. LAMP says an unplug or crash releases button 5 and so opens the contact. CORE's own source reading, which I repeated, shows the box keeps the last button state after an unplug. A crashed Pi program can also leave the USB link alive with no new report, so button 5 stays 'held' and the contact stays closed. A hung box keeps its output pin as it was.

**Use this instead.** Dots-seen signal: the lamp sends an 8-bit counter on a vendor-defined usage, never a mouse button. It changes at least every 100 ms, and only while the dots are seen. The box closes the call contact only while that counter keeps changing. It opens the contact when the counter has not changed for 500 ms, or on unplug, box restart or loss of power. The output drives a transistor with a pull-down and an isolated changeover contact, so an undriven pin means 'open'. This needs new box firmware and the box watchdog. Until both pass test 6, the lamp has no call output and no text may say it calls for help.

*Basis:* hid-remapper ccc5e06: device_disconnected_callback (firmware/src/remapper.cc:2258-2268) and clear_descriptor_data (descriptor_parser.cc:391-451) erase descriptors but never write input_state. input_state is zeroed only in set_mapping_from_config (line 431). fault_led.cc fault_blink_forever runs 'cpsid i' and touches only the LED pin. Read, not run.

### CORE.spec 'Freeze: start and end' as applied to MICRO, LAMP stick mode and any joystick

**Major, confidence 0.88.** The distance rule fails with a stick, which keeps sending motion while it is held off centre. The box would count that as a long movement and turn a click into a drag. MICRO promises a freeze from first contact, which this rule does not give.

**Use this instead.** The box knows two kinds of pointer. POSITION (mouse, trackball, cuff, tablet, dot in SLIDE mode): freeze by distance as written, measured on raw millimetres before any speed gain. SPEED (stick, dot in STICK mode): freeze for the whole press and until the stick has been near centre once after release. A held press never becomes a drag in SPEED mode. Dragging uses the HOLD latch only. The lever's distances are ignored in SPEED mode, and the card says so.

*Basis:* Calculation: 2 mm at the default 40 counts per mm is 80 counts. MICRO's own speeds are 49, 289 and 900 px/s at 1, 2 and 3.3 mm. The freeze would end after 1.6, 0.28 and 0.09 s.

### LAMP.spec 'Output into the box' (button 5 held while dots are seen) and CORE.spec 'Pin plan'

**Major, confidence 0.82.** A mouse button held for hours is unsafe in a design whose first rule is that nothing sticks. If the box is missing or wrongly set, the computer sees the 'forward' button held down. In CORE it would also start a freeze. CORE's plan has no output for the call contact the lamp relies on.

**Use this instead.** LAMP reports 'dots seen' as a separate vendor-defined input, never as a mouse button. Plugged straight into a computer, it does nothing. In the box this input drives only the call output and the lost-dot tone. It never reaches the host and never starts a freeze. CORE reserves GP28 for one isolated output, contact held closed only while 'dots seen' is fresh, and labels it 'extra signal, not a nurse call'.

*Basis:* LAMP: 'button 5 HELD while the dots are seen'. CORE: freeze 'starts on the first closing edge of any click, from a jack or the pointer's own button'; pin plan lists GP28 as spare and no output jack. That some desktops treat a held button as a continuing drag is inference.

### LAMP / Output into the box, 'button 5 HELD while the dots are seen' (host behaviour)

**Major, confidence 0.85.** Button 5 is a real mouse button. With the lamp plugged straight into a computer, or with CORE's lever at PLAIN where 'movement and buttons pass through unchanged', the computer sees a button held for hours. Every lost dot then acts as a button release. In CORE, button 5 closing when dots are found again also counts as 'any click', which starts a freeze and drops a latched drag.

**Use this instead.** The lamp's mouse report carries only movement, wheel and real clicks. Status is sent on a vendor-defined usage that computers ignore. The box never passes status usages to the computer in any lever position, and status changes never start a freeze or drop a latch. Bench check: plugged directly into Windows, macOS and Linux with dots appearing and disappearing 20 times, no button event may be seen.

*Basis:* Microsoft WM_XBUTTONUP page: XBUTTON1 and XBUTTON2 are 'often mapped to an application function, such as forward and backward navigation in a Web browser'. WM_APPCOMMAND page: 'DefWindowProc generates the WM_APPCOMMAND message when it processes the WM_XBUTTONUP'. Xlib manual (x.org libX11.html): after a press the automatic grab ends only 'when the logical state of the pointer has all buttons released', so one held button ties the pointer to one window (last step is inference). CORE behaviour rows 'Lever at PLAIN' and 'Drag by latch'.

### LAMP / STICK mode and 'No click logic in the head'

**Major, confidence 0.8.** STICK turns distance from rest into speed inside the lamp and sends mouse counts. None of MICRO's stop rules can reach it from the box. If the limb settles 1 mm from its old rest, the cursor creeps, and rest is relearned only after a still pause.

**Use this instead.** STICK mode must contain, inside the lamp, the shared stop module: release-to-stop, a distance cap of 3,000 counts without a stop, a bounded drift limit, and zero output for 1 s after dots are found. Use one tested C module for both box and lamp. Until it exists the lamp offers SLIDE and SWITCH only.

*Basis:* LAMP rows 'Mapping' and 'MOVE, STICK mode' against MICRO 'in the box, for every stick'. MICRO's calculation: a dead zone alone lets the cursor travel 288 px in 4.9 s after a 1 mm settle.

### All specs: comparison of parts cost with shop prices

**Moderate, confidence 0.88.** Fitted parts are compared directly with retail prices. No one can buy a box for USD 18. The specs give no figure for assembly, set-up, delivery and support, which decide whether a disabled person gets the thing.

**Use this instead.** Add to every spec: 'Cost to the person: not yet known. Parts are USD x. Assembly, small-order fees, delivery, tax, set-up and support come on top. For scale, one small seller asks GBP 95 plus postage for an assembled adapter from the same open project.' Do not write 'one twentieth of the price' or similar.

*Basis:* https://oneswitch.org.uk/art.php?id=369 (opened): an assembled HID Remapper v7 with cables sells at 'GBP 95 (plus postage)', custom programming extra. It is a controller converter, not the switch-jack box. AMAneo MX is GBP 249 before VAT. The parts cost of v7 is not known here.

### LAMP / Lights: 'within 7.9 mm of the lens axis at 300 mm, or 5.2 mm at 200 mm'

**Moderate, confidence 0.88.** The chosen camera cannot meet this rule. Its lens is 14 mm across, so a 5 mm LED cannot sit closer than 9.5 mm.

**Use this instead.** With the OV9281-110 and 5 mm LEDs against the lens rim, work at 365 to 450 mm, where 5 mm of movement is 4.8 to 3.9 pixels. For 200 to 350 mm use 2 mm surface-mount LEDs at 8 mm (1.5 degrees at 306 mm) or a camera with a smaller lens. Measure the return at the real offset in test 4 before drawing the case. Make the upright 400 mm tall, not 250.

*Basis:* Waveshare OV9281-110 dimension drawing (OV9281-110-Camera-details-size.jpg, opened): 'Φ14 Lens outer diameter'. 7 + 2.5 = 9.5 mm gives 2.72 degrees at 200 mm, 1.81 at 300 and 1.21 at 450. The 1.5 degree rule is met only beyond 363 mm. By LAMP's own extrapolation the return at 200 mm is about 2.6 cd/lux/m2 against 10 at 1.5 degrees.

### LAMP / 'Separate 5 V supply for the Pi' while plugged into the box

**Moderate, confidence 0.7.** Two 5 V sources are joined. The Pi's power socket goes straight to its 5 V rail, and the same board can be powered through its data socket. The extra supply can therefore push current back into the box and the computer, and can keep the box alive after the computer lead is pulled, which defeats 'box unplugged' as a recovery.

**Use this instead.** Use a data lead with the 5 V wire open between the Pi and the box, and label it. Fit a reverse-blocking switch on each box USB socket. Bench check: with the computer lead out and the Pi supply on, the box's 5 V rail must be below 0.5 V. If this fails, power the Pi through the box only, within 500 mA in total.

*Basis:* Raspberry Pi Zero 2 W reduced schematic: J1 pin 1 is wired directly to the 5V net with no diode or fuse. Raspberry Pi OTG white paper RP-009276: 'With just one USB connection providing both power and serial communication'. The data socket's own circuit is not in the reduced schematic, so back-feed is inference and must be measured.

### Box prices in SLIDE, MICRO, LAMP, PUCK and RING

**Minor, confidence 0.97.** The heads add the old box prices (14.17, 15.77 or 'about 14 to 16'). The CORE spec now costs USD 18.20.

**Use this instead.** With the USD 18.20 box: cuff with own mouse 24.11; cuff with new mouse 37.10; cuff with tablet 62.09; micro stick on hand plate 34.97, or 60.96 on the arm; lamp 125.18. Take off 2.69 from the micro totals if one of the box's two switches serves as its stop switch.

*Basis:* Parts re-added: CORE 18.20, SLIDE 43.89, MICRO 16.77, LAMP 106.98, PUCK 39.24, sled 18.90 or 5.91 with a mouse already owned.

### SLIDE, MICRO and LAMP / system totals

**Minor, confidence 0.97.** Totals use old box prices, and MICRO counts a switch twice.

**Use this instead.** With the 18.20 box: SLIDE 62.09 (not 59.66). MICRO 34.97, or 32.28 without its own switch (not 30.94). LAMP 125.18. The fixes in this review may add a few dollars to the box (speaker and driver, isolated contact, protected sockets). They are not priced here.

*Basis:* All four parts lists add up: CORE 18.20, SLIDE 43.89, MICRO 16.77, LAMP 106.98. SLIDE adds 15.77 and MICRO 14.17 for the box. CORE now includes two switches; MICRO includes a third at 2.69.

## Draft: No-force head: a camera that follows a reflective dot on any body part, used only after free tracking has failed

A small camera with dim infrared lights watches a reflective sticker on a finger, thumb, toe or cheek. When the sticker moves, the pointer moves, so nothing has to be pushed, held or worn except the sticker. It is for people who can see a screen and visibly move one part of the body, but cannot slide a finger or push a light stick, and for whom the free head and eye pointing in phones and computers did not work. A helper has to place the stickers and set up the camera. It can stop working if the sticker is covered or moves out of view, so it must never be the only way to call for help.

**Drafted verdict: test with borrowed parts first.** The physics closes, the parts exist, and nothing in the family serves people who can move but cannot push. Three facts stop a build now. (1) Head, face and eye pointing are now built into Macs, iPhones, iPads and Chromebooks, so few people are left, and nobody has counted them. (2) No source I opened documents anyone steering a two-way pointer with a finger or toe dot. The Camera Mouse paper names thumb and toe but gives no count, and the one ALS thumb user found worked a one-bit switch. (3) The cheap four-point camera is out of stock at its maker. A phone video and free webcam software answer the main question before any purchase. If the head is needed, adopt PhilNav (MIT) on an OV9281 camera with a Raspberry Pi, a pair already used for reflective-marker tracking. Do not draw a new camera board.

**First user.** Access profile, not a diagnosis. All of these must be true: (a) sees and follows a cursor; (b) one finger, thumb or toe moves visibly in TWO independent directions by about 5 mm or more, repeatedly; (c) cannot slide a fingertip on a touchpad or push a light stick; (d) has tried built-in head pointing and eye tracking, and they failed because of droopy lids, dry eyes, fatigue, constant recalibration, a dark room, or a face turned away from the camera; (e) has a helper once a day and a separate way to call. Nearest documented person: a man with ALS whose eye-tracking trials 'were unsuccessful' and who used 'a proximity switch activated with small thumb movements' (PMC7715037). Today they can buy HeadMouse Nano at USD 1,285.99 (one dot, sold for head use), Quha Zono 2 at GBP 990 (23 g, worn on 'any body part'), or a one-bit switch. The lamp adds nothing electronic on the body, close-range optics sized for millimetres, and correction for bed and breathing movement.

**Not for.** People who can use built-in head, face or eye pointing: use that, it is free. People who can slide a finger or push a few grams: touchpad, or the micro stick head (COM-5). People with only ONE direction of movement: use the lamp or a proximity sensor as a switch with the host's own switch scanning. People whose eye tracking failed because of double vision, nystagmus or poor acuity: they may not be able to follow a cursor either. Hands under covers or curled shut: a body-worn motion sensor is the better rival. Dystonia, chorea or strong tremor in the only usable part. Anyone alone with no second way to call for help. People who move from place to place.

**Cheapest useful version.** USD 0: a phone video plus a borrowed laptop webcam with eViacam, face location unticked, aimed at the hand. It loses darkness, locked-down hosts, bed-motion correction and speed (about 55 ms). About USD 41: four-point camera on a Pico with four LEDs, limb board, upright and a printed ball joint in place of the bought arm (USD 69 with the arm). It keeps the main benefit and adds the strongest privacy, but gives only 29 counts for 5 mm at 300 mm, so STICK or re-centred SLIDE only, and the camera cannot currently be bought from its maker. All figures exclude the shared box at about USD 14 to 16. The USD 107 build buys supply, range and light margin, not extra features.

### Specification

| Item | Value | Basis |
|---|---|---|
| WHO IS LEFT: what free tools already cover | Mac head pointer uses the built-in or a connected camera. iPhone and iPad have Head Tracking and Eye Tracking. Chromebooks have Face control. Windows, Linux and Android have free eViacam or Project Gameface. Windows eye control needs a listed Tobii or EyeTech device. All of these follow a face, head or eyes, and Apple and Google both require adequate light. Left over: no usable head or face AND eyes that fail, or a dark room, or a face not facing the device, or a host that blocks software and has no built-in option. | https://support.apple.com/guide/mac-help/use-head-pointer-mchlb2d4782b/mac ; https://www.apple.com/accessibility/features/?mobility ; https://support.google.com/chromebook/answer/15824371 ; https://support.microsoft.com/en-us/accessibility/windows/eye-control/get-started-with-eye-control-in-windows ; https://eviacam.crea-si.com/ ; group size not found in any source |
| Pair A, first trial only: four-point infrared camera (DFRobot SEN0158) + RP2040 | PROVEN PAIR: OpenFIRE firmware names exactly this camera and the Pico, and states 209 position updates a second. The chip finds 4 points itself. NOT A PRODUCT BASE: the maker's own page is marked OutOfStock with 'A new version ... is currently in development', and two Australian shops list it as retired or no longer available. OpenFIRE is LGPL, so run it unmodified or write a small MIT driver from the public register notes. | https://raw.githubusercontent.com/TeamOpenFIRE/OpenFIRE-Firmware/OpenFIRE-dev/README.md ; .../OpenFIREmain/README.md line 44 ; https://www.dfrobot.com/product-1088.html ; https://core-electronics.com.au/positioning-ir-camera.html.md ; https://littlebirdelectronics.com.au/products/ir-positioning-camera-for-arduino.md |
| Pair B, durable trial head: OV9281 mono global-shutter camera + Raspberry Pi Zero 2 W | PROVEN PAIR: Waveshare lists its OV9281-110 for 'Zero / Zero 2 W'. The Pi kernel tree ships the driver (ov9282.c) and an ov9281 overlay. AsterTrack uses an OV9281 with a Pi Zero to follow retroreflective tape at 0.9 megapixel and 120 frames/s. Second camera makers: Inno-maker and Arducam. PhilNav (MIT) supplies a working dot-to-mouse program for the Pi. FLAW: one board maker and closed boot code, which conflicts with the no-proprietary rule, so use it for trials and not for release. | https://www.waveshare.com/ov9281-110-camera.htm ; https://raw.githubusercontent.com/raspberrypi/linux/rpi-6.6.y/drivers/media/i2c/ov9282.c ; https://www.hackster.io/news/pis-with-eyes-for-affordable-optical-tracking-8d55e8eff1d9 ; https://www.inno-maker.com/product/cam-mipiov9281/ ; https://raw.githubusercontent.com/stedwick/PhilNav-Python-RaspberryPi/main/LICENSE |
| Pair C, release candidate: ESP32-P4 + SC035HGS or OV9281 | Espressif lists ESP32-P4 with SC035HGS(MIPI) at 640x480 and 100 fps, and its component ships an OV9281 driver at 640x400 and 100 fps. No operating system or memory card, and the chip needs a companion chip for wireless. NOT YET A PROVEN BOARD PAIR: the USD 14.99 Waveshare P4 board lists only the OV5647 camera, and I found no public OV9281-on-P4 report. One bring-up test decides it. | https://docs.espressif.com/projects/esp-techpedia/en/latest/esp-friends/solution-introduction/camera/dvp-mipi-csi-camera-solution.html ; esp_cam_sensor OV9281 driver source lines 113-139 ; https://www.waveshare.com/esp32-p4-eth.htm |
| Rejected pair: ESP32-S3 + SC031GS (the original concept) | Espressif lists it at 240x240 and 125 fps, but the chosen board does not list the camera, the only priced module was one auction page, and the open driver fixes the window at the frame centre. Drop. | esp32-camera sensors/sc031gs.c: 'offset_x = (640-w) /2 + 4' ; OPN-2 physics ruling |
| View and scale | Four-point camera: 178 x 122 mm at 300 mm, 0.174 mm per count, so 5 mm = 29 counts. At 200 mm: 118 x 81 mm and 43 counts. OV9281 with 2.1 mm lens, 640x400: 0.86 mm per pixel at 300 mm, so 5 mm = 5.8 pixels, about 116 steps if noise is 0.05 pixel (assumed). | calculation: 2*D*tan(FOV/2) with 33x23 deg (DFRobot page); 6 um effective pixel * D / 2.1 mm |
| Lights: distance from the lens is the critical dimension | Glass-bead tape returns light in a narrow cone. Catalogue minimum is 330 at 0.2 deg, 25 at 1.0 deg and 10 at 1.5 deg. Lights must sit within 7.9 mm of the lens axis at 300 mm, or 5.2 mm at 200 mm, to stay inside the 1.5 deg table edge. The M18 four-point camera forces about 10.5 mm: 2.0 deg at 300 mm (about 20 times white paper) and 6 deg at 100 mm (about 2 times, which fails). So the concept's '172 steps per 10 mm at 100 mm' cannot be used with reflective dots. Work at 200 to 450 mm. | https://www.orafol.com/products/europe/en/technical-data-sheet/oralite-gp-010-4600-technical-data-sheet-europe-en.pdf Table 1 ; calculation: atan(offset/D). Values past 1.5 deg are extrapolated. The table is for visible light, so use at 850 nm is inference |
| Dots | Moving dot A: 8 mm for the four-point camera, 5 mm for the OV9281, beaded tape, wrapped over the nail edge because return falls to about 0.4 of head-on at 40 deg. Reference: ONE strip with TWO 3 to 5 mm dots 20 mm apart on the back of the hand or foot, not a single dot. Optional action dot C. Total four, the limit of the cheap camera. Test dots printed on a glove tip or toe sock for fragile skin. | ORALITE table (4 against 10 at 1.5 deg); choice |
| Why two reference dots | One dot cancels sliding but not rolling. With 30 mm between moving and still dots, a 5 deg roll leaves 2.6 mm of false movement, half of a 5 mm range. Two dots measure the roll. Raw noise on the cheap camera then rises to 0.43 mm (1 count rms assumed), so average only the reference path over about 50 frames (0.18 mm). The pointer path gets no added delay. | calculation: r*theta; Monte Carlo scratch calculation, not kept |
| Mapping: chosen by measured range, set with a three-way switch | SLIDE, about 15 mm of travel or more: relative motion, re-centred with the box's freeze key. STICK, about 5 to 15 mm: distance from rest sets speed, with a dead zone. SWITCH, one direction only: a button press. Do NOT map a 5 mm range onto the whole screen: a 60 px target would need 0.11 mm control, about equal to a healthy finger's mean tremor of 0.097 mm. Relative motion at 5 mm needs about 4 re-centred strokes to cross the screen. | calculation: 0.7*5/32 mm; tremor figure Duval and Jones, snippet only. That STICK suits this group is unproven: cited work says free-moving devices suit position control (https://arxiv.org/pdf/0804.0556) |
| Latency into the computer, through the box | Four-point at 209 Hz: mean 12.0, max 15.8 ms. The same camera at the 100 Hz quoted elsewhere: max 28.8 ms, a fail. OV9281 on Pi at 200 fps: mean 10.3, max 15.0; at 120 fps max 18.2; at 75 fps (PhilNav default) max 23.1, a fail. P4 with OV9281 at 100 fps: max 18.9. Ordinary 30 fps webcam: mean about 55 ms. Rule: at least 120 fps on the Pi and at least 200 Hz on the four-point camera. Screen delay is extra. | calculation: lat.py. Inputs: exposure 0.3 ms, 9.1 us per line from the ov9282.c constants, 1-3 ms processing (assumed), one-frame pipeline in the four-point chip (assumed), box 0.5-1.5 ms |
| Infrared exposure | Four 850 nm LEDs of 105 mW/sr (170 maximum) at 100 mA, all on all the time: 10.5 W/m2 at 200 mm (17 worst case), against the exempt-group cornea and lens limit of 100 W/m2. The limit is reached at 65 mm (82 mm worst case). Retinal: under 9% of the 6000/alpha limit for an apparent source of 1.5 mm or more. Eight LEDs worst case at 100 mm would be 136 W/m2, over the limit, so cap at four. Strobing at 0.3 ms and 120 fps cuts the average to 3.6%. | https://www.vishay.com/docs/84636/tshg6400.pdf ; https://www.vishay.com/docs/81935/eyesafe.pdf ('Ee = 100 W/m2 ... Ie = 4 W/sr') ; Lumileds AB191-4 Tables 3 and 5 (R = 0.501 at 850 nm; exempt 6000/alpha) ; calculation: n*I/D^2. Not a certification |
| Daylight | With an 850 nm filter and four LEDs, a dot at the 1.5 deg return gives about 6 to 7 times the signal of white cloth in full sun. Without the filter, sun swamps the dot. The filter is required, and sun on the dot is a test case, not a claim. | calculation: calc.py, sensor efficiency 0.15 and 0.9 W/m2/nm sunlight assumed |
| Mount | Clamp to a hand or foot board, with an upright of about 250 mm, that the limb rests on, so limb and lamp move together when the person is turned or the bed is raised. The previously chosen arm is only 22.1 cm long, so alone it cannot hold the lens 300 mm away. Second tether so the head cannot fall on a face or breathing tube. | https://neewer.com/products/neewer-articulating-arm-and-clamp-kit-66600577 ('22.1x 11.71x 4.19cm', 2 kg load); choice |
| Output into the box | A plain USB mouse: 16-bit relative X and Y, button 4 = action dot C, button 5 HELD while the dots are seen. The box maps clicks, latch, scroll and freeze as for any pointer. HID Remapper has GPIO outputs its manual says can drive relays, so losing button 5 can drive a tone and a call contact with no new box firmware. No click logic in the head. | https://www.remapper.org/manual/ 'GPIO outputs' ; https://raw.githubusercontent.com/jfedor2/hid-remapper/master/custom-boards/README.md ; mapping untested |
| Software scope | Pi route: replace PhilNav's network output with the kernel's USB HID gadget, add OV9281 mode and strobe settings, reference-strip arithmetic, three mappings and the dot-state logic. Offer it upstream. Four-point route: one I2C driver and the shared logic on a Pico. Shared logic in plain C with host tests, so the P4 route reuses it. | PhilNav README: 'uses the network', 'No clicking', MIT ; https://kernel.org/doc/html/v5.4/usb/gadget_hid.html (search result, not opened) |

### Behaviour

- START: power from USB. The lamp looks for one strip (two dots at 20 mm) and one moving dot. One soft tone when all are seen. The pointer stays still until then.
- MOVE, SLIDE mode: dot A minus the strip moves the pointer relatively, with a 0.1 to 0.5 mm dead band set per person.
- MOVE, STICK mode: leaning away from the rest point sets speed. The rest point is re-learned only after a still pause, never during motion.
- STOP: stop moving (SLIDE) or return to rest (STICK).
- RE-CENTRE: press the box's freeze, move the part back, press again.
- CLICK: a switch at any other site through the box, or action dot C, or the host's dwell. Freeze on click comes from the box.
- RIGHT CLICK, DRAG, SCROLL: the box's functions, unchanged. The latch is always lit and heard at the box.
- SWITCH mode: a one-direction movement past a set line, held for a set time, sends a button for the host's own scanning.
- REST: dot A hidden while the strip is still seen. The lamp reads this as choice: pointer frozen, no alarm.
- LOST DOT: strip AND dot gone. Pointer freezes, button 5 is released, a rising tone sounds at the box, and after a delay set by the person the call contact opens.
- STRIP LOST, DOT SEEN: keep pointing without correction and give a different short cue.
- TOO MANY DOTS (rail, buckle, glasses): freeze and cue. A helper covers the shiny object or runs set-up again.
- FOUND AGAIN: anywhere in view, any orientation, with nobody's help. The pointer resumes from where it was, with no jump.
- SLEEP: a helper's key press silences the tone. It re-arms by itself the next time the dots are seen.
- UNPLUG, CRASH OR POWER LOSS: button 5 is released, so the call contact opens the same way. Any held drag is dropped by the box.
- RECOVER: replug. It finds the dots with no pairing or calibration screen.

### Parts

| Part | USD | Basis | Second source |
|---|---:|---|---|
| Raspberry Pi Zero 2 W | 19.05 | https://www.adafruit.com/api/products/5291 (stock 0 when read); GBP 14.40 at https://thepihut.com/products/raspberry-pi-zero-2.json | One maker, many shops. Replace with ESP32-P4 board, USD 14.99, https://www.waveshare.com/esp32-p4-eth.htm, after bring-up |
| OV9281 mono global-shutter camera, 2.1 mm lens | 25.99 | https://www.waveshare.com/ov9281-110-camera.htm | Inno-maker CAM-MIPIOV9281; Arducam (page refused) |
| Camera cable for Zero boards | 3.95 | https://www.adafruit.com/api/products/5211 (stock 0 when read) | Generic 22 to 15 way cable |
| Memory card | 6.00 | allowance. Not needed with P4 | Any maker |
| 850 nm band-pass filter | 3.00 | allowance | Several optical sellers, not checked |
| Four 850 nm LEDs, 5 mm (TSHG6400 class) | 2.00 | allowance; data sheet https://www.vishay.com/docs/84636/tshg6400.pdf | Any 850 nm 5 mm LED with similar angle and intensity; redo the exposure sum |
| LED switch, resistors, SLIDE/STICK/SWITCH selector | 0.50 | allowance | Commodity |
| Printed head with sliding shutter and tether eye | 3.00 | allowance | Print anywhere |
| Articulating arm and clamp | 28.99 | https://neewer.com/products/neewer-articulating-arm-and-clamp-kit-66600577 | Any quarter-inch-thread arm |
| Limb board with 250 mm upright | 6.00 | allowance | Plywood or foam board and tube |
| USB cable | 1.50 | allowance | Commodity |
| Dots and reference strip, beaded reflective tape | 1.00 | allowance; ORALITE GP 010 or 3M 8910 class | Orafol, 3M |
| Separate 5 V supply for the Pi | 6.00 | allowance. Pi plus LEDs may exceed the box's USB port (inference). Not needed with P4 or Pico | Commodity |
| **Total** | **106.98** | | |

### Safety

- NEVER THE ONLY CALL. The person must keep a separate, independent way to summon help that does not use the camera, the box or the computer. If the dotted part is their only movement, fit a contact or proximity switch to that same part for calling first. The lost-dot contact is an extra signal, not a nurse call or a medical alarm.
- FAIL-SAFE OUTPUT: the call contact is held closed only while 'dots seen' is active. Lost dots, an unplugged lead, a crash or a power cut all open it. Test each case, not only the lost dot.
- INFRARED: no more than four LEDs, fixed by resistors and not by software. At 200 mm the worst case is 17% of the exempt cornea and lens limit. Keep the head at least 200 mm from skin and eyes and point it at a hand or foot. For anyone who cannot blink fully, do not aim it at the face without a clinician's agreement and a measured value. Have the finished head measured.
- OTHER INFRARED DEVICES: the lamp may disturb an eye tracker or depth camera in the same room (inference). Check before leaving both on.
- FALLING PARTS: second tether, no mounting above the face, cable routed away from breathing tubes. Pull-test the clamp before use.
- SKIN: glue on fragile skin can tear it. Prefer the nail, a splint, a glove tip or a sock. Remove at any redness.
- PRIVACY, four-point camera: the chip returns only positions, and a published source says raw pixels are not available to the host. This is the strongest promise because it cannot be undone by software.
- PRIVACY, Pi: it is a computer with a camera and radio in a bedroom. Radio off, no network set up, read-only card, no image saving in the build, physical shutter, and it must show up to the host as a mouse and never as a camera. The P4 route removes the card and the radio.
- ALARM FATIGUE: resting must not sound the tone. The reference strip exists partly to prevent this.

### Tests, cheapest first

**1. Movement film** Needs: A phone, a ruler and a helper. No custom hardware Method: Film the best finger, thumb or toe beside the ruler for 20 slow repeats in each direction, then at the end of a normal day. Read off range, whether two directions are independent, shake at rest, and how often a cover or turn hides the part. Pass: Two independent directions of at least 5 mm, repeatable on 16 of 20 tries, part visible for 45 of 60 minutes If it fails: One direction: go to SWITCH use or a proximity switch. None, or hidden: the lamp is the wrong tool

**2. Free tools first** Needs: The person's own device, a borrowed laptop with a webcam. No custom hardware Method: Try built-in head and eye pointing where the person actually uses the screen, in daylight and in the dark, sitting and lying. Then aim eViacam's tracking box at the hand with face location off. Use the repository's comparison tasks with the person's own switch. Pass: The lamp proceeds only if all of these fail or tire the person, for a written reason If it fails: If any works, that person's answer is free. Record it, publish it, stop here for them

**3. Borrowed dot tracker** Needs: Loan HeadMouse Nano, or a used Wii Remote with an LED ring and opentrack's Wiimote tracker or the Linux driver Method: Tape on the moving part at 300 mm. 20 targets of 60 px with the person's own switch. Compare relative motion with speed control. Same part on a micro stick and, if obtainable, a body-worn motion sensor. Pass: 16 of 20 targets, effort rated no higher than the present method, dot lost no more than once per 20 targets, and better than test 2 If it fails: No case for the head. If the micro stick or worn sensor wins, build that instead

**4. Bench optics** Needs: Pair A or B on a ruler stage Method: Dot at 200, 300 and 450 mm, tilted 0, 40 and 60 deg, on white cloth, beside a steel rail, in the dark and in sun. Step 1 mm. Rock the limb board 5 and 10 deg with a dummy hand. Pass: 1 mm step reads at least 5 times the resting spread, no false dot in 10 minutes, less than 0.5 mm false movement at 5 deg of roll If it fails: Move lights closer, enlarge the dot, or drop that distance from the claim

**5. Latency through the box** Needs: An LED blinked by a second Pico in place of the dot, USB capture Method: 1,000 steps, with every filter off, at the frame rate that will ship Pass: 95% under 20 ms and mean under 16 ms at the computer's USB port If it fails: Raise the frame rate. If the four-point camera runs at 100 Hz and not 209, drop it

**6. Nobody in the room** Needs: Full set-up with a dummy hand, then the person with the helper out of sight but in reach Method: 20 events each: blanket over, hand rolled, lamp knocked, lead pulled, computer asleep, program crashed, deliberate rest Pass: Call contact opens in all fault cases, never in deliberate rest, pointer returns unaided whenever dots come back into view, and no button is left down If it fails: Not to be left with anyone alone. No release

**7. Infrared and P4 bring-up** Needs: A calibrated meter at 200 mm and a P4 board with the OV9281 module Method: Measure all LEDs on continuously. Run the open P4 driver at 100 frames/s for a day. Pass: Under 20 W/m2 at 200 mm. No dropped tracking on P4 If it fails: Reduce current. If P4 fails, try the SC035HGS pair Espressif lists before any release

### Repository changes this would need

- `docs/ACCESSIBILITY-RESEARCH.md`: Section 5 table (cost row, line 492) and section 6 (line 528): add free built-in head and eye pointing with links, add 'visible movement but no force' as its own row with the test 1 questions, and stop sending all advanced ALS straight to eye tracking or a brain interface.
- `docs/scoping/NO-FORCE-HEAD.md`: New scoping page: who is left, the three pairs with driver evidence, light-offset rule, exposure sum, lost-dot states, output contract, tests 1 to 7.
- `docs/ACTIVE-LANE-CHECKLIST.md`: Line 15 defers cameras. Keep that for hardware. Add one exception: tests 1 to 3 with borrowed parts. Reopen only on a pass at test 3. Needs the owner's decision.
- `docs/BENCH-INPUT-COMPARISON.md`: Add rival arms: built-in head or eye pointing, webcam on the hand, borrowed dot tracker, micro stick.
- `companion/web/comparison/index.html`: Add a printable movement-film sheet with ruler and the SLIDE, STICK or SWITCH decision table.
- `docs/IP-STRATEGY.md`: Record US4823170A (reflector on any body part, listed as expired) and the discontinued SmartNav as prior art. Do not cite US7064742B2 for this form.
- `firmware/heads/lamp/`: Only after test 3 passes: shared C logic for the reference strip, mappings and dot states with host tests. Offer the USB output and strip logic to PhilNav under MIT.

### Evidence

- A person with ALS failed eye tracking and used tiny thumb movement, but as a switch. https://www.ebi.ac.uk/europepmc/webservices/rest/PMC7715037/fullTextXML. 'Participant 2 had trialed eye tracking with an experienced SLP, but the trials were unsuccessful, and he instead accessed his SGD using a proximity switch activated with small thumb movements'
- Access failures in ALS are often visual, which also harms any cursor. same paper, citing McCane 2014 (a brain-interface spelling study). 'of 25 participants with ALS, the eight who performed with <70% accuracy ... all presented with visual impairments'
- Camera Mouse gives no count of finger or toe users. https://www.cs.bu.edu/fac/betke/cs591/papers/gips-betke-dimattia.pdf Table 1. 'slight movements of the head or thumb or toe'; nine of twelve continuing, six spelling; the table has no body-part column; three 'did not have sufficient muscle control'
- Mac already tracks the head with any camera. https://support.apple.com/guide/mac-help/use-head-pointer-mchlb2d4782b/mac. 'as detected by the camera that's built into or connected to your Mac'; may fail if 'the lighting is too bright or dark'
- iPhone and iPad have both Head Tracking and Eye Tracking. https://www.apple.com/accessibility/features/?mobility. 'Head Tracking uses the camera on your device to follow the movement of your head to control a pointer on your screen'
- Chromebook Face control needs light. https://support.google.com/chromebook/answer/15824371. 'make sure your workspace has adequate lighting'
- The cheap camera is not in stock at its maker. https://www.dfrobot.com/product-1088.html. Page data 'https://schema.org/OutOfStock', price 23.55; 'A new version of Gravity: IR Positioning Camera is currently in development'
- Four-point camera and Pico are a working open pair at 209 Hz. https://raw.githubusercontent.com/TeamOpenFIRE/OpenFIRE-Firmware/OpenFIRE-dev/OpenFIREmain/README.md line 44. 'the mouse position updates at 209Hz, or roughly every ~4.8ms'. Conflicts with 100 Hz at https://medesign.seas.upenn.edu/index.php/Guides/MAEVARM-mWii
- OV9281 with a Pi Zero already tracks reflective tape. https://www.hackster.io/news/pis-with-eyes-for-affordable-optical-tracking-8d55e8eff1d9. 'using an OV9281 image sensor and a Raspberry Pi Zero'; '0.9 megapixel images at a rate of 120 frames per second'; 'retroreflective tape or infrared LEDs'
- PhilNav can be reused under the project's licence. https://raw.githubusercontent.com/stedwick/PhilNav-Python-RaspberryPi/main/LICENSE and README.md. 'MIT License'; 'Not Plug-and-Play Over USB, uses the network'; '75 FPS'
- Tape return collapses with angle. https://www.orafol.com/products/europe/en/technical-data-sheet/oralite-gp-010-4600-technical-data-sheet-europe-en.pdf Table 1. At 5 deg entrance: 330 (0.2 deg), 250 (0.33), 25 (1.0), 10 (1.5). At 40 deg entrance: 65, 60, 10, 4 cd/lux/m2
- Cornea and lens limit governs infrared LEDs. https://www.vishay.com/docs/81935/eyesafe.pdf page 6. 'the irradiance to Ee = 100 W/m2 which is expressed as intensity a value of Ie = 4 W/sr ... 0.2 m distance'
- The box can drive a call relay from a head's button. https://www.remapper.org/manual/. GPIO outputs: 'you could wire them to relays to control some external hardware'
- Best paid alternatives. https://www.schoolhealth.com/headmouse-nano (opened by the attack-stage judges) ; https://www.inclusive.com/products/quha-zono-mouse-2 ; https://www.zyteq.com.au/uploads/PDF/Access/Zono_Comparison_Nov2024.pdf. USD 1,285.99; GBP 990.00; 'Any body part', 23 g
- Dots on any body part are old art. https://patents.google.com/patent/US4823170A/en. 'said focusing reflector means may be placed on any part of the user's body'; priority 1985-02-22; 'Expired - Fee Related'

### Open questions

- How many people are left after built-in head and eye pointing? No source counts them. An occupational therapist or assistive technology loan library could screen for the profile in who_first.
- Can anyone in this group steer in two directions with 5 to 15 mm of finger or toe movement, and is speed control or re-centred sliding easier? Undocumented in what I found.
- Would a wired motion sensor on the same finger or toe do better? It needs no line of sight and works under covers, but puts electronics on the body and drifts.
- Does the four-point camera really run at 209 Hz, and what will DFRobot's replacement be?
- Does an off-the-shelf OV9281 module run on a commodity ESP32-P4 board? This decides whether the release version can avoid the Pi's closed boot code.
- Will the owner accept the Pi for trials only, and lift the camera deferral in docs/ACTIVE-LANE-CHECKLIST.md:15 for borrowed-part tests?
- How often does a dot vanish during a normal night with turning and blankets? If more than a carer can tolerate, limit the claim to daytime use with someone nearby.
- Tape return at 850 nm and beyond 1.5 deg, sensor efficiency and real position noise are assumed here and need the bench test.

