#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# /// script
# requires-python = ">=3.11"
# dependencies = ["gerbonara==1.6.3", "shapely==2.2.0"]
# ///
"""Optional independent check of plotted P1 copper and plated drill connectivity.

Install the two listed free libraries locally, then pass --cam to p1_review.py.
Use the Gerbonara renderer for KiCad X2 objects. The subset here accepts only
these outlines and optical cutouts, dark additive drawing commands, positive metal,
negative mask openings and metric KiCad point drills. Reject unfamiliar input.
"""
from __future__ import annotations

from collections import Counter, defaultdict
from itertools import combinations
from importlib.metadata import version
from pathlib import Path
import json
import warnings
import xml.etree.ElementTree as ET

from gerbonara import GerberFile, ExcellonFile, MM, graphic_primitives as gp
from gerbonara.graphic_objects import Flash
from gerbonara.utils import approximate_arc
import shapely as geo

if __package__:
    from .check_p1 import (SIZES, WINDOW, CLIP_X, CLIP_Y, CLIP_RADIUS, board_pads,
                           manufacturing, netlist, require, xy)
else:
    from check_p1 import (SIZES, WINDOW, CLIP_X, CLIP_Y, CLIP_RADIUS, board_pads,
                          manufacturing, netlist, require, xy)

# Millimetres. Chord sag on a 3 mm radius is below 0.00025 at 64 segments/quadrant.
CHORDS = 64
EPS = .001
TOL_AREA = 1e-6


def disc(x, y, radius):
    return geo.Point(x, y).buffer(radius, quad_segs=CHORDS)


def geometry(p):
    require(p.polarity_dark, "subtractive object, review polarity")
    if isinstance(p, gp.Circle):
        return disc(p.x, p.y, p.r)
    if isinstance(p, gp.Line):
        return geo.LineString([(p.x1, p.y1), (p.x2, p.y2)]).buffer(p.width/2, quad_segs=CHORDS)
    if isinstance(p, gp.Arc):
        line = approximate_arc(p.cx, p.cy, p.x1, p.y1, p.x2, p.y2, p.clockwise, max_error=.00025)
        return geo.LineString(list(line)).buffer(p.width/2, quad_segs=CHORDS)
    if isinstance(p, gp.Rectangle):
        p = p.to_arc_poly()
    require(isinstance(p, gp.ArcPoly) and not any(p.arc_centers), f"unsupported primitive {type(p)}")
    shape = geo.Polygon(p.outline)
    if shape.is_valid:
        return shape
    # A Gerber region may use a zero-width bridge to a cutout. Require that
    # parity reconstruction, winding cleanup and the signed area agree.
    cleaned = shape.buffer(0)
    require(cleaned.is_valid and not cleaned.is_empty and abs(shape.area-cleaned.area) < TOL_AREA
            and geo.make_valid(shape).symmetric_difference(cleaned).area < TOL_AREA,
            "ambiguous self-crossing region")
    return cleaned


def layer(directory, suffix, function):
    path, = directory.glob("*."+suffix)
    gerber = GerberFile.open(path)
    expected = ("Negative",) if function[0] == "Soldermask" else ("Positive",)
    require(gerber.file_attrs.get(".FileFunction") == function and
            gerber.file_attrs.get(".FilePolarity") == expected, f"changed layer function on {suffix}")
    shapes, pads = [], []
    for obj in gerber.objects:
        shape = geo.union_all([geometry(p) for p in obj.to_primitives(unit=MM)])
        require(shape.is_valid and shape.area > 0, f"empty object in {suffix}")
        shapes.append(shape)
        if isinstance(obj.attrs, dict) and ".P" in obj.attrs:
            require(isinstance(obj, Flash), "non-flash pin")
            pads.append((obj.attrs[".P"][:2], obj.x, obj.y, shape))
    return list(geo.get_parts(geo.union_all(shapes))), pads


