<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# P1 supplier questions and fit records

**Engineering inquiry only. No authorization to order parts, fabricate boards or substitute components.** The matching optical assembly is the first decision. A usable response identifies the manufacturer, full order codes, lots, drawings and revisions. A catalogue photo or price for the sensor alone leaves LIGHT on hold.

## Questions for the optical supplier

Can you supply one complete, traceable **PAW3204DB-TJ3L** assembly, and repeat it at ten sets? Please itemize the sensor, PNLR-012LSI lens, matching IR emitter, retaining clip, optical stops and any additional component. Identify the source and warranty for each. Quote unit and minimum purchase quantities, increments, currency, validity, packaging and delivery charges separately. No substitution without a separate review.

- Please provide dimensioned top, underside and section drawings. Identify pin 1, axes of positive motion, optical centre, package height, individual lead locations and cross sections over insertion, lead splay and allowed forming, acceptable finished holes, board thickness and cutouts, bend and post positions, keep-outs, retention and emitter direction.
- Which surface defines working distance? Please give its offset from the seated PCB, allowable distance and tilt across the usable tracking field, bearing faces, aperture and stray-light requirements. Include worst-case tolerances, allowable preload and assembly sequence.
- Please confirm the high-supply connection at 3.3 V, pin 8 bypass, power sequencing, independently switched operation, reset/configuration defaults, exact serial read timing, overflow bits, motion orientation and revision IDs. Provide the allowed emitter current waveform, bin, wavelength, driver limits, duty cycle, shielding and optical safety data for the complete pairing.
- Which details can be shared publicly for community repair? Identify any documentation restrictions before transmitting restricted files. Please identify independent supply channels and whether replacement sets can be purchased without a board assembly service.

