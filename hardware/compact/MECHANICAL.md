<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# Mechanics and service · C2

**Engineering review only.** Use drawings, paper and virtual gauges now.
The following sequence specifies interfaces for a future qualified build.
Keep power and packs out. Check all fits with inert surrogates before any
electronic, powered or human work. The geometry has no safety approval.

## Choose a fit

Edit [compact.scad](mechanics/compact.scad) or use OpenSCAD overrides.
Millimetres. +Z is up from the desk. +Y is away from the operator. Angles are
measured up from the surface. In each form the sensor looks down. Its centre
defines the point of travel. Both slide and click operate without a shared
platform.

| Variable | Default | Range to explore |
| --- | ---: | --- |
| `finger` | 18 | 14–26 mm circular gauge including any personal liner. Not an anatomical fit or circumference claim |
| `ring_angle` | 30 | 20–40° on the band support |
| `pen_angle` | 50 | 30–70° built into the pair of shell halves |
| `grip` | 16 | 13–24 mm outside diameter of the split pen sleeve |
| `tail_relief` | 0.60 | 0–0.60 mm reduction in radius between the two upper pen bands. Zero gives a straight control |
| `seated` | true | false shows the rim protruding with no load. Its film lies 0.30 mm below the old desk plane in this view |
| `explode` | 0 | Positive millimetres separate layers for inspection only |

```sh
openscad -D 'form="pen"' -D 'grip=20' -D 'pen_angle=60' hardware/compact/mechanics/compact.scad
openscad -D 'form="ring"' -D 'finger=22' -D 'explode=6' hardware/compact/mechanics/compact.scad
```

- [Ring](mechanics/ring.scad). The pad sits 9.15 mm above the desk, with
  the relaxed switch top 0.54 mm below that datum. The open band carries
  a 17.72 × 27.70 × 14.57 mm dorsal case. At the default gauge the full
  assembly envelope is about 22.62 × 30.78 × 48.27 mm. The last number
  includes the height occupied by the finger and inclined case. Check
  knuckles, neighbouring fingers, approach under a tray and lateral strain.
  A flexible side with a single peel-away joint is essential. Avoid any
  continuous rigid finger loop or fastener needing a two-handed pinch.
- [Pen](mechanics/pen.scad). A 116 mm axial body rises from the elbow
  datum 6 mm above the desk. The handle stem is 11 mm across. The 18.8–20 mm
  upper section carries the module and pack one after the other. The bands
  reach 20.4 mm. The fixed 11.4 mm nose ends in a 7.66 mm wear ring.
  It is a surface pointer with a finite contact patch. Changing the lean
  requires different shell halves. Changing the grip requires a sleeve and
  rerouting the primary pair. Verify balance, rocking, yaw and edge catches
  with the intended support. Do not assume arbitrary tilt like a digitizer.
- [Puck](mechanics/puck.scad). The 28 × 15 mm body glides on three feet
  and the live rim. The three short grooves point forward. The top key sits
  in the dish. The hand can rest against the surrounding surface. Check
  drift, rotation, sliding versus tipping, re-acquisition and button force.

## Pen balance

The upper barrel narrows between the band shoulders. The inner bore, rails,
antenna reserve, connector and pack location stay fixed. The nominal wall
through the relieved span is 1.08 mm. The tradeoff is stiffness. For a
plain circular tube the ratio of second moments there is
`(9.4⁴ − 8.32⁴) / (10⁴ − 8.32⁴) ≈ 0.58`. Seams, ribs and bands change
this. Check flex, joint slip, torsion, drops, closure retention and pack
clearance under load. Keep the straight option for that comparison.

In the offline viewer select Pen and open the grip comparison. It uses
volume and centre of mass from the two closed shell meshes at each angle.
These are **shell contributions** for a hypothetical uniform 1 g/cm³
material and a pivot on the centreline 34 mm up the pen at the key.
The remaining parts are omitted. The results cannot predict hand effort.

