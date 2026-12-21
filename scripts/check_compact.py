#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check C2 KiCad exports against the electrical and case drawings."""

import argparse
from collections import Counter
import json
import math
from pathlib import Path
import tempfile

if __package__:
    from .check_p1 import (ROOT, board_pads, check_vias, dimensions, edge_pairs,
                           export, netlist, require, rows, sot, xy)
else:
    from check_p1 import (ROOT, board_pads, check_vias, dimensions, edge_pairs,
                          export, netlist, require, rows, sot, xy)

BASE = ROOT / "hardware/compact"
MECHANICS = BASE / "mechanics"
FORMS = ("ring", "puck", "pen")
BOARDS = (*FORMS, "tip")
ASSEMBLY = {"ring": ("ring", "tip"), "pen": ("pen", "tip"), "puck": ("puck",)}
# Top of the assembly viewed from the radio side. +Y points toward its antenna.
OUTLINES = {
    "ring": [(-7.2, 0), (7.2, 0), (7.2, -17), (5.8, -18.4), (-5.8, -18.4), (-7.2, -17)],
    "puck": [(-8, 0), (8, 0), (9, -1), (9, -14.65), (6.15, -17.5),
             (-6.15, -17.5), (-9, -14.65), (-9, -1)],
    "pen": [(-7.1, 0), (7.1, 0), (7.1, -19), (4.6, -24), (-4.6, -24), (-7.1, -19)],
}
# Pin numbers are physical module/EL package positions, not GPIO numbers.
MODULE = "ANT P0.27 P0.28 P0.29 P0.30 P0.10 P0.09 P0.03 P0.04 VCC GND P0.11 P0.12 P0.17 P0.18 SWDIO SWCLK P0.21"
IMAGER = "VLD VDDA VDD VSS SCL SDA MOTION ID_SEL"
LOOM = "HEAD GND SCL SDA IRQ_N SEAT"


def population():
    out = {board: {} for board in BOARDS}
    for row in rows(BASE / "parts.csv"):
        for board in row["boards"].split("|"):
            for ref in row["refs"].split():
                require(ref not in out[board], f"duplicate {board} {ref}")
                out[board][ref] = row
    for board, parts in out.items():
        if board != "puck":
            require(parts["J3"]["nets_in_pin_order"] == LOOM, f"{board} head wiring")
        if board != "tip":
            require(parts["U1"]["nets_in_pin_order"] ==
                    "- - SCL SDA IRQ_N - - HEAD_EN - V3 GND KEY_N SEAT_N - - SWDIO SWCLK RESET",
                    f"{board} module pin assignment changed")
        if board in ("puck", "tip"):
            require(parts["U5"]["nets_in_pin_order"] == "HEAD VDDA HEAD GND SCL SDA IRQ_N GND",
                    f"{board} imager rail or address")
    return out


def row_pads(count, pitch, w, h):
    return [(str(k+1), (k-(count-1)/2)*pitch, 0, w, h) for k in range(count)]


# Nominal land sizes in mm. Package drawings and the uncertain test-pad datum
# still need supplier sign-off. The check catches mirroring and library drift.
PATTERNS = {
    "C0603": row_pads(2, 1.55, .9, .95), "R0603": row_pads(2, 1.65, .85, .95),
    "C0805": row_pads(2, 1.9, 1, 1.4), "SWD": row_pads(5, 1.27, .8, .8),
    "Click": row_pads(2, 1.5, 1.05, 1.3), "Travel": row_pads(2, 1.35, .95, 1.1),
    "Link": row_pads(6, 1.1, .75, 1.1),
    "Arc": [(str(i+1), (i-2.5)*1.1, y, .75, .99)
            for i, y in enumerate((2.1, 2.72, 3, 3, 2.72, 2.1))],
    "JST_ACH_2": [("1", -.6, -1.875, .6, .85), ("2", .6, -1.875, .6, .85),
                  ("3", -1.75, 1.9, .7, .8), ("4", 1.75, 1.9, .7, .8)],
    "RT9080_J5": sot(1.3, .95, 1, .7, 5),
    "SOT23": sot(1.1, .95, 1.1, .65, 3),
    "TPS22919_DCK": sot(1.1, .65, .9, .4, 6),
    "MS50SFA1": [(str(n), -5.6 if n <= 9 else 5.6, 11.02 - abs(n-9.5)*1.27 + .635, 1.8, .8)
                 for n in range(1, 19)],
    "PAT9125EL": [(str(i+1), x, -1.015 if i < 4 else 1.065, .50, .85 if i < 4 else .75)
                  for i, x in enumerate((1.2, .4, -.4, -1.2, -1.2, -.4, .4, 1.2))],
}


