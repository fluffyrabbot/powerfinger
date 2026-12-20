<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# PowerFinger P1 · Controller and passive switch feasibility

**HOLD · Engineering and pricing review only.** No build, reservation, substitution, shipment or charge is authorized. Please flag exceptions and return a marked process proposal before changing any data. All dimensions are in mm.

## Scope for pricing

Quote **one set** and **ten sets** as alternatives. One set contains one CORE and one CONTACT. Please separate the following costs in USD and identify minimum quantities, pack increments, excess parts, attrition, tooling, panel charges, inspection, delivery and validity.

1. Bare boards by design, including electrical test. State the guaranteed finished stack, copper, plating, solder mask, hole and routing tolerances.
2. CORE component supply and top-side assembly. See `bench-bom.csv` and `core/core-smt-review.csv`. List any manufacturer or order code you cannot obtain. Keep all suffixes and supply traceability. Quote placement of customer-supplied parts separately if practical.
3. CONTACT bare as the default. Quote the dome with an identified replaceable retainer as a separate option. Include retainer thickness, placement tolerance, vent path and removal method. No solder on the switch.
4. Quote optional hand attachment of prepared insulated tails as a separate operation. Base pricing leaves **all J pads bare**. No power, programming, batteries, sensor, USB receiver or other assemblies.

## Board review

| Check | CORE | CONTACT |
|---|---|---|
| Finished outline at Edge.Cuts centreline | 28 × 20 | 10 × 13 |
| Plated drill hits | 40 × Ø0.25 | 4 × Ø0.25 and 1 × Ø0.41 |
| Nonplated drill hits | 0 | 0 |
| Top SMT | 25 placements | None |
| Stencil | Top only, confirm apertures and thickness | None |

Use the two copper layers and nominal 1.0 finished FR-4. Price 1 oz outer copper and report guaranteed minimum foil and barrel thickness. Job-file finish is unspecified. Propose a flat lead-free finish for CORE and a separately qualified contact finish for CONTACT. Confirm mask registration and dams. Tent the Ø0.25 circuit vias on both faces. Preserve pad openings. No paste on tails, service lands, switch or underside. Keep the plated and empty nonplated drill files distinct.

**Routed separation only.** Please supply a panel or carrier drawing with routing, tabs, support, tooling, fiducials and removal sequence. Keep break points, nibs, tooling and panel material clear of the module, switch, cables and probe path. No V-scoring. CORE U1 extends 5.4 past the right edge over Y = 3.4 to 16.6 measured down from the upper left. Provide clearance for the entire component and free antenna. Confirm manufacturability with the overhang in place, including separation without loading the module. Return panel quantities and cost of any mandatory overbuild.

Use nominal top-view KiCad positions in mm from the upper left, X right and negative Y down. Confirm pick origins, reel rotation, pin 1, polarity, land patterns, stencil reduction, reflow limits and inspection of hidden ground joints on U1. Return a marked placement preview and proposed X-ray coverage. No production stencil is approved.

## CONTACT needs a clear vent

SW1 is a mechanical Snaptron RCG05200N. Preserve the Ø2.03 centre electrode, Ø4.00 inside and Ø5.76 outside ring and Ø5.96 top mask opening. Report the finish, hardness, thickness, flatness and any exposed conductor in the switch area. Confirm compatibility with repeated low-current switching. Separate pricing for nickel or hard gold on contact surfaces is welcome. Keep wire pads solderable. Do not assume ordinary immersion gold meets the wear requirement.

The **Ø0.41 finished plated hole at (5, 5)** measured right and down is an air vent. Please specify minimum clear aperture after processing, inspection of **every** vent, and any process restriction. Keep both faces open. No tent, plug, fill, paste, adhesive, solder or support blocking it. No enlargement without switch approval.

## Optional hand work and service

Remove the source and all service connections before fitting or removing parts. Use supported insulated tails, removable strain relief and metered pin identification. Price six wire joints per set separately if offered.

| Board | Optional hand joints | Remain bare |
|---|---|---|
| CORE | J1.1 simulator positive, J1.2 return, J3.3 primary, J3.2 return | J2 all, J3.1 auxiliary, J4 all six service pads |
| CONTACT | J1.1 normally open signal, J1.2 return | SW1 electrodes and vent |

The two switch leads terminate in a passive detachable plug and socket. There is no supply on the service jig. Check isolation, correct polarity, electrical continuity, open-at-rest and free return after release. For repair, isolate and disconnect, release restraints and lift the removable retainer before changing the dome. Avoid loading pads. Remove the entire board for supported solder rework and repeat inspection after any repair.

Hardware under CERN-OHL-S-2.0. See the enclosed licence and native sources for these two boards. Please retain the design revision with any response.