| Angle | Straight pair, cm³ | Reduced pair, cm³ | Straight moment, N·mm | Reduced moment, N·mm |
| ---: | ---: | ---: | ---: | ---: |
| 30° | 9.81 | 8.44 | 2.95 | 2.30 |
| 50° | 9.87 | 8.50 | 2.18 | 1.70 |
| 70° | 9.89 | 8.52 | 1.15 | 0.90 |

For a grip at Y coordinate `g`, each added gram at `y` contributes
`0.00980665 × (g − y)` N·mm. The pen leans toward negative Y. Upward
reaction `F` at the point adds `−g × F` in the same direction as the
tail weight. At 50° the 34 mm pivot has a 21.85 mm horizontal arm.
The illustrative 0.172 N rim load below adds 3.76 N·mm. A lighter barrel
cannot compensate for a stiff contact. Measure actual centroids, load
curves, sideways drag, grip location and support separately. A steeper
shell may reduce this moment while asking for an unsuitable hand posture.

## Datum chain at the surface

See [optics.scad](mechanics/optics.scad). The desk is z=0 in the seated
state. Wear film is 0.15 mm thick. Fixed feet on ring and puck are 0.25 mm.
The lower keeper catches the shoulder at z=0.78 mm on release. In operation
the shoulder reaches the fixed stop at 1.76 mm. A keyed post guides travel.
The rim and wear film have a 4.90 × 4.32 mm rounded opening. The 4.50 ×
4.08 mm solid gauge tests a clear passage only. It does not model the
emitted beam, return cone, adhesive meniscus, dust, tilt or light safety.

The board seats at z=4.20 mm. With a 1.20 mm provisional package and joint
envelope the face is at 3.00 mm. The actual package, solder, finish and
seating surface could move this. Require a supplier datum and measure the
working height, including the change at full stroke. A clear window does
not establish optical compatibility with any surface.

SW1 sits behind the opening. At the seated stop the top of the carrier is
3.685 mm, the assumed electrode plane 4.165 mm. A 2.10 × 0.82 × 0.60 mm
conductive elastomer bridge is compressed by 0.120 mm. With 0.30 mm travel
it clears the pads by 0.180 mm on release. Four compliant dots at radius
4 mm, 0.74 mm across and 0.71 mm free height, compress to 0.41 mm. Require
actual rebound, pressure, hysteresis, electrical resistance and wear tests.
The rigid shoulder must carry the final load before the board or sensor.
A stuck contact could keep motion enabled after lift.

**Match the cap to a measured stack.** A ±0.10 mm gap variation defeats the
nominal design. Measure the gap without the bridge at the hard stop, available
travel and free bridge thickness including any backing. Use micrometres
and include uncertainty, finish, wear and material variation. Record the
largest observed shortfall from full seating with the actual skates, film,
surface, load and tilt. Use that upper bound as `--lost-um`. An omitted
value assumes perfect seating. A hypothetical gap of 460–500, minimum travel
280 and cap 590–610 leaves 30 µm to share across **all** seating losses.

```sh
python3 scripts/compact_limits.py --bridge 460 500 280 590 610 --lost-um 30
```

The screen asks for 60–165 µm compression (10–27.5% of nominal stock) and
at least 120 µm released clearance. These are design hypotheses. The example
spans 60–150 µm compressed with 130 µm minimum clearance. It fails at 31 µm
lost travel. At the same assumed gap and stock **variation**, a thinner
400 µm cap with 75 µm nominal compression leaves only 5 µm of travel loss
under the same percentage goals. Moving the rigid post down 155 µm gains
margin without changing the boards. A 700 µm cap with 140 µm nominal
compression leaves just 110 µm of release at the adverse corner.

