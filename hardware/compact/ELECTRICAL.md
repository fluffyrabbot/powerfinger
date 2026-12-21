<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# C2 electrical review

**Hold all power and fabrication.** This is a wiring and test reference for
[the three moving products](README.md). P1 and R30 belong to other circuits.
Take a fresh continuity record against the [pin schedule](parts.csv) and
actual orientation before applying any source. Neither the drawings nor the
models establish safe operation.

## What is shared

Ring and pen each have a dedicated radio PCB plus a 9 mm optical point
joined inside the enclosure. The puck has one PCB. The circuit is the same
across the three. The small point **cannot** operate on its own.
Open [ring](ring/ring.kicad_sch), [pen](pen/pen.kicad_sch),
[puck](puck/puck.kicad_sch) and [tip](tip/tip.kicad_sch) in KiCad 10.
The same J3 position numbers apply at both ends regardless of which way
the boards face. Every exposed termination needs insulation and strain relief.

| Position | Pin numbers in order | Function |
| --- | --- | --- |
| J1, F | 1 PACK, 2 GND, 3 and 4 isolated hold-downs | One disconnected source at a time. No USB input |
| J2, B | 1 KEY, 2 GND | One normally open passive primary. Fit a local key or substitute an isolated passive switch in the comparison |
| J3 on ring or pen B, tip F | 1 HEAD, 2 GND, 3 SCL, 4 SDA, 5 IRQ_N, 6 SEAT | Six insulated conductors. Straight through by number. No J3 in the puck |
| J4, B | 1 V3 sense, 2 GND, 3 SWDIO, 4 SWCLK, 5 RESET | Probe array at 1.27 mm pitch, 0.80 mm pads. Target reference only. Use a high impedance sense input and prevent back-feed |
| SW1, B at the sensor | 1 SEAT, 2 GND | Dry, exposed lands. The moving rim closes a conductive bridge. Never apply paste |

