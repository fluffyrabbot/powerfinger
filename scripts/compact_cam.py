#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Independent C2 artwork review. Plot into temporary storage and retain review outputs only."""
from __future__ import annotations

import argparse
from collections import Counter
from importlib.metadata import version
from itertools import combinations, product
import json
from pathlib import Path
import subprocess
import tempfile
import warnings
import xml.etree.ElementTree as ET

import shapely as geo
from shapely.affinity import rotate, translate

if __package__:
    from . import check_compact as design, compact_cost, p1_cam as cam
    from .check_p1 import require, board_pads, netlist, xy
else:
    import check_compact as design, compact_cost
    import p1_cam as cam
    from check_p1 import require, board_pads, netlist, xy

LAYERS = "F.Cu,B.Cu,F.Mask,B.Mask,F.Paste,B.Paste,F.Silkscreen,B.Silkscreen,Edge.Cuts"
LABELS = {"ring": "Ring", "pen": "Pen", "puck": "Puck", "tip": "Ring and pen tip"}


def kicad(*args):
    subprocess.run(["kicad-cli", *args], check=True, timeout=120, stdout=subprocess.DEVNULL)


def plot(folder, output, name):
    folder.mkdir()
    path = design.BASE / name / name
    pcb = path.with_suffix(".kicad_pcb")
    kicad("sch", "export", "pdf", "-o", output / f"{name}.pdf", path.with_suffix(".kicad_sch"))
    kicad("pcb", "export", "gerbers", "-l", LAYERS, "--check-zones", "-o", str(folder)+"/", pcb)
    job = json.loads((folder / f"{name}-job.gbrjob").read_text())
    spec = job["GeneralSpecs"]
    require(spec["LayerNumber"] == 2 and spec["BoardThickness"] == .8 and
            len(job["FilesAttributes"]) == 9, "C2 plot stack changed")
    kicad("pcb", "export", "drill", "--format", "excellon", "--excellon-units", "mm",
          "--excellon-zeros-format", "decimal", "--excellon-separate-th", "-o", str(folder)+"/", pcb)


def border_plot(folder, name):
    path, = folder.glob("*.gm1")
    gerber = cam.GerberFile.open(path)
    edges = [p for obj in gerber.objects for p in obj.to_primitives(unit=cam.MM)]
    require(gerber.file_attrs[".FileFunction"] == ("Profile", "NP") and
            all(p.polarity_dark for p in edges), "unexpected profile")
    if name == "tip":
        require(len(edges) == 2 and all(isinstance(p, cam.gp.Arc) and p.clockwise and
                (p.cx, p.cy, p.y1, p.y2, abs(p.x1-p.cx), p.x1+p.x2) ==
                (50, -50, -50, -50, 4.5, 100) for p in edges) and
                edges[0].x1 == edges[1].x2, "expected two half circles")
        return cam.disc(50, -50, 4.5)
    shape = translate(geo.Polygon(design.OUTLINES[name]), 50, -50)
    lines = [[(p.x1, p.y1), (p.x2, p.y2)] for p in edges if isinstance(p, cam.gp.Line)]
    require(len(lines) == len(edges) == len(design.OUTLINES[name]) and
            shape.boundary.equals(geo.MultiLineString(lines)), f"{name} different outline")
    return shape


def check_layer(folder, doc, labels, group, i):
    level, side, suffix = (("L1", "Top", "t"), ("L2", "Bot", "b"))[i]
    copper, pins = cam.layer(folder, "g"+suffix+"l", ("Copper", level, side))
    masks = cam.layer(folder, "g"+suffix+"s", ("Soldermask", side))[0]
    paste = cam.layer(folder, "g"+suffix+"p", ("Paste", side))[0]
    legend = cam.layer(folder, "g"+suffix+"o", ("Legend", side))[0]
    expected = Counter(((ref, num), *xy(pad.find("Location")))
                       for pad, ref, num in board_pads(doc, ("F.Cu", "B.Cu")[i], labels))
    require(Counter((key, x, y) for key, x, y, _ in pins) == expected, f"{side} plotted pins moved")
    opening = geo.union_all(masks)
    require(not opening.intersects(geo.union_all(legend)), f"{side} silk over mask")
    pads = geo.union_all([shape for _, _, _, shape in pins])
    # KiCad emits polygonal openings with mask sliver removal on. A 24-sided
    # opening on the .8 mm probe pads retracts .00394 at the midpoint of a chord.
    require(len(masks) == len(pins) and pads.buffer(.055).difference(opening).area < cam.TOL_AREA
            and opening.difference(pads.buffer(.063, quad_segs=64)).area < cam.TOL_AREA,
            f"{side} mask drift")
    intended = [shape for (ref, _), _, _, shape in pins if group[ref]["item"] != "land"]
    require(len(intended) == len(paste) and
            geo.union_all(intended).symmetric_difference(geo.union_all(paste)).area < cam.TOL_AREA,
            f"{side} stencil differs from fitted devices")
    return copper, pins, masks, paste


