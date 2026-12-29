<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->
# Micro stick: draft specification and corrections

Read [the decision document](../DESIGN-RED-TEAM.md) first.

> **This is a draft plus its corrections, not a build file.** Three reviewers checked it after it was
> written. **Where the draft and a correction disagree, the correction wins.** Nothing here has been built,
> powered or used by a person. Prices are public listings and allowances, not quotes.

Working names in this record: CORE is the box, RING is the ring decision and the cuff sled, SLIDE is the tablet
insert, MICRO is the micro stick, LAMP is the dot tracker and PUCK is the refined puck.

## Corrections that override the draft

### CORE.spec 'Analogue input' and MICRO.spec 'Plug'

**Major, confidence 0.93.** The two specs do not work together. CORE feeds the head through 100 ohm. MICRO needs 22 ohm. With 100 ohm the sensors run below their minimum voltage.

**Use this instead.** Both specs: one 4-contact 3.5 mm jack. Tip X, first ring Y, second ring ground, sleeve 3.3 V through 22 ohm. The head may draw up to 8 mA and then sees at least 3.12 V. A wrong plug or a plug sliding in can draw about 150 mA for a moment, so add a current-limited switch or resettable fuse ahead of the resistor and prove the box does not restart in 50 hot plugs. Put 100 kohm pull-downs on X and Y. A signal outside 0.7 to 2.6 V means no head: send no motion, drop the latch and give a cue.