Use [JST ACH](https://www.jst-mfg.com/product/pdf/eng/eACH.pdf) drawings
for BM02B-ACHSS-GAN-ETF(LF)(SN), ACHR-02V-S and two SACH-003G-P0.2B
contacts. J1.1 is left of J1.2 in the through-board F view with antenna
forward. Require a qualified preterminated pair with actual mating drawing,
verified polarity, crimp and insulation diameter. Never infer polarity from
colour or a similarly shaped plug. Do not hot-plug the sensor or debug leads.

## Radio and GPIO

The candidate is MinewSemi MS50SFA1 1Y32AI with the PCB antenna and
nRF52832. This table follows the **pin drawing** on p.6 of the
[MS50SFA data sheet](https://store.minewsemi.com/wp-content/uploads/2024/03/MS50SFA-nRF52832_Datasheet_K_EN.pdf).
Section 4 lists the two debug functions in the other order. The J3 example
on p.7 also disagrees with the orientation. **Stop for a written, dimensioned
pad map from the supplier.** Confirm pad 1, both rows, power and ground,
GPIO, DEBUG and fitted antenna type. The tests check internal agreement
with one interpretation. They cannot settle a supplier ambiguity.

| U1 pin | nRF52832 | C2 connection |
| ---: | --- | --- |
| 1 | ANT | No host connection. PCB antenna beyond board edge |
| 3, 4 | P0.28, P0.29 | SCL, SDA at 100 kHz. Open drain, no internal pulls |
| 5 | P0.30 | Active-low optical motion |
| 8 | P0.03 | Active-high HEAD_EN with R1 100 kΩ to ground |
| 10, 11 | VCC, GND | V3, return |
| 12, 13 | P0.11, P0.12 | KEY_N and SEAT_N. Active low, independent |
| 16, 17 | SWDIO, SWCLK | Provisional correspondence to J4.3 and J4.4 |
| 18 | P0.21 | RESET with R10 10 kΩ pull-up. Reset functionality depends on module configuration |
| 2, 6, 7, 9, 14, 15 | Other IO | Isolated |

The [board description](../../firmware/compact/boards/powerfinger/pf_c2/pf_c2.dtsi)
is shared. Compile-time assertions check the resolved pins, pulls, active levels,
bus and 7-bit address. The firmware uses the internal LF RC option and does
not require a vendor binary or a running AT modem. Confirm flash size, SWD
access, clocks, DC/DC population, reset configuration and antenna matching
on an actual shipment. Never program through J4 until those are resolved.

Provide the antenna with an overhang and a provisional 4 mm exclusion above
and below its radiating end, based on the [earlier Minew guidance](https://en.minewsemi.com/file/nRF52832-MS50SFA-Specification-V1.0.pdf).
Check edge, shield, case, cell, harness, surface and hand effects in each
orientation. A geometry check cannot qualify RF operation.

## Power path and limits

1. J1.1 reaches the drain of [Q1 AO3401A](https://www.aosmd.com/sites/default/files/res/datasheets/AO3401A.pdf).
   Its source is VIN and its gate is grounded. Verify reverse isolation and
   forward drop. Q1 does not provide current limiting or a pack disconnect.
2. [U4 XC61CC3302MR-G](https://product.torexsemi.com/system/files/series/xc61c.pdf)
   monitors VIN. Its CMOS output RUN controls EN on
   [U2 RT9080-30GJ5](https://www.richtek.com/assets/product_file/RT9080/DS9080-09.pdf).
   C1 and C2 are 10 µF on VIN and V3, C3 bypasses the radio, and C4 supplements
   U3 input. Check actual capacitance under DC bias, ripple, stability,
   temperature, inrush, leakage and loaded dropout. The regulator's tolerance
   under specified test conditions is not a guarantee near cutoff.
3. At 25 °C, a nominal 3.30 V detector at ±2% suggests a falling threshold
   of 3.234–3.366 V. Applying 2–8% hysteresis gives 3.299–3.635 V rising.
   The lowest calculated hysteresis is only 64.7 mV. Test source rebound,
   cold start, droop, auto-restart cycling and partial power. Do not credit
   this detector as cell protection. There is no battery gauge or manual
   electronic power switch. Disconnect at J1 for storage or service.
4. V3 feeds U1 and [U3 TPS22919DCKR](https://www.ti.com/lit/ds/symlink/tps22919.pdf).
   Its output and discharge pad share START. R2 is **47 Ω, 1%, 0.33 W**
   [CRCW060347R0FKEAHP](https://www.digikey.com/en/products/detail/vishay-dale/CRCW060347R0FKEAHP/2826022).
   Use that high-power part for review. A common 0.10 W or 0.125 W 0603 is
   below the modeled fault power. A nominal part rating cannot establish
   safe temperatures on these small footprints or in a closed case.
5. HEAD powers U5 VLD and VDD, local capacitors and optical line pull-ups.
   IRQ_N uses R5 100 kΩ. The rail is software-gated, with R1 holding the
   request low on reset. A local GPIO interrupt requests off on either seat
   edge. This is **not an independent optical safety interlock**. Verify the
   real off path, residual current, no phantom powering through IO, discharge
   and minimum restart interval. The idealized 20.2 µF through 47 Ω and a
   typical 24 Ω discharge element takes about 6.6 ms to fall to 1%. Probe
   VDDA separately. Firmware adds a 16 ms minimum OFF interval independent
   of the 6 ms seat debounce. Confirm the true discharge and reset conditions.

### Conditional calculations

Run [the screen](../../scripts/compact_limits.py) with `--output` for 270
pulse cases plus a contact sweep. The following assumptions are deliberately
visible so that a measured adverse corner can invalidate the design.

| Check | Calculation and consequence |
| --- | --- |
| V3 | Assume 2.85–3.15 V for sensitivity. Confirm at the actual regulator pins at startup, near trip and during RF bursts |
| Sensor budget | At 2.85 V with HEAD at 2.70 V, allow 47.47 Ω for R2 plus 1.50 Ω for gate, copper, loom and joints. Deduct both 4.7 kΩ and the 100 kΩ loads low at −1%. About **1.875 mA** remains for U5 |
| Example steady load | At 0.7 mA, HEAD models at 2.756 V with the same simultaneous pull-downs. The data sheet's 0.7 mA is typical on stainless steel at 3.3 V. Verify actual current and pulse shapes |
| Downstream fault | 3.15 V across 46.53 Ω gives 67.7 mA and 0.213 W. Adding a hypothetical 30 mA elsewhere gives 97.7 mA before other transients. R2 does not protect an upstream short |
| Line rise | With 4.7 kΩ +1% and a 1 µs Standard-mode rise budget, 0.8473 RC permits about 249 pF. At 180 pF it predicts 724 ns. Check capacitance, sink, leakage, logic highs and transient overshoot at both ends. [I²C specification](https://www.nxp.com/docs/en/user-guide/UM10204.pdf) |
| Switch inputs | 22 kΩ to V3 after a 2.2 kΩ series resistor per input. With 1 µA assumed leakage and 1% parts, a 1 kΩ contact plus wire passes the 0.3/0.7 V3 screen. 8 kΩ fails. Verify actual open leakage and motion artefacts. [nRF GPIO](https://docs.nordicsemi.com/r/bundle/ps_nrf52832/page/gpio.html) |

D1 [PESD5V2S2UT](https://assets.nexperia.com/documents/data-sheet/PESD5V2S2UT.pdf)
and series resistors are a transient mitigation proposal. Confirm whole-device
ESD performance with the actual cable. For [radio load](https://docs.nordicsemi.com/r/bundle/ps_nrf52832/page/radio.html)
do not assume a DC/DC-equipped module or use a radio-only number as a full
source rating. Require a separate review of pack fault isolation and surface
temperatures. The 1.5 Ω allocation comprises 0.4 switch, 0.4 board paths,
0.5 wire pair and 0.2 joints. Measure the total. The simple pulse sweep omits
regulator transients, source inductance, ESR, capacitor bias and pulse trains.

## Optical package

Use only the I²C **PAT9125EL-TKIT** for this drawing. The
[PixArt v1.2 sheet](https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PAT9125EL-TKITPAT9125EL-TKMT.pdf?ext=.pdf)
shows a 3.50 × 3.20 × 1.00 mm package. Figures 9–10 and the pin table drive
the drawing. B faces the surface. From F looking through the PCB, pins 1–4
run left to right on the forward row, with pins 8–5 across the rear row.
Check the actual pin-1 mark before assembly.

- Pins 1 and 3 use HEAD with local 10 µF and 100 nF pairs. Pin 2 is the
  high-segment VDDA regulator output with C9 4.7 µF to GND. Never connect
  VDDA directly to HEAD in this configuration. Pins 4 and 8 ground the device
  and select 0x75. Pins 5–7 are SCL, SDA and active-low motion.
- Pin 9 is a factory site. Leave it completely isolated. Figure 9 gives a
  diameter but lacks a toleranced centre and assembly land recommendation.
  The provisional centre is +1.10 mm X from package centre in the F projection.
  Plots have 0.5175 mm nominal copper clearance radius. Obtain the actual
  centre, paste pattern, aperture, process and orientation before release.
- Use **2.7–3.3 V** at VLD because the pin table is tighter than the
  3.6 V upper bound elsewhere. Confirm the sheet's 100 mV peak-to-peak noise
  limit over 10 kHz–80 MHz with suitable measurement equipment. The 850 nm
  VCSEL is integrated. A component-level laser classification cannot establish
  safety for an assembled, tilted, lifted, open or faulted system.
- Published distance and speed examples use stainless steel. At less than
  3 mm the sheet flags reduced resolution. Treat the seated gap near 3 mm as
  experimental. Confirm field clearance, permitted window materials, ambient
  light rejection, minimum off time, startup and register read order with
  the supplier. Require an enclosed controlled evaluation before any application.

## Board and copper checks

Two layers, nominal 0.80 mm, 0.16 mm signal and 0.21 mm supply routes,
0.60/0.30 mm vias and at least 0.40 mm copper to edge by project rule.
Solder mask expansion is 0.06 mm. Mask the vias on both faces. ENIG is a
candidate contact finish. Confirm dry-contact wear and contamination.
There are no exposed stencil openings on the service, contact or wire lands.

The plotted set has 289 pin lands and 97 plated vias. Minimum measured
different-net separation is 0.1605 mm, mask web 0.1300 mm and edge clearance
0.4005 mm. Inspect the [artwork tool](../../scripts/compact_cam.py).
A sparse copper sheet model uses the actual plated islands. Below are
separate loop resistances in milliohms at 20 °C with a 25 µm sampling grid.
The head columns already include the tip when fitted.

| Device | Radio 35 µm | Head 35 µm | Radio 70 µm | Head 70 µm |
| --- | ---: | ---: | ---: | ---: |
| Ring | 35.96 | 128.99 | 17.98 | 65.99 |
| Pen | 39.15 | 138.39 | 20.00 | 70.26 |
| Puck | 35.21 | 97.37 | 18.03 | 49.45 |

The 35 µm case assumes 20 µm barrel walls. The 70 µm case uses 25.4 µm.
These are path screens. They exclude all components, leads and joints.
The two loads partially share paths. Do not sum loop drops as independent
circuits or interpret these as thermal or transient results. Inspect the 50,
35 and 25 µm grid variation before relying on small differences. Verify
the supply, routing and assembly on the [bench record](BRINGUP.md).