def optic_checks(name, planes, masks, pins):
    # Pad 9 has no electrical assignment or toleranced centre in the brief.
    # The chosen clearance is provisional. Measure it in the actual bottom copper.
    y = -50 - (6.40 if name == "puck" else 0)
    centre = geo.Point(51.1, y)
    metal = geo.union_all(planes[1])
    clearance = metal.distance(centre)
    require(clearance >= .515 and centre.distance(geo.union_all(masks[1])) >= .49,
            f"{name} factory test site exposed or routed")
    contact = geo.box(50-1.05, y-2.95-.41, 50+1.05, y-2.95+.41)
    lands = {key: shape for key, _, _, shape in pins[1] if shape.intersects(contact)}
    require(set(lands) == {("SW1", "1"), ("SW1", "2")}, "bridge lands changed")
    uncovered = contact.intersection(geo.union_all(masks[1])).intersection(metal)
    require(len(list(geo.get_parts(uncovered))) == 2 and
            all(land.intersection(uncovered).area > .65 for land in lands.values()),
            "separate dry contact faces required")
    # Conservative mask reserve for a 3 mil shift in any direction. Sample at
    # both ends of the guide play and an assembly angle error about the cap.
    # Exposed metal here estimates possible overlap, never actual contact area.
    openings = geo.union_all(masks[1])
    guaranteed = openings.buffer(-.0762)
    faces = [land.intersection(guaranteed) for land in lands.values()]
    other = geo.union_all([opening for opening in masks[1]
                           if not any(opening.intersects(land) for land in lands.values())]).buffer(.0762)
    overlaps = []
    for x, dy, angle in product((-.20, 0, .20), (-.20, 0, .20), (-4, 0, 4)):
        envelope = translate(rotate(contact, angle, origin="center"), x, dy)
        require(not envelope.intersects(other), "bridge could reach a third electrode")
        overlaps.append(min(envelope.intersection(face).area for face in faces))
    require(min(overlaps) > .30, "bridge has little land left after guide play")
    return dict(test_site_radius_mm=round(clearance, 4), bridge_exposure_mm2=round(uncovered.area, 4),
                sampled_bridge_min_per_land_mm2=round(min(overlaps), 4), samples=len(overlaps))


def inspect_board(root, name, group):
    folder = root / name
    labels = netlist(ET.parse(root / f"{name}.xml").getroot(), group, "PowerFinger_C2")
    doc = ET.parse(root / f"{name}-ipc.xml").getroot()
    for node in doc.iter():
        node.tag = node.tag.split("}")[-1]
    border = border_plot(folder, name)
    holes = cam.drilled(folder, doc)
    planes, pins, masks, paste = zip(*(check_layer(folder, doc, labels, group, i) for i in (0, 1)))
    physical, _, vias = cam.connected(planes, holes, pins, labels)
    gap = min(cam.separation(layer) for layer in physical)
    web = min(cam.separation(list(enumerate(layer))) for layer in masks)
    edge = min(border.boundary.distance(p) for layer in planes for p in layer)
    require(all(border.covers(p) for layer in planes for p in layer), f"{name} copper outside outline")
    require(gap >= .16-cam.EPS and web >= .11-cam.EPS and edge >= .40-cam.EPS,
            f"{name} CAM clearance drift {gap} {web} {edge}")
    report = dict(net_endpoints=len(labels), plated=len(holes), top_stencil=len(paste[0]),
                  bottom_stencil=len(paste[1]), min_spacing_mm=round(gap, 4), min_mask_web_mm=round(web, 4),
                  min_edge_mm=round(edge, 4), min_outer_edge_mm=round(edge, 4),
                  total_islands=list(map(len, physical)),
                  **cam.bore_clearances(physical, vias, masks, tented_diameter=.30))
    if name in ("tip", "puck"):
        report.update(optic_checks(name, planes, masks, pins))

    # Same top-left origin and +Y up for the DC model and the interactive preview.
    x0, y1, x1, y0 = border.bounds
    size = (round(x1-x0, 4), round(y0-y1, 4))

    def shift(shape):
        return translate(shape, -x0, -y0)

    physical = [[(net, shift(shape)) for net, shape in layer] for layer in physical]
    points, terminals = [], {}
    for i, layer in enumerate(pins):
        for key, x, y, _ in layer:
            label = ".".join(key)
            net = labels[key] if labels[key] != "-" else "NC "+label
            points.append((net, key, x-x0, y-y0))
            terminals[label] = (net, i, x-x0, y-y0)
    vias = [(net, x-x0, y-y0, d) for net, x, y, d in vias]
    view = cam.preview(LABELS[name], size, report, physical, points, vias,
                       [[shift(p) for p in side] for side in masks],
                       [[shift(p) for p in side] for side in paste], shift(border))
    print(f"{name} {len(labels)} lands, {len(vias)} vias. Copper {gap:.4f}, web {web:.4f}, edge {edge:.4f} mm",
          flush=True)
    return view, (size, physical, terminals, vias)