Verify actual force, debris, bounce, angled lift, resistance and creep.
The active bridge area projected onto the post is 1.72 mm². The four
return dots occupy another 1.72 mm² in total. At a hypothetical uniform
mean stress of 50 kPa on both, the axial reaction would be about 0.172 N
before guide losses. The dots and cap work at different strains. Require
separate load curves, contact resistance and a combined force measurement
at operating travel. A material suitable for static shielding can shed,
creep or fail as a repeatedly switched contact. Reject on any of those
outcomes or if users cannot settle without unintended presses. The
CAM overlap screen samples translations ±0.20 mm and rotation ±4° with
a mask reserve. It measures a projected minimum of 0.4414 mm² per electrode
in 27 poses of each optical board. Check the deformed cap physically.

## Tilt, sliding and off-centre presses

The [fit tool](../../scripts/compact_fit.py) removes the moving rim, leaves
all fixed surfaces and checks the worst direction of tilt for each fit. For
a fixed vertex at cylindrical radius **r** beyond the 3.83 mm film radius
and height **z**, the travel loss **d** occurs at an angle with tangent
`(z + d) / (r − 3.83)`. Take the smallest angle over the mesh. These are
ideal hard-plane thresholds with no initial mismatch. A loss from stack
variation, debris or wear consumes the same budget.

| Shape | First fixed touch | 30 µm lost | 120 µm lost | 300 µm lost |
| --- | ---: | ---: | ---: | ---: |
| Ring | 0° | 0.39° | 1.57° | 2.90–3.92° |
| Puck | 0° | 0.21° | 0.83° | 2.08° |
| Pen | 12.48° | 13.92° | 16.44–18.13° | 16.92–25.95° |

These are extra angles from the **seated** body, independent of the chosen
grip slope. They do not establish optical tracking or switch operation. The
30° pen with a 24 mm grip meets the surface earlier at high tilt. The
120 µm column consumes all nominal cap squeeze. In practice guide play,
elastic deformation and rocking can open one contact much earlier.

Place three equal fixed skates at 90°, 210° and 330° about the point.
The ring uses Ø2.20 mm skates at 7.11 mm radius. The puck uses Ø3.10 mm
at 10.55 mm. Check the whole backing, with 0.10 mm placement allowance,
against the case. Measure the bonded stacks as a set. Match or replace
all three and the wear film if the device rocks, an edge catches or the
rim cannot close reliably. Keep adhesives clear of the moving parts.

The nearest side of the fixed contact hull is 4.65 mm from the ring
centre and 6.82 mm on the puck. A vertical force at the edge of the
7.2 mm key thus leaves 1.05 and 3.22 mm respectively in an ideal rigid
model. Dividing that reserve by key height gives a worst-direction
lateral-to-downward force ratio of 0.12 and 0.22 at incipient tipping
if only the key force acts. Weight, hand contact, rim reaction, friction
and soft feet change this result. Compare sliding, tipping and unwanted
activation with measured loads. The pen requires hand support.

## Independent primary

[primary.scad](mechanics/primary.scad) specifies a replaceable membrane
candidate with two separate lower poles and a conductive bridge on the
underside of the movable top film. The outer targeting ridge can be felt.
Primary connects to J2, completely separate from SW1. It should be possible
to point without clicking and click without bearing down on the desk.
Neither force nor independence has been demonstrated.

Generate a 2D review layer by selecting `part="pattern"` and a `key_layer`
of `base`, `poles`, `spacer`, `bridge`, `cover`, `tail` or `target`.
The disc centre is the common origin. Keep the viewBox coordinates when
overlaying these independently cropped SVGs. Mirror the conductor on the
underside of the cover when making its tool.

```sh
openscad -o pen-poles.svg -D 'form="pen"' -D 'part="pattern"' -D 'key_layer="poles"' hardware/compact/mechanics/compact.scad
```

- Target envelope Ø7.20 mm × 0.38 mm plus 0.20 mm relief. Proposed stack
  from below is 55 µm removable backing, 100 µm PET, 20 µm lower print,
  90 µm spacing above the lower print, 75 µm upper PET and 40 µm skin.
  A 20 µm upper bridge projects into the gap, leaving 70 µm nominal.
  The spacer sits on bare PET outside the poles and needs a net height
  of 110 µm there, including its bonding layers. Keep the edge vent clear.