*Basis:* DRV5055 data sheet (https://www.ti.com/lit/ds/symlink/drv5055.pdf): supply 3 V to 3.63 V, current 2 mA typical and 4 mA maximum at 3.3 V. Two sensors draw 8 mA maximum. 3.3 - 0.008 x 100 = 2.50 V. Typical: 3.3 - 0.004 x 100 = 2.90 V. With 22 ohm: 3.12 V.

### CORE.spec 'Freeze: start and end' as applied to MICRO, LAMP stick mode and any joystick

**Major, confidence 0.88.** The distance rule fails with a stick, which keeps sending motion while it is held off centre. The box would count that as a long movement and turn a click into a drag. MICRO promises a freeze from first contact, which this rule does not give.

**Use this instead.** The box knows two kinds of pointer. POSITION (mouse, trackball, cuff, tablet, dot in SLIDE mode): freeze by distance as written, measured on raw millimetres before any speed gain. SPEED (stick, dot in STICK mode): freeze for the whole press and until the stick has been near centre once after release. A held press never becomes a drag in SPEED mode. Dragging uses the HOLD latch only. The lever's distances are ignored in SPEED mode, and the card says so.

*Basis:* Calculation: 2 mm at the default 40 counts per mm is 80 counts. MICRO's own speeds are 49, 289 and 900 px/s at 1, 2 and 3.3 mm. The freeze would end after 1.6, 0.28 and 0.09 s.

### CORE / Analogue input ('supply through 100 ohm') and MICRO / Plug ('through 22 ohm')

**Major, confidence 0.94.** The two specs disagree, and with CORE's value the stick does not have a valid supply. CORE also omits the pull-downs that MICRO relies on to detect an unplugged head, so an empty analogue jack would float.

**Use this instead.** Analogue socket, one definition for box and heads: tip X, ring 1 Y, ring 2 ground, sleeve 3.3 V. Supply through 22 ohm rated 1 W. Head draws 8 mA at most and must work at 3.1 V. 100 kohm from each signal to ground on the socket side. Signal valid only between 0.7 and 2.6 V, otherwise neutral and a cue. A mono switch plug left in this socket draws 150 mA and must not damage, reset or move anything: test for 10 minutes.

*Basis:* DRV5055 data sheet SBAS640C: VCC 3 V minimum, ICC at 3.3 V 2 mA typical and 4 mA maximum, two chips fitted. Through 100 ohm: 3.3 - 0.4 = 2.90 V typical and 3.3 - 0.8 = 2.50 V worst. Through 22 ohm: 3.21 and 3.12 V. Short with 22 ohm: 150 mA and 0.50 W, which lasts as long as a mono switch plug is left in the wrong socket. The Pico data sheet asks for less than 300 mA from 3V3.

### MICRO / 'What the plug works with: By design: the box and HID Remapper v8'

**Major, confidence 0.94.** The published v8 board cannot power this head. MICRO rejects the Xbox jack for its 1 kohm supply, and v8 has the same 1 kohm in the supply leg and another in the ground leg.

**Use this instead.** Works with this project's box only. Not with the published HID Remapper v8 board, which has 1 kohm in both supply legs, nor with Xbox or PlayStation access jacks. Its v8 firmware can be used on a Pico wired as in this spec. Potentiometer sticks may work on v8; this Hall head does not. Remove v8 from the compatibility claim.

*Basis:* Net list extracted from hid-remapper custom-boards/v8/kicad/Remapper.kicad_pcb: R2 1k from +3V3 to jack sleeve, R1 1k from GND to ring 2, R3 and R4 100k pull-downs. Two DRV5055 at 2 mA each would need 4 mA x 2 kohm = 8 V of drop. The v8 README also says it 'doesn't have USB inputs'.

### CORE / Freeze start and end, and MICRO / Click: 'The cursor freezes from first contact'

**Major, confidence 0.88.** CORE's freeze ends when summed movement passes a distance. A stick sends speed, so the sum grows for as long as the button is held. The freeze breaks by itself and becomes an accidental drag. Jack 2 has the same fault: a right click turns into scroll.

**Use this instead.** Two freeze rules, chosen by head type. Position heads (mouse, trackball, tablet, sled): hold until D mm is passed. Speed heads (stick, lamp in STICK mode): motion is zero for the whole press and the settle period, however long, and never turns into a drag. Dragging with a speed head is by the HOLD latch only. For a speed head, jack 2 scrolls only if the stick passes 1 mm of cap travel after returning to its dead zone.

*Basis:* Calculation at CORE's default 40 counts/mm and MICRO's own speeds: a 2 mm hold breaks after 1.63 s at 49 counts/s, 0.28 s at 289 and 0.09 s at 900. Even 8 mm breaks in 0.36 s at full deflection.

### MICRO / Sensing: Hall elements 5.3 and 8.7 mm below the magnet centre

**Major, confidence 0.85.** The near sensor does not fit. The model allowed 0.75 mm from copper to sensing element, which is a TO-92 lying flat, but a flat chip reads vertical field. To read sideways field the chip must stand on edge, and then its body overlaps the copper disc.

**Use this instead.** Stand both chips on edge with leads out sideways, elements 6.5 and 10.5 mm below the magnet centre, faces at right angles. Use DRV5055A4 near and DRV5055A2 far. Calculated slopes about 94 and 85 mV/mm, 238 mV far-axis signal at 3.3 mm, direction error up to 2.4 degrees. Noise about 0.025 mm single-sample, 0.006 mm averaged over 16. The 1% zero drift is about 0.36 to 0.38 mm over the full temperature range, above the 0.3 mm dead zone, so re-zero at each start. Add about 2 mm to body height. The firmware must take 16 samples; stock reads one per millisecond.

*Basis:* Copper underside: 1.5 (half magnet) + 0.7 (gap) + 2.0 = 4.2 mm, leaving 1.1 mm. DRV5055 data sheet Fig 6-5: the element is 1.54 mm from one end and 2 mm from each side of the TO-92. Section 7.3: sensitive to fields 'perpendicular to the top of the package'. scratch file, not kept uses 'cc=H/2+0.7+2+0.75'. My re-run is scratch file, not kept

### MICRO / 'Cheapest useful version' using stock HID Remapper v8 firmware

**Major, confidence 0.85.** In that version an unplugged or broken lead reads 0 V, which the published example turns into full deflection. The cursor runs to a corner and stays there. The spec notes that the 'fault check' is lost but still offers the version for trials.

**Use this instead.** Cheapest version: never used with a person unless its configuration forces zero movement when either input is below 870 or above 3,220 counts (0.7 and 2.6 V), and stops after 3,000 counts of travel without a return to centre. Both can be written as stock expressions (inference, untested). Pass 50 unplugs and one cut of each wire with no cursor movement first.

*Basis:* v8 README example: '0xfff80000 input_state -2000 add 0.085 mul 128 add 0 255 clamp'. With input 0 and the 100k pull-down this clamps to 0, which is full travel one way.

### MICRO / 'Creep protection, in the box, for every stick' and test 2 with borrowed sticks

**Major, confidence 0.82.** The rules need the cap position. A stick that acts as a USB mouse sends speed only, so the box cannot apply a dead zone in millimetres, drift limits or re-zero. Test 2 cannot compare them as written.

**Use this instead.** Where the stick has a joystick or gamepad mode, use it: the box then gets position and can apply all five rules. In mouse mode only three apply: stop when speed falls 36% from its peak (the same as a 20% fall in push with a square curve), stop at the distance cap, and stop on the PAUSE switch. State which mode each borrowed stick was tested in.

*Basis:* MICRO test 2: 'Compare dead zone only with release-to-stop' on Willow, Dangle, Feather or mo-vis. The mo-vis HID also offers a joystick class (COM-5 rival ruling citing thiis.co.uk). A relative report contains no position.

### CORE, SLIDE and MICRO / safety: calling for help

**Major, confidence 0.86.** Only LAMP covers this. MICRO is aimed at people with one or two usable movements, and a trial may take over the finger or switch that now works their call bell. A latched, frozen or crashed box then leaves no way to call.

**Use this instead.** Same line in all specs: 'Before starting, the person shows that they can call for help by a route that does not use this device, the box or the computer, and shows it again with the device in place. If their call switch uses the same movement, keep the call switch and do not fit this device to that movement. In trials the helper stays within hearing.'

*Basis:* MICRO safety asks only that 'someone else must be able to unplug the pod quickly'. CORE and SLIDE safety lists do not mention calling. LAMP: 'NEVER THE ONLY CALL'.

### MICRO.who_first rival list, MICRO.tests[2] and docs/ACCESSIBILITY-RESEARCH.md stick table

**Moderate, confidence 0.85.** MICRO leaves out FLipMouse, an open low-force finger or lip stick that this repository already lists as a rival and a collaborator. It comes as a kit, and a few finished ones are given away free.

**Use this instead.** Test 2, borrowed sticks: a FLipMouse as well as Willow with its 49 mm topper, Dangle, Feather or mo-vis HID, all as USB mice through the box. Measure the FLipMouse's force and drift with the same scale and publish them, because no figure is available. It senses force with almost no travel, so it also shows whether this person needs the felt 3 mm of movement. Build MICRO only if none of them serves the person.

*Basis:* docs/ACCESSIBILITY-RESEARCH.md section 5 and docs/OUTREACH.md Tier 4. https://www.asterics-foundation.org/?p=833 (opened): 'very sensitive and detects subtle movements of mouth or fingers'; 'a limited number of assembled and tested FLipMice can be donated for free!' Manual (github.com/asterics/FLipMouse): 'very low forces are sufficient'; the force sensors 'show small inaccuracies which can result in mouse cursor drifting'. No force figure or kit price was found.

### All specs: comparison of parts cost with shop prices

**Moderate, confidence 0.88.** Fitted parts are compared directly with retail prices. No one can buy a box for USD 18. The specs give no figure for assembly, set-up, delivery and support, which decide whether a disabled person gets the thing.

**Use this instead.** Add to every spec: 'Cost to the person: not yet known. Parts are USD x. Assembly, small-order fees, delivery, tax, set-up and support come on top. For scale, one small seller asks GBP 95 plus postage for an assembled adapter from the same open project.' Do not write 'one twentieth of the price' or similar.

*Basis:* https://oneswitch.org.uk/art.php?id=369 (opened): an assembled HID Remapper v7 with cables sells at 'GBP 95 (plus postage)', custom programming extra. It is a controller converter, not the switch-jack box. AMAneo MX is GBP 249 before VAT. The parts cost of v7 is not known here.

### MICRO / Release-to-stop as a default

**Moderate, confidence 0.8.** The rule also removes the normal way to aim a stick, which is easing off near the target. The cursor cannot be slowed below about 60% of its peak speed without stopping, so every approach becomes a series of nudges.

**Use this instead.** Release-to-stop is a choice with three settings: OFF, GENTLE (stop after a 50% fall in push) and FIRM (20%). Start at GENTLE. The distance cap and the PAUSE switch stay on in all three. Trial all three with small targets, and record overshoot and the number of nudges, not only how fast the cursor stops.

*Basis:* Calculation with the spec's curve, speed = 900 x ((x-0.3)/3)^2 px/s: pushing to 2.5 mm gives 484 px/s and the lowest speed before a stop is 289 (60%). From 3.3 mm it is 548 of 900 (61%).

### Box prices in SLIDE, MICRO, LAMP, PUCK and RING

**Minor, confidence 0.97.** The heads add the old box prices (14.17, 15.77 or 'about 14 to 16'). The CORE spec now costs USD 18.20.

**Use this instead.** With the USD 18.20 box: cuff with own mouse 24.11; cuff with new mouse 37.10; cuff with tablet 62.09; micro stick on hand plate 34.97, or 60.96 on the arm; lamp 125.18. Take off 2.69 from the micro totals if one of the box's two switches serves as its stop switch.

*Basis:* Parts re-added: CORE 18.20, SLIDE 43.89, MICRO 16.77, LAMP 106.98, PUCK 39.24, sled 18.90 or 5.91 with a mouse already owned.

### RING cheapest_useful_version 'FULL SYSTEM', and the same line in SLIDE and MICRO

**Minor, confidence 0.98.** The totals use an older box price. The current box is USD 18.20 with two switches.

**Use this instead.** Totals with the box and two switches at USD 18.20: sled 37.10 with a new mouse, 24.11 with a mouse already owned. Tablet slide head 62.09. Micro stick 34.97. Puck stand-alone 39.24 (it does not use the box). Lamp 125.18.

*Basis:* CORE fitted_usd 18.2, two switches included. RING uses 15.77 (total 34.67), SLIDE 15.77 (59.66), MICRO 14.17 (30.94), PUCK 'about USD 14 to 16'.

### SLIDE, MICRO and LAMP / system totals

**Minor, confidence 0.97.** Totals use old box prices, and MICRO counts a switch twice.

**Use this instead.** With the 18.20 box: SLIDE 62.09 (not 59.66). MICRO 34.97, or 32.28 without its own switch (not 30.94). LAMP 125.18. The fixes in this review may add a few dollars to the box (speaker and driver, isolated contact, protected sockets). They are not priced here.

*Basis:* All four parts lists add up: CORE 18.20, SLIDE 43.89, MICRO 16.77, LAMP 106.98. SLIDE adds 15.77 and MICRO 14.17 for the box. CORE now includes two switches; MICRO includes a third at 2.69.

## Draft: Micro head: a finger-sized cap hung on four steel wires, about 7 grams at 3.3 mm, with stop rules in the box

This is a small cap that a finger, thumb, lip or chin nudges about 3 millimetres. The cap hangs on four thin steel wires, so nothing rubs, and it needs about the weight of a sheet and a half of paper to move it. The further you push, the faster the cursor goes, and it stops as soon as you start to let go. Clicking is done with a separate switch, and one switch always stops everything. If a borrowed low-force stick already works for you, use that one instead.

**Drafted verdict: test with borrowed parts first.** The suspension now works on paper. Four hung wires remove sliding friction, and a resting finger makes the stick firmer instead of collapsing it. The gap it fills is much narrower than COM-5 claimed: - By its own torque test, the open Willow stick with its existing 49 mm topper needs about 8.3 gf at 3.3 mm. That matches the commercial mo-vis Micro. - Celtic Magic sells a 5 to 20 g stick and publishes print files for a 10 g one. All three judges missed both. - Every one of these already plugs into the box as a USB mouse. So the order is: 1. Measure the person. 2. Try a borrowed Willow, Dangle or mo-vis through the box. 3. Build MICRO only for people who need less than about 8 gf, who rest finger weight on the cap, or who cannot pay USD 135 or more. The stop rules matter more than the spring and should ship in the box for every stick. At this force the finger's own stiffness partly sets where the cap rests, so no spring in this class can guarantee a stop.

**First user.** A person with late Duchenne or SMA whose hand rests on a tray, with one thumb or finger that still moves 2 to 6 mm sideways at 3 to 10 gf, and who already knows a mini joystick from their chair. What they can buy today: - mo-vis Micro HID: about USD 865 (snippet only). - Celtic Magic Feather: GBP 600 in the Willow survey. - Willow: about USD 135 to 180 in parts. MICRO beats these only on price, on having no rubbing pivot, and on staying stable when the finger's weight rests on it. It is not proven better in use.

**Not for.** - Anyone who can slide a coin's width or more. Position control on a tablet or trackball will be faster. - Anyone a borrowed Willow, Dangle or mo-vis already suits. - Strong spasm, athetosis or resting tremor. - People with no useful force or visible movement, who need the infrared dot tracker (OPN-2). - Wheelchair driving. This is a computer pointer only. - Anyone with a cardiac implant who would mount it at the chin or chest.

**Cheapest useful version.** If a stick can be borrowed, the cheapest version is no build at all: plug it into the box. If one must be built: - The same pod without copper disc, plate or bought switch is about USD 10.48. It sits in a hole in the person's own tray. - With a USD 4 Pico running HID Remapper v8 firmware, a jack and a lead, the total is about USD 16.50. That version loses vibration damping, the hand plate and, unless configured separately, release-to-stop, the distance cap, the fault check and the latch cues. It is a trial tool, not a daily pointer.

### Specification

| Item | Value | Basis |
|---|---|---|
| Suspension | Four parallel steel wires, 40 mm free length, on a 10 mm radius. The top ends are fixed to the frame and the bottom ends to a small carrier. A stem rises through the frame to the cap, so finger weight pulls the wires tight. Nothing slides or pivots. | choice. Same layout as optical-disc pickups: https://patents.google.com/patent/US5734638A/en describes four wires with both ends soldered to circuit boards and damping gel |
| Side stiffness, no finger load | 12.6 / 20.1 / 30.6 / 44.9 N/m for .008 / .009 / .010 / .011 inch wire (1.28 / 2.05 / 3.13 / 4.58 gf per mm) | calculation: k = 4 x 12EI/L^3, E 200 GPa, L 40 mm |
| Force at 3.3 mm with 0 / 10 / 20 / 50 g of finger weight on the cap | .008: 4.2 / 5.2 / 6.2 / 9.2 gf. .009 (default): 6.8 / 7.8 / 8.8 / 11.8. .010: 10.3 / 11.3 / 12.3 / 15.3. .011: 15.1 / 16.1 / 17.1 / 20.1 | calculation, exact beam under tension, finger weights 0, 0.1, 0.2 and 0.5 N. The physics judge's 5.9 and 8.4 gf for .008 wire become 6.2 and 9.2 |
| Buckling | If the same four wires stood under the cap, they would lose all side stiffness at 0.41 N (.008) or 0.66 N (.009). A 0.2 N finger would already cut .008 stiffness from 12.6 to 6.5 N/m. They must hang. An upward stop at 0.5 mm protects them when the cap is pulled off. | calculation: total Pcr = 4 x pi^2 EI/L^2 |
| Comparison with a pivot stick of equal stiffness | A 30 mm stick loses half its 12.6 N/m under a 0.2 N finger and collapses at 0.38 N. The hung cap gets stiffer instead. | calculation: k - P/h |
| Wire stress and fatigue | 298 to 365 MPa bending at full travel with 0.5 N on the cap, plus under 5 MPa axial. As-made spring wire endured 30 to 34% of its tensile strength in reversed bending. With a conservative 2,600 MPa for 0.2 mm wire that is about 780 MPa, so roughly 2.3 times margin before clamp damage or solder softening. Use is about 1.3 million cycles a year. | calculation. https://nvlpubs.nist.gov/nistpubs/jres/14/jresv14n1p17_A1b.pdf (3.8 mm wire, so this is a large extrapolation). Wire strength from ASTM A228, snippet only. Cycles assume 6 a minute for 10 hours a day |
| Travel and cap path | 3.3 mm any direction to a hard ring. The cap rises 0.16 mm at full travel and does not tilt. | calculation: 0.6 x^2/L. Travel matched to mo-vis Micro |
| Return error, stick alone | Target under 0.05 mm. The slide-on-deck design would stop 1.6 mm off centre with a 0.2 N finger on .008-equivalent stiffness, and 4.0 mm off with 0.5 N. | calculation for the deck: 0.1 N/k. The 0.05 mm target is a choice to be tested |
| Return error, with a finger on it | The finger sets it. Healthy relaxed knuckle stiffness of 0.033 to 0.047 Nm/rad gives about 4 to 6 N/m at the fingertip. After stroke it is 10 to 79 N/m. A stiff finger that settles 2 mm away leaves up to 85% of that shift in the cap (.008 wire). | calculation from https://pmc.ncbi.nlm.nih.gov/articles/PMC7775510/ Table 2 with a 90 mm finger. No Duchenne or SMA data found |
| Sag of the moving parts under tilt (2.6 g) | .008: 0.27 / 0.98 / 2.06 mm at 8 / 30 / 90 deg. .009: 0.17 / 0.62 / 1.28. .010: 0.11 / 0.41 / 0.84. Use .010 or .011 when the cap points sideways at chin or lip. Extra cap mass costs about 0.37 mm per gram at 30 deg on .008. | calculation: m g sin(t)/k |
| Finger weight under tilt | At 8 deg on .009 wire, 5 / 10 / 20 / 50 g of finger weight pushes the cap 0.32 / 0.60 / 1.07 / 2.0 mm. The digit therefore rests on a padded hand plate, and no more than about 5 g should sit on the cap. | calculation. mo-vis also warns: 'Do not use the control as only support for hands or limbs' (installation manual) |
| Vibration | The moving part rings at 11 to 21 Hz. Undamped, 0.5 m/s2 rms at resonance would shake a .009 cap about 1.6 mm. With an 8 x 3 mm magnet 0.7 mm above a 2 mm copper disc, damping ratio is about 0.25 and movement falls to about 0.12 mm, under the dead zone. | calculation: eddy drag c = (sigma t/2) x integral of Bz^2 dA = 0.12 N s/m. 0.1 to 0.5 m/s2 on brick pavers is quoted in https://www.mdpi.com/2571-631x/5/1/6 |
| Sensing | Two linear Hall chips stacked one above the other on the magnet axis, elements 5.3 and 8.7 mm below the magnet centre: DRV5055A4 near, DRV5055A2 far. Slopes 151 and 159 mV/mm, full scale 391 and 425 mV, direction error about 1 deg. | calculation with a finite-disc magnet model (checked against the on-axis formula). Sensitivities 7.5 and 30 mV/mT at 3.3 V from https://www.ti.com/lit/ds/symlink/drv5055.pdf |
| Sensing noise and drift | Position noise about 0.004 mm after 16-sample averaging. Zero drift up to 33 mV over -40 to 125 C, about 0.2 mm, inside the 0.3 mm dead zone. | calculation from RP2040 ADC 8.7 effective bits (RP2040 datasheet 4.9.3) and DRV5055 +/-1% of supply |
| Steel and magnets nearby | No steel within 30 mm of the base. A steel plate 15 mm from the magnet pulls about 1.8 gf, falling to about 0.1 gf at 30 mm. | calculation: image force 3 mu0 m^2/(32 pi z^4), m = 0.155 A m2 |
| Body | About 36 mm diameter and 67 mm tall. A short version with .007 wire, 30 mm long, is about 57 mm tall and gives 5.9 gf (8.5 gf with a 20 g finger) at 420 MPa. The cap is at least 20 mm wide so it always covers the opening. | calculation. For scale, mo-vis is 50 x 29 mm and Feather 65 x 43 mm (maker sheets) |
| Mount A, default for finger or thumb | Padded hand plate. The pod sits through a hole in the plate on a split collar, with +/-10 mm slots in two directions and about 10 mm of height adjustment. Hand and stick then tilt and bounce together. Placement target is within 1 mm of the resting digit. | choice. A 1 mm offset leaves 2.3 of 3.3 mm on one side |
| Mount B, for chin, lip or bed | 1/4-20 nut and a locking arm with clamp, USD 28.99, rated 2 kg. Keep reach under about 150 mm where possible. | https://neewer.com/products/neewer-articulating-arm-and-clamp-kit-66600577 (opened, in stock). Hold on a powered chair is untested |
| Plug | 3.5 mm four-pole: tip X, ring 1 Y, ring 2 ground, sleeve 3.3 V. The box feeds the sleeve through 22 ohm, so 8 mA maximum leaves 3.12 V and a plug-in short draws about 150 mA. It has 100 k pull-downs on both signals. | Order matches https://aka.ms/D4Xbox_XAC_Input_Spec Table 5. DRV5055 needs 3.0 V and draws 4 mA maximum each. Pico 3V3 output is under 300 mA (Pico datasheet) |
| What the plug works with | By design: the box and HID Remapper v8. Probably the Forest Hub, to be checked. NOT the Xbox Adaptive Controller or PlayStation Access analogue jacks: they supply 1.8 V, Xbox through 1 kohm, and Sony says its ports do not support peripherals that need power. For Xbox, go through USB from the box or the v8 adapter. | Microsoft input spec v1.6 Tables 5 and 8. Sony Expansion Port Specifications v1.00 section 2.1. v8 jack from release notes, snippet only |
| Creep protection, in the box, for every stick | 1) Dead zone 0.3 mm with a gentle squared curve. 2) Release-to-stop: the cursor stops when the push drops 20% and at least 0.2 mm from its peak. 3) Slow drift is absorbed only inside 0.5 mm, up to 1 mm in total, then a cue. 4) Distance cap: after about 1.5 screen widths without a stop, freeze with a tone. 5) A signal outside 0.7 to 2.6 V means unplugged or broken: neutral and a cue. | choice, plus simulation. Rule 2 already exists as 'Auto Brake' in the Dangle handbook and should be credited |
| Effect of release-to-stop | If the cap settles 1.0 mm off centre, a dead zone alone lets the cursor creep at 49 px/s and travel 288 px in 4.9 s. Release-to-stop limits it to 23 px in total. | calculation: 900 px/s top speed, 2.5 mm push, 0.15 s relaxation |
| Stop input | Any normally open switch in a box jack. The first contact freezes the cursor. A hold of about 1.5 s means 'this is my rest position' and re-zeros, for use after the chair tilts. | choice |
| Latency | 1 kHz sampling and 1 kHz USB polling give under 5 ms before the host. | calculation |
| System totals | Head kit 16.77. With the box (14.17) 30.94. With the arm in place of the hand plate 56.93. | sum of parts. Box figure from the COM-1 entry in INDEX.md |
| Elastic cord head | It shares this pod, plug and firmware. A stirrup and an alternative base let the cord pull the carrier downward, which tightens the wires. At 0.3 N pull on .009 wire the cone is +/-18.6 deg, or +/-67 mm at 200 mm of cord. It loses the stretch reading, so it runs as speed control, where slack means stop. | calculation. Pulling on the cap instead would buckle .008 wires at about 0.41 N |