def paths_for(name):
    """Isolated test currents. Radio and head cases share the first two nets."""
    if name == "tip":
        return {"HEAD": [("J3.1", "U5.1"), ("J3.1", "U5.3")], "GND": [("U5.4", "J3.2")]}
    integrated = name == "puck"
    return {
        "PACK": [("J1.1", "Q1.3")], "VIN": [("Q1.2", "U2.1")],
        "V3": [("U2.5", "U1.10"), ("U2.5", "U3.1")],
        "START": [("U3.6", "R2.1")],
        "HEAD": [("R2.2", dst) for dst in (("U5.1", "U5.3") if integrated else ("J3.1",))],
        "GND": [("U1.11", "J1.2"), ("U5.4" if integrated else "J3.2", "J1.2")],
    }


def voltage(name, size, layers, terminals, vias):
    if __package__:
        from . import p1_dc as dc
    else:
        import p1_dc as dc
    cases = []
    for step, foil, wall in ((.05, 35, 20), (.035, 35, 20), (.025, 35, 20), (.025, 70, 25.4)):
        losses, values, stats = {}, {}, {}
        for net, endpoints in paths_for(name).items():
            grid, links, x, y = dc.mesh(layers, vias, net, step, size, thickness_mm=.8, wall_um=wall)

            def pad(ref):
                label, side, cx, cy = terminals[ref]
                require(label == net, f"{name} unexpected {ref} on {label}")
                return dc.terminal(grid[side], x, y, [(cx, cy)])

            legs = [(pad(a), pad(b)) for a, b in endpoints]
            sheet = dc.RHO / (foil * 1e-6)
            values[net], stats[net] = dc.solve(dc.laplace(grid, links, sheet), legs[0][1][0][0], legs)
            losses.update({f"{net} {a} to {b}": resistance for (a, b), resistance in
                           zip(endpoints, values[net])})
        if name == "tip":
            loops = {"head": max(values["HEAD"]) + values["GND"][0]}
        else:
            supply = values["PACK"][0] + values["VIN"][0]
            loops = {"radio": supply + values["V3"][0] + values["GND"][0],
                     "head": supply + values["V3"][1] + values["START"][0] +
                     max(values["HEAD"]) + values["GND"][1]}
        cases.append(dict(step_mm=step, thickness_um=foil, wall_um=wall, branch_ohms=losses,
                          loop_ohms=loops, diagnostics=stats))
    return dict(assumption="Separate currents in copper only. Omit parts, joints, loom and transients. "
                "Head uses the larger of VDD or VLD path resistance. Add tip for ring and pen.",
                board_mm=.8, reference_celsius=20, thin_hot=dc.STRESS,
                numpy=dc.np.__version__, scipy=dc.scipy.__version__, cases=cases)