def transform(component):
    back = component.get("layerRef") == "B.Cu"
    require(back or component.get("layerRef") == "F.Cu", "unexpected mounting side")
    xf = component.find("Xform")
    attrs = xf.attrib if xf is not None else {}
    angle = float(attrs.get("rotation", 0))
    require(set(attrs) <= {"rotation", "mirror"} and angle % 90 == 0 and
            attrs.get("mirror", "false") == ("true" if back else "false"),
            f"unexpected IPC placement {attrs}")
    return back, int(-angle if back else angle) % 360


def local(point):
    x, y = xy(point)
    return round(x-50, 5), round(y+50, 5)


def perimeter(doc, board):
    profile = doc.find(".//Profile")
    require(len(profile) == 1 and profile[0].tag == "Polygon", "unexpected slot or contour")
    poly = profile[0]
    require(poly[0].tag == "PolyBegin" and all(p.tag == "PolyStepSegment" for p in poly[1:]),
            "unexpected edge type")
    pts = [local(p) for p in poly]
    require(pts[0] == pts[-1], "open profile")
    if board != "tip":
        require(edge_pairs(pts[:-1]) == edge_pairs(OUTLINES[board]), f"{board} outline mismatch")
    else:
        angles = [math.atan2(y, x) for x, y in pts]
        steps = [math.remainder(b-a, math.tau) for a, b in zip(angles, angles[1:])]
        require(all(abs(math.hypot(*p)-4.50) < .01 for p in pts)
                and max(map(abs, steps)) < .15 and abs(sum(map(abs, steps))-math.tau) < 1e-5,
                "expected 9 mm round head")