### Behaviour

- Move: nudge the cap past 0.3 mm. Further is faster: about 49 px/s at 1 mm, 289 at 2 mm, 900 at 3.3 mm. All values are per person.
- Stop: start to relax. The cursor stops at a 20% drop from the strongest push, without needing to reach centre. This can be turned off for people whose tremor triggers it.
- Continue: push again by 0.25 mm, or change direction.
- Fine aim: a slow range on the second input, about 40 px/s maximum.
- Click: any switch in the box. The cursor freezes from first contact.
- Right click: second input or a box setting. The head carries no button.
- Drag: the box latch, with light and tone. Any later press releases it.
- Scroll: hold or toggle the scroll input, then nudge up or down.
- Freeze: the first contact on the stop switch sends zero motion in the next report. It stays frozen until the cap returns near centre or the switch is pressed again.
- Re-zero: hold the stop switch about 1.5 s with the digit relaxed. A tone confirms it.
- Cue: tones for frozen, latched, re-zeroed, distance cap reached, and head missing or faulty.
- Plug in or power up: the box reads the cap for about 1 s. If it is more than 0.8 mm off centre, it stays neutral and cues instead of moving the cursor.
- Unplug or broken wire: the signal leaves the valid range, so motion goes to zero and any latch releases.
- Recover: replug, or hold the stop switch. If the hand slips off, the cap centres itself and the hand plate marks where to return, but the person may still need a helper.