def witnesses(name, size, terminals):
    """Nominal pad centres on bare boards. NC pads are separate conductors."""
    conductors, lands, pairs = {}, [], []
    for pad, (net, side, x, y) in sorted(terminals.items()):
        require(0 < x < size[0] and 0 < -y < size[1], f"{pad} outside board bounds")
        require(not net.startswith("NC ") or net == "NC " + pad, "pooled NC pads")
        anchor = conductors.setdefault(net, pad)
        lands.append(dict(board=name, pad=pad, net=net, side=("F", "B")[side],
                          front_view_right_mm=round(x, 5), front_view_down_mm=round(-y, 5),
                          face_view_right_mm=round(size[0]-x if side else x, 5),
                          same_net_anchor=anchor if pad != anchor else "",
                          measured_ohm="", result="unmeasured", record_id="", notes=""))
    for (n1, a), (n2, b) in combinations(conductors.items(), 2):
        pairs.append(dict(board=name, net_a=n1, pad_a=a, net_b=n2, pad_b=b,
                          measured_ohm="", result="unmeasured", record_id="", notes=""))
    return lands, pairs


def circuit_index(out, with_dc, parent):
    tour = '<a href="../index.html">← Device review</a> / ' if parent else ""
    dc = ' · <a href="drops.json">Copper resistance model</a>' if with_dc else ""
    sheets = " · ".join(f'<a href="{name}.pdf">{label}</a>' for name, label in LABELS.items())
    (out / "index.html").write_text(f"""<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>PowerFinger C2 / Circuit review</title>
<style>
body{{max-width:42em;margin:5vw auto;padding:1em;color:#123640;font:1.15em/1.55 system-ui,sans-serif}}
strong{{color:#993914}}a{{color:#00635b;text-underline-offset:.18em}}h1,h2{{line-height:1.15}}
</style>
{tour}<strong>C2 · Engineering review · Hold fabrication, orders and power</strong>
<h1>Four circuits, three pointers</h1>
<p>Ring and pen each include the round point. The puck has the same imager on its own board.</p>
<p><a href="copper.html">Trace a net</a> · <a href="cam.json">Clearances</a>{dc}</p>
<h2>Schematic PDFs</h2><p>{sheets}</p>
<h2>Bare board worksheets</h2>
<p><a href="lands.csv">Pad centres and continuity</a> · <a href="isolation.csv">Isolation pairs</a></p>
<p>For planning only. Keep these blank masters and make a copy per specimen.
These checks apply only to bare, unpowered boards with no components, bridges, cables or cells.
The CSVs give no probe clearances, test settings, limits or measurement results.</p>
<p>Use the upper left of the board bounding box, including on the disc. Down is positive.
Front view looks through to the back. Face view mirrors the back horizontally with the top edge
held up. Confirm each pad against the copper drawing.</p>
<p>On each net one pad is the reference and has a blank anchor field. The remaining pads
reference that first pad. Isolation uses one pair per two distinct conductors, including
isolated NC lands. Confirm continuity first. Partial opens can hide bridges from these pairs.
Use separate records for optical alignment, populated assemblies and loom checks.</p>
</html>""", encoding="utf-8")


def review(out, with_dc=False, parent=False):
    out.mkdir(parents=True, exist_ok=True)
    views, drops, lands, pairs = {}, {}, [], []
    require(all(not (out / f).exists() for f in ("isolation.csv", "lands.csv")),
            "Use a new output directory to protect existing worksheets")
    with tempfile.TemporaryDirectory() as tmp, warnings.catch_warnings():
        warnings.simplefilter("error", SyntaxWarning)
        root = Path(tmp)
        design.check(root, False)
        for name, parts in design.population().items():
            plot(root / name, out, name)
            views[name], metal = inspect_board(root, name, parts)
            rows, comparisons = witnesses(name, metal[0], metal[2])
            require(len(rows) == views[name]["stats"]["net_endpoints"], "missing worksheet pin")
            lands.extend(rows)
            pairs.extend(comparisons)
            if with_dc:
                drops[name] = voltage(name, *metal)
    evidence = dict(revision="C2", release="HOLD", gerbonara=version("gerbonara"),
                    shapely=geo.__version__, units="mm", clearance_tolerance=cam.EPS,
                    boards={name: view["stats"] for name, view in views.items()})
    cam.write_review(out, evidence, views, "C2")
    compact_cost.write(out / "lands.csv", lands)
    compact_cost.write(out / "isolation.csv", pairs)
    circuit_index(out, with_dc, parent)
    if with_dc:
        (out / "drops.json").write_text(json.dumps(drops, indent=2, allow_nan=False)+"\n")
    print("Temporary plots discarded. No manufacturing, continuity or safety approval.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--dc", action="store_true")
    args = parser.parse_args()
    review(args.output, args.dc)
