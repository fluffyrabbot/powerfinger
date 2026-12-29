<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->
# Attack record: every finding against the C2 family

Read [the decision document](../DESIGN-RED-TEAM.md) first. This file is its evidence.

Four lenses attacked the ring, pen, puck and two-ring pair. A second, separate reviewer re-opened the
sources, redid the arithmetic and tried to refute each finding. **Checked statement** is the version that
survived. The original claim is kept so the correction stays visible. Severity and confidence are the
checker's judgement, not measurements. Everything here is desk research. Nothing was built or powered.

The cost ceilings were lifted after this stage. Read any severity that rests on USD 15, USD 25 or the
10 mm ring height with that in mind. "Scratch calculation, not kept" marks working that was not saved.

IDs: PHY sensing and mechanics, HUM motor function and daily life, BLD electrical, firmware, cost and supply,
RIV rival products and prior art. An M marks a finding added by a checker. CRT marks one added by the final critic.

## Sensing, optics, contact and mechanics

### PHY-1 · ring, pen, puck, pair, family

**Narrowed, major, confidence 0.85.** Original claim, rated fatal: All three devices use a glossy-metal motion encoder as a desk mouse sensor. The manufacturer lists its tracking surface as 'Glossy surface' only.

**Checked statement.** C2 selects a sensor whose maker rates it for glossy surfaces only, and specifies distance, speed, CPI and current only on stainless steel, as the sole tracker for matte desks, paper and cloth. No published data supports those surfaces. The surface matrix should read 'outside manufacturer rating', not 'untested'. No C2 board should be committed around this part before a coupon test on matte materials.

**Refinement.** The direction is right, but the proposed swap has errors. (1) PMW3610DM-SUDU cannot sit on the C2 HEAD rail. Its sheet gives VDD 1.7-2.1 V with an absolute maximum of 2.2 V, and HEAD is about 2.7-3.1 V, so it needs a 1.8 V regulator. (2) LED mouse sensors draw pulses. The PAW3204LU LED DAC is about 2.5 mA x strength, up to about 17.5 mA. That drops 0.8 V across the 47 ohm R2, which was sized for VCSEL faults. Feed the LED from V3 with local storage, or cut R2 to about 10 ohm. (3) The +1.65 mm covers only the PCB underside. The lens posts pass through the board and PixArt recommends a 1.6 mm PCB. (4) The PAW3222LU and lens set has no price, so the saving is unproven. Better order: first run a PAT9125 breakout and the existing P1 PAW3204DB head on one straight stage over white paper, matte laminate, wood and cloth at 3.0 and 3.5 mm. Change the puck first, because it has the area and about USD 11 of margin. Move ring and pen only if the PAT9125 fails and a priced small lens set exists. Keep glossy and glass exclusions honest for the LED option.

**Attacks.** hardware/compact/ELECTRICAL.md:130 ('Use only the I2C PAT9125EL-TKIT') and docs/COMBINATORICS.md:22-29, which lists wood desk, fabric, paper and matte plastic as merely 'Untested' target surfaces.

**Sources**

- PixArt product page, PAT9125EL-TKIT / TKMT: https://www.pixart.com/products-detail/72/PAT9125EL-TKIT___TKMT
- PixArt PAT9125EL data sheet v1.2: https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PAT9125EL-TKITPAT9125EL-TKMT.pdf?ext=.pdf
- PixArt optical tracking sensor comparison table: https://www.pixart.com/products-comparison/9/Optical_Tracking_Sensor
- Prusa-Firmware PR 2467 (short quotes read through WebFetch): https://github.com/prusa3d/Prusa-Firmware/pull/2467
- Prusa help article, Filament sensor MK3 (non-S): https://help.prusa3d.com/article/filament-sensor-mk3-non-s_2125
- Hackaday, The Prusa i3 MK3S and a Tale of Two Sensors: https://hackaday.com/2020/10/08/the-prusa-i3-mk3s-and-a-tale-of-two-sensors/
- Third-party PAT9125 build, counter-evidence: https://raw.githubusercontent.com/Ayunken/prusa_sensor_marlin2.0/master/README.md
- PixArt PAW3204LU-TJDU data sheet with bundled PNSR-015-RB1 lens: https://bit-trade-one.co.jp/forUser/paw3204spec.pdf
- PixArt PAW3222LU-TJDU product page and mouse sensor table: https://www.pixart.com/products-detail/16/PAW3222LU-TJDU
- Zephyr upstream paw32xx driver: https://raw.githubusercontent.com/zephyrproject-rtos/zephyr/main/drivers/input/input_paw32xx.c

**Cheapest way to prove it wrong.** A written PixArt or distributor statement that PAT9125EL-TKIT is supported on white paper, matte laminate and woven cloth at 3 mm with default registers. Alternatively, any published CPI-versus-surface data for matte materials at 1-5 mm.

### PHY-2 · pen

**Narrowed, major, confidence 0.82.** Original claim, rated fatal: The pen's presence switch opens when the pen gets about 1 degree steeper, so a pull stroke of about 2 mm can cut the sensor's power.

**Checked statement.** The pen's rim has no feature that keeps it parallel to the body. When the pen steepens, the seat switch loses all nominal squeeze at 0.93 deg, or at 1.54 deg when it leans sideways, unless the tip is pressed with at least 1.6 N (1.2 N sideways) using 50 kPa foam-class parts, or far more with solid rubber. A 2 mm finger stroke can change lean by that much. The 13.92 to 18.13 deg figures in MECHANICAL.md describe a different failure and mislead.

**Refinement.** Deleting the rim is right. A pitch-only hinge is not enough: normal pen use also rolls the barrel and leans it sideways (see PHY-M1). Use a two-axis joint, either a small gimbal or an elastomer bellows, with its centre within about 6 mm of the desk, +/-12 deg in pitch and roll, and yaw keyed. Put the feet on the shoe. Add a light centring force so the shoe does not flop on lift. Interim step at zero cost: gate motion from Shutter and Frame_Avg, or from image quality, and leave SW1 unpopulated.

**Attacks.** hardware/compact/MECHANICAL.md:154-164 says the pen loses 30 um only at 13.92 degrees and 120 um at 16.44-18.13 degrees. The model is scripts/compact_fit.py:180-198 (first_interference).

**Sources**

- calculation: static moment balance: hardware/compact/mechanics/optics.scad:7-16,28-30,48-75
- calculation: numeric rigid-contact solve of rim, stop, keeper, dots and cap: calculation
- Repo claim contradicted: hardware/compact/MECHANICAL.md:154-164
- calculation: lean change per mm of finger stroke: calculation

**Cheapest way to prove it wrong.** Print the socket, rim, keeper and cap post, fit foam dots and a scrap conductive pad, and wire a multimeter across it. Press at 1 N on glass with a 1 degree wedge (0.35 mm shim over 20 mm) raising the front edge. If continuity holds in both directions, the finding is wrong. No sensor or battery is needed.

### PHY-3 · ring, pair

**Narrowed, major, confidence 0.75.** Original claim, rated fatal: The ring needs a flat three-foot stance, but a finger-driven fore-aft stroke pitches the fingertip 14-29 degrees in 5 mm.

**Checked statement.** In ordinary index-finger drags the fingertip pitches about 10 deg and rolls about 10 deg within one stroke (median), about 20 deg at the 90th percentile. The ring has no joint, so finger pulp and a 0.27 mm liner must absorb this. At light finger loads (0.5 N or less) that is close to or beyond the tipping threshold, and only 1.57 deg of tilt spends all nominal switch squeeze. Finger-only users are worst affected, with an estimated 13-26 deg of pitch per 5 mm of pull.

**Refinement.** A pitch-only hinge 'with no roll' ignores roll excursions as large as the pitch. The +/-25 deg range also needs about 3.5 mm of end clearance over an 8.4 mm half-length, so pad height rises to about 11-12 mm. Use a compliant cradle-to-shoe joint: an elastomer or printed flexure, +/-12 deg in pitch and roll, stiff in yaw. Set a stiffness limit of about 0.14 N*mm/deg, so 10 deg of finger motion stays below the 1.4 N*mm that a 0.3 N finger load can resist. Keep the joint centre at or below 6 mm, which also lowers the drag point. If this cannot fit, state that the ring is for users who move the hand, and offer the puck to finger-only users.

**Attacks.** hardware/compact/README.md:8-13 ('a small movement can cover more screen area') with a fixed 30 degree ring angle (hardware/compact/mechanics/compact.scad) and a stance that loses its 30 um contact budget at 0.39 degrees (hardware/compact/MECHANICAL.md:156).

**Sources**

- calculation: index finger linkage with fixed knuckle height: calculation
- Cadaveric index finger study, joint coupling: https://pmc.ncbi.nlm.nih.gov/articles/PMC2483967/
- Repo stance tolerance: hardware/compact/MECHANICAL.md:154-158,173-179
- calculation: moment capacity: calculation

**Cheapest way to prove it wrong.** Tape a flat 19 x 17 x 9 mm block to an index finger pad, rest the palm, and pull back 10 mm on a table while filming from the side. If the block stays flat with no visible gap at 0.5 N (kitchen scale), the finding is wrong.

### PHY-4 · ring, pen, puck, pair, family

**Confirmed, major, confidence 0.88.** Original claim, rated major: The moving-rim switch earns no safety credit and duplicates lift detection that mouse sensors do in a register. Its tolerance budget is smaller than a grain of grit.

**Checked statement.** The moving-rim switch gives no safety credit (the repo says not to rely on it), repeats a function lensed mouse sensors perform in a register, and needs a cap graded to +/-10 um when stock soft materials vary by 100-200 um. A 65-70 um speck under a rear foot uses up the 30 um loss budget. It is needed only while the PAT9125 is kept, because that part can see glossy surfaces up to 30 mm away and has no quality register.

**Refinement.** Adopt it, with three conditions. Delete the rim only together with a sensor that has a quality register, or after Shutter and Frame_Avg are shown to separate contact from lift on real desks. Set the acceptance test as no cursor motion above 2 mm lift on wood, paper, laminate and cloth. Leave the SW1 lands and SEAT net in the first layout as an unpopulated option, which costs nothing.

**Attacks.** hardware/compact/MECHANICAL.md:100-117 (SW1, 30 um shared 'across all seating losses') and hardware/compact/ELECTRICAL.md:94-97 (rail gated by the seat).

**Sources**

- PixArt PAT9125EL data sheet v1.2: https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PAT9125EL-TKITPAT9125EL-TKMT.pdf?ext=.pdf
- PixArt PAW3204LU-TJDU data sheet: https://bit-trade-one.co.jp/forUser/paw3204spec.pdf
- PixArt PMW3610DM-SUDU data sheet: https://atta.szlcsc.com/upload/public/pdf/source/20250805/5683F7E84178FEFE1E76BD4C4B33C995.pdf
- Repo already reads this register on another board: firmware/ring/components/sensors/paw3204.c:209-240
- Prusa-Firmware PR 2467 (short quotes via WebFetch): https://github.com/prusa3d/Prusa-Firmware/pull/2467
- Formlabs tolerance guide (vendor): https://formlabs.com/blog/understanding-accuracy-precision-tolerance-in-3d-printing/
- calculation: grit equivalent of 30 um: calculation

**Cheapest way to prove it wrong.** Lift any PAW3204-based mouse such as the CHERRY DW 3000 already named in the P1 fixture notes. If the cursor keeps tracking above about 1-2 mm on wood, paper and cloth, register-based lift detection is not adequate.

### PHY-5 · ring, pen, puck, pair

**Narrowed, moderate, confidence 0.8.** Original claim, rated major: The rim's closing force is assumed to be 0.17 N. Ordinary conductive rubber at the specified squeeze needs roughly 1.3-3 N, which users must supply for the whole stroke.

**Checked statement.** The 0.17 N seating force can be met only with foam-class parts. Solid 40-65A conductive rubber would need about 1.3-3 N, held for the whole stroke. Stock foam meets the force but varies about ten times more in thickness than the cap window allows. No commodity material found meets both. Even at 0.17 N, a puck of about 7 g (0.07 N) cannot seat under its own weight, so tracking always needs a pressing hand.

**Refinement.** Keep the rule 'tracks under its own weight with zero applied force' as a family requirement, since it helps weak and fatigued users directly. If a contact is retained, use a metal leaf or dome with a positive stop and at least 0.3 mm overtravel, so thickness tolerance stops mattering. Do not specify any squeezed material by percentage.

**Attacks.** hardware/compact/MECHANICAL.md:132-135 ('hypothetical uniform mean stress of 50 kPa ... about 0.172 N').

**Sources**

- calculation: Gent + neo-Hookean compression: calculation
- TYM conductive silicone sheet data: https://cdn.shopify.com/s/files/1/1087/2094/files/TYM_CONDUCTIVE_SILICONE_SHEET.pdf
- TE/Kemtron conductive elastomer data: https://canada.newark.com/wcsstore/ExtendedSitesCatalogAssetStore/cms/asset/pdf/common/te-connectivity-motion-drives/conductive-elastomers.pdf
- Fingertip shear stiffness, citing Nakazawa et al.: https://pmc.ncbi.nlm.nih.gov/articles/PMC4191101/
- Community mousepad friction measurements: https://docs.google.com/spreadsheets/d/1Ix0RN4WDgRIn9uSUMy2smG_vWR3FTnZHgNpumChfHM0/gviz/tq?tqx=out:csv

**Cheapest way to prove it wrong.** Put a 2.1 x 0.8 x 0.6 mm piece of conductive keypad rubber on a kitchen scale and squeeze it 0.12 mm with a feeler-gauge stop. Under 0.2 N disproves this.

### PHY-6 · ring, pen, puck, pair, family

**Confirmed, major, confidence 0.95.** Original claim, rated major: As written, the firmware runs the sensor at about 100 counts per inch, because it never writes the resolution registers or PixArt's tracking setup.

**Checked statement.** C2 firmware never writes the sensor's public resolution registers, so it runs at the reset value of about 100 CPI (80 below 3 mm), a quarter to a third of a millimetre per count, against up to 1,275 CPI available. Host gain can only multiply those coarse steps. This contradicts the stated benefit of large cursor travel from small movement.

**Refinement.** Write, read back and verify RES_X and RES_Y on every power-up. Carry the value in the session profile next to the gains. Reject profiles whose gain exceeds about 2 output counts per raw count. Quantisation then stays invisible and the setting stays configurable, as AGENTS.md:131 requires.

**Attacks.** firmware/compact/src/pat.c:2-3 ('Diagnostic reads only. No bank switching ... or speculative surface tuning') and firmware/compact/README.md:104 (reset defaults assumed sufficient).