- Conductive traces are 0.36 mm wide on a 1.36 mm insulated tail. The
  coverlay brings its nominal thickness to 0.23 mm. Leave the final
  1.20 mm for the termination. Review bond process, insulation, minimum
  bend radius, registration and strain relief with a switch fabricator.
  Do not hand-solder directly onto unsupported polymer.
- The ring tail exits toward the fixed side. The pen routes toward the
  radio through a port behind the active face. The puck uses the lid
  channel. Check that the active area is fully supported. Insulate both
  joint ends. A remote passive contact can be evaluated off body in
  place of the key, never in parallel or linked to another powered board.

## Wire paths and strain relief

`part="loom"` reports centre lengths from the same points used to model the
leads. The [fit tool](../../scripts/compact_fit.py) evaluates all fits in
`geometry/fit.json`. At the ring's two branches the key pair joins the
six point conductors along the fixed side. Count that shared length once per
conductor. The pen carries the key pair in a second route. No optical lead
leaves the puck board.

| Nominal fit | Point, one leg | Key, one leg | Signal wire scenario | Point supply pair |
| --- | ---: | ---: | ---: | ---: |
| Ring | 54.09 mm | 47.23 mm | 0.579 m | 0.267 Ω |
| Pen | 82.63 mm | 69.17 mm | 0.794 m | 0.370 Ω |
| Puck | On board | 15.45 mm | 0.071 m | On board |