### Parts

| Part | USD | Basis | Second source |
|---|---:|---|---|
| Plain steel guitar string, .009 or .008, cut into four wires | 1.50 | https://www.simsmusic.com/daddario-008-plain-steel-single-string.html (opened, 1.50) | Any string maker or music wire |
| DRV5055A4 Hall sensor, TO-92 (near) | 0.73 | DigiKey, snippet only | Honeywell SS49E class, 2.7 to 6.5 V. It needs box scaling and drifts more on the far axis |
| DRV5055A2 Hall sensor, TO-92 (far) | 0.80 | allowance from the A4 price | As above |
| 8 x 3 mm N42 disc magnet | 0.50 | allowance. A 5/16 x 3/32 inch N42 disc was seen at 0.46, snippet only | Many makers |
| Copper disc, about 20 x 2 mm (damper) | 0.60 | allowance | Any copper blank or sheet. Aluminium gives about 60% of the damping |
| Two small round boards that hold the soldered wire ends | 1.00 | allowance, share of a five-piece order | Any board house, or printed clamps with set screws |
| Four-pole 3.5 mm plug | 2.95 | https://www.adafruit.com/api/products/1799 (opened) | Many makers |
| Four-core flexible cable, 1.5 m | 1.20 | allowance | Many makers |
| Printed body, stop ring, collar and three caps | 1.20 | allowance | Any printer |
| Screws and 1/4-20 nut | 0.50 | allowance | Commodity |
| Capacitors and series resistors | 0.10 | allowance | Commodity |
| Hand plate with slots, thumb screws and padding | 3.00 | allowance, sheet plastic or plywood | Commodity, or a hole in the person's own tray |
| Light stop or click switch with 3.5 mm plug | 2.69 | 1.60 membrane key (access ruling in COM-5.md) plus 1.09 plug, hardware/shared/P1/connectors.csv J3 FE-ADT-331 | Any assistive switch the person already uses |
| **Total** | **16.77** | | |