**Sources**

- PixArt PAT9125EL data sheet v1.2, Figure 8 and register table: https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PAT9125EL-TKITPAT9125EL-TKMT.pdf?ext=.pdf
- Zephyr upstream pat912x driver: https://raw.githubusercontent.com/zephyrproject-rtos/zephyr/main/drivers/input/input_pat912x.c
- C2 sensor code: firmware/compact/src/pat.c:9-14,43-65
- Prusa PAT9125 driver: https://raw.githubusercontent.com/prusa3d/Prusa-Firmware/MK3/Firmware/pat9125.cpp
- calculation: calculation

**Cheapest way to prove it wrong.** Read register 0x0D after reset on any PAT9125 breakout, or find a data sheet revision with a reset value other than 0x14. The arithmetic needs no hardware.

### PHY-7 · ring, puck, pair

**Narrowed, moderate, confidence 0.72.** Original claim, rated major: Pressing the key more than about 1.3 mm off centre while starting a drag tips the ring and the puck, because three feet give the smallest possible support area.

**Checked statement.** With three feet, a one-finger press more than about 1.3 mm (mu 0.30) to 2.7 mm (puck, mu 0.20) off centre while starting a drag rocks the puck up to about 2 deg before its rim catches. That is enough to open the seat switch or defocus a lensed sensor in mid-drag. The strapped ring is less exposed than the calculation implies.

**Refinement.** Prefer one continuous low-friction perimeter ring to six separate feet. On the puck use about 12 mm outer radius. On the ring use a 2 mm band around the 19.2 x 16.8 mm shoe. It gives the same stability, cannot rock on a mismatched foot, and spreads load on cloth (see PHY-M3). Adopt it with rim deletion, not before, because the current 30 um budget cannot tolerate an uneven ring.

**Attacks.** hardware/compact/MECHANICAL.md:166-180 (three skates at 90/210/330 degrees; edge-press ratios 0.12 ring and 0.22 puck, with no friction value compared).

**Sources**

- calculation: tipping with rim reaction: calculation
- Repo stability numbers, reproduced: hardware/compact/MECHANICAL.md:173-179
- Community mousepad friction measurements: https://docs.google.com/spreadsheets/d/1Ix0RN4WDgRIn9uSUMy2smG_vWR3FTnZHgNpumChfHM0/gviz/tq?tqx=out:csv
- calculation: foot layout: calculation

**Cheapest way to prove it wrong.** Print or carve a 28 x 15 mm disc weighted to 7 g, add three feet, and push from the top edge of a 7.2 mm target with one finger on a mousepad. If it slides without the far foot lifting (slip paper under it), the finding is wrong. Repeat with six feet.

### PHY-8 · puck, family

**Confirmed, major, confidence 0.72.** Original claim, rated major: The round puck turns freely under the finger and cannot sense it. A 20 degree turn sends a 500-pixel move 171 pixels off target.

**Checked statement.** The disc's heading can change at every lift and re-grip and nothing measures it. A 10-20 deg slip sends the first 500 px of a move 87-171 px off line, which users must correct by eye each time. The three grooves are the only cue. Slip size on a 28 mm disc is unmeasured.

**Refinement.** A keyed body and a re-aim gesture help, but a fixed oblong shape removes the puck's advantage for people who approach from any side or cannot turn it back. The finding dismisses sensing too early. A 6-axis IMU keeps integrating heading through lifts, which a second optical sensor cannot, so cursor axes can stay fixed to the desk whatever way the disc turns. Search-result listings showed LSM6DS3TR-C at about USD 0.86-1.55 for one (snippet only), within the puck's USD 11 margin. Zero the gyro bias whenever the puck is still, and keep the re-aim gesture for residual drift. Offer the oblong shell as a snap-on option. This needs an owner decision, because docs/ACTIVE-LANE-CHECKLIST.md:16-17 defers IMU hybrids.

**Attacks.** hardware/compact/MECHANICAL.md:48-51 and hardware/compact/README.md:21 (28 mm disc with three short grooves as the only heading cue).

**Sources**

- Kim et al., Optimal Sensor Position for a Computer Mouse, CHI 2020: https://arxiv.org/pdf/2001.03352
- Wikipedia, Apple USB Mouse: https://en.wikipedia.org/wiki/Hockey_puck_mouse
- SlashGear on the same mouse: https://www.slashgear.com/810251/why-people-couldnt-stand-apples/
- calculation: calculation

**Cheapest way to prove it wrong.** Give people a plain 28 x 15 mm disc with a marked arrow. Ask for ten lift-and-replace cycles with eyes on a screen, photographing the arrow each time. If heading spread stays under about 5 degrees standard deviation, the finding is weak.

### PHY-9 · ring, pen, puck, pair, family

**Confirmed, major, confidence 0.92.** Original claim, rated major: Every lift or contact bounce blanks the pointer for about 39-64 ms because the sensor is powered off and restarted.

**Checked statement.** Any seat opening, even 1 ms, blanks tracking for 42 ms before radio delay, and every normal lift costs 32 ms after touchdown. Both exceed the 20 ms rule on their own, and the motion made in that time is lost, not delayed. The repo excludes this from its latency target.

**Refinement.** Same direction. Add one safeguard: with the PAT9125, leaving the emitter on while lifted changes the exposure case, so the planned optical review must cover it. With an LED sensor this concern goes away. Make 'first motion after touchdown under 20 ms' and 'a break under 10 ms loses at most one report' host tests. The harness needed is a few lines around pf_tick and pf_fetch.

**Attacks.** firmware/compact/src/input.h:21-22 and firmware/compact/src/input.c:159-176 against the under-20 ms latency rule (AGENTS.md:90).

**Sources**

- C2 timing constants: firmware/compact/src/input.h:21-22
- C2 state machine: firmware/compact/src/input.c:95-103,159-176
- Polling fallback and radio interval: firmware/compact/README.md:74-83
- calculation: calculation
- PAW3204LU sleep current: https://bit-trade-one.co.jp/forUser/paw3204spec.pdf

**Cheapest way to prove it wrong.** Run the existing host tests on the C state machine with a 1 ms seat glitch during steady motion and count the time to the next accepted sample. If it is under 20 ms the finding is wrong. No hardware needed.

### PHY-10 · ring, pen, puck, family

**Narrowed, minor, confidence 0.8.** Original claim, rated moderate: The 3.00 mm gap sits exactly on the sensor's own step change, where counts per inch jump by about 22% and the speed rating triples.

**Checked statement.** The 3.00 mm nominal gap lies on the boundary the data sheet uses between its two specified regimes, 10 ips and about 80 CPI below against 30 ips and about 98 CPI above. Tolerances put units on either side. It costs nothing to move clear of it if the PAT9125 is kept. It is moot if the sensor changes.

**Refinement.** Use a worst-case minimum of 3.4 mm if the part stays. On the ring this moves pad height from 9.15 to about 9.75 mm, still within the roughly 10 mm budget in AGENTS.md:93.

**Attacks.** hardware/compact/MECHANICAL.md:94-98 (package face at 3.00 mm nominal) and hardware/compact/mechanics/optics.scad:3-5.

**Sources**

- PixArt PAT9125EL data sheet v1.2, Table 3, Figure 8 and Figure 9: https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PAT9125EL-TKITPAT9125EL-TKMT.pdf?ext=.pdf
- Repo height stack: hardware/compact/MECHANICAL.md:94-98
- calculation: calculation

**Cheapest way to prove it wrong.** A PixArt plot of CPI against distance showing a smooth curve through 2.8-3.4 mm rather than two regimes.

## Motor function and daily life

### HUM-1 · ring, puck, family

**Narrowed, major, confidence 0.75.** Original claim, rated fatal: The finger that steers the ring or puck must also press down on it, and that press will slide or tip the device before a click is registered.

**Checked statement.** For users with spastic, paretic or forceful presses, steering and clicking with the same finger on a low sled with worst-case tipping ratios of 0.12 (ring) and 0.22 (puck) will often move the cursor or rock the device during a click. Light, well-directed taps (about 2-3 deg off vertical, 0.7 N average) probably will not. A separate switch site should be the accessible default; the pulp key should be an option.

**Refinement.** Keep 'remote switch by default'. Drop the ring thumb-side wall key as the default for three reasons. (a) On a right index finger the thumb side is -X, which is the peel-away wing (ring.scad:166-168), so the key tail would cross the release side that MECHANICAL.md says must stay clear. (b) The attacker's own HUM-9 source reports that the 3 of 14 excluded participants failed because they could not move, or did not have, a thumb. (c) The key would sit on the part that must tear off in an emergency. Do not mount a 3.5 mm socket on the moving device either. A parked 13.9 g puck resists only about 0.03 N sideways (friction 0.2), so the cable would steer it, and BENCH-INPUT-COMPARISON.md:43 rejects steering by the cable. Use a thin flexible pigtail from J2 to a separately anchored inline 3.5 mm mono socket on the forearm, tray edge or cradle. Click rewind should be an option, not the default. Host pointer acceleration and screen-edge clamping mean one inverse report does not return the cursor to where it was. Cheaper first steps are to freeze motion from the first contact edge until travel exceeds a set distance, and to use a wider skate base on the puck.

**Attacks.** Local recessed primary key under the pointing finger is the default click (hardware/compact/README.md:16, mechanics/ring.scad key at seat centre, puck top key). docs/COMBINATORICS.md:843-845 claims 'no accidental clicks during cursor movement (the click is on a different finger from the cursor)', but its own role table gives ring 1 both cursor and left click.

**Sources**

- Repo mechanics: hardware/compact/MECHANICAL.md:172-178
- Enders & Seo 2015, Exp Brain Res (11 stroke, 11 control; power grip, so analogous rather than identical to a fingertip press): https://pubmed.ncbi.nlm.nih.gov/25795079/
- Irwin & Sesto 2012, Applied Ergonomics (37 with motor control disability, 15 without): https://pubmed.ncbi.nlm.nih.gov/22483677/
- Trewin PhD thesis 1998, sections 4.6.2 and 4.6.4 (20 with motor disabilities, 6 controls): https://era.ed.ac.uk/bitstreams/fd373214-6613-4dde-abeb-cb96ffb8d110/download p.97-99
- MacKenzie, Sellen, Buxton CHI 1991 (12 able-bodied): https://www.yorku.ca/mack/CHI91.html
- Slip estimate: calculation

**Cheapest way to prove it wrong.** No electronics: a 28 mm and a ring-footprint block at key height on three low-friction dots over carbon paper, pressed 50 times with a cheap force-indicating key. If median slip at 1-2 N is under 0.05 mm with no tipping, this is wrong.

### HUM-2 · ring, pen, puck, pair, family

**Confirmed, fatal, confidence 0.8.** Original claim, rated fatal: To recharge, the user must open the case and unplug a connector 1.4 mm high and 4.3 mm wide, about every 3 to 13 days, with no warning and no pointer while it charges.

**Checked statement.** As drawn, a person with one usable hand, weak pinch, tremor or low vision cannot recharge any C2 device alone, and at the requested radio settings must do so about every 2-7 days with no warning. This blocks independent daily use in all three forms before pointing quality matters.

**Refinement.** First cut the cadence at zero cost. Set preferred peripheral latency to about 30 at 15 ms. The device can still transmit at the next event when it moves, and my estimate rises from 4-7 days to 11-14 days. Add system-off with wake on seat, plus a battery service and an audible low warning. Then add the drop-in cradle with these changes. Put the contacts on the fixed cup, not the removable lid, so no contact spans a joint. Keep PACK+ disconnected at the pads until the cradle is detected, because sweat and metal will bridge bare pads. Sense temperature with an on-board thermistor beside the cell instead of a three-wire pack, which would lose multi-source supply. Have it reviewed, because it reverses the 'never charge a fitted pack' rule. The cradle does not solve 'no pointer while it charges', so specify overnight charging. Budget conflict: the attacker's own ring additions sum to 0.45-1.20 USD (HUM-1 0-0.35, HUM-2 0.15-0.40, HUM-5 0.30-0.45) against 0.68 remaining, and SOURCING.md shows that wire at USD 1/m alone leaves 0.08. On the ring, choose the cradle first and leave the second membrane off.

**Attacks.** No on-board charging; removable protected pack on a JST ACH pair; 'no battery gauge or manual electronic power switch. Disconnect at J1 for storage or service' (hardware/compact/ELECTRICAL.md:86-87); access by peeling the seam strip, lifting the lid within switch slack and supporting the tray (hardware/compact/MECHANICAL.md:311-318).

**Sources**

- Repo: hardware/compact/ELECTRICAL.md:86-87; hardware/compact/MECHANICAL.md:311-318; firmware/compact/prj.conf:15-17
- JST ACH datasheet: https://www.farnell.com/datasheets/91634.pdf
- Hearing Review dexterity study (n=50, none with dexterity problems, simulation gloves; manufacturer-linked): https://hearingreview.com/inside-hearing/research/rechargeable-batteries-study-time-savings-ease-use
- Scoping review figure reported by AudiologyOnline: https://www.audiologyonline.com/articles/resound-universal-design-makes-custom-28463
- Phillips & Zhao 1993 (n=227) and a review of computer access: https://pubmed.ncbi.nlm.nih.gov/10171664/ and https://pmc.ncbi.nlm.nih.gov/articles/PMC2788505
- Charge interval: calculation

**Cheapest way to prove it wrong.** Printed case, inert pack gauge and a real ACH pair, no power. Ten one-handed or gloved able-bodied attempts at the full open, unplug, replug, close cycle. If 9 of 10 finish without help or wire damage, this is wrong.

### HUM-3 · ring, pair

**Narrowed, moderate, confidence 0.75.** Original claim, rated major: The only way to stop the cursor is to lift the finger, and finger extension is the movement many of these hands have lost.

**Checked statement.** The ring has no way to pause pointing or clear a fault except by unloading the hand from the surface. That excludes people whose arm and hand cannot unload on demand, and leaves resting tremor steering the cursor. A stop that needs no lift is required.

**Refinement.** Do not make the 400 ms parking brake a default. People with bradykinesia or weakness pause mid-approach, and 1-2 mm of dead travel then blocks the final fine correction, which is the hardest part of pointing. Ship it off by default with a per-person distance. Make tap-to-freeze on the second input (HUM-5) the main stop. Clear faults on key release plus rail-off time, with no lift needed, but only after the optical safety reviewer accepts re-arming with the seat closed. Contraindicate by function, not diagnosis: 'cannot unload the hand from the table on demand, by any joint'.

