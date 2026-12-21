#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare native KiCad 10 exports with the P1 population and land drawings.

Scope is deliberately small: one flat sheet per P1 board, IPC-2581 C in
millimeters, top assembly, orthogonal parts. An unknown pin or shape is an
error. KiCad owns connectivity, parsing, zone filling, ERC and DRC.
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
import csv
from decimal import Decimal
import json
import math
from pathlib import Path
import re
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
P1 = ROOT / "hardware/shared/P1"
SIZES = {"core": (28, 20), "light": (46, 20), "axis": (10, 12), "contact": (10, 13)}
# F.Cu artwork coordinates in mm (positive X right, negative Y down).
WINDOW = [(4.60, -5.858), (4.60, -14.142), (5.05, -14.592), (32.85, -14.592),
          (33.30, -14.142), (33.30, -5.858), (32.85, -5.408), (5.05, -5.408)]
CLIP_Y = (-2.456, -17.544)
CLIP_X, CLIP_RADIUS = 42.01, 1.626
LIGHT_BORE = .72  # finished plated diameter for the preliminary U1 and J2 holes
# Package top, measured from the upper left next to pin 1, TI Fig. 6-2.
HALL_X, HALL_Y, HALL_DEPTH = 4.88, 4.5, .73
CONTACT_VENT = .41  # Snaptron 5.3 mm double-sided switch pattern, open plated air path
FORMS = ("ring", "puck", "pen", "fixture")
BOM_POLICY = ROOT / "hardware/contracts/prototype-bom.json"
SOURCES = {n: P1 / n / n for n in SIZES}
SOURCES.update({
    "r30": ROOT / "hardware/ring/R30-OLED-NONE-NONE/kicad/r30_oled_none_none",
    "hub": ROOT / "hardware/shared/USB-HUB/kicad/usb_hub",
})
MIN_VIA_MARGIN = 0.10  # hole edge to rectangular pad envelope, mm
EXPORT_TIMEOUT = 60
# Only the existing supplier fields on the earlier designs. An empty field is
# never a substitute for qualifying an exact ordering code with a distributor.
P0_ORDER_CODES = {
    "hub": ("USB-HUB", {"D1": ("USBLC6-2SC6", "C7519"), "J1": ("USB-05", "C112454"),
                        "U2": ("RT9080-33GJ5", "C841192")}),
    "r30": ("R30-OLED-NONE-NONE", {"U3": ("TP4054", "C32574"), "U4": ("RT9080-33GJ5", "C841192")}),
}
# ESP32-C3-MINI-1 pin assignment, Table 3-1. Never infer these from the GPIO number.
C3_GPIO_PAD = {0: 12, 1: 13, 2: 5, 3: 6, 4: 18, 5: 19, 6: 20, 7: 21, 8: 22, 9: 23,
               10: 16, 18: 26, 19: 27, 20: 30, 21: 31}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def rows(file):
    with file.open(encoding="utf-8", newline="") as stream:
        yield from csv.DictReader(stream)


def population():
    parts = {name: {} for name in SIZES}
    for row in rows(P1 / "parts.csv"):
        board = parts[row["board"]]
        for ref in row["refs"].split():
            require(ref not in board and re.fullmatch("[A-Z]+[0-9]+", ref), f"bad ref {ref}")
            board[ref] = row
    return parts


def bom_limits():
    """Inclusive limits for complete fitted units, shared with the R30 contract."""
    policy = json.loads(BOM_POLICY.read_text(encoding="utf-8"))
    ring, other = policy["base_ring_max_usd"], policy["per_variant_max_usd"]
    require(type(ring) is type(other) is int and 0 < ring <= other, "invalid prototype limits")
    return {form: Decimal(ring if form == "ring" else other) for form in FORMS}


BOM_LIMITS = bom_limits()


def under_cap(form, amount):
    require(form in BOM_LIMITS, f"unknown population {form}")
    return 0 <= amount <= BOM_LIMITS[form]


def targets(parts):
    prices = {n: sum(Decimal(p["target_each_usd"]) for p in group.values())
              for n, group in parts.items()}
    systems = list(rows(P1 / "systems.csv"))
    totals = {}
    for form in FORMS:
        total = Decimal(0)
        for row in systems:
            amount = int(row[form])
            cost = row["target_each_usd"]
            unit = prices[row["item"]] if cost == "auto" else Decimal(cost)
            require(amount >= 0 and unit >= 0, "negative cost or quantity")
            total += unit * amount
        require(under_cap(form, total), f"{form} target over ceiling of USD {BOM_LIMITS[form]}")
        totals[form] = total
    return totals