### Safety

- Not for driving a wheelchair or any life-critical control. Celtic Magic says the same of its Feather.
- Magnet: keep the pod at least 15 cm from implanted devices, following FDA advice for consumer electronics. Calculated field is about 9 microtesla at 15 cm, and 1 millitesla is reached at about 31 mm. Do not chin-mount it for anyone with a cardiac implant.
- The magnet is sealed inside the body below the wires, never in the cap, so it cannot be swallowed if a cap comes off.
- Lip and chin caps need a choking check and a tether. No free wire end may be reachable through the cap opening.
- The cap must pop off sideways at a low force during a spasm. The stop ring takes the load, not the wires.
- If a wire breaks, a catch holds the carrier, and the signal check must send neutral.
- Carry the hand and digit on the plate. Check skin under the pads after each session.
- Avoid the .008 wire on mounts tilted over 10 deg. mo-vis sets a 10 deg limit on its 5 g version.
- Elastic cord accessory: supervised trials only, never in bed or near the neck, and not on a person until every pull direction parts below 4 N.
- Someone else must be able to unplug the pod quickly, and a second pointer must be available in every trial.

### Tests, cheapest first

**1. Does this person need it?** Needs: Pocket scale (0.1 g), ruler, tape, the person's own tray and chair Method: With the hand supported, the person pushes the scale edge sideways in four directions, five times each. Record comfortable force and travel. Record finger weight resting on the scale, level and at usual chair tilt. Pass: Repeatable 3 to 15 gf over 1.5 to 6 mm in all four directions If it fails: More travel: use a tablet or trackball. Less force or fewer directions: use the dot tracker or switches. Do not build this head.