**Attacks.** Seat contact as the on/off for motion: lifting the ring is the clutch, the rest state and the fault recovery ('Both contacts must open to recover', firmware/compact/README.md; input.c PF_READY/PF_FAULT paths). docs/ACCESSIBILITY-RESEARCH.md:544 lists hemiparesis only as 'use with caution'.

**Sources**

- Barry, Kamper et al. 2022, Top Stroke Rehabil (n=95, Chedoke hand stage 2-3): https://pubmed.ncbi.nlm.nih.gov/33657985/
- Kamper et al. 2006, Arch Phys Med Rehabil (n=30): https://pubmed.ncbi.nlm.nih.gov/16935065/
- Findlater et al. CHI 2017 (16 with, 16 without motor impairments): https://makeabilitylab.cs.washington.edu/media/publications/Findlater_ComparingTouchscreenAndMouseInputPerformanceByPeopleWithAndWithoutUpperBodyMotorImpairments_CHI2017.pdf
- Firmware: firmware/compact/src/input.c (pf_tick) and input.h:21-22
- Puck self-weight: calculation

**Cheapest way to prove it wrong.** Paper: ask two or three hand therapists whether clients they would consider for this can raise and hold the index finger for 5 s, 50 times. If most of the intended hemiparetic group can, this is wrong for them.

### HUM-4 · ring, puck, pen, pair

**Narrowed, major, confidence 0.82.** Original claim, rated major: The ring needs arm movement to work, and as coded one sensor count is a quarter of a millimetre, so finger-only users cannot steer it.

**Checked statement.** With the current driver the sensor runs at about 100 cpi (0.25 mm per count), which makes every C2 form coarse. The strapped ring also allows only a few millimetres of fore-aft finger-only travel before it tilts, so the ring needs arm movement. The published claim must say so.

**Refinement.** The register write as proposed would silently fail or be unreliable. RES_X and RES_Y sit behind Write_Protect (0x09, reset 0x00). Both the Zephyr driver and the Prusa code write 0x5A to 0x09 first, then 0x0D and 0x0E, then restore 0x00. Read back and fault on mismatch after every head power-up. The sheet warns that cpi can be lower than set below 3 mm, so calibrate per unit. Keep the heel or forearm glide, but do not declare finger-only steering unsupported across the family. The loose puck lets the finger change pitch freely in its dish, so at 1275 cpi a 10 mm finger stroke gives about 500 counts and needs a gain of only about 3.8 for 1920 px. Make high-resolution puck the finger-only candidate and mark only the strapped ring as arm-driven. See HUM-M2 for who is lost otherwise.

**Attacks.** Primary claim is 'A user with limited wrist mobility can browse, click, drag, and scroll' (docs/GO-NO-GO-RUBRIC.md:67; docs/ACTIVE-LANE-CHECKLIST.md:8) because the ring 'requires only lateral drag force, not grip force or wrist movement' (docs/ACCESSIBILITY-RESEARCH.md:503-504). Firmware does 'register reads only' and relies on reset defaults (firmware/compact/README.md; src/pat.c:2-3).

**Sources**

- Balakrishnan & MacKenzie CHI 1997 (10 able-bodied, 45,000 trials, left-right finger movement): https://www.dgp.toronto.edu/~ravin/papers/chi97_limb_study.pdf
- PAT9125EL datasheet v1.2 register table: https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PAT9125EL-TKITPAT9125EL-TKMT.pdf?ext=.pdf p.12
- Zephyr PAT912x binding and driver: https://docs.zephyrproject.org/latest/build/dts/api/bindings/input/pixart,pat912x.html
- Repo: firmware/compact/src/pat.c:2-3; hardware/compact/MECHANICAL.md tilt table
- Finger kinematics and screen coverage: calculation

**Cheapest way to prove it wrong.** Resolution: a register read-back on any PAT9125 board or the vendor's register notes. Geometry: tape a 9 mm spacer under one fingertip, brace the wrist, and measure how far the spacer slides before it rocks. Over 20 mm flat would refute it.

### HUM-5 · ring, pen, puck, pair

**Narrowed, major, confidence 0.85.** Original claim, rated major: One button is not enough: dragging is the task motor-impaired users rate hardest, and the design offers no drag lock, scroll or right click.

**Checked statement.** A single hold-to-drag primary with no scroll, secondary click or latch is not a complete pointer for motor-impaired users, and it leaves them the one operation they rate hardest. A second passive input belongs in the first board revision, not after the ring pair.

**Refinement.** Adopt the second input (J5 with the same series and pull-up network). Latch and mode cycling need state feedback. C2 has no light, sounder or haptic part, so a user could not tell a latched drag from a normal state and would meet a 'stuck button'. Fit the indicator in HUM-M1 before any latch ships. Do not rely on tapping the second switch while the primary is held, since that needs two simultaneous reliable movements. Use tap second = arm latch, next primary press = latched drag, any later press = release. Auto-release on link loss and when the device is put in its cradle. On the ring fit only the land and passives (about USD 0.05) and take the switch itself as an external accessory, to stay under USD 15.

**Attacks.** 'Only primary, signed relative X and Y are generated. Wheel and other buttons stay zero' (firmware/compact/README.md). Scrolling is deferred until one control works (docs/ACTIVE-LANE-CHECKLIST.md:8-11). Single-ring fallback is 'long-press for right click' (docs/COMBINATORICS.md:912).

**Sources**

- Trewin PhD thesis 1998, section 4.6.4 (20 with motor disabilities, 6 controls): https://era.ed.ac.uk/bitstreams/fd373214-6613-4dde-abeb-cb96ffb8d110/download p.98-99
- Sesto, Irwin et al. 2012, Human Factors (n=52): https://pubmed.ncbi.nlm.nih.gov/22768644/
- Repo wiring: hardware/compact/ELECTRICAL.md:56
- Pair cost: calculation

**Cheapest way to prove it wrong.** No hardware: a familiar mouse and a drag-lock setting in a desktop OS, comparing hold-drag with latched drag for a few users who find dragging hard. If success does not improve, this is wrong.

### HUM-6 · ring, pen, puck

**Narrowed, major, confidence 0.82.** Original claim, rated major: The tremor plan would leave most of the shake in the cursor while breaking the latency limit, and weighting the pen is not supported by the evidence.