def netlist(root, group, library="PowerFinger_P1"):
    comps = root.findall("./components/comp")
    actual = {p.attrib["ref"]: (p.findtext("value"), p.findtext("footprint")) for p in comps}
    expected = {r: (p["value"], library + ":" + p["footprint"]) for r, p in group.items()}
    require(len(actual) == len(comps) and actual == expected,
            f"unexpected population {set(actual.items()) ^ set(expected.items())}")
    pins = {}
    for net in root.findall("./nets/net"):
        name = net.attrib["name"]
        nodes = net.findall("node")
        if name.startswith("unconnected-"):
            require(len(nodes) == 1 and "no_connect" in nodes[0].attrib["pintype"], "bad NC")
            name = "-"
        else:
            require(name.startswith("/") and len(nodes) > 1, f"unexpected net {name}")
            name = name[1:]
        for node in nodes:
            key = node.attrib["ref"], node.attrib["pin"]
            require(key not in pins, f"duplicate endpoint {key}")
            pins[key] = name
    wanted = {(r, str(i)): net for r, p in group.items()
              for i, net in enumerate(p["nets_in_pin_order"].split(), 1)}
    require(pins == wanted, f"pin differences {set(pins.items()) ^ set(wanted.items())}")
    if group.get("U1", {}).get("footprint") == "C3_MINI_1":
        for gpio, pad in C3_GPIO_PAD.items():
            node = root.find(f'./nets/net/node[@ref="U1"][@pin="{pad}"]')
            func = {18: "USB_DM", 19: "USB_DP", 20: "RXD", 21: "TXD"}.get(gpio, f"IO{gpio}")
            require(node is not None and node.get("pinfunction") in (func, f"{func}_{pad}"),
                    f"unexpected module function on U1.{pad}, expected {func}")
    return pins


def turn(element):
    xf = element.find("Xform")
    if xf is None:
        return 0
    angle = float(xf.get("rotation", "0"))
    require(set(xf.attrib) <= {"rotation"} and angle % 90 == 0, f"unsupported transform {xf.attrib}")
    return angle


def xy(point):
    return float(point.attrib["x"]), float(point.attrib["y"])


def dimensions(primitive, pad):
    if primitive.tag == "Circle":
        return (float(primitive.attrib["diameter"]),) * 2
    require(primitive.tag in ("RectRound", "RectCenter", "RectCham", "Oval"),
            f"unsupported pad {primitive.tag}")
    spans = float(primitive.attrib["width"]), float(primitive.attrib["height"])
    return spans[::-1] if turn(pad) % 180 else spans


def check_vias(lands, holes):
    require(holes and lands, "missing drill or land evidence")
    for ref, x, y, width, height in lands:
        for u, v, diameter in holes:
            gap = math.hypot(max(0, abs(x-u) - width/2), max(0, abs(y-v) - height/2)) - diameter/2
            require(gap >= MIN_VIA_MARGIN - 1e-6, f"via at {u},{v} near {ref}, gap {gap:.4f} mm")


def sot(spacing, pitch, w, h, count):
    coords = [(-spacing, -pitch), (-spacing, pitch), (spacing, 0)]
    if count > 3:
        coords = [(-spacing, -pitch), (-spacing, 0), (-spacing, pitch),
                  (spacing, pitch), (spacing, -pitch)]
        if count == 6:
            coords.insert(4, (spacing, 0))
    return [(str(i), x, y, w, h) for i, (x, y) in enumerate(coords, 1)]


# Relative to the placement origin, viewed from F.Cu. See P1/README.md.
RT = sot(1.3, .95, 1, .7, 5)
DRAWINGS = {
    "core": {"U2": RT, "U3": sot(1.1, .65, .9, .4, 6),
             **{r: sot(1.1, .95, 1.1, .65, 3) for r in ("D1", "Q1")}},
    "hub": {"U2": RT, "D1": sot(1.15, .95, 1.2, .6, 6)},
    "r30": {"U4": RT},
    "axis": {"U1": sot(1.3, .95, 1.1, .6, 6)},
    # Projection only. This does not validate the supplier's optical assembly.
    "light": {"U1": [(str(i+1), x, 6.172 if i < 4 else -6.172, 1.3, 1.3)
                     for i, x in enumerate((-2, 0, 2, 4, 3, 1, -1, -3))],
              "J2": [("1", 0, -1.194, 1.3, 1.3), ("2", 0, 1.194, 1.3, 1.3)]},
    "contact": {"SW1": [("1", 0, 0, 2.03, 2.03)]},
}