**2. Borrowed sticks through the box** Needs: Borrowed Willow with its 49 mm stick topper, or a Dangle, Feather or mo-vis HID, plus the box or a laptop Method: Set gain so full speed comes at the travel found in test 1. Compare dead zone only with release-to-stop. The person moves in eight directions and relaxes on cue. Pass: The cursor stops within 25 px of the cue in 9 of 10 tries, and the person can use it for a chosen task without extra tiredness If it fails: If it passes, adopt that stick and retire MICRO for this person. If it fails on force, finger weight or drift, go on to test 3.

**3. Unpowered wire pod** Needs: Printed frame and jig, .008, .009 and .010 strings, scale, calipers, 10 g and 20 g weights Method: Measure force at 1, 2 and 3.3 mm in eight directions with 0, 10 and 20 g on the cap. Release 100 times. Pass: Force within 20% of the table for each gauge. Unassisted return within 0.05 mm in 95 of 100 If it fails: Clamps slip or lengths differ. Fix the joint or change to set-screw clamps before any electronics.

**4. Tilt, shake and passive finger** Needs: Pod from test 3, protractor, chair or cart, a volunteer's relaxed finger Method: Tilt to 8, 30 and 90 deg. Roll over a threshold and rough paving with and without copper. Rest a relaxed finger on the cap, move it and let go. Pass: Sag within 25% of the table. Cap shake under 0.3 mm with copper. Finger offset recorded, not hidden If it fails: Use heavier wire, a longer hand plate, or limit use to a parked chair.