**Checked statement.** The published smoothing profiles for essential tremor remove too little tremor for their delay and break the latency rule in the severe case. The backlash filter helps resting tremor (mostly Parkinson's) but does almost nothing for tremor during movement. The claim that a pen-weight device steadies tremor is unproven at that mass; load effects are shown for essential tremor at much larger wrist loads and not for Parkinson's.

**Refinement.** Remove the fixed-alpha profiles, but do not leave essential tremor with backlash only. Use two separate, opt-in stages: backlash in micrometres (0-4 mm, 16-bit state) for rest, and a speed-adaptive low-pass (strong when slow, open when fast) for movement. In my run one setting of that kind left 21-52% of a 5 Hz tremor from rest to 30 mm/s, at a cost of roughly 60-130 ms lag. No simple causal filter removes 5 Hz tremor within 20 ms, so state the rule honestly: under 20 ms applies to the unfiltered path, and chosen smoothing is shown to the user with its lag. Tuning must be by time constant, not alpha. For weight, make no claim and offer an optional removable mass to try per person. Bridge seat gaps only by keeping the position reference; do not shorten the off time without optical review.

**Attacks.** Essential tremor is called the 'primary target population' for firmware filtering, using a moving average of alpha 0.6/0.3/0.15 (docs/ACCESSIBILITY-RESEARCH.md:84-98, 291-300, 347-360). 'Added weight stabilizes tremor' (docs/WAND-COMPETITIVE.md:172-175; also docs/POWERPEN-SPEC.md:32 and docs/POWERPUCK-SPEC.md:560-561).

**Sources**

- Filter response: calculation
- Backlash versus average simulation, 5 Hz, 0.5 mm amplitude, 8 ms poll: calculation
- C2 constants: firmware/compact/src/input.h:20-22
- Meshack & Norman 2002, Clin Rehabil (n=16): https://pubmed.ncbi.nlm.nih.gov/12194619/
- McGruder et al. 2003 (n=5): https://pubmed.ncbi.nlm.nih.gov/14527112/
- Zhang et al. 2017 (25 PD, 20 ET): https://pubmed.ncbi.nlm.nih.gov/28884038/

**Cheapest way to prove it wrong.** Replay any public mouse trace set from users with motor impairments through both filters on a computer. If the moving average reaches targets with fewer errors at under 20 ms added delay, this is wrong.

### HUM-7 · family, ring

**Narrowed, major, confidence 0.9.** Original claim, rated major: The accessibility research file misattributes key studies, and one of them contradicts the population decision it is used to support.

**Checked statement.** At least five entries in the accessibility file point to the wrong authors, journal or study, two more are cited wrongly in the text but correctly in the references, and the claim that tremor severity poorly predicts function is untraceable and contradicted by Norman et al. 2011. The per-population viability rows rest on pinch force, which does not measure this task.

**Refinement.** Correct the entries, delete untraceable numbers and add the title-to-identifier check, but do not swap one blanket label for another. Dropping local-key profiles for all C6 and C7 is not supported by Harvey, who found high function overall. Replace diagnosis rows with observable screening questions, and add one the attacker omitted: 'can you slide your resting forearm 5 cm?' (see HUM-M2). Correct the tremor-severity statement with Norman 2011. Note that Seferian 2015 also exists as a different paper (PLoS One 10(2):e0113999, 53 non-ambulant DMD patients).

**Attacks.** docs/ACCESSIBILITY-RESEARCH.md, which 'exists to make that rule concrete and testable' and sets click force, viability and profiles per population.

**Sources**

- Harvey et al. 2001, Spinal Cord (47 patients, 81 hands): https://pubmed.ncbi.nlm.nih.gov/11224013/
- Decostre et al. 2024 (n=168): https://pmc.ncbi.nlm.nih.gov/articles/PMC11307056/
- Sugiyama et al.: https://pubmed.ncbi.nlm.nih.gov/37277918/
- Haubenberger et al. 2011: https://pubmed.ncbi.nlm.nih.gov/21714004/
- Bani hashem et al. 2014: https://api.crossref.org (DOI 10.1080/10400435.2013.845271)
- Mateo et al. 2013 and 2015; Veluvolu & Ang 2011: https://pubmed.ncbi.nlm.nih.gov/22945744/ ; https://pubmed.ncbi.nlm.nih.gov/25637224/ ; https://pubmed.ncbi.nlm.nih.gov/22163783/

**Cheapest way to prove it wrong.** Look up the identifiers above. Any one that resolves as the file states refutes that item.

### HUM-8 · ring, pair

**Narrowed, major, confidence 0.82.** Original claim, rated major: The ring opens only on its left side, so a left-hand wearer cannot reach the release with their own thumb, and two default rings do not fit side by side.

**Checked statement.** The ring exists in one handedness only. For a left-hand wearer, or on a middle finger, the emergency release faces a neighbouring finger and may be out of reach of the wearer's own thumb, which is a safety and access defect. Two 22.6 mm wide rings on adjacent fingers have almost no sideways clearance, so one will disturb the other during lateral steering.

**Refinement.** Add the hand parameter, but it is not a print-only change. J3 is central, while J2 sits 5.15 mm to the +X side of the ring board, so a mirrored ring needs the key pair to cross under the board near the J4 pads and exit on the other side. Either re-route and re-run the clash check, or move J2 to the centreline while the board is still paper. Do not make index the only supported finger. BENCH-INPUT-COMPARISON.md:45 lets the participant choose side and digit, and people with missing or contracted fingers need that. Make index the default and let the tab side be chosen independently of finger and hand. Dropping two same-hand rings as the family paradigm is reasonable.

**Attacks.** 'The left side peels away independently' (hardware/compact/mechanics/ring.scad:3) with the loom fixed on the right; 'Verify the peel tab is reachable from the desired side' (hardware/compact/MECHANICAL.md:289); canonical pair on middle and index fingers (docs/COMBINATORICS.md, canonical setup).

**Sources**

- Repo CAD: hardware/compact/mechanics/ring.scad:2-3, 157-175, 187-192; mechanics/compact.scad (no hand parameter)
- Repo dimensions: hardware/compact/MECHANICAL.md:34-35
- Zatsiorsky, Li, Latash 2000 (n=10 healthy): https://pubmed.ncbi.nlm.nih.gov/10766271/
- Li et al. 2003, Clin Neurophysiol (16 stroke, 16 control): https://pubmed.ncbi.nlm.nih.gov/12948793/

**Cheapest way to prove it wrong.** Render the ring for a left index finger and point to the tab, or cut two 22.6 mm wide card blocks and hold them on adjacent fingertips while resting the hand.

### HUM-9 · family, ring, pen, puck, pair

**Narrowed, major, confidence 0.65.** Original claim, rated major: The ring-first order is backwards: evidence favours a loose puck with a separate switch first, a pen second, and the ring only for a narrow group.

**Checked statement.** No evidence supports the ring as the default first product. It asks the user for more abilities than the loose puck (donning, release, unloading to stop, one finger for steering and pressing) and has the least budget margin. A loose puck with a separate switch is the better first test, chiefly on task analysis, not on comparative data. The evidence does not settle whether pen or ring comes second.

**Refinement.** Lead with one optical core plus interchangeable tops, not a single larger puck: (a) 28-32 mm dish for finger-only users at high resolution, (b) palm or fist top, (c) an open, unstrapped finger cup that gives the ring's gesture with no donning and leaves the finger free. All three need a non-round outline (HUM-M3) and a separate switch. Decide second place by the A/B/C/D comparison already written, with the person's own mouse plus an added switch as the control. Keep the ring for users who show in that test that a loose device gets lost and who can put it on and release it alone. Test tops as inert shapes before changing boards.

**Attacks.** 'A usable ring remains the first product goal' (docs/ACTIVE-LANE-CHECKLIST.md:8-11). 'A user who can't grip anything uses the ring' (docs/WAND-COMPETITIVE.md, final section).

**Sources**

- Vatavu & Ungurean CHI 2022 (14 of 28 with upper-body motor impairments; ring was a touch surface, not a pointer): https://mintviz.usv.ro/publications/2022.CHI.pdf
- Wobbrock & Gajos 2008 (8 motor-impaired): https://faculty.washington.edu/wobbrock/pubs/taccess-08.pdf Fig. 3, Tables I and II
- Trewin thesis 1998: https://era.ed.ac.uk/bitstreams/fd373214-6613-4dde-abeb-cb96ffb8d110/download p.92
- Balakrishnan & MacKenzie 1997 (10 able-bodied): https://www.dgp.toronto.edu/~ravin/papers/chi97_limb_study.pdf
- Repo cost: scripts/compact_cost.py output

**Cheapest way to prove it wrong.** Unpowered shapes: show 5-8 people with varied impairments a dummy puck, fist puck, pen and ring beside their current device and ask which they can pick up, position, press and put away alone. If most choose the ring, this is wrong. Needs the project's own consent rules first.

## Electrical, firmware, cost and supply

### BLD-1 · ring, pen, puck, pair, family

**Narrowed, major, confidence 0.85.** Original claim, rated fatal: Re-powering the sensor on every seat closure costs about 35 ms per touch and turns hand tremor into a cursor that drops 20 to 60 percent of motion.

**Checked statement.** Any seat opening, even 3 ms long, costs about 34 ms of dead time and discards pending motion. If tremor opens the contact once per cycle, delivered cursor motion at 60 mm/s falls to about 79% at 4 Hz, 60% at 8 Hz and 47% at 10 Hz. The repo's own tilt table (30 um lost at 0.39 degrees on the ring, 0.21 degrees on the puck) makes that plausible. Loss on ordinary start-from-rest reposition strokes is only about 0.3 to 4%.

**Refinement.** Three faults in the proposal. (a) It drops the rail after longer idle and also deletes U3, but U3 is the only part that can drop the rail. (b) Reporting for 20-30 ms after an open edge leaks lift motion: 30 ms at 60 mm/s is 1.8 mm, about 71 counts at 1000 CPI, and the sensor's published depth of field on steel reaches 30 mm, so it can keep tracking while lifted. (c) It removes the fault-limiting parts before the optical review. Better: keep U3 and R2. On an open edge, stop sending but keep accumulating into a hold buffer. If the seat re-closes within about 30 ms, release the buffer. Otherwise discard it. That avoids both the tremor loss and the lift leak. Keep the rail on for a short bounded time after a lift, then use software power-down (register 0x06 bit 3, as in the Zephyr driver), then the rail. Allow this only in the pointer image after the assembled-aperture review passes. Log seat bounces per minute. BOM delta 0.

**Attacks.** The seat contact hard-gates sensor power. Any edge drops the rail, then 16 ms dark, 6 ms seat debounce, 25 ms settle, ID reads and a discarded sample must pass. firmware/compact/src/input.h:21-22, src/input.c pf_tick/pf_fetch, src/main.c changed(), hardware/compact/README.md (rim closes seat before optics).

**Sources**

- Simulation of real firmware core (scratch harness scratch calculation, not kept, compiled with unmodified input.c and pat.c): calculation
- Repo firmware constants: firmware/compact/src/input.h:21-22
- Repo mechanics: hardware/compact/MECHANICAL.md:116 and :156
- PixArt PAT9125EL data sheet v1.2: https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PAT9125EL-TKITPAT9125EL-TKMT.pdf?ext=.pdf
- Essential tremor review: https://pmc.ncbi.nlm.nih.gov/articles/PMC6214818

**Cheapest way to prove it wrong.** Tape a printed rim and conductive cap mock-up to a hand and log dry contact opens with a multimeter or microcontroller while a user with tremor slides it, no optics fitted. If there are no opens under 100 ms during sliding, the tremor half falls. The 35 ms per-lift loss needs only the host test.

### BLD-2 · ring, pen, puck, pair, family

**Narrowed, major, confidence 0.8.** Original claim, rated fatal: The removable, externally charged cell must be unplugged roughly every two to three days, by people who often cannot do it, and a normal hobby charger exceeds the cell's charge limit.

**Checked statement.** As configured (LDO mode, no peripheral latency) the 70 mAh cell lasts roughly 2-4 days. Each recharge then needs a fine two-handed task that many target users cannot do alone. Firmware can stretch the interval to a week or more, but a daily-use device still needs a charging path that does not involve unplugging J1.

**Refinement.** The proposal adds USD 0.75-0.90 to a ring with only 0.6839 left, so it breaks the USD 15 ceiling. It also puts raw cell contacts on a worn device without mentioning reverse blocking. Better: put the charger IC in the cradle, set to about 14 mA. SOURCING.md:33-35 already tracks an external charger outside the fitted ceiling. The device gets only two recessed pads and a series blocking diode or P-FET, so worn contacts are never live. My estimate is +0.10 to +0.20 per device, keeping the ring near 14.5 at repo prices. A Schottky drop ends charge around 3.9-4.0 V, which costs some capacity and slows ageing. Make the cradle size-adjustable for 14-26 mm rings, and have firmware hold the optics off while docked. Do DC/DC and peripheral latency first because they are free. Keep J1 for repair.

**Attacks.** Direct BLE with no on-board charging and a removable 18.5 x 12.6 x 4.4 mm pack on a JST ACH plug. hardware/compact/ELECTRICAL.md:86-87, MECHANICAL.md:312-316, BRINGUP.md (Never charge a fitted pack), hardware/compact/mechanics/boards.scad:11.

**Sources**

- Nordic current measurement guide: https://devzone.nordicsemi.com/tutorials/29/current-measurement-guide-measuring-current-with-n/
- nRF52832 Product Specification v1.1: https://docs.arduino.cc/resources/datasheets/nRF52832_PS_v1.1.pdf (section 23.15.2)
- Zephyr v4.4.3 nrf52832.dtsi: https://raw.githubusercontent.com/zephyrproject-rtos/zephyr/v4.4.3/dts/arm/nordic/nrf52832.dtsi line 107
- Repo config: firmware/compact/prj.conf:15-17
- 401215 cell data sheet cited by the repo: https://www.fpbattery.com/wp-content/uploads/2024/06/fpbattery-401215-3.7V-70mAh-Lithium-Polymer-Battery-Specification.pdf
- Adafruit 100 mAh cell page: https://www.adafruit.com/product/1570
- McCormack and Fortnum 2013 scoping review: https://pmc.ncbi.nlm.nih.gov/articles/PMC3665209/
- JST ACH series sheet: https://www.jst-mfg.com/product/pdf/eng/eACH.pdf
- Repo service text: hardware/compact/MECHANICAL.md:312-318

**Cheapest way to prove it wrong.** Ask five target users to unplug and replug an unpowered ACH dummy inside a printed tray, one-handed and unaided. If all succeed repeatedly, the burden argument weakens. For the energy half, a nRF52832 dev board running this image on a power profiler under 1.5 mA linked-and-moving would refute it.

### BLD-3 · ring, pen, puck, pair, family

**Confirmed, major, confidence 0.96.** Original claim, rated major: The firmware never writes the sensor's resolution registers, so all three devices would track at 100 counts per inch, or about 80 inside 3 mm.

**Checked statement.** At reset defaults the sensor reports about 100 counts per inch, or about 80 below 3 mm on steel. One count is 0.25-0.32 mm of hand travel, a 25 mm range yields under 100 steps, and the calibration tool would accept it.

**Refinement.** Writing 0x5A, RES_X and RES_Y, reading them back and adding a counts-per-mm acceptance line is right, at zero cost. Repeat the writes after every rail cycle. Two changes. (1) Do not enable Sleep1/2 unconditionally. The sheet bases them on 32 ms and 128 ms sampling periods, so the first movement after a pause could exceed the 20 ms limit, which hurts people who move, pause and correct. Allow sleep only after the seat has been open or the device still for seconds, and force run mode while seated and recently moving. (2) Do not simply raise the nominal face to 3.5 mm. That changes the rim, switch stack and ring height, and the return from diffuse surfaces may weaken with distance. First measure scale against gap from 2.5 to 4.0 mm on wood and paper, then set the datum.

**Attacks.** pat.c performs register reads only and leaves sufficiency of reset defaults as an open supplier question. firmware/compact/README.md:99-105, src/pat.c header. MECHANICAL.md:95 puts the sensor face at 3.00 mm.

**Sources**

- PixArt PAT9125EL data sheet v1.2, register list and Figure 8: https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PAT9125EL-TKITPAT9125EL-TKMT.pdf?ext=.pdf (p.8, p.12)
- Zephyr v4.4.3 driver input_pat912x.c: https://raw.githubusercontent.com/zephyrproject-rtos/zephyr/v4.4.3/drivers/input/input_pat912x.c lines 51-54, 161-162
- Prusa firmware cited by the repo as precedent: https://raw.githubusercontent.com/prusa3d/Prusa-Firmware/MK3/Firmware/pat9125.cpp
- Repo reader: firmware/compact/src/pat.c
- Quantization: calculation

**Cheapest way to prove it wrong.** Read p.8 and p.12 of the data sheet. A supplier statement that register value 20 is not 100 CPI, or a move of 25.4 mm on any PAT9125 breakout at reset returning several hundred counts, would refute it.

### BLD-4 · ring, pen, puck, pair, family

**Confirmed, major, confidence 0.9.** Original claim, rated major: One-report-in-flight firmware sends a report only every second BLE interval, so continuous-motion lag breaks the 20 ms rule at 11.25 and 15 ms.

**Checked statement.** Because only one report may be outstanding, continuous motion is reported every second connection event. Mean added lag is about 12.5, 20 and 27.5 ms at 7.5, 11.25 and 15 ms, before sensor frame, host stack and display. The 15 ms default in AGENTS.md cannot meet the 20 ms rule with this link code.

**Refinement.** Keep two reports in flight plus a sensor read about 2.5 ms before each anchor. By calculation that gives a maximum age near 17.5 ms at a 15 ms interval, so 15 ms passes. Drop the idea of marking 15 ms hosts out of spec: Apple's published guidelines set 15 ms as the general minimum, so it would brand compliant phones and tablets as failures. In the open Zephyr controller the anchor can be estimated from the time of the sent callback. Do not move to 400 kHz as drawn. The nRF52832 has a published 400 kHz TWIM timing anomaly (390 kHz workaround, snippet only). The 300 ns rise limit with 4.7 k pull-ups allows only about 75 pF, while ELECTRICAL.md's example uses 180 pF. Stronger pull-ups would worsen BLD-8. Use one burst read of registers 0x02-0x04 at 100 kHz instead.

**Attacks.** Only one notification can be outstanding, at a preferred interval of 7.5-15 ms. firmware/compact/src/link.c (static busy flag, pf_offer atomic_cas at :241), prj.conf:15-17, AGENTS.md BLE HID latency < 20ms.

**Sources**

- Nordic nRF Desktop HID Service module: https://nrfconnectdocs.nordicsemi.com/addons/addon-hid/latest/applications/nrf_desktop/doc/hids.html
- Nordic support engineer: https://devzone.nordicsemi.com/f/nordic-q-a/29159/radio-notifications-and-relationship-with-ble_gatts_evt_write-and-ble_gatts_evt_hvn_tx_complete
- Zephyr v4.4.3 host: https://raw.githubusercontent.com/zephyrproject-rtos/zephyr/v4.4.3/subsys/bluetooth/host/hci_core.c (hci_num_completed_packets)
- Simulation of real input.c and pat.c with link model: calculation
- Repo gate: docs/GO-NO-GO-RUBRIC.md:105

**Cheapest way to prove it wrong.** Log connection-event counts and HID notifications on any nRF52832 dev board running pf_offer with constant synthetic motion. If a report arrives on every connection event, this finding is wrong.

### BLD-5 · ring, pen, puck, pair, family

**Narrowed, major, confidence 0.85.** Original claim, rated major: With no bonding, no battery reading and no indicator, every cell swap or dropout can leave a user needing a second pointer to get this one back.

**Checked statement.** The boards as drawn cannot report cell state or show any status, because no net carries pack voltage to an ADC and there is no indicator. That needs fixing before artwork is ordered. The no-bond, reset-on-stall and 30 s limits are declared bench guards, but there is no written requirement that they be removed before a pointer is offered to a person who has no other pointer.

**Refinement.** The VIN divider into pin 9 is good and cheap. Do not put the LED on pin 6 or 7: they are P0.10 and P0.09, the nRF52832 NFC pins by factory default, and need a UICR change before they work as GPIO. Use pin 2 (P0.27), or P0.28/P0.29 once BLD-8 frees them. A static LED meets the low-frequency limit there. An LED alone excludes blind and low-vision users, so also expose the standard Battery Service so the host can announce it. Sample VIN with the radio off and debounce the warning. Write an explicit gate: no human pointer session until bonding, reconnect after host sleep and stall recovery without reset all pass on a host.

**Attacks.** No saved bonds, a new calibration profile in every session, no battery gauge. firmware/compact/README.md:68-70 and Calibration section, prj.conf:14 CONFIG_BT_BONDABLE=n, link.c:183-230 and :340-345, hardware/compact/ELECTRICAL.md:86, parts.csv (no LED, no VIN sense).

**Sources**

- BlueZ HOGP PICS (HID Device role): https://hadess.github.io/bluez/hogp-pics.html
- Repo link layer: firmware/compact/src/link.c:207-230, :340-345
- Repo config: firmware/compact/prj.conf:14
- Repo electrical: hardware/compact/ELECTRICAL.md:86-87
- Repo guard logic: firmware/compact/src/input.c:154, :167
- MS50SFA data sheet: https://store.minewsemi.com/wp-content/uploads/2024/03/MS50SFA-nRF52832_Datasheet_K_EN.pdf (p.6)

**Cheapest way to prove it wrong.** Pair the pointer image with one host, sleep and wake that host, and see whether the cursor works again without opening Bluetooth settings. If it reconnects unaided with BONDABLE=n, the core claim falls.

### BLD-6 · ring, pair

**Narrowed, major, confidence 0.88.** Original claim, rated major: The ring does not meet USD 15 at any public one-off cell price, and the specified pack cannot be bought or home-crimped.

**Checked statement.** At every public single-unit price I could find for a protected cell of about 60-100 mAh (4.95 to 5.95), the ring costs at least USD 16.47 even with the hopeful 2.65 sensor. The ring needs a pack at or under USD 3.48, or pack plus sensor at or under 6.13. None of those cells fits the 18.5 x 12.6 x 4.4 mm bay with an ACH plug as sold.

**Refinement.** Leading with the puck is right and fits the existing rule that each form is decided separately. Do not redraw the ring around one TinyCircuits pack: it is a single vendor, sold out at its maker, and 5 mm thick, which adds height over the finger. Specify a bay for a generic cell size with at least two makers, and accept either a JST SH pigtail or an ACH plug made from stocked pre-crimped leads. Set the purchase gate at pack <= 3.48 at quantity 1 to 10 with a stated protection circuit. If that fails, hold the ring as over ceiling. Do not recover the gap by deleting U3 and R2, which protect the sensor rail during an unresolved optical review.

**Attacks.** Ring fitted cost USD 14.3161 with a 2.80 pack and a 2.65 sensor. hardware/compact/SOURCING.md cost table, materials.csv:2-3, scripts/compact_cost.py.

**Sources**

- DigiKey TinyCircuits ASR00011: https://www.digikey.com/en/products/detail/tinycircuits/ASR00011/8680975
- Adafruit 1570: https://www.adafruit.com/product/1570
- Ampul 401215 60 mAh: https://ampul.eu/en/battery/4074-li-pol-battery-60mah-37v-401215
- UTSource sensor listing (broker): https://www.utsource.net/itm/p/9381659.html
- JST ACH series sheet: https://www.jst-mfg.com/product/pdf/eng/eACH.pdf
- Repo pack gauge: hardware/compact/mechanics/boards.scad:11
- Recomputed totals: calculation

**Cheapest way to prove it wrong.** One written quote for 1 and 10 pieces of a protected cell within 18.5 x 12.6 x 4.4 mm, ACH-terminated, at or under 2.80, together with a traceable sensor offer at or under 3.33.

### BLD-7 · ring, pen, puck, pair, family

**Narrowed, moderate, confidence 0.75.** Original claim, rated moderate: The tracking sensor has only broker supply in my searches, and the tip wiring locks out its SPI twin and every sensor that needs a chip select.

**Checked statement.** The sensor is single-maker and quote-only, with no public in-stock one-off price found from a mainstream distributor. Its sheet recommends hermetic or enclosed use, which C2's open aperture is not. Tying pin 8 to ground on the tip also excludes the SPI version of the same chip.

**Refinement.** Do not drop SEAT. The sensor's published range on steel is 1 to 30 mm, so frame data may still show tracking well after a lift, and without the contact a lift-and-return stroke could drag the cursor back. Repositioning by lifting is essential for people with small reach. Keep the six wires and SEAT, and give up IRQ_N instead. Let conductor 5 carry IRQ_N for the I2C part or NCS for the SPI part, chosen by one 0 ohm link on the tip. BLD-4 already moves to a timed read before each radio event, so the interrupt is not needed. Cost is under USD 0.01. Then prototype one alternate tip using a lensed mouse sensor whose lens closes the opening, on the pen or puck where USD 9-11 of margin exists. Ask PixArt or EPS in writing about open-surface use and a cover window before committing to the PAT9125.

**Attacks.** Use only the I2C PAT9125EL-TKIT and exclude the SPI TKMT. hardware/compact/ELECTRICAL.md Optical package section, SOURCING.md evidence table, J3 pinout HEAD GND SCL SDA IRQ_N SEAT in parts.csv.

**Sources**

- UTSource listing: https://www.utsource.net/itm/p/9381659.html
- PixArt data sheet v1.2: https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PAT9125EL-TKITPAT9125EL-TKMT.pdf?ext=.pdf
- Repo pin table: hardware/compact/parts.csv (U5 and J3 rows)
- Zephyr v4.4.3 bindings: https://raw.githubusercontent.com/zephyrproject-rtos/zephyr/v4.4.3/dts/bindings/input/pixart,pmw3610.yaml and pixart,paw32xx.yaml
- 21 CFR 1002.1 Table 1 and 1040.10(a): https://www.law.cornell.edu/cfr/text/21/1002.1

**Cheapest way to prove it wrong.** A dated stock page or written offer from two authorised distributors for PAT9125EL-TKIT at 1 and 10 pieces, with a PixArt active-status statement.

### BLD-8 · ring, pen, puck, family

**Confirmed, minor, confidence 0.85.** Original claim, rated moderate: The 100 kHz sensor bus and its long loom sit on radio pins that the chip maker limits to signals under 10 kHz, while two suitable pins are left unused.

**Checked statement.** SCL and SDA use two pins that the chip maker reserves for low-drive, low-frequency signals near the radio, while P0.17 and P0.18 sit unused. The sensitivity cost is unknown and likely small, but moving the pins costs nothing before artwork is released.

**Refinement.** Move SCL and SDA to pins 14 and 15 on all three controllers as proposed, updating the devicetree, BUILD_ASSERTs, parts.csv and artwork together. Also time the sensor read to finish before each radio event (the BLD-4 change), which removes most overlap whatever the pins. Do not raise the bus to 400 kHz on the present pins. The freed P0.28 or P0.29 can carry the pack-voltage sense or a static status LED from BLD-5.

**Attacks.** SCL and SDA assigned to U1 pins 3 and 4, P0.28 and P0.29. hardware/compact/ELECTRICAL.md:49, compile-time asserted in firmware/compact/src/main.c and pf_c2.dtsi.

**Sources**

- nRF52832 Product Specification, GPIO located near the radio: https://docs.nordicsemi.com/r/bundle/ps_nrf52832/page/pin.html
- Repo pin assignment: hardware/compact/ELECTRICAL.md:49 and :56
- MS50SFA pin drawing: https://store.minewsemi.com/wp-content/uploads/2024/03/MS50SFA-nRF52832_Datasheet_K_EN.pdf (p.6)
- Bus occupancy: calculation

**Cheapest way to prove it wrong.** On any nRF52832 board, compare packet error rate near sensitivity with a 100 kHz bus running on P0.28/P0.29 through 80 mm of wire against P0.17/P0.18. No measurable difference would downgrade this to cosmetic.

## Rivals, use paradigm and prior art

### RIV-1 · family, ring, pen, puck, pair

**Narrowed, major, confidence 0.85.** Original claim, rated major: The programme has no arm that could tell it to stop: nothing in the gates compares C2 with the free or USD 25-30 products it must beat.

**Checked statement.** No C2 gate or decision record requires evidence that a C2 form serves anyone better than a USD 25 touchpad, a USD 28-30 trackball, a free phone-as-trackpad app or the person's present pointer. The only rival named in a gate is 'keyboard or trackpad', for scroll, at Gate 4. These rivals cost about the same as one C2 ring's modeled parts outlay before labour, and they already scroll and right-click. The comparison needs no C2 board, so it should come before any board order.

**Refinement.** Keep the pre-order gate but drop the 'cannot do the task on N1-N3' test. It would reject a device that is merely less painful, less tiring or preferred, which are valid access gains. Pass a form if at least one named access profile completes more, tires less or states a clear preference with the unpowered C2 posture against their best of N1-N3, over repeated sessions. Borrow N1-N3 rather than buying them. Keep the participant's own supports and OS settings in every arm, as BENCH-INPUT-COMPARISON already requires. Publish losing cases. Replace the section 5 table with this rival set and leave area cursors as a software note.

**Attacks.** docs/ACCESSIBILITY-RESEARCH.md section 5 table compares the ring only with LipSync, FLipMouse, GlassOuse, SmartNav and HeadMouse. 'trackball', 'trackpad' and 'touchpad' do not occur in that file or in any hardware/compact/*.md. docs/BENCH-INPUT-COMPARISON.md compares only P1 configurations A-G and files the user's own pointer under 'Practice only'. WAND-COMPETITIVE.md says 'the wand competes with nothing'.

**Sources**

- Perixx store product feed, fetched 2026-12-28: https://perixx.com/products.json?limit=250
- F-Droid, Bluke 1.1.0, added 2026-10-12, AGPL-3.0: https://f-droid.org/packages/dev.arnv.bluke/
- F-Droid, Bluetooth Remote 0.0.7, GPL-3.0, added 2026-06-21: https://f-droid.org/en/packages/io.github.jqssun.btremote/
- Makers Making Change Ivy Nunchuck adapter README: https://github.com/makersmakingchange/Ivy-Nunchuck-Joystick-Adapter
- Repo cost model: hardware/compact/SOURCING.md 'Fitted and purchased costs'
- Findlater et al., UIST 2010 abstract: https://uist.acm.org/archive/html/keywords/kwarea.html

**Cheapest way to prove it wrong.** Name one real access profile, from an occupational therapist or a disabled reviewer, who has tried N1 and N2 and cannot use either but can slide a 28 mm inert disc. One documented case defeats 'nobody needs this'.

### RIV-2 · ring, family

**Narrowed, moderate, confidence 0.65.** Original claim, rated major: The ring's three-foot flat stance removes most of the finger-only travel that a bare fingertip gets, so it needs hand and arm motion it claims to avoid.

**Checked statement.** With a planted palm, the ring's flat stance limits fore-aft finger-only travel to roughly 4-14 mm at +-10 deg of liner compliance, about half of a bare fingertip's usable range. Side-to-side travel is much less affected. ACCESSIBILITY-RESEARCH.md:503-504 should stop saying the ring needs no wrist movement, because C2's own README says the whole device moves with the hand. The axis imbalance matters most for people with proximal weakness or a fixed forearm.

**Refinement.** The strapped puck is the right thing to test, but as described it has three faults. The strap presses the finger onto a key that sits in the centre of the dish, so resting tension loads the primary. A 28 mm disc under an 18 mm finger pushes neighbouring fingers apart. It also hangs and tilts from one strap on every lift. Test it first as an inert printed part with the key moved off the pad axis (thumb-side pad on J2), a strap that anchors behind the pad and carries lift only, and a body narrowed to about 22-24 mm across the fingers. For the existing ring, add 'fore-aft travel at planted palm' as a measured Gate 1 value with separate X and Y gain, which the 2x2 profile matrix already allows. Do not add a hard 15 mm pass limit, because my model shows that some hands get less than that even with a bare finger.

**Attacks.** docs/ACCESSIBILITY-RESEARCH.md:503-504 'a device that requires only lateral drag force, not grip force or wrist movement', against hardware/compact/MECHANICAL.md:156, where the ring loses 30 um of seat travel at 0.39 deg and all 120 um of nominal cap squeeze at 1.57 deg.

**Sources**

- Kinematic model, this review: calculation
- Repo tilt table: hardware/compact/MECHANICAL.md:154-164
- Malheiros et al. 2016, citing James and Orr on DMD: https://pmc.ncbi.nlm.nih.gov/articles/PMC4699593/ (full text read through the Europe PMC API)

**Cheapest way to prove it wrong.** Set a loose, inert flat 14 mm three-foot disc under the index pad with the palm planted, mark fore-aft travel with the disc kept flat, then repeat with the bare fingertip and compare with a ruler. If disc travel is at least 70% of bare travel, this finding is wrong.

### RIV-3 · pen

**Narrowed, major, confidence 0.8.** Original claim, rated fatal: The C2 pen has lost every advantage the repo's own competitive case gives it, and is now a fixed-angle optical pen mouse with fewer functions than the ones it criticises.

**Checked statement.** C2 removed the two advantages that made the wand the fallback product: surface independence and angle independence. What remains is a fixed-lean optical pen mouse with one button and no scroll. Its nose loses contact at roughly 12-18 deg of lean error or 20-26 deg of barrel roll. WAND-COMPETITIVE.md and four pivot lines in GO-NO-GO-RUBRIC.md still describe the ball-and-Hall product. The pen should not be the automatic Gate 2 or Gate 6 fallback until it wins a comparison as the optical device it now is.

**Refinement.** Test the jointed handle on the puck, but not with a plain ball joint. A free ball joint passes no yaw torque, so a round 28 mm base would spin under the handle and the cursor axes would drift. The claim that 'the puck base and its three grooves fix roll and heading' fails because the hand is on the handle, not on the grooves. Use a two-axis universal joint that tilts at least +-30 deg and transmits twist, with its centre as low as the shell allows. Make the existing 50 deg nose and this handle rival inert prints in P1 condition D before dropping either. Correct WAND-COMPETITIVE.md and the rubric now. That costs nothing and does not depend on the test.

**Attacks.** docs/WAND-COMPETITIVE.md:100-114 'competitive advantages are structural': works on glass, fabric and skin because it 'does not use optics'; angle independent because 'optical sensors fail past ~20 degrees'. GO-NO-GO-RUBRIC.md makes the wand the fallback product if the ring fails.

**Sources**

- Repo competitive case: docs/WAND-COMPETITIVE.md:100-114 and :185
- Repo C2 pen: hardware/compact/MECHANICAL.md:40-47 and :158
- Current pen spec: docs/POWERPEN-SPEC.md 'Current engineering revision'
- The Gadgeteer, Penclic R2 review: https://the-gadgeteer.com/?p=215198
- The Human Solution, Penclic brand page: https://www.thehumansolution.com/brands/Penclic.html

**Cheapest way to prove it wrong.** Print the existing inert 50 deg nose. If people with varied grips slide it 50 mm in four directions and turn it +-15 deg in roll without lifting an edge, the fixed nose is viable.

### RIV-4 · ring, pen, puck, pair, family

**Narrowed, major, confidence 0.85.** Original claim, rated major: No single C2 device can right-click or scroll, and the plan to fix that costs a second ring and a hub when a second passive contact would do.

**Checked statement.** No single C2 device can right-click or scroll, so none can meet the Gate 0 claim alone. The only planned remedy is a second ring plus a USB hub, at 28.63 fitted before the hub. That is an expensive way for a one-handed user to get two missing contacts. One device should be able to complete move, left, right, drag and scroll before a pair is considered.

**Refinement.** Do not remap a lifted press. (a) On the ring and puck the key sits on top of the device and is pressed against the desk. With the device lifted, the pointing finger has nothing to press against, so a second digit would be needed (inference from the geometry). (b) A lifted press is now a left click (input.c:152), which on the pen is the one click that cannot slip off target. The proposal would turn it into a right click. (c) The ring seat margin starts to go at 0.39 deg of tilt, so a tilted press could be read as lifted and produce the wrong button. Use the attacker's other option as the default: a three-way J2 and one spare GPIO for a second passive contact at any site. Tap is right click, and hold while sliding is scroll. For people with only one contact, offer an opt-in 'press and hold still' right click, with a user-set time, that becomes a drag as soon as the device moves. A second membrane leaves 0.23 under the ring ceiling, so price it with the harness sensitivity in SOURCING.md, which could already add 0.60.

**Attacks.** GO-NO-GO-RUBRIC.md:67-68 primary claim 'browse, click, drag, and scroll on everyday surfaces without host-side remapping software', against firmware/compact/README.md:128-129 'Only primary, signed relative X and Y are generated. Wheel and other buttons stay zero', with scroll deferred to the PAIR and USB hub (Gate 4).

**Sources**

- Repo primary claim: docs/GO-NO-GO-RUBRIC.md:67-68
- Repo C2 firmware: firmware/compact/README.md:128-129
- Repo cost model: calculation from python3 scripts/compact_cost.py
- Prolo Ring coverage, 2026-10-22: https://www.yankodesign.com/2026/10/22/prolo-ring-lets-you-click-and-scroll-without-a-mouse/

**Cheapest way to prove it wrong.** Remap an ordinary mouse on a test PC so only left button and motion work, then try to read three web pages. If participants finish without frustration, scroll is not needed at Gate 1.

### RIV-5 · ring, puck

**Narrowed, moderate, confidence 0.7.** Original claim, rated major: The ring asks the pointing fingertip to press its own key, which is the act motor-impaired users already do worst and which every documented finger-worn mouse that points with that finger avoids or restricts.

**Checked statement.** The default ring asks the pointing fingertip to press a key on the moving part. Motor-impaired mouse users already moved during a median 28.1% of clicks using a separate button on a wider, heavier device. The ring has 1.05 mm of ideal margin for a press at the key edge. The local key is therefore an unproven default and should not be fixed before the A-B and F-G comparisons.

**Refinement.** A 40-60 mm lead cannot reach an armrest, tray edge or the other hand from a ring that moves. It reaches the thumb side of the same hand only, and any longer lead tethers the moving finger. Offer two J2 options at the same price: a thumb-side pad on the fixed band wing (40-60 mm tail), and the local pad key. Longer remote leads belong on the puck, or on a ring worn by someone who accepts the tether. Let the A-B and F-G results pick the default for each person. For firmware, extend the existing slack band to a breakout set in millimetres that stays active while the key is down, instead of writing a new freeze. Its size depends on fixing the sensor resolution first (RIV-M1).

**Attacks.** hardware/compact/MECHANICAL.md:282 'Fit the supported key in the upper seat', directly above the optical tip; MECHANICAL.md:173-179 tipping margin; firmware/compact/src/input.c pf_move, which rejects motion only for quiet_ms (maximum 150 ms) after a key edge.

**Sources**

- Trewin PhD thesis, Edinburgh, chapter 4: https://era.ed.ac.uk/bitstreams/fd373214-6613-4dde-abeb-cb96ffb8d110/download
- Repo tipping screen: hardware/compact/MECHANICAL.md:173-179
- Gadget Review on Borslon, 2026: https://www.gadgetreview.com/borslon-is-a-finger-worn-gaming-mouse-that-rethinks-how-you-click
- New Atlas on Padrone Primera: https://newatlas.com/wearables/padrone-primera-mouse-ring/
- MakeUseOf Mycestro review: https://www.makeuseof.com/tag/mycestro-wearable-mouse-review-giveaway/

**Cheapest way to prove it wrong.** Press the centre of an inert, correctly footed ring dummy at the measured key force on graph paper under a phone camera. If median slip is under 0.2 mm and no foot lifts across several motor-impaired testers, the pad key can stay.

### RIV-6 · ring, pen, puck, pair

**Confirmed, major, confidence 0.8.** Original claim, rated major: Recharging any C2 device means opening the case and unmating a 1.2 mm-pitch connector, while every rival uses a cable, a dock or an AA cell.

**Checked statement.** As drawn, every recharge and every storage period requires opening the shell and unmating a 1.2 mm-pitch two-way connector. With no sleep state in the firmware and no power switch, a 70 mAh pack would need that roughly 70-155 times a year at assumed currents. This contradicts the project's own rule against two-handed pinch and excludes users with 1-5 N of pinch from charging alone.

**Refinement.** The drop-in dock is the right direction, with four corrections. Contacts must be dead unless docked (back-to-back MOSFETs or an ideal diode plus fuse), because pack voltage on skin or in a pocket is a new hazard. Battery reporting needs a gated divider to an ADC-capable module pad, because the radio only sees the regulated 3 V rail, so it is a board change and not firmware alone. Make the dock the puck's parking place on the tray, so parking the device also charges it and marks where to find it. Add an idle sleep state and a disconnected power-off in firmware first. It costs nothing and cuts openings under any charging scheme. All of this still needs the independent battery review, since it reverses 'never charge a fitted pack'.

**Attacks.** hardware/compact/ELECTRICAL.md:86-87 'There is no battery gauge or manual electronic power switch. Disconnect at J1 for storage or service'; BRINGUP.md 'Never charge a fitted pack'; MECHANICAL.md 'Disassembly'.

**Sources**

- Repo service rules: hardware/compact/BRINGUP.md 'Still separate'; hardware/compact/ELECTRICAL.md:86-87; hardware/compact/MECHANICAL.md 'Disassembly'
- Repo connector footprint: hardware/compact/Compact.pretty (ACH footprint), pads 1 and 2
- Charge interval estimate: calculation
- VR.org on KiWear, 2026-12-03: https://vr.org/articles/kiwear-ring-299-gesture-control-index-finger-2026
- New Atlas on Ring Mouse, 2025-03-27: https://newatlas.com/wearables/ring-mouse-android-windows-ios-macos

**Cheapest way to prove it wrong.** Ask someone with limited pinch to open an inert printed puck and unmate a bare ACH pair unaided, five times. Five successes in five attempts would show the current scheme is acceptable.

### RIV-7 · ring, puck, pen, family

**Confirmed, moderate, confidence 0.9.** Original claim, rated major: The patent map is aimed at a lapsed patent and misses two active 2025 grants on finger-worn optical mice whose claims sit much closer to the C2 layout.

**Checked statement.** The patent documents analyse the older P0 designs and send the most attorney time to US8648805B2, which lapsed for unpaid fees effective 2026-02-11. They omit two active Quanta Computer grants on finger-operated optical mice, US12439511B2 (2025-10-07) and US12493364B2 (2025-12-09), whose claim language is closer to the C2 rim, seat switch and ring key arrangement. IP-STRATEGY.md:116 also misdescribes US8125448B2, and the Hall-effect reasoning no longer fits an optical pen. The claim map needs redoing for C2 before counsel is briefed.

**Refinement.** Accept, with one addition. Record the element-by-element split between key J2 and seat switch SW1 as a fact in the revised map, and treat 'the key does not report surface contact' and 'the rim carries no optics' as deliberate layout constraints. That makes it visible if a later change, such as a combined force sensor or a floating optical head, removes either one. Do not hold the ring key test for this. Moving the key off axis should be decided on access evidence.

**Attacks.** docs/IP-STRATEGY.md:113 and :164 and docs/PATENT-CLAIM-MAP.md:35 and :444 name US8648805B2 the closest match deserving 'the most attorney time'. A search of the repo's Markdown finds neither US12439511 nor US12493364. The map analyses P0 designs, not C2.

**Sources**

- US 12,439,511 B2, Google Patents: https://patents.google.com/patent/US12439511B2/en
- US 12,493,364 B2, USPTO PDF, front page, columns 5-8 read: https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/12493364
- US8648805B2 legal events: https://patents.google.com/patent/US8648805B2/en
- US8125448B2: https://patents.google.com/patent/US8125448B2/en
- US12353649B2: https://patents.google.com/patent/US12353649B2/en
- C2 rim and seat switch: hardware/compact/mechanics/optics.scad:2; hardware/compact/ELECTRICAL.md:26

**Cheapest way to prove it wrong.** Pull current USPTO status and full claims for both numbers and compare element by element with optics.scad and the ring key stack. Loss of status, or a finding by counsel that an element is absent, removes the priority.

### RIV-8 · ring, puck, pen

**Narrowed, minor, confidence 0.7.** Original claim, rated moderate: C2 makes every reposition a lift, a power cycle and a blind interval, and offers no way to keep going at the end of reach.

**Checked statement.** Each C2 lift costs at least 31 ms of sensing, about 0.3-3 mm depending on landing speed, and the only relief for short reach is more gain. Someone who cannot lift has no way to continue a movement or a drag at the end of reach. Evidence that hybrid rate control would help is from able-bodied users at large display distances with elastic feedback, so it supports a trial, not a feature decision.

**Refinement.** First set the sensor resolution (RIV-M1) and add speed-dependent gain, which is standard, reversible and supported by the cited work. Offer glide only as an opt-in trial after that, simulated first on an ordinary touchpad. Without an elastic edge the user cannot feel the zone boundary, so release or return must stop it at once. Remove the suggestion to keep the sensor powered for 150-300 ms after a lift. It would defeat the interrupt that cuts the VCSEL on either seat edge, which is the only gating of a lifted emitter in this design, to save at most a few millimetres.

**Attacks.** hardware/compact/README.md 'With an appropriate mapping a small movement can cover more screen area'; firmware/compact/src/input.h:21-22 (PF_SEAT_MS 6, PF_DARK_MS 16, PF_SETTLE_MS 25) and a constant linear gain matrix.

**Sources**

- Repo firmware constants: firmware/compact/src/input.h:20-23 and input.c pf_tick, pf_fetch
- Lost travel: calculation
- RubberEdge, Casiez et al., UIST 2007: https://arxiv.org/pdf/0804.0556
- Casiez et al. 2008: https://gwern.net/doc/design/2008-casiez.pdf
- Prolo Ring coverage, 2026-10-22: https://www.yankodesign.com/2026/10/22/prolo-ring-lets-you-click-and-scroll-without-a-mouse/

**Cheapest way to prove it wrong.** Simulate the 31 ms blank and the glide mode in the offline companion page using an ordinary touchpad with travel masked to 15 mm. If motor-impaired testers show no reduction in lifts or time, or more overshoot, leave glide out.

## Findings added late and checked by the critic

### PHY-M1 · pen

**Major, confidence 0.72.** The pen's flat nose stops sitting flat after about 2.4 degrees of barrel roll, unless the tip is pressed with about 1.2 N or more.

CONFIRMED, NARROWED. Rolling a barrel leaned at 50 deg tilts the nose by 2*asin(sin40*sin(R/2)): 6.42 deg for 10 deg of roll. The switch loses its nominal 120 um at 1.54 deg of sideways tilt, which is 2.4 deg of roll (1.78 deg at a 30 deg lean). Corrections to the submitted text: (1) The source describes stroke-relative roll with 77.5% of samples within +/-10 deg. Its authors conclude users do 'not roll a pen severely', and 98.1% of samples were within +/-10 deg OR slower than 30 deg/s, so '10 degrees and more' is the tail, not the norm. (2) The nose can partly align itself. At 0.5 N the aligning moment is at most about 0.5 x 3.83 = 1.9 N*mm, likely below grip friction, but at 1-2 N it is 3.8-7.7 N*mm, so harder pressers are less affected. (3) The key pad does give one roll cue. The point stands for light presses, and it survives deleting the rim: 6.4 deg of tilt moves the aperture centre 0.43 mm, more than the focus range of any lensed replacement (+/-0.1 to 0.2 mm).

**Refinement.** Two-axis joint (about +/-12 deg pitch and roll, twist transmitted) between barrel and a flat sensor shoe, centre within 6 mm of the desk. Same part family as the ring joint. A flat or three-sided sleeve aligned to the key.

### PHY-M2 · ring, pair

**Moderate, confidence 0.75.** The ring's 20-40 degree fit range misses about half of natural index-finger strokes, and the usual posture of about one user in four.

CONFIRMED, NARROWED after an independent re-analysis of the raw data. Right index, flat tablet, drags and traces: stroke median pitch 10th/50th/90th percentile 17/36/52 deg, 51% within 20-40 deg, 34% above 40. The left hand gives the same (51%, 34%). A fitted ring is chosen per person, so user medians matter more: 8 of 11 fall inside 20-40 on each hand, 3 of 11 do not (right 17, 43, 51; left 41, 42, 48). The submitted 15-55 range still leaves out about 15% of strokes. I checked the reference frame, which nobody had: the data file holds the same strokes twice, and the uncorrected 'Pitch 0 world' rows give a median of 55 deg. The paper says the 'Pitch 0' rows subtract a calibration taken with the last finger segment laid flat, so they are the right ones. Limits: 12 volunteers, mean age 27, tablet just above lap level, bare finger.

**Refinement.** Widen the range to about 10-55 deg, pick the angle from paper wedges, and add +/-12 deg of pitch and roll compliance so one print covers a stroke. Re-run the fit checks at both ends.

### PHY-M3 · ring, puck, pair

**Moderate, confidence 0.5.** On very soft surfaces the small feet can sink by their full 0.25 mm height, which matters most after the rim is removed.

NARROWED. The formula is right, but the submitted figures leave out the seated rim film, which is coplanar with the feet at the hard stop and adds 25.2 mm2 to the ring's 11.4 and the puck's 22.6. With it, sink per newton is about 0.46/0.26/0.13 mm (ring) and 0.38/0.21/0.11 mm (puck) at 0.14/0.25/0.5 MPa, against 0.98/0.55/0.28 and 0.70/0.39/0.20 mm for feet alone. So C2 as drawn bottoms out only near the soft-foam end. The larger figures apply once the rim is deleted and three dots are kept, which is what PHY-4 plus a sensor swap would produce by default. They exceed the height tolerance of every lensed candidate. Real mousepads and blankets were not measured. The half-space formula overstates sink for a thin pad and ignores the woven top layer.

**Refinement.** When the rim goes, replace the dots with one continuous low-friction band about 2 mm wide (about 119 mm2 on the ring shoe) and 0.5-0.6 mm high. State that soft bedding needs a card or tray.

### HUM-M1 · ring, pen, puck, pair

**Major, confidence 0.86.** When the cursor stops, nothing on the device tells the user why, and nothing on the closed device lets them recover it.

CONFIRMED. I re-read parts.csv, ELECTRICAL.md, link.c and POWERPUCK-SPEC.md. No light, sounder or haptic part is listed, reset is a 0.80 mm probe pad inside the case, and link.c keeps no pairing. At least six states look the same to the user: low cell, no host, no profile, waiting for both contacts to open, fault, seat not closed. One correction: advertising restarts by itself after a disconnect (link.c recycled()), so the missing piece is an accepted bond and a cue, not a pairing trigger alone. The project's own puck specification asked for an audible option that C2 dropped. It also blocks any drag latch or mode change, which would feel like a stuck button.

**Refinement.** One LED on U1 pin 2, or on pin 3 or 4 once the bus moves, not pins 6 or 7 (NFC by default). The sounder goes in the cradle or puck and pen. At most four cues, each switchable off. Hold the primary for a set time with the device lifted or docked to re-pair, longer to restart. Battery Service so the host can speak the level.

### HUM-M2 · ring, pen, puck

**Major, confidence 0.74.** Recommending arm-driven use shuts out people with muscular dystrophy, who often keep the fingers after losing the arm. A high-resolution puck is the only form that could serve them.

CONFIRMED, NARROWED. The cited study has a median Brooke arm score of 5 of 6 in DMD (n=86) with a median key pinch of 1.18 kg, and a second source states proximal loss comes first. I found stronger direct support: a DMD computer-task paper says finger flexors 'can be preserved', and that hands are 'likely' to suffice for a standard mouse because shoulders and elbows are most affected. Corrections: (1) 'The standing family has no form that serves them' is wrong. The loose puck can be moved by the finger with the hand at rest once resolution is fixed (10 mm at 1275 cpi is about 500 counts). (2) The 1.2-5 N forearm load uses a healthy-body segment ratio and assumed friction, so treat it as an order of magnitude. (3) I could not open a source for the Brooke grade 5 wording, so do not quote it. (4) Many of these people already use joysticks, phones and ordinary mice, so the rival arms in RIV-1 apply strongly here.

**Refinement.** Support two modes. Finger-only: a small dish puck on a low-rim tray with the hand resting level with it, near-maximum sensor resolution, a remote switch, and tap-to-freeze so the puck can be re-centred without a lift. Arm-driven: a low-friction forearm glide. Screen with 'can you slide your resting forearm 5 cm, ten times?' instead of a diagnosis.

### HUM-M3 · puck

**Major, confidence 0.68.** The round 28 mm puck gives the hand no lasting forward direction, so strokes go off at an angle. (Merges PHY-8 and RIV-M2.)

CONFIRMED as a risk, with the size still unmeasured. The mechanism is certain: one sensor reports in the body's frame, the body is symmetric, and the correction matrix is set once per session. A 10, 20 or 30 deg slip sends 17, 34 or 50% of each stroke sideways. The precedent is real but only an analogy: that mouse was larger and held by the whole hand. It is described as awkward for its 'tendency to rotate in use', and a later touch indentation made it only 'slightly improved', which is close to the remedy C2 relies on. Two limits: users steer by eye, so this costs corrections, not missed targets. No source measures how far a 28 mm disc slips under one finger. DISAGREEMENT RESOLVED: a fixed oblong body (PHY-8) removes the puck's approach-from-any-side benefit, and an IMU is deferred by ACTIVE-LANE-CHECKLIST, so test directional tops first.

**Refinement.** Round optical core, directional tops: a flat-sided or tailed lid with the cue inside the dish, symmetrical or in left and right versions. Add an opt-in re-aim stroke that rotates only the matrix. Record yaw at re-grasp and drift over 20 strokes in the comparison sheet.

### BLD-M1 · ring, pen, puck, pair

**Major, confidence 0.94.** One 8-bit report every second radio event caps cursor speed, so high-gain users silently lose part of each fast stroke.

CONFIRMED with a separately written harness on the unmodified C core. A 25 mm stroke in 400 ms at 15 ms intervals delivers 98%, 63% and 36% at 1000, 2000 and 4000 output counts per inch. At 7.5 ms and 4000 it delivers 63%. Two in flight at 15 ms and 4000 still gives only 63%. The clamp discards the excess, so it is lost, not late. Added nuance: today's image cannot reach 2000 or 4000. At the 100-count reset and the gain limit of 16 the output tops out near 1600, where the same stroke delivers 75% at 15 ms and 44% at 30 ms. The loss therefore grows as soon as the resolution bug (PHY-6) is fixed, so the two fixes must ship together.

**Refinement.** 16-bit relative X and Y in the shared map, a wider pending accumulator, and carry any remainder into the next report while the key state is unchanged. Change the BLE and hub paths together. Host test: at least 98% delivered for 25 mm in 400 ms at 4000 counts per inch at 7.5, 11.25 and 15 ms.

### BLD-M2 · ring, pen, puck, pair

**Moderate, confidence 0.72.** The connection request breaks Apple's published rules, so iPhones and iPads may refuse it. The likely result is 15 ms, not the 30 ms first claimed.

RULE BREACH CONFIRMED, CONSEQUENCE NARROWED. Section 57.6 also needs Interval Min to be a multiple of 15 ms and Interval Max either 15 ms above Min or both exactly 15. C2 therefore misses four bullets, not two. Zephyr sends these values 5 s after connecting and retries three times. The first write-up assumed the host then stays near 30 ms, giving about 58 ms lag. My harness gives 59 ms mean and 90 ms worst at 30 ms, so the arithmetic is right. But a developer report I opened says iOS moved the accessory to 15 ms when HID was added and rejected 11.25 ms (iPhone 6 and 8), and a Nordic engineer calls 15 ms a hard limit there. That points to 15 ms, where the harm is BLD-4's lag. Not measured on a current iPad. The first proposed fallback (11.25-15 ms) also breaks the rule.

**Refinement.** Ask for 7.5-15 ms once. If refused or unchanged, ask for exactly 15/15 ms with a 6 s timeout. Record the granted interval in the diagnostic snapshot. Pair this with two reports in flight and a timed sensor read, which makes 15 ms pass the 20 ms rule by calculation.

### BLD-M3 · ring, pen, puck, pair

**Moderate, confidence 0.9.** A click made while moving is sent about 38-42 ms late on average, because it waits for a 12 ms debounce and then behind a motion report.

CONFIRMED with my own harness, 40 press phases per case. Press to transmission, mean/max: still 17.9/21.5 ms at 7.5 ms, 20.1/25.4 at 11.25 and 21.9/29.0 at 15. Moving at 60 mm/s: 25.8/29.3, 36.9/45.1 and 38.4/56.0 ms. The first submission gave 41.7 ms for the last mean, within the spread expected from phase and wake-up modelling. Host and display time are extra. At 60 mm/s, 38 ms is 2.3 mm of travel before the press lands.

**Refinement.** Report the press on the first closing edge, then ignore changes for a user-set lockout. Keep the debounced release and an optional deliberate-hold filter. Reserve the second in-flight slot for button edges. Freeze motion from first key contact.

### RIV-M1 · ring, pen, puck, pair

**Major, confidence 0.96.** The firmware leaves the sensor at about 100 counts per inch. (Duplicate of PHY-6 and BLD-3, confirmed by three separate reviews.)

CONFIRMED. I read pat.c, input.c and main.c in full: the reader interface has no write function at all. Reset value 0x14 x 5 = 100, and three facts agree (data sheet Figure 8 at register value 20, 255 x 5 = 1275 maximum, the upstream driver constant). One count is 0.254 mm. Correction to the submitted text: '10 px per count' depends on the chosen gain. The fixed facts are a 0.25 mm step and a gain limit of 16. It also skews cross-form and rival comparisons, so it must be fixed before any human trial.

**Refinement.** Unlock with 0x5A to 0x09, write 0x0D and 0x0E (start 0xC8), read back, relock, and repeat after every rail cycle. Store resolution as a user setting. Express slack and breakout in millimetres. Reject profiles above about 2-3 output counts per raw count.

### RIV-M2 · puck

**Major, confidence 0.68.** The round puck repeats a known failure of a round mouse. (Duplicate of PHY-8 and HUM-M3, see HUM-M3 for the merged text.)

CONFIRMED as a duplicate. The added point that holds: the repo already names the precedent and calls it 'one of the worst mice ever designed', then limits its response to a possible rename. The remedy C2 uses, a tactile mark, is the one the source calls only 'slightly improved'.

**Refinement.** As HUM-M3. Add the precedent to the puck's risk list as a design risk, not a naming risk.

### RIV-M3 · ring, puck, pen

**Moderate, confidence 0.8.** C2 has no latching drag, although the assistive trackballs checked all provide one.

CONFIRMED. I re-opened the three product pages and searched the repo: no drag lock or click latch is planned anywhere. Two limits. Some hosts already offer click lock, so C2 needs its own latch only where the host does not. And no latch may ship before the device can show it is active (HUM-M1), or it becomes a stuck button. The design does already allow a lift with the key held, which removes one of the two causes of the 38 stuck drags.

**Refinement.** With the second input: tap second = arm, next primary press = latched drag, any later press = release. With one input: an opt-in press-and-hold-still latch. Auto-release on link loss, fault or docking. Fit the indicator first. Score 'drag with latch' as its own row.

### CRT-1 · ring, puck, pen, pair

**Fatal, confidence 0.82.** The ring's fixes do not fit together: added up, they break both its USD 15 ceiling and its height budget. The puck absorbs the same fixes.

NOBODY ADDED THEM UP. COST: accepted fixes with low/high estimates: remove presence -0.18/0, joint +0.10/0.20, dock pads and blocking +0.10/0.40, second-input land +0.05, divider and LED +0.03/0.06, perimeter band +0.03/0.05, 1.8 V regulator 0/0.16. Total +0.13 to +0.92. The ring lands at 14.45-15.24 with the repo's unquoted 2.80 pack and 2.65 sensor, at 16.60-17.39 with the cheapest public protected single cell (4.95), and at 20.36-21.15 with the 6.41 sensor too. To hold 15.00 the pack must cost 2.56-3.35. The harness sensitivity in SOURCING.md could add another 0.60. HEIGHT: the lensed sensor sold for desks lifts the board from 4.20 to 5.85 mm, so the pad goes from 9.15 to 10.80 mm. A +/-12 deg joint over the 8.4 mm half-length needs 1.79 mm more, giving 12.6 mm, about a quarter over budget, before the thicker 1.6 mm board PixArt recommends. A taller pad also worsens tipping. The puck with the same fixes is 16.14-16.93 at the 4.95 cell and 19.90-20.69 with the costlier sensor, under 25, and it needs no joint. So a sensor-under-the-pulp ring cannot be fixed one finding at a time. Limits: all part deltas are the lenses' unquoted estimates.

**Refinement.** Freeze the present ring layout. Put sensor, dock, second input, status and firmware fixes into the puck core first. Reopen the ring only as a new layout with the sensor beside or ahead of the pulp (CRT-2), or as an open finger cup on the puck core, priced under the puck's ceiling with the owner's explicit agreement.

### CRT-2 · ring, pen, puck

**Major, confidence 0.72.** A desk-class sensor exists that does not have to sit under the fingertip. Its supply and voltage are unresolved, so it is a lead for a new ring and pen layout, not a swap.

PixArt's table lists PMT9123QS-TVIT, which no lens examined. It looks out of the side of its package: the board stands upright and the sensor sees the desk past its edge. Size with lens is 6.0 x 6.0 x 3.6 mm, infrared LED, two-wire bus, motion pin, quality register at 0x06, 2000 cpi, 25 ips, 0.45 mA running and 7-50 uA resting. PixArt rates it for 'Diffuse or aluminum surfaces' at 1.5 +/-0.3 mm on white-paper-like surfaces, the class the PAT9125 lacks. LAYOUT EFFECT (calculation): the upright slab is about 4.4 mm thick and reaches 7.5 mm above the desk. Placed ahead of the fingertip it frees the space under the pulp. A 1.5-2.5 mm shoe plus 1.8 mm of joint clearance gives a pad height of about 3.3-4.3 mm instead of 9.15 or 12.6. In a pen it lies along the barrel. BLOCKERS: it needs 1.7-2.0 V with a 2.1 V absolute maximum, so today's 2.7-3.1 V HEAD rail would destroy it. A 1.8 V regulator and level shifting are needed, since the radio module sheet advises at least 2.3 V. Supply is quote-only at one distributor and a broker, with no public price. It has the same single maker as every other option. Wood and cloth are not named in its rating. A sensor ahead of the finger may cost some accuracy: in a mouse study the best position beat front and rear by 11-14% in throughput. FOR THE PUCK, where height is free: PMW3610DM-SUDU was listed at USD 1.65 for 1-9 pieces, without lens, on a page whose data shows zero stock, and a bulk listing with the LM18 lens asks USD 8 each at 10-99. That part is a laser and also needs 1.8 V on its core. The P1 PAW3204DB-TJ3L kit runs from a higher supply and has open firmware here, so it is the shortest path.

**Refinement.** Puck: move to the P1 PAW3204DB-TJ3L kit now, with PMW3610 as a documented alternate. Ring and pen: draw a side-looking tip on paper only, with the sensor slab ahead of the fingertip or along the barrel, a 1.5-2.5 mm shoe and a two-axis joint. Route a sensor-neutral six-wire tip link. Do not commit until a written price, an active-status statement and a coupon run on matte laminate, wood and cloth exist.

## What the attack could not break

- Component eye safety. I tried to show the 850 nm VCSEL needs a mechanical interlock and could not. The data sheet states Class 1 output with on-chip fault detection and factory calibration, and comparable PixArt laser mouse sensors ship on the same basis. That removes the case for the rim rather than supporting it. Assembled-product classification still needs its own check.
- Repo stability and tilt arithmetic. I reproduced it independently: ring 0.39/1.57/3.92 degrees, puck 0.21/0.83/2.08 degrees, pen first touch 12.47 degrees and 13.92 at 30 um, hull distances 4.65 and 6.82 mm, edge ratios 0.12 and 0.22. The numbers are right for their stated model. The pen fails because the model assumes the rim stays parallel to the body.
- The thin stack. No lensed mouse sensor I found beats the 4.20 mm board height. The PAW3204LU and PNSR-015 stack needs 5.85 mm. The PAT9125's height advantage is real, 1.65 mm, but it is bought with the wrong surface class.
- Sensor supply current. 0.7 mA typical is ordinary for this class (PMW3610 0.60 mA, PAW3222LU 0.3 mA listed, PAW3204LU 1.0-1.6 mA with LED), so power is not a reason to change sensor. The C2 rail allowance of about 1.875 mA covers these averages. LED pulse current would still need a local capacitor check.
- Tracking speed. 10 ips (254 mm/s) below 3 mm is enough for slow and moderate pointing by the intended users, so the speed limit alone does not kill the part.
- Ring heading. Strapping the sensor to the finger keeps its axes aligned with the finger, so side-to-side finger sweeps read as clean sideways motion. The yaw failure is specific to the round puck.
- Separate click switch. Keeping the primary key independent of surface contact is sound and survives every change proposed here.
- Light weight. My volume estimate puts the puck at about 6.7-7.2 g, and the ring shares the same pack and radio class. Retail finger mice are listed at roughly 20-35 g (retail figures seen in search snippets only).
- Seat contact as touch-to-engage on the PUCK. I tried to show the disc would switch itself on under its own weight. Even a solid 28 x 15 mm disc at 1.5 g/cm3 is 13.9 g, or 0.136 N, below the repo's illustrative 0.172 N closing load, so a released puck should go quiet on a level surface. This depends on the assumed 50 kPa stress.
- Holding the primary key across a lift (firmware/compact). In the 1998 study 38 drags failed partly because people ran out of space and could not lift with the button held. C2 allows exactly that. Keep it.
- Backlash 'slack' filtering in pf_move. I attacked it as crude, but in simulation it removes resting tremor below its width with no time delay and preserves slow deliberate strokes. It beats the moving average in the research document. Only its units and range need fixing (HUM-6).
- Sliding force. The seat load is about 0.17 N, so drag from the rim alone is a few hundredths of a newton. Even the weakest measured key pinch in the DMD and SMA study is not a barrier to moving the device. Weakness blocks clicking, donning and charging, not sliding.
- Wearing something on a finger. I looked for evidence that people with painful hands would not tolerate it. In a randomised crossover trial of finger ring splints in rheumatoid arthritis, 47 of 50 completed and only 2 chose neither splint (pubmed 19644897). One review of a commercial finger-worn mouse called it comfortable over extended use. Rejecting the ring on tolerance alone is not justified. Slipping off and appearance were the complaints more often linked to metal ring splints.
- Open textile band instead of a closed rigid loop. It handles swelling, knuckle size and emergency release better than any closed ring. The defect is only which side opens (HUM-8).
- Pen grip as a motor strategy. Thumb and index together gave the best bandwidth measured (about 4.5 bits/s, 5.2-5.6% error), against 3.0 bits/s and 8.8% for the index finger alone. Able-bodied data only, n=10.
- Pen barrel roll. Incidental roll in normal writing is within about 10 degrees (dgp.toronto.edu uist2008_penroll.pdf). At a 50 degree lean that tilts the foot 6.4 degrees and raises the aperture about 0.43 mm. That stays under the 12.48 degree fixed-touch limit and inside the sensor's published 1-30 mm range on steel, so it is not a design-breaker. It does rotate the axes by about 8 degrees.
- Separate, electrically independent primary input at J2. The architecture already supports a remote switch. HUM-1 asks for it to become the default, not for a new circuit.
- nRF52832 with the open Zephyr controller instead of an integrated mouse SoC. My objection to Telink, PixArt or similar mouse chips is their closed toolchains and radio libraries, which would break the no-proprietary-dependency rule. That is from general knowledge, not checked per vendor.
- 47 ohm head limiting and the 3.0 V supply window. At 2.85 V input the repo's 2.70 V floor leaves 1.875 mA for the sensor against 0.7 mA typical, and the 0.213 W fault stays inside the 0.33 W part. I found no arithmetic error. The remaining gap is that PixArt gives no maximum run current.
- Supervisor hysteresis of 64.7 mV against load steps. The repo's example cell is rated under 60 milliohm, so a 15 mA radio peak moves the cell by about 1 mV. Load-driven chatter looks unlikely. Slow chemical rebound after cut-off is still open.
- I2C rise time on the 54-83 mm loom. 4.7 k pull-ups allow about 249 pF, and I found no reason a short six-wire loom exceeds that. The pin choice is the problem (BLD-8), not the pull-ups.
- Pouch LiPo as the chemistry. A CR2032 is nominally 3.0 V and would sag under the sensor's 2.7 V VLD minimum as it discharges and under radio pulses (inference). US coin-cell rules also require a tool or two independent and simultaneous hand movements to open the compartment, which conflicts with one-handed access. A 1 F supercapacitor from 4.2 to 3.3 V stores 3.4 J, about 5 to 8 minutes at the active loads in BLD-2.
- Bench safety guards as bench guards: locked default image, fail-dark on either seat edge, first-sample discard, 2 s watchdog, ordered button edges with neutral recovery. These are sound for an unqualified optical bench. Only carrying them into the product breaks it.
- Puck and pen against their USD 25 ceiling. With the 4.95 cell and the 6.41 sensor they come to 19.77 and 21.62, so public one-off prices do not kill them. The 13.09 broker sensor price would push the puck to 26.45.
- Sliding, relative position control as the transfer function. I tried to replace it with a trackball or isometric stick and the evidence would not support it. Motor-impaired throughput was 3.07 bits/s for mouse pointing and 1.76 for trackball pointing (Wobbrock and Gajos 2008, Table II, https://faculty.washington.edu/wobbrock/pubs/taccess-08.pdf), with the caveat that participants used their own preferred device and both SCI participants chose trackballs. In cerebral palsy a position joystick beat an isometric one, against the authors' hypothesis (Rao et al. 2000, Drexel research portal page). Rate control is worth adding as an option, not as a replacement.
- Direct optical displacement sensing over an IMU-only ring. A bare-pad IMU ring looked like the obvious way to delete the under-finger tip board. TraceRing (CHI 2026, single IMU ring) took 2.26 s per target against 1.27 s for a touchpad and 0.88 s for a mouse, and some users got only 60-70% click recognition. MouseRing reached near-touchpad speed (658 ms against 629 ms) only with two IMU rings. Optical sensing keeps its place. All participants in both studies were able-bodied, so far as I could tell.
- The puck as the core device. Its dish lets the finger pitch freely, so it largely avoids RIV-2. Its key tipping margin is 3.22 mm against 1.05 mm for the ring. It needs no donning, has one board and no loom, and is the cheapest form (13.86). WHERE IT WINS: users who cannot make reliable bare-skin contact with a touchpad (splints, curled or gloved fingers, knuckle or side-of-hand use) and want a very light movable target on a lap tray. Against a USD 25 touchpad for users with normal skin contact it does not clearly win. This is inference pending RIV-1.
- WHERE THE RING WINS: only for someone who can translate the hand or arm, cannot keep hold of or find a loose device, and cannot use a touch surface. No shipped finger-worn mouse I found serves that person at a low price: Ring Mouse from 59 on Kickstarter, Borslon 99 (delivery targeted February 2027), Prolo 99-129 early pledges, Padrone EUR 259, KiWear 299. That is a real but narrow niche, and a strapped puck may serve it better.
- WHERE THE PEN WINS: nowhere in its present fixed-angle optical form. A jointed handle on the puck could win for pen-grip users.
- Separation of surface presence from click. Unlike several tap-to-click rings, C2 never infers a click from surface contact. TraceRing's click recognition failures support keeping a dedicated contact.
- Standard BLE HID with no app, account or phone. KiWear routes control through a phone and needs recent handsets. The C2 direct mouse link is a genuine advantage over that class.
- Apple US12353649 as a blocker for the optical C2 pen. The repo's stated reason (Hall effect) no longer applies. But independent claims 1 and 10 still recite a second device with its own sensors tracking distance to the surface and a display showing content on that surface, which a plain mouse host does not describe. Factual reading only.
- Refusing to rely on crowdfunded precedent. Finger-worn mice have a poor delivery record: Core77 says Mycestro raised 354,000 before struggling to deliver, Padrone refunded its 2019 backers in full, and an unverified reader comment alleges Ring Mouse shipped nothing to 2,312 backers. An open, buildable design avoids that failure mode.

## Disagreements between lenses and how they were settled

- SEAT line and rim: PHY-4/PHY-9/BLD-1 say delete or stop power-gating. The BLD-7 checker calls dropping SEAT harmful, and the RIV-8 checker says the seat edge is the only gating of a lifted emitter. RESOLVED as conditional on the sensor. The PAT9125 sheet gives 1-30 mm range on steel and no quality register, so with that part SEAT stays, as a motion mute and bounded-time gate. With a lensed part that has a quality register (PAW3204LU 0x07, PMW3610 0x06, PMT9123 0x06 SQUAL) the rim, dots, cap, SW1 and SEAT go. Never delete the rim before the sensor changes.
- Keep the optics powered after a lift: PHY-9 yes, BLD-1 yes for at least 1 s, RIV-8 checker no. FAVOURS the BLD-1 checker's hold buffer (accumulate across gaps under about 30 ms, else discard) plus a short bounded rail-on time, only after the assembled-aperture review. With an infrared LED sensor the laser objection falls away. PMW3610 is NOT an LED part. Its data sheet says it holds a VCSEL, so PHY-1 and BLD-7 are wrong to list it as an escape from laser review.
- Pen barrel roll: HUM 'survived' (10 deg roll is not a design-breaker) and RIV-3 (contact opens at 20-26 deg roll) versus PHY-M1 (fails at 2.4 deg). RESOLVED: HUM and RIV-3 use the repo model that holds the rim parallel to the body, and nothing in the CAD does that. I recomputed nose tilt = 2*asin(sin40*sin(R/2)) = 6.42 deg for 10 deg roll. PHY-M1 holds below about 1.2 N tip force with foam-class parts. HUM's 'inside 1-30 mm range' also stops applying once a lensed +/-0.1 to 0.2 mm sensor replaces the PAT9125.
- Thumb-side ring key: the RIV-5 checker recommends 'a thumb-side pad on the fixed band wing', while the HUM-1 checker says the thumb side is the peel-away wing. HUM-1 IS RIGHT. ring.scad:3 and :157-175 put the peel tab at side<0 (operator's left) and the loom at +X. On a right index finger -X faces the thumb, so the fixed wing faces the middle finger. Mirroring the part (HUM-8) moves the fixed wing to the thumb but the peel tab to the middle finger. A thumb key and a thumb-reachable release therefore compete for one side of a right or left ring.
- Remote-switch cable: HUM-1 checker and BENCH-INPUT-COMPARISON.md:43 reject a socket or cable that can steer the device (a parked 13.9 g puck resists about 0.03 N). HUM-9 and HUM-5 still specify two 3.5 mm sockets on the puck. The evidence favours no socket on any moving body. Use a thin pigtail to an anchored inline socket, or a separate wireless button (see open_holes).
- Puck outline: PHY-8 28x40 mm keyed body, RIV-2 22-24 mm narrow strapped body, HUM-9 60-70 mm fist top, RIV-M2 rear tail, PHY-8 checker round body plus IMU. These suit different users. FAVOURS one optical core with interchangeable directional tops, plus a re-aim stroke through the existing 2x2 matrix. The IMU stays an owner decision because ACTIVE-LANE-CHECKLIST defers it.
- Pen rank: HUM-9 puts the pen second on Balakrishnan 1997 bandwidth. RIV-3 says it wins nowhere. Both hold: the bandwidth data are 10 able-bodied people and concern the grip, not a fixed-lean flat nose. FAVOURS keeping the grip as a two-axis, twist-transmitting handle on the puck core, not the present 50 deg shell.
- Hinge type: PHY-3 'pitch only, no roll' and PHY-2 pitch hinge versus the checkers' two-axis joint. TWO-AXIS WINS. My independent re-analysis of the public finger data gives within-stroke spans of 9.9 deg pitch and 9.6 deg roll (medians, right index, flat tablet).
- Arm drive versus finger drive: HUM-4/HUM-9 recommend arm-driven use, while HUM-M2/RIV-2 say many target users lose the arm first. FAVOURS supporting both: ring is arm-driven only, loose high-resolution puck is the finger-only option.
- Ring cost: RIV-1 says ring outlay (23.35) is near parity with a 24.99 touchpad. BLD-6 shows that rests on a 2.80 pack and a 2.65 sensor. At public one-off prices the fitted ring is 16.47 to 20.23, so parity does not hold at those prices.
- Charger location: BLD-2 puts the IC in the device (+0.75 to 0.90), HUM-2, RIV-6 and both checkers put it in the cradle. CRADLE WINS. The ring has 0.6839 left, and a charger in the cradle keeps the body-worn part unable to charge itself.
- 3 mm gap: PHY-10 raises it to at least 3.4 mm for free. The BLD-3 checker says measure 2.5-4.0 mm on diffuse surfaces first. FAVOURS BLD-3, since all published PAT9125 distance data are for steel. Moot if the sensor changes.
- Clutch-free pause: HUM-3 proposes a 400 ms parking brake and its checker rejects that as a default. FAVOURS the checker (tap-to-freeze on a second input), since a brake blocks the final fine correction for slow movers.
- Apple link outcome: BLD-M2 predicts a stay at about 30 ms. A forum report I opened says iOS moved the poster's accessory to 15 ms once HID was present and refused 11.25 ms (iPhone 6 and 8). The likelier result is 15 ms, so the harm is BLD-4's roughly 27 ms mean lag, not 60 ms.

## Holes nobody closed

- None of the twelve 'missed' findings fails outright. The weakest are PHY-M3 (left out the rim film as a load path, and no cloth was measured) and the 30 ms consequence in BLD-M2 (contradicted by a field report). RIV-M1 and RIV-M2 are duplicates.
- UNASKED, POTENTIALLY DECISIVE: does the remote click need a cable or hub at all? A separate button-only BLE HID device built from the same radio board could supply click, right click and scroll mode if the host merges buttons and motion from two mice. Partly resolved: GNOME's compositor source keeps one button count per seat across devices (mutter meta-seat-impl.c, update_button_count), and a Windows forum post says holding one mouse and moving the other counts as a drag (snippet only). macOS, iPadOS and Android are unverified. Free test: hold the left button on one ordinary mouse and drag with another on each host. If it works, the pair-plus-hub paradigm loses its main reason.
- UNASKED: does a loose puck stay on a wheelchair tray? By calculation it slides once the tray tilts past about 8.5, 11 or 17 deg at friction 0.15, 0.20 or 0.30. Tilting seats may exceed that (not sourced). Needs a low rim, tether or parking cradle, and it is the ring's best remaining argument.
- UNASKED: every component has a single maker where it matters. The MS50SFA1 radio module is 4.60 of the ring's 14.32, comes from one vendor, and has an unresolved pin-order and antenna discrepancy (BRINGUP.md). The multi-source hard rule is therefore failed by the radio as well as by every PixArt sensor. No drop-in second module was looked for.
- UNASKED: cleaning and shared use. C2 has an open 4.9 x 4.3 mm aperture, textile band, foam or rubber parts and exposed dock pads. No lens checked wipe-down, sweat, spills or dust build-up on the optics, although Prusa's field record names dust as a failure cause.
- UNASKED: who can build it. The parts include a custom membrane, a 36 AWG six-wire loom, an LGA optical part and, today, caps graded to 10 micrometres. No one estimated yield or whether a volunteer maker could finish one.
- UNASKED: use before log-in, on locked-down work or school computers, and on several hosts. These decide whether it can be someone's only pointer. Bonding is off, so none of it can be tested on the present image.
- No evidence of demand from disabled users, therapists or clinics exists in the repo or in any lens. All studies cited for ring and puck are analogies from mice, trackballs, touchscreens or able-bodied people.
- Lift-off height, and tracking on wood, matte laminate and cloth, are unmeasured for every candidate sensor. PixArt's PAT9125 application notes stayed unreachable (connection closed, HTTP 503).
- Prices are unresolved for PAW3222LU with PNSR-015-RB3, for PMT9123QS with LST0-M30, and for a single PMW3610 with lens from a stocked source. AliExpress singles at roughly USD 1-6 were seen as search snippets only.
- Module certification for body-worn use, antenna loss beside a finger and cell, and skin effects under the band remain unchecked by anyone.
- Two-axis joint stiffness, wear and drop survival are unproven. It is now the critical mechanical part for both ring and pen, and no lens supplied a dimensioned design.
- Yaw slip of a 28 mm disc, ring mass at the fingertip and real press direction on a C2-height sled are all cheap inert tests that nobody has run.