def profile(directory, name):
    path, = directory.glob("*.gm1")
    gerber = GerberFile.open(path)
    edges = [edge for obj in gerber.objects for edge in obj.to_primitives(unit=MM)]
    require(gerber.file_attrs[".FileFunction"] == ("Profile", "NP") and
            all(isinstance(p, (gp.Line, gp.Arc)) and p.polarity_dark for p in edges),
            "unexpected outline command")
    w, h = SIZES[name]
    border = geo.box(0, -h, w, 0)
    lines = [[(e.x1, e.y1), (e.x2, e.y2)] for e in edges if isinstance(e, gp.Line)]
    arcs = [e for e in edges if isinstance(e, gp.Arc)]
    if name == "light":
        border = border.difference(geo.Polygon(WINDOW))
    require(len(lines) == (12 if name == "light" else 4) and
            border.boundary.equals(geo.MultiLineString(lines)), "unexpected edge plot")
    if name == "light":
        # Expect exactly two opposite semicircles per nonplated clip opening.
        actual = sorted(tuple(round(v, 6) for v in (a.cx, a.cy, a.x1, a.y1, a.x2, a.y2))
                        for a in arcs if a.clockwise)
        expected = sorted((CLIP_X, y, round(CLIP_X+d, 6), y, round(CLIP_X-d, 6), y)
                          for y in CLIP_Y for d in (-CLIP_RADIUS, CLIP_RADIUS))
        require(len(arcs) == 4 and actual == expected, "incorrect clip openings")
        for y in CLIP_Y:
            border = border.difference(disc(CLIP_X, y, CLIP_RADIUS))
    else:
        require(not arcs, "unexpected routed arcs")
    return border


def drilled(directory, doc):
    # KiCad emits G90 just after %, before any coordinates. Gerbonara
    # warns about its position, then applies absolute positioning.
    with warnings.catch_warnings():
        warnings.simplefilter("error", SyntaxWarning)
        warnings.filterwarnings("ignore", ".*G90 header statement found after end of header", SyntaxWarning)
        holes = []
        for kind, plating in (("PTH", "Plated"), ("NPTH", "NonPlated")):
            path, = directory.glob("*-"+kind+".drl")
            require(f"; #@! TF.FileFunction,{plating},1,2,{kind}" in path.read_text().splitlines(),
                    f"unexpected {kind} plating")
            for hole in ExcellonFile.open(path).objects:
                require(kind == "PTH" and isinstance(hole, Flash) and hole.unit == MM, "unexpected drill type")
                holes.append((hole.x, hole.y, hole.aperture.diameter))
    expected = [(*xy(h), float(h.attrib["diameter"])) for h in doc.findall(".//Hole")]
    # Excellon decimal output rounds the four half-micron thermal vias.
    require(holes and len(holes) == len(expected) and
            all(abs(x-u) <= .000501 and abs(y-v) <= .000501 and d == e
                for (x, y, d), (u, v, e) in zip(sorted(holes), sorted(expected))),
            "plotted drill locations differ from IPC")
    return holes


def connected(planes, holes, pins, labels):
    """Build electrical islands from the artwork, without using Gerber net labels."""
    cuts = geo.union_all([disc(x, y, d/2) for x, y, d in holes])
    layers = [list(geo.get_parts(geo.union_all(p).difference(cuts))) for p in planes]
    parents = {(i, j): (i, j) for i, shapes in enumerate(layers) for j in range(len(shapes))}

    def root(k):
        while parents[k] != k:
            parents[k] = parents[parents[k]]
            k = parents[k]
        return k

    def locate(i, shape):
        found = [(i, j) for j, item in enumerate(layers[i]) if shape.intersects(item)]
        require(len(found) == 1, f"disconnected or split feature at {shape.bounds}")
        return found[0]

    vias = []
    for x, y, d in holes:
        # Require continuous lands and >=0.149 mm radial copper at each plated bore.
        outer = disc(x, y, d/2+.149)
        ring = outer.difference(disc(x, y, d/2+EPS))
        a, b = (locate(i, ring) for i in range(2))
        for i, j in (a, b):
            require(layers[i][j].covers(ring), f"drill annulus at {x}, {y}")
        parents[root(b)] = root(a)
        vias.append((a, x, y, d))

    groups, named, points = defaultdict(set), defaultdict(set), []
    for i in range(2):
        for key, x, y, surface in pins[i]:
            net = labels[key]
            net = net if net != "-" else "NC " + ".".join(key)
            island = root(locate(i, surface.difference(cuts)))
            groups[net].add(island)
            named[island].add(net)
            if i == 0:
                points.append((net, key, x, y))
    for net, islands in groups.items():
        require(len(islands) == 1, f"plotted open on {net}")
    lookup = {}
    for island in set(map(root, parents)):
        require(len(named[island]) == 1, f"unidentified copper or short {named[island]} at {island}")
        lookup[island], = named[island]
    physical = [[(lookup[root((i, j))], geom) for j, geom in enumerate(layer)]
                for i, layer in enumerate(layers)]
    return physical, points, [(lookup[root(k)], x, y, d) for k, x, y, d in vias]