**5. Electronics and faults** Needs: Sensor stack, box input, multimeter Method: Map X and Y on a 1 mm grid. Hot-plug 50 times. Cut each wire in turn. Warm by 15 C. Release from full travel to offsets of 0.5, 1.0 and 1.5 mm. Pass: Direction error under 5 deg. No unplug or cut moves the cursor. Warm drift under 0.3 mm. Under 40 px of travel after each release If it fails: Do not put it in front of a person. Fix the range check or sensor spacing.

**6. Person trial** Needs: MICRO, the best borrowed stick, and the person's present pointer, all through the same box Method: Same tasks, support and switch, in rotated order over several sessions. Record completed tasks, unwanted movement, stops, tiredness and preference. Pass: MICRO completes more, tires less or is clearly preferred by at least one person in the first profile If it fails: Retire the head. Keep the stop rules in the box, and offer the wire table and results to the Willow project.

**7. Wire life** Needs: Small motor crank and a counter Method: Drive four soldered and four clamped samples at full travel for 10 million cycles. Pass: No break, and stiffness change under 5% If it fails: Lengthen the wires, add a strain-relief sleeve, or set a replacement interval.

**8. Cord breakaway, dummy only** Needs: Stirrup base, cord, magnetic breakaway, spring scale Method: Fifty pulls covering every direction, dry and damp. Pass: Every pull parts between 2 and 4 N If it fails: The cord accessory is not offered to anyone.

### Repository changes this would need

- `hardware/heads/micro/README.md`: New page after test 2 shows a need: who it is for, borrowed sticks to try first, wire table, mounting and limits. State that it is a paper design.
- `hardware/heads/micro/mechanics/micro_pod.scad`: Parametric frame, 40 mm and 30 mm jigs, stop ring, collar, umbrella cap, and the alternative cord base with stirrup.
- `hardware/heads/micro/wires.csv`: Gauge, length, stiffness, force against finger weight, stress and sag, each marked calculated or measured.
- `hardware/heads/micro/parts.csv`: Parts above, with source status for each price.
- `Box firmware (location set by the box design), stick module`: MIT host-tested module for analogue and USB sticks: dead zone, release-to-stop, drift limit, distance cap, valid-voltage check, stop priority, 2 x 2 axis rotation. Write it fresh. Do not copy GPL code from Willow, OHMni or Bean.
- `docs/ACCESSIBILITY-RESEARCH.md`: Add a low-force stick table after the filter comparison near line 227: mo-vis Micro and 5 g version, Feather, Dangle, Willow, OHMni-Stick, Ploopy Bean. Add Pellegrini 2004 and label it as wheelchair driving, not cursor use.
- `docs/WAND-COMPETITIVE.md`: Line 32 prices assistive joysticks and head trackers at USD 100 to 500. Correct it with the USD 850 to 1,400 and GBP 420 to 600 figures and their source status.
- `docs/BENCH-INPUT-COMPARISON.md`: Add the scale-and-ruler screen (test 1) and a rule that borrowed sticks run before any custom head.
- `docs/OUTREACH.md`: Under Makers Making Change, propose sharing release-to-stop results, force-against-finger-weight measurements and the wire suspension for a lower-force Willow option.
- `docs/DEFENSIVE-PUBLICATION.md`: Add the disclosure text below, naming Dangle Auto Brake and optical-pickup suspensions as prior art.

### Evidence