The scenario adds 20 mm per loose conductor and assumes at most 1.8 Ω/m
at the worst operating temperature. Verify the [series allocation](ELECTRICAL.md)
after flexing. Use nominal 36 AWG flexible stranded copper as a sourcing
lead. The [Daburn 2452/36 drawing](https://www.daburn.com/specs/2452_PTFE_Spec.pdf)
lists 0.236 mm nominal OD. Require a measured maximum 0.28 mm for this
screen. No wire is qualified. Pack leads are separate, supplied with the
pack. Require 0.38–0.44 mm OD within the selected ACH contact limits,
plus verified conductor area, insulation, crimp and current rating.

The model assumes straight bundles of round wires. Two touch side by side,
six fit in a circle three diameters across, and seven around one need
`1 + 1/sin(π/7)` diameters. The case check uses conservative faceted
envelopes. It does not solve bending or the space for exits and splices.
The pack routes show local exit space only. They cannot demonstrate
unplugging. Require actual termination and service loops, measured minimum
bend radius, adequate slack for supported opening and strain relief at
both ends. Reject any layout that loads the pouch, crosses the peel side
or needs wire tension to stay assembled.

## Assembly sequence for review

Use [the electrical numbering](ELECTRICAL.md). Verify visual orientation and
all dry contacts on isolated boards. All board and cell models are clearance
volumes. The translucent or solid representations of flexible parts do not
specify a print process. The 18.5 × 12.6 × 4.4 mm pack gauge includes
protection, insulation and all tolerances, excluding separately routed leads.
The box is a maximum for inert fit evaluation. It makes no allowance for an
unapproved swollen pack.

1. Inspect both PCB faces, finish, edge burrs and dry lands. Keep the emitter
   area protected. Confirm the optical package and SW1 face down. Use J4 on
   the open controller only. Remove the probe before enclosing. Do not use
   the case or its metalwork to press against solder.
2. Register the four compliant dots under the stop and the cap on the keyed
   carrier. Install the sliding rim from below, with the cap to the rear.
   Install the flush keeper and replaceable film. Use a removable exterior
   restraint at the seam. Keep all retention material off the moving lip,
   aperture, guide and feet. Verify the restraint survives shear and releases
   without debris. No snap force or tape adhesion is assumed by CAD.
3. For ring or pen, preassemble and continuity-check the six-wire harness
   straight through by pin number. The [tip](tip/tip.kicad_pcb) enters from
   above the socket. Align the contact with the keyed post. Fit the side
   wrap and insulating top annulus, leaving J3 and components free. The
   unbranched centre paths in CAD are approximately 54 mm in the nominal
   ring, 47–71 mm across the ring gauges, and 83 mm in the pen. Add measured
   fanout, bend and service slack. These are not cut lengths. The tip loom
   reserve is about 1.36 mm across. Check actual bundle packing, insulation,
   bends, resistance, strain relief and the separate primary pair.
4. **Ring.** Route the loom over the point through the lower lateral channel.
   Fit the supported key in the upper seat, tail through the second channel,
   then the soft load liner. Close the seat on the lower body. Route the
   insulated bundle along the fixed textile wing only. Keep the other wing
   peelable with its broad pull tab toward the knuckle. Lead both pairs through
   the dorsal side port without crossing
   the finger opening. Seat the controller on its rails, antenna forward.
   Match insulating shims, fit the separate load tray, inert gauge and lid.
   Verify the peel tab is reachable from the desired side.
5. **Puck.** Align the single board vertically on the stops in the cup.
   Check SW1 registration before fitting the side and top shims. Route the
   primary pair up the side slot, through the tray cutout and under the
   lid tail. Keep slack for lid removal. Fit the isolated tray, inert gauge,
   lid and three equal feet. Prevent force on the pouch area.
6. **Pen.** Bring the point socket to the elbow. Lay the harness along
   the stem in one open half. Seat the radio on the longitudinal rails,
   antenna toward the tail. Fit the inert pack gauge between the skirts.
   Keep its lead and the optical loom separate. Feed the primary pair out
   under the removable grip. Close the second half and fit the three
   removable bands. Fit the slit sleeve and key. Retain the nose at its
   outer seam, clear of the film. Test torsion, grip movement and flex.
7. For each form, select nonconductive shims against measured PCB thickness.
   The nominal axial gap above a 0.80 mm PCB at the tip, ring tray or puck
   tray is 0.18 mm. The compressed board pad is `0.98 − pcb_t`. Other shims
   and the pen channel require separate fit checks. Use peelable seam strips
   on reopenable joints. Keep the antenna, pouch, optical path, switches and
   release tab free. Confirm service access, retention and strain under load.

## Disassembly

Keep the device off the body. De-energize the external source and remove all
probes. For ring or puck, release the seam strip, lift the lid within the
available switch slack and support the tray independently. For pen, free
the split grip and bands before separating the halves sideways. Remove
inert gauges by their tabs. If a pack is ever qualified, a design review
must first demonstrate safe access to the J1 housing with the tray in place
or supported, isolation before any board handling, and no tug on the leads.
Never pry a pouch, peel it from glue, squeeze it, or charge through a board.

Lift boards by their free edges. A technician can desolder and renew the
loom at the numbered lands with the source absent. Release the perimeter
restraint, retain the four dots, and withdraw the keeper and rim downwards.
Replace switch, glides, liner, cap, bands and insulating shims individually.
Service integrated components by board replacement or qualified rework.
Recheck insulation, free return, contact, clearances and orientation.

## What has been checked

The [fit tool](../../scripts/compact_fit.py) checks 27 closed rigid and soft
meshes, 50 seated/released models, nine nominal insertion cases and twelve
additional thickness and insertion cases at the default fits. It also
requires nine deliberate interference controls to be detected. Support
checks cover 25 size and angle combinations and four adhesive footprint
cases. Two oversized adhesive offsets must fail the footprint check. Models
sample 0.74 and 0.96 mm finished board thickness with matched shims and
0.01 and 0.07 mm electrode projection. Review actual supplier tolerances.
The thickness cases are fit probes, **not** guaranteed process limits.
No load, elasticity, wear, retention, conductor fatigue, comfort, pack
safety, skin compatibility, optical field or human performance is simulated.