def c3_lands():
    lands = []
    for i in range(11):
        lands.append((str(1+i), 1.3-.8*i, -5.9, .4, .8))
        lands.append((str(25+i), -6.7+.8*i, 5.9, .4, .8))
    for i in range(13):
        lands.append((str(12+i), -7.6, -4.8+.8*i, .8, .4))
        lands.append((str(36+i), 2.2, 4.8-.8*i, .8, .4))
    for x in (-4.675, -2.7, -.725):
        for y in (-1.975, 0, 1.975):
            lands.append(("49", x, y, 1.45, 1.45))
    for i, (x, y) in enumerate(((2.25, 5.95), (-7.65, 5.95), (-7.65, -5.95), (2.25, -5.95))):
        lands.append((str(50+i), x, y, .7, .7))
    return lands


DRAWINGS["core"]["U1"] = c3_lands()


def check_drawing(ref, component, pads, drawing):
    angle = math.radians(turn(component))
    cx, cy = xy(component.find("Location"))
    actual = []
    for pin, x, y, w, h in pads:
        dx, dy = x-cx, y-cy
        if turn(component) % 180:
            w, h = h, w
        actual.append((pin, dx*math.cos(angle)+dy*math.sin(angle),
                       dx*math.sin(angle)-dy*math.cos(angle), w, h))

    def normalized(items):
        return Counter((p, *(round(v, 5) for v in geom)) for p, *geom in items)

    require(normalized(actual) == normalized(drawing), f"{ref} land pattern mismatch")


# x, y down from upper left, first contact, step and count. These points
# register flexible tails, UART pogo contacts and the mechanical test heads.
TAILS = {
    "core": {"J1": (1.5, 1.55, 0, 2, 2), "J2": (1.6, 18.55, 2, 0, 4),
             "J3": (1.5, 6.4, 0, 2, 3), "J4": (17.25, 18.62, 1.6, 0, 6)},
    "axis": {"J1": (2, 10.45, 2, 0, 4)},
    "light": {"J1": (1.55, 7, 0, 2, 4), "J2": (43.153, 8.806, 0, 2.388, 2)},
    "contact": {"J1": (4, 11.4, 2, 0, 2)},
}
REGISTRATION = {
    "core": ("U1", 25.1, 10), "light": ("U1", 16, 10),
    "axis": ("U1", 5, 4.1), "contact": ("SW1", 5, 5),
}


def check_tails(name, local):
    for ref, (x, y, dx, dy, count) in TAILS[name].items():
        expected = {(str(i+1), round(x+i*dx, 5), round(-y-i*dy, 5)) for i in range(count)}
        actual = {(pin, round(u, 5), round(v, 5)) for pin, u, v, _, _ in local[ref]}
        require(actual == expected, f"{name} {ref} tail registration or polarity changed")


def check_bores(name, holes, local):
    expected = []
    if name == "light":
        expected = [(x, y, LIGHT_BORE) for ref in ("U1", "J2") for _, x, y, _, _ in local[ref]]
    if name == "contact":
        expected = [(5, -5, CONTACT_VENT)]
    nonvias = [(*xy(h), float(h.attrib["diameter"])) for h in holes
               if h.get("platingStatus") != "VIA"]
    require(all(h.get("platingStatus") in ("VIA", "PLATED") for h in holes)
            and sorted(nonvias) == sorted(expected), f"{name} plated leads or vent changed")


def check_dome(shape, x, y):
    # KiCad tessellates the annular electrode with a narrow contour bridge.
    polygon = shape.find("Polygon")
    require(polygon is not None and len(polygon) > 16, "missing outer electrode")
    radii = []
    angles = []
    for point in polygon:
        require(point.tag in ("PolyBegin", "PolyStepSegment"), "unsupported electrode geometry")
        u, v = xy(point)
        dx, dy = u+x-5, v+y+5
        radii.append(math.hypot(dx, dy))
        angles.append(math.atan2(dy, dx))
    for radius in (2.00, 2.88):
        arc = sorted(a for a, r in zip(angles, radii) if abs(r-radius) < .01)
        require(len(arc) > 16 and max(b-a for a, b in zip(arc, arc[1:]+[arc[0]+2*math.pi])) < .3,
                "dome missing or incorrect ring diameter")
    require(all(1.99 <= r <= 2.89 for r in radii), "dome electrode outside annulus")