The [TJ3L brief](https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PAW3204DB-TJ3L.pdf?ext=.pdf) lists the lens. The [older family layout](https://datasheet.datasheetarchive.com/originals/library/Datasheet-090/DSA0010688.pdf#page=27) informed the provisional cutouts. Neither establishes the fit of a delivered set.

[PixArt's Americas distributor list](https://www.pixart.com/sales_support-distribution/3/AMERICA) identifies WPG Americas and Electronic Product Services (EPS Global). Use [WPG's PixArt contact](https://wpgacorp.com/pixart/) and the EPS channel in the manufacturer list for separate inquiries. Two distributors for the same kit still depend on PixArt. No price, drawing or availability follows from a listing.

## Questions for fabrication and assembly

Quote **single line items**, separating bare boards, panel and tooling, passive population, module or sensor placement, manual joints, inspection and electrical test. Keep freight, assembly minimums, spares and attrition explicit. The drawings are for feasibility review.

| Set | Contents for costing | Decision |
|---|---|---|
| First bench | One CORE and one CONTACT. No head, cell, charger or USB receiver | First electrical check after separate approval |
| Optical | One LIGHT with the verified matched assembly | Hold pending kit evidence |
| Comparison | One CORE, one LIGHT and two CONTACTs in total | Same electronics through A–G. Reuse the first bench boards |
| Magnetic | One AXIS X with A2. Price a second AXIS Y with B2 separately | Same artwork. Distinct placements, markings and addresses |

Ask the fabricator to return a marked drawing of panel edges, rails, tooling, fiducials and break points. Require support for two copper layers, nominal 1.0 mm finished FR-4, all **finished** hole sizes, remaining annuli, mask registration, tenting, paste, edge clearances and routed interior shapes. Request tool radius and guaranteed inward error for the LIGHT window and both post holes. No breakaway nibs under the optical stack, antenna, switch or sliding surfaces. Leave the module antenna free after separation. Confirm fixture access, no solder on the dome electrodes or probes and no stencil apertures for hand-wired tails. Confirm dome contact finish and retainer with the switch supplier. Identify which X-ray or other checks cover hidden joints.

Use the [connection list](connectors.csv) and [length examples](leads.csv) for a separate harness quote, including both ends, wire types, branch construction, crimp data, covers, mounting hardware and a replacement quantity of one. Keep the three [complete devices and test fixture](systems.csv) separate when comparing prices. Record source, evidence and actual cost in the [quote sheets](README.md#check-a-real-quote). Do not send participant records or internal budgets with an inquiry.

## Process checks before quoting

Use [the two-board feasibility brief](BENCH-DFM.md) for the first step. The local review generates `CORE-CONTACT-DFM-HOLD.zip`. Its `START-HERE.md`, editable sources, plots, drills, schematic PDFs, 25 CORE placements and price-free `bench-bom.csv` cover only those two designs. It excludes drafts, quotes and the other boards. Review contents, source revision and checksums before any separate decision to share. Keep the complete review private.

### Nominal copper and drills

These are **minimum edge gaps in mm** reconstructed from plotted metal, mask openings and drill positions by `scripts/p1_review.py --cam`. The outer edge excludes internal routing. Every board uses a two-sided return fill. The Ø0.25 circuit vias are tented. Open plated pads are LIGHT leads and the CONTACT vent.

| Board | Different nets | Outer edge | Between bores | Via bore to other net | Open bore to other net | Via bore to mask opening |
|---|---:|---:|---:|---:|---:|---:|
| CORE | 0.2000 | 0.2805 | 0.5587 | 0.3500 | — | 0.1851 |
| LIGHT | 0.2005 | 0.2805 | 0.6024 | 0.3505 | 0.4905 | 0.2879 |
| AXIS | 0.2005 | 0.2805 | 1.0347 | 0.3505 | — | 0.2564 |
| CONTACT | 0.2005 | 0.2805 | 2.7500 | 0.3505 | 1.0105 | 0.5351 |

The following published limits were reviewed on 2026-12-20. Reconfirm the process and tolerances in writing. None of these comparisons guarantees an assembled board.

- **Route the outlines.** [JLCPCB](https://jlcpcb.com/capabilities/pcb-capabilities) specifies 0.20 to routed edges and 0.40 to V-cuts. [PCBWay](https://www.pcbway.com/pcb_prototype/PCB_Manufacturing_tolerances.html) lists 0.25 and 0.35 respectively. All four clear both nominal routing limits and fall short for both V-cuts. PCBWay flags extra cost below 0.30 drill. Quote the Ø0.25 vias explicitly. [OSH Park's standard two-layer service](https://docs.oshpark.com/services/two-layer/) uses 1.6 board thickness and 0.381 edge keep-out. It would require a new layout and fit review.
- **Support the module.** CORE's 5.4 overhang needs a [carrier review](https://jlcpcb.com/help/article/pcb-assembly-fixtures). The [standard assembly service](https://jlcpcb.com/capabilities/pcb-assembly-capabilities) lists a 70 × 70 minimum. The smaller economic service lists hot-air solder levelling at 1.0 thickness. Avoid changing stack or electrode finish to fit a price tier. Request separate pricing for a routed panel with [process rails and tooling](https://jlcpcb.com/help/article/specifications-for-adding-process-edges-and-positioning-holes) or a supported single-board assembly.
- **Keep CONTACT open.** The [dome drawing](https://www.snaptron.com/products/pcb-pads/double-sided-contact-pad/) specifies the 0.41 vent. It is a plated pad hole, distinct from [circuit vias](https://jlcpcb.com/help/article/pcb-via-covering). JLCPCB recommends ≥0.50 to reduce blockage risk. Ask for a guaranteed open vent, clean flat lands and inspect every hole. Obtain [finish and actuator approval](https://www.snaptron.com/products/pcb-pads/plating-venting/) at the intended switch current and life. Confirm retainer, preload, release and stop limits for a flat Ø1.20 face, including the remote lever's nominal 0.73° swing and 0.10 lateral excursion. A serviceable external passive switch can bypass this board.
- **Keep LIGHT provisional.** With JLCPCB's +0.13/−0.08 through-hole tolerance a 0.72 nominal finished bore could be 0.64–0.85. A 0.075 radial position error leaves at most 0.490 centred diameter for a guaranteed fit at the small end. If 0.075 applies independently on both axes, only `0.64 − 2 × √2 × 0.075 ≈ 0.428` remains. Both are below even the provisional 0.524 lead diagonal before splay. Ask which convention applies and what tighter registration the actual process supports. Both suppliers list ±10% at 1.0 thickness and ±0.20 for normal routing. A 0.20 inward error would exceed the 0.177 chamfer budget below. Get separate bounds for internal cuts and tool radii.

## Check LIGHT against the actual kit

The review contains `light/LIGHT-xy.csv` and `light/LIGHT-z.csv`. Copy both to a private folder or generate blank sheets. Use one folder per combination of board process, kit revision, tolerances and carrier. Preserve the supplied coordinates. Keep evidence with the report. Commands work in a checkout or an extracted review.

```sh
python3 scripts/p1_optics.py --template kit-local
# Fill both files in kit-local from the actual evidence.
python3 scripts/p1_optics.py --check kit-local
```

### In-plane fit

Use mm from the upper-left of LIGHT, component side facing you, X right and **Y down**. Register every envelope to the same optical axis at (16, 10) and approved orientation. Do not recenter each lead to make it fit. Include angular play, alignment, forming, position and measurement uncertainty in the occupied region.

| Blank column | Required limit |
|---|---|
| `x_mm`, `y_mm` | Centre of the bounding region for that feature over the entire insertion path |
| `width_mm`, `height_mm` | Full widths of the axis-aligned bounding rectangle. For a post, repeat the enclosing circle's diameter in both columns |
| `inset_mm` | Positive distance lost inward from the nominal board opening anywhere around its perimeter. Include fabrication and relative registration errors once, plus required free clearance |
| `source` | Reference to the dimensioned drawing, process evidence, measurement method and assumptions for that row |

For a round opening, include half of any hole undersize plus the maximum radial centre error. For the octagon, obtain a bound that **includes internal tool radii at the corners**. The permitted opening must contain the nominal polygon moved inwards by the entered amount on every edge. For U1 and J2 the checker uses the farthest corner of each lead rectangle. For posts it uses centre separation plus radius. For the lens it checks the occupied rectangle against every side of the octagon.

At nominal dimensions a centred 28 × 8.484 rectangle leaves 0.35 at the sides but only `(2 × 0.35 − 0.45) / √2 = 0.177` at the chamfers. The [lead span example](ELECTRICAL.md#motion-boards) can already exceed a 0.72 hole. These are reasons to require actual limits. A conservative bounding box can also reject a shaped part that would fit. Obtain a more precise overlay in that case. Do not force the part or enlarge a drill without rechecking annuli and clearances.

### Vertical fit

Enter positive minimum and maximum values with a source for each interval. Use the guaranteed finished PCB range and the allowed range for the matched kit. Measure from the seated PCB underside to the glide mounting plane and separately to the optical reference, positive downward. Include preload, tilt, warping, wear and measurement uncertainty. Use the worst compressed glide and shim stack over the intended load and all feet. Supply the kit's allowed focus interval from its own reference.

The extremes are the distance to the glide seat plus compressed glide thickness minus the distance to the optical reference. The minimum uses the two shortest supporting dimensions and the largest optical offset. The maximum uses the opposite limits. Both must be strictly inside the intersection of the kit's limits and 2.4–3.2 mm. For example the unverified model gives `6.00 + 0.50 − 4.05 = 2.45`. Against 2.3–2.5 that leaves only 0.05 on either side of the common range. Use measured pad/shim options and recheck after any sole change.

The checker rejects blanks, nonpositive tolerance allowances, altered reference columns, nonpositive margins and missing rows. A positive result concerns only the entered geometry. It cannot establish authenticity, independent sourcing, illumination, timing, safety or fit under load. Continue with [the physical gates](BRINGUP.md).