def separation(named):
    return min((p.distance(q) for (s, p), (t, q) in combinations(named, 2) if s != t), default=None)


def bore_clearances(physical, vias, masks, tented_diameter=.25):
    """Finished hole edge distances in mm. Separate tented vias from open plated pads."""
    exposure = geo.union_all([opening for side in masks for opening in side])
    tented, opened = [], []
    for net, x, y, diameter in vias:
        centre = geo.Point(x, y)
        radius = diameter / 2
        foreign = min(centre.distance(poly) for layer in physical for label, poly in layer if label != net)
        if diameter == tented_diameter:
            tented.append((foreign - radius, centre.distance(exposure) - radius))
        else:
            opened.append(foreign - radius)
    gaps = [geo.Point(x, y).distance(geo.Point(u, v)) - (d + e) / 2
            for (_, x, y, d), (_, u, v, e) in combinations(vias, 2)]
    require(tented and gaps and min(gaps) > 0, "missing or overlapping drill pattern")
    foreign, covered = map(min, zip(*tented))
    require(covered > 0, "mask opening over a via")
    return dict(min_bore_gap_mm=round(min(gaps), 4),
                min_via_to_other_net_mm=round(foreign, 4),
                min_pad_bore_to_other_net_mm=round(min(opened), 4) if opened else None,
                min_via_to_mask_opening_mm=round(covered, 4))


def audit(root, native, name, parts):
    directory = root / name / "plots"
    labels = netlist(ET.parse(native / f"{name}.xml").getroot(), parts)
    doc = ET.parse(native / f"{name}-ipc.xml").getroot()
    manufacturing(doc, name, labels)
    border = profile(directory, name)
    holes = drilled(directory, doc)
    planes, pins, masks, paste, legends = [], [], [], [], []
    for level, side, copper, mask, stencil in (("L1", "Top", "gtl", "gts", "gtp"),
                                                ("L2", "Bot", "gbl", "gbs", "gbp")):
        plane, pads = layer(directory, copper, ("Copper", level, side))
        planes.append(plane)
        pins.append(pads)
        masks.append(layer(directory, mask, ("Soldermask", side))[0])
        paste.append(layer(directory, stencil, ("Paste", side))[0])
        legends.append(layer(directory, "gto" if side == "Top" else "gbo", ("Legend", side))[0])
    require(not paste[1], f"{name} bottom stencil must be empty")
    for i, side in enumerate(("F.Cu", "B.Cu")):
        expected = Counter(((ref, num), *xy(pad.find("Location")))
                           for pad, ref, num in board_pads(doc, side, labels))
        require(Counter((key, x, y) for key, x, y, _ in pins[i]) == expected,
                f"{name} {side} plotted pins moved")
        opening = geo.union_all(masks[i])
        require(not opening.intersects(geo.union_all(legends[i])), f"{name} silk over mask")
        # Check the 25 µm mask expansion both ways, allowing for KiCad's
        # 5 µm polygon chord tolerance. The dome needs a single full opening.
        dome = name == "contact" and i == 0
        pads = geo.union_all([shape for (ref, _), _, _, shape in pins[i] if not dome or ref != "SW1"])
        small, large = pads.buffer(.018), pads.buffer(.032)
        if dome:
            small = small.union(disc(5, -5, 2.972))
            large = large.union(disc(5, -5, 2.988))
        require(len(masks[i]) == len(pins[i])-int(dome) and small.difference(opening).area < TOL_AREA
                and opening.difference(large).area < TOL_AREA, f"{name} {side} solder mask drift")
    # For this review all mounted SMT land apertures are 1:1. A later process
    # change must be checked against that assembler's approved reduction.
    intended = [g for (r, _), _, _, g in pins[0] if
                not r.startswith(("J", "TP", "SW")) and (name, r) != ("light", "U1")]
    require(len(intended) == len(paste[0]) and
            geo.union_all(intended).symmetric_difference(geo.union_all(paste[0])).area < TOL_AREA,
            f"{name} unreviewed paste geometry")
    physical, points, vias = connected(planes, holes, pins, labels)
    if name == "contact":
        # A same-net ground pour can intrude between the contact disk and
        # the annulus without a short or a DRC error. Check actual copper.
        at_radius = lambda radius: disc(5, -5, radius)
        top = geo.union_all(planes[0])
        require(top.disjoint(at_radius(1.99).difference(at_radius(1.025)))
                and top.covers(at_radius(2.86).difference(at_radius(2.02))),
                "copper in dome gap or incomplete ring")
    gaps = [v for v in map(separation, physical) if v is not None]
    webs = [v for v in (separation(list(enumerate(plane))) for plane in masks) if v is not None]
    edge = min(border.boundary.distance(p) for plane in planes for p in plane)
    outer = min(border.exterior.distance(p) for plane in planes for p in plane)
    require(all(border.covers(p) for plane in planes for p in plane), "copper outside outline")
    require(min(gaps) >= .20-EPS and min(webs) >= .10-EPS and edge >= .28-EPS, "CAM clearance drift")
    report = dict(net_endpoints=len(labels), plated=len(holes), top_stencil=len(paste[0]),
                  min_spacing_mm=round(min(gaps), 4), min_mask_web_mm=round(min(webs), 4),
                  min_edge_mm=round(edge, 4), min_outer_edge_mm=round(outer, 4),
                  total_islands=list(map(len, physical)), **bore_clearances(physical, vias, masks))
    print(name, report)
    return report, physical, points, vias, masks, paste, border