def board_pads(doc, layer, pins=None):
    for group in doc.findall(f'.//LayerFeature[@layerRef="{layer}"]/Set'):
        for pad in group.findall("Pad"):
            key = pad.find("PinRef")
            if key is None:
                continue  # Vias are checked from drill features.
            ref, number = key.attrib["componentRef"], key.attrib["pin"]
            if pins is not None and layer in ("F.Cu", "B.Cu"):
                expected = pins.get((ref, number))
                net = group.get("net", "")
                require(net.startswith("unconnected-") if expected == "-" else net == "/" + str(expected),
                        f"unexpected PCB net at {ref}.{number}: {net}")
            yield pad, ref, number


def edge_pairs(points):
    return Counter(tuple(sorted(pair)) for pair in zip(points, points[1:] + points[:1]))


def check_profile(name, profile):
    """Recognize closed line loops, including KiCad's faceted IPC circle output."""
    def loop(path):
        require(len(path) >= 4 and path[0].tag == "PolyBegin" and
                all(p.tag == "PolyStepSegment" for p in path[1:]), "unsupported edge geometry")
        points = list(map(xy, path))
        require(points[0] == points[-1], "open profile")
        return points[:-1]

    w, h = SIZES[name]
    require(profile is not None and len(profile) and profile[0].tag == "Polygon" and
            all(path.tag == "Cutout" for path in profile[1:]) and
            edge_pairs(loop(profile[0])) == edge_pairs([(0, 0), (w, 0), (w, -h), (0, -h)]),
            "board outline changed")
    windows, clips = 0, list(CLIP_Y)
    for path in profile[1:]:
        points = loop(path)
        if edge_pairs(points) == edge_pairs(WINDOW):
            windows += 1
            continue
        # In IPC a circle becomes a closed path circumscribed to about 5 µm.
        # Check winding as well as point radii and spacing.
        cy = next((cy for cy in clips if all(
            abs(math.hypot(x-CLIP_X, y-cy)-CLIP_RADIUS) < .006 for x, y in points)), None)
        require(cy is not None, "unknown routed opening")
        angles = [math.atan2(y-cy, x-CLIP_X) for x, y in points]
        steps = [math.remainder(b-a, math.tau) for a, b in zip(angles, angles[1:]+angles[:1])]
        require(max(map(abs, steps)) < .18 and abs(abs(sum(steps))-math.tau) < 1e-6 and
                (min(steps) > 0 or max(steps) < 0), "bad clip rout")
        clips.remove(cy)
    require((windows == 1 and not clips) if name == "light" else len(profile) == 1,
            f"{name} routed openings changed")


