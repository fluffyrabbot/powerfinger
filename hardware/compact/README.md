<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# C2 · Compact surface pointers

> **Held.** The [access box and forearm cuff](../../docs/ACTIVE-LANE-CHECKLIST.md) lead.
> [What the review found](../../docs/DESIGN-RED-TEAM.md#what-happened-to-the-standing-designs).

**Hold fabrication, ordering, power, cells and wear.** The four routed
projects and mechanical assemblies are design proposals. No tested surface,
force, RF range, travel precision, operating life or final price is claimed.

Pick a form. The whole device moves with your hand. A replaceable rim detects
surface contact. A separate switch handles press, hold and release. With an
appropriate mapping a small movement can cover more screen area. The design
provides relative mouse input. A pen trace does not map a point on the table
to a fixed screen pixel. The pointer cannot see where a lifted tip is aimed.

| Device | Open in KiCad 10 | Intended fit | What to question first |
| --- | --- | --- | --- |
| PowerFinger | [Ring radio](ring/ring.kicad_pro) and [point](tip/tip.kicad_pro) | Open band, 30° finger, 9.15 mm nominal pad height | Does the case above the finger interfere with adjacent fingers or removal? Can a resting finger avoid pressing the key? |
| PowerPen | [Pen radio](pen/pen.kicad_pro) and [point](tip/tip.kicad_pro) | 50° pen, 16 mm default split grip, 18.8–20 mm radio section | Can a supported hand slide the nose and turn without catching an edge or fighting the tail weight? |
| PowerPuck | [Puck](puck/puck.kicad_pro) | Flat 28 mm diameter disc, 15 mm tall, shallow dish | Can a finger find the same forward direction again and click without moving the disc? |

The small circular tip PCB fits **inside** two devices. The puck includes the
same sensing circuit on its own board. All three use the same electrical
architecture, normally open contacts, voltage supervision, BLE firmware and
replaceable wear parts. There is no outside electronics box in the product.

## Boundaries and source files

- [Circuits, pin numbering and power limits](ELECTRICAL.md) · [contact and head nets](parts.csv)
- [Mechanical datums, assembly and repair](MECHANICAL.md) · [OpenSCAD entry](mechanics/compact.scad)
- [Fitted costs, price evidence and gaps](SOURCING.md) · [part listings](catalog.csv) · [allowances](materials.csv)
- [Bench plan and decision criteria](BRINGUP.md) · [locked, capture and pointer firmware](../../firmware/compact/README.md)

The native schematics and layouts are editable sources. Keep
[Compact.kicad_sym](Compact.kicad_sym), the [Compact.pretty](Compact.pretty/PAT9125EL.kicad_mod) footprints
and each local table in this relative arrangement. Open the project before
the board. The mechanical envelopes use the checked IPC-2581 component positions.
After reviewing a placement change, regenerate with
`python3 scripts/check_compact.py --write-placements`. Review the resulting
diff and rerun all cases. Exporting the electronics does not update switch,
wire, pack or support geometry automatically.

Retain [P1](../shared/P1/README.md) **only as an accessibility comparison
fixture**. Its interchangeable supports let someone compare grip and click
location with the same electronics. Disposable paper checks or a familiar
mouse can establish preferences without buying a fixture. Never connect the
P1 head, live controller, cabling or firmware to C2. The separate metal-shaft
experiment is still a research option. A rolling ball is absent from C2.

## Verification

Run these from the repository root. The first three commands need no radio,
CAD or embedded SDK. The fourth runs strict schematic, parity, layout and
native export checks with KiCad CLI 10. The fifth includes the existing ESP
experiments and sanitizers. The final command needs the separate
[Zephyr workspace](../../firmware/compact/README.md#local-builds).

```sh
scripts/verify-firmware-local.sh --fast
python3 scripts/compact_cost.py
python3 scripts/compact_limits.py
scripts/verify-firmware-local.sh --hardware-only
scripts/verify-firmware-local.sh --all
python3 scripts/verify_compact.py --all
```

The hardware path checks four C2 projects alongside six earlier projects.
It checks the plated bores, exposed contacts without paste, component
transforms on both faces, assembly coordinates and numbered schematic nets.
The host path exercises the exact C motion core, parser, signed transforms,
quote coverage and synthetic outliers. It cannot establish real tracking.

For an independent artwork and low-frequency screen use Python 3.12 with
Gerbonara 1.6.3, Shapely 2.2.0, NumPy and SciPy. Run in a private environment
with KiCad available. Include ReportLab for the paper checks. These dependencies
are optional offline tools and do not run on the pointer. Use fresh output
directories. Keep completed worksheets outside regenerated folders.

```sh
python3 -m unittest scripts.test_compact_cam scripts.test_p1_cam
python3 scripts/compact_cam.py --dc --output build-kicad/c2-review/circuits
python3 scripts/compact_limits.py --output build-kicad/c2-review/limits
python3 scripts/compact_cost.py --output build-kicad/c2-review/quotes
python3 scripts/compact_calibrate.py --templates build-kicad/c2-review/blanks
```

Inspect `circuits/copper.html` offline. Select a net or click copper.
Flip for the back view. The script discards its temporary Gerber and drill
files. It reconstructs plated conductors independently of Gerber net labels
and checks both against native exports. Test copies deliberately bridge the
contact, add paste, move a pin, change the outline, resize a drill and
route through the factory site. Detected mutations check the tests themselves.

## Offline review

For a single local handoff, install the optional tools above plus Pandoc,
ReportLab and an OpenSCAD CLI with the Manifold backend. From the repository
root choose an unused output path.

```sh
python3 scripts/compact_review.py --output build-kicad/c2-review
```

Open `index.html` locally. Select a device and rotate the model by dragging or
using the buttons. Inspect the whole assembly, electronics, key or point.
The separated view illustrates layers. It hides wire and shim reserves.
Check [the service sequence](MECHANICAL.md) before inferring access. Each
view fits its own frame. Use the paper sheets to compare physical sizes.
Under Pen, compare [shell weight and grip moment](MECHANICAL.md#pen-balance)
for five angles. Vary the support point, material density and force at
the tip. This is a static comparison of two case profiles only.

The generator reruns strict hardware and fit checks, reads the plotted
copper, and builds a local price calculator, blank worksheets, paper checks
and a checksummed review ZIP. Its source selection omits operator data,
correspondence, fabrication plots and flash images. The ZIP contains device
sources and selected tools. Use the full repository for verification and
regeneration. With Playwright, Chromium, WebKit and Firefox installed, check
the generated review with `node scripts/test-compact-review.cjs build-kicad/c2-review`.

`circuits/lands.csv` gives every pad centre in millimetres and a same-net
reference. `circuits/isolation.csv` gives one representative pair for each
pair of distinct conductors. These plans apply to **bare, unpowered boards**.
See the local circuit index for view orientation, assumptions and limitations.

## Paper fit

Use an OpenSCAD build supporting Manifold and the `openscad` CLI. Generate the
geometry and the two paper formats with the optional Python tools above.

```sh
python3 scripts/compact_fit.py --output build-kicad/c2-review/geometry
python3 scripts/compact_print.py build-kicad/c2-review/geometry build-kicad/c2-review/Letter.pdf
python3 scripts/compact_print.py --a4 build-kicad/c2-review/geometry build-kicad/c2-review/A4.pdf
```

Print at 100% and measure the 50 mm reference. Keep the page flat. Compare
the outline against a pen, finger rest or pointer you already use. Check the
height over the finger, space for neighbouring fingers, the widest part of
the pen and room to raise its point. Do not wrap anything around a finger.
A helper can move the paper. Record inability to reach, added support,
unwanted posture changes or a decision to stop. The
[offline task](../../companion/web/comparison/index.html) works with the
usual pointer in **Practice only**.

The [next review](BRINGUP.md) requires supplier drawings, actual prices and
an independent check of the enclosed emitter and supply before any build
decision. The public hardware source and instructions use CERN-OHL-S-2.0.
The software tools and firmware use MIT.