- An open stick already matches the commercial force class.. https://raw.githubusercontent.com/makersmakingchange/Willow-Joystick/main/Documentation/Willow_Joystick_Design_Rationale.pdf pages 39-40. '105-gram force millimeters per angle of displacement'. My calculation: 49 mm topper at 3.3 mm = 105 x 3.86 deg / 49 = 8.3 gf, and 16 gf at 7.5 deg. The short 23.5 mm topper needs 36 gf at 3.3 mm
- Willow has measurable return error, and clinicians saw drift.. Same PDF, pages 39-42. X and Y hysteresis 'fall within a 0.7 mT range' at 1.73 mT per degree, about 0.40 deg or 0.35 mm at the 49 mm topper. 'Some drift was noted'. 'the device got out of calibration quickly'. These were early test units
- The judges missed two very light sticks.. Same PDF, pages 7-11, and https://www.celticmagic.org/feather. Feather '5, 10, 15, 20 g', 600 GBP. Dangle '10 g', 'You can build your own Dangle for £55, or buy one prebuilt for £190'. mo-vis Micro '8 or 5 g', $3400 CAD
- Dangle's openness is partial.. https://www.celticmagic.org/dangle-build-your-own and its user manual section 6.4. Technology offered 'free to any Makers', with five print files and a parts list. The manual says no reuse 'unless it is clearly stated ... licensed under the Open Source Hardware (OSHW) Definition 1.0'. I found firmware downloads but no source code
- Release-to-stop is existing practice for this group.. Dangle user manual section 2.2.3, linked from https://www.celticmagic.org/dangle. Auto Brake works by 'automatically stopping the mouse cursor dead when the joystick begins to return to centre and before the joystick is actually on centre'
- The 5 g class is sensitive to tilt, wind and vibration even in a commercial product.. https://www.mo-vis.com/sites/default/files/2025-01/D-P002-51-70-M1-1201%20Micro%20Joystick%20Installation%20Manual.pdf pages 14, 55-56. 'may not be mounted in an angle of more than 10° in any direction'. 'even heavy wind blows could affect the device'. 'vibrations ... can heavily influence the driving experience'. 'Do not use the control as only support for hands or limbs'
- The analogue plug will not work on console access controllers.. https://aka.ms/D4Xbox_XAC_Input_Spec Table 5, and Sony Access Controller Expansion Port Specifications v1.00 section 2.1. Xbox: '1.8 V pull-up via a 1K resistor', maximum input 1.8 V. Sony: 'Expansion ports do not support peripherals that need power supply', Vdd = 1.8 V
- OHMni-Stick reads about 1 gram but gives almost no felt travel and cannot be shown to meet 20 ms.. https://hackaday.io/project/191229-ohmni-stick/log/219641-alpha-prototype, log 219647, and https://cdn.sparkfun.com/datasheets/Sensors/ForceFlex/hx711_english.pdf. 0.2 mm at 1 kg. 'maximum sampling rate of 80 samples per second', which is 12.5 ms per sample. HX711 settling is listed as 50 ms at that rate after a reset or channel change
- Ploopy Bean is open hardware but not specified as low force.. https://blog.ploopy.co/?p=435 and https://ploopy.co/bean/ and its GitHub README. 'it can move a total of 11mm in each axis'. CAD 69.99 to 74.99. Hardware CERN-OHL-S v2, firmware GPLv3. No operating force published on the pages I read
- The finger, not the spring, partly decides where a light stick rests.. https://pmc.ncbi.nlm.nih.gov/articles/PMC7775510/ Table 2. Knuckle stiffness 0.0328 to 0.0466 Nm/rad in four healthy people, 0.0849 to 0.6362 in four after stroke. Divided by (0.09 m)^2 this is 4 to 79 N/m, against 12.6 to 45 N/m for the wires
- Small, well-placed controls restored function in Duchenne.. Europe PMC record 15099587, Pellegrini et al. 2004, abstract. 'Eighteen restricted drivers were reassessed ... All of them regained the ability to drive unrestricted.' This is wheelchair driving with several control types, not cursor pointing
- Fine spring wire has a fatigue margin at these stresses.. https://nvlpubs.nist.gov/nistpubs/jres/14/jresv14n1p17_A1b.pdf. Valve-spring wire with its original surface: fatigue limit 76,000 lb/in2, 'an endurance ratio of 34 percent', and 30 percent for a second wire. Tested at about 3.8 to 4.1 mm diameter
- Side-by-side Hall chips misread direction.. Calculation: scratch calculation, not kept and mag.py. 8 x 3 mm N42 magnet, chips 2.2 mm off axis: 3.9 deg error at 1 mm, 8.9 at 2 mm, 16.8 at 3.3 mm. Stacked at 5.3 and 8.7 mm: 1.0 deg
- Repository price range for assistive joysticks is too low.. docs/WAND-COMPETITIVE.md:32. 'Assistive pointing devices ($100–500) are joysticks, head trackers'. QuadMouse was seen at USD 850 and the mo-vis HID at USD 865 (second figure snippet only)

### Open questions

- How many people need less than the roughly 8 gf that a borrowed Willow with its tall topper gives? Nobody has measured this, and it decides whether MICRO exists.
- What do relaxed fingers and thumbs weigh, and how stiff are they, in late Duchenne and SMA? I found only healthy and stroke data.
- Is mo-vis's 8 g figure the force at full travel or the force to start? The two sources I opened word it differently.
- How much force does the Ploopy Bean need, and does its printed spring creep when a finger rests on it?
- Does soldering soften the wire ends enough to shorten their life?
- Will the makers of the Dangle state a clear open licence and publish firmware source?
- Which licence route lets Willow's CERN-OHL-W parts be used beside CERN-OHL-S parts? This needs a proper reading.
- What voltage does the Forest Hub put on its joystick jack? I did not confirm it.
- Does the USD 29 camera arm hold within 1 mm on a powered chair after a day of use?
- Which release-to-stop setting suits people with both weakness and tremor?
- Can a person whose hand slips off return to the cap alone? The hand plate may help, but this is untested.