def manufacturing(doc, name, pins=None):
    require(doc.get("revision") == "C" and doc.tag == "{http://webstds.ipc.org/2581}IPC-2581",
            "expected IPC-2581 C")
    for node in doc.iter():
        node.tag = node.tag.split("}")[-1]
    dictionary = doc.find(".//DictionaryStandard")
    require(dictionary is not None and dictionary.get("units") == "MILLIMETER", "unsupported units")
    primitives = {e.attrib["id"]: e[0] for e in dictionary.findall("EntryStandard")}
    components = {e.attrib["refDes"]: e for e in doc.findall(".//Component")}
    holes = [(*xy(p), float(p.attrib["diameter"])) for p in doc.findall('.//Hole[@platingStatus="VIA"]')]
    lands = []
    local = defaultdict(list)
    seen = Counter()
    paste = Counter()
    for layer in ("F.Cu", "F.Paste"):
        for pad, ref, number in board_pads(doc, layer, pins):
            if layer == "F.Paste":
                paste[ref, number] += 1
                continue
            seen[ref, number] += 1
            shape = primitives[pad.find("StandardPrimitiveRef").attrib["id"]]
            x, y = xy(pad.find("Location"))
            if shape.tag == "Contour":
                # Vented contact. Check its entire keep-clear area about the center bore.
                require((name, ref, number) in (("contact", "SW1", "2"), ("r30", "SW1", "2")),
                        "unexpected custom primitive")
                if name == "contact":
                    check_dome(shape, x, y)
                lands.append((ref, *xy(components[ref].find("Location")), 5.76, 5.76))
                continue
            width, height = dimensions(shape, pad)
            lands.append((ref+"."+number, x, y, width, height))
            local[ref].append((number, x, y, width, height))
    check_vias(lands, holes)
    if name == "core":
        # The removable J4 guide clears the module by 0.55 mm. Keep the
        # remaining component lands out of this strip as well.
        for ref, _, y, _, h in lands:
            if not ref.startswith(("J2.", "J4.")):
                require(-y + h/2 <= 16.7, f"{ref} encroaches on service guide")
    for ref, drawing in DRAWINGS[name].items():
        check_drawing(ref, components[ref], local[ref], drawing)
    if pins is not None:
        require(all(c.get("layerRef") == "F.Cu" for c in components.values()), "check new assembly side")
        require(set(pins) == set(seen), "PCB and schematic pin sets differ")
        expected_paste = Counter()
        for ref, number in seen:
            count = 9 if (name, ref, number) == ("core", "U1", "49") else 1
            require(seen[ref, number] == count, f"{ref}.{number} pad multiplicity")
            if not ref.startswith(("J", "TP", "SW")) and (name, ref) != ("light", "U1"):
                expected_paste[ref, number] = count
        require(paste == expected_paste, "missing or excess paste aperture")
        check_profile(name, doc.find(".//Profile"))
        ref, x, y = REGISTRATION[name]
        device = components[ref]
        require(xy(device.find("Location")) == (x, -y) and turn(device) == 0,
                f"{name} mechanical registration changed")
        check_tails(name, local)
        check_bores(name, doc.findall(".//Hole"), local)
    return len(lands), len(holes)


def order_codes(name, sch, ipc):
    """Require agreement of the archived schematic, assembly and BOM supplier IDs."""
    stem, expected = P0_ORDER_CODES[name]
    bom = {r["Ref"]: (r["MPN"], r["Supplier PN"]) for r in rows(ROOT/"hardware/bom"/(stem+".csv"))
           if r["Supplier"] == "LCSC"}
    fields = [(c.get("ref"), f.text) for c in sch.findall(".//components/comp")
              for f in c.findall("fields/field") if f.get("name").lower() == "lcsc" and f.text]
    placed = [(r.get("name"), f.get("textualCharacteristicValue")) for b in ipc.findall(".//BomItem")
              for r in b.findall("RefDes") for f in b.findall("Characteristics/Textual")
              if f.get("textualCharacteristicName").lower() == "lcsc" and f.get("textualCharacteristicValue")]
    ids = sorted((r, code) for r, (_, code) in expected.items())
    require(ids == sorted(fields) == sorted(placed) and all(bom.get(k) == v for k, v in expected.items()),
            f"{name} LCSC mismatch. Recheck manufacturer, code, footprint, assembly and BOM")


def export(path, *args):
    cmd = ["kicad-cli", *map(str, args), "-o", str(path)]
    result = subprocess.run(cmd, text=True, capture_output=True, timeout=EXPORT_TIMEOUT)
    output = result.stdout + result.stderr
    require(result.returncode == 0 and "annotation errors" not in output.lower(),
            f"export failed {path.name}\n{output[-1200:]}")
    return ET.parse(path).getroot()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, help="retain netlist and assembly XML for review")
    args = parser.parse_args()
    parts = population()
    print("Prototype targets only", targets(parts))
    with tempfile.TemporaryDirectory() as folder:
        dest = args.output or Path(folder)
        dest.mkdir(exist_ok=True, parents=True)
        for name, base in SOURCES.items():
            sch = export(dest/(name+".xml"), "sch", "export", "netlist", "--format", "kicadxml",
                         base.with_suffix(".kicad_sch"))
            ipc = export(dest/(name+"-ipc.xml"), "pcb", "export", "ipc2581", "--version", "C",
                         "--units", "mm", base.with_suffix(".kicad_pcb"))
            pins = netlist(sch, parts[name]) if name in parts else None
            pads, holes = manufacturing(ipc, name, pins)
            if name in P0_ORDER_CODES:
                order_codes(name, sch, ipc)
            print(name, f"{pads} land envelopes, {holes} via holes",
                  f"and {len(pins)} P1 endpoints" if pins else "(P0 geometry and LCSC fields)")


if __name__ == "__main__":
    main()