def svg_path(shape):
    """Compress only the human preview. Keep the numerical checks independent."""
    segments = []
    for poly in geo.get_parts(shape.simplify(.003, preserve_topology=True)):
        for ring in (poly.exterior, *poly.interiors):
            segments.append("M" + " ".join(f"{round(x, 4)},{round(-y, 4)}"
                                            for x, y in list(ring.coords)[:-1]) + "Z")
    return "".join(segments)


def preview(label, size, report, layers, points, holes, mask, paste, border):
    return dict(
        label=label, stats=report, size=size, profile=svg_path(border),
        metal=[[(net, svg_path(g)) for net, g in side] for side in layers],
        holes=[(net, x, -y, d) for net, x, y, d in holes],
        pins=[(net, ".".join(key), x, -y) for net, key, x, y in points],
        masks=["".join(map(svg_path, side)) for side in mask],
        stencil=["".join(map(svg_path, side)) for side in paste])


def write_review(root, evidence, boards, revision):
    (root / "cam.json").write_text(json.dumps(evidence, indent=2, allow_nan=False)+"\n", encoding="utf-8")
    payload = json.dumps(boards, separators=(",", ":"), allow_nan=False).replace("<", "\\u003c")
    template = Path(__file__).with_suffix(".html").read_text(encoding="utf-8")
    html = template.replace("{{revision}}", revision).replace("/* boards */", payload)
    (root / "copper.html").write_text(html, encoding="utf-8")


def export(root, native, parts, with_dc=False):
    results = {}
    boards = {}
    with warnings.catch_warnings():
        # Fail closed on interpreter warnings, including unsupported drawing commands.
        warnings.simplefilter("error", SyntaxWarning)
        for name, group in parts.items():
            report, layers, points, holes, mask, paste, border = audit(root, native, name, group)
            if with_dc and name == "core":
                if __package__:
                    from . import p1_dc
                else:
                    import p1_dc
                p1_dc.export(root, layers, points, holes)
            results[name] = report
            label = {"core": "Controller", "light": "Optical head", "axis": "Magnetic head",
                     "contact": "Switch"}[name]
            boards[name] = preview(label, SIZES[name], report, layers, points, holes, mask, paste, border)
    evidence = {
        "method": "Dark KiCad X2 polygons minus metric plated bores. Group annuli across layers. "
                  "Match physical islands to schematic pins and the P1 pin table.",
        "units": "mm", "segments_per_quadrant": CHORDS, "clearance_tolerance": EPS,
        "gerbonara": version("gerbonara"), "shapely": geo.__version__, "boards": results}
    write_review(root, evidence, boards, "P1")