def assembly(doc, board, parts, pins):
    require(doc.get("revision") == "C" and doc.tag == "{http://webstds.ipc.org/2581}IPC-2581",
            "expected IPC-2581 C")
    for node in doc.iter():
        node.tag = node.tag.split("}")[-1]
    dictionary = doc.find(".//DictionaryStandard")
    require(dictionary.get("units") == "MILLIMETER" and
            float(doc.find(".//Stackup").attrib["overallThickness"]) == .8, "C2 uses 0.8 mm PCBs")
    perimeter(doc, board)
    primitives = {e.attrib["id"]: e[0] for e in dictionary.findall("EntryStandard")}
    devices = doc.findall(".//Component")
    require(Counter(c.get("refDes") for c in devices) == Counter(parts.keys()), f"{board} components")
    placed, expected = [], {}
    for c in sorted(devices, key=lambda e: e.get("refDes")):
        ref = c.get("refDes")
        x, y = local(c.find("Location"))
        back, angle = transform(c)
        side = "B" if back else "F"
        package = parts[ref]["footprint"]
        require(c.get("packageRef").startswith(package+"_"), f"unexpected IPC package {ref}")
        if ref == "U1":
            require((x, y, side, angle) == (0, 0, "F", 0), "antenna moved over board")
        if ref in ("U5", "SW1"):
            oy = -6.4 if board == "puck" else 0
            require((x, y, side, angle) == (0, round(oy - (2.95 if ref == "SW1" else 0), 5), "B", 0),
                    "lens or travel datum shifted")
        placed.append([ref, package, side, x, y, angle])
        co = round(math.cos(math.radians(angle)))
        si = round(math.sin(math.radians(angle)))
        for pin, dx, dy, w, h in PATTERNS[package]:
            dx = -dx if back else dx
            if angle % 180:
                w, h = h, w
            expected[ref, pin] = side, round(x+co*dx+si*dy, 5), round(y+si*dx-co*dy, 5), w, h
    seen, paste, mask, lands = {}, Counter(), Counter(), []
    for side in ("F", "B"):
        for pad, ref, number in board_pads(doc, side+".Cu", pins):
            key = ref, number
            require(key not in seen, f"duplicate pad {key}")
            x, y = local(pad.find("Location"))
            shape = primitives[pad.find("StandardPrimitiveRef").attrib["id"]]
            w, h = dimensions(shape, pad)
            seen[key] = side, x, y, w, h
            lands.append((ref+"."+number, *xy(pad.find("Location")), w, h))
        for kind, counts in ((".Paste", paste), (".Mask", mask)):
            counts.update((ref, number, side) for _, ref, number in board_pads(doc, side+kind))
    require(set(seen) == set(expected) == set(pins), f"{board} pin count")
    for key, target in expected.items():
        require(seen[key] == target, f"{board} {key} actual {seen[key]} expected {target}")
    for_paste = Counter((r, n, s) for (r, n), (s, *_) in seen.items() if parts[r]["item"] != "land")
    require(paste == for_paste, f"{board} stencil openings or dry contacts changed")
    require(mask == Counter((r, n, s) for (r, n), (s, *_) in seen.items()), f"{board} mask openings")
    holes = doc.findall(".//Hole")
    require(all(p.get("platingStatus") == "VIA" and float(p.get("diameter")) == .30 for p in holes),
            "unexpected drill")
    check_vias(lands, [(*xy(h), .30) for h in holes])
    print(f"{board}: {len(placed)} positions, {len(seen)} lands, {len(holes)} through vias")
    return placed


def check(output, write):
    parts = population()
    lines = ["// SPDX-License-Identifier: CERN-OHL-S-2.0",
             "// Derived from KiCad IPC-2581 C by scripts/check_compact.py --write-placements.",
             "// [ref, package, side, x, y, degrees] in F.Cu view. +Y points up.", ""]
    for board in BOARDS:
        path = BASE / board / board
        sch = export(output/(board+".xml"), "sch", "export", "netlist", "--format", "kicadxml",
                     path.with_suffix(".kicad_sch"))
        pins = netlist(sch, parts[board], "PowerFinger_C2")
        for ref, names in (("U1", MODULE), ("U5", IMAGER)):
            if ref in parts[board]:
                for number, name in enumerate(names.split(), 1):
                    node = sch.find(f'./nets/net/node[@ref="{ref}"][@pin="{number}"]')
                    require(node.get("pinfunction") in (name, f"{name}_{number}"), f"{ref}.{number} {name}")
        ipc = export(output/(board+"-ipc.xml"), "pcb", "export", "ipc2581", "--version", "C",
                     "--units", "mm", path.with_suffix(".kicad_pcb"))
        poses = assembly(ipc, board, parts[board], pins)
        if board in OUTLINES:
            lines.append(f"{board}_outline = {json.dumps(OUTLINES[board])};")
        lines.append(f"{board}_parts = [")
        lines.append(",\n".join("    "+json.dumps(p) for p in poses))
        lines.extend(["];", ""])
    file = MECHANICS / "placements.scad"
    expected = "\n".join(lines)
    if write:
        MECHANICS.mkdir(exist_ok=True)
        file.write_text(expected, encoding="utf-8")
    require(file.read_text(encoding="utf-8") == expected, "mechanical placements stale, review changes")
    print("C2 drawing checks passed. Physical validation and purchasing remain on hold.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--write-placements", action="store_true")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        dest = args.output or Path(folder)
        dest.mkdir(exist_ok=True, parents=True)
        check(dest, args.write_placements)
