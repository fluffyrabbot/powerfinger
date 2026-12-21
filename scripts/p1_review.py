#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Create an offline P1 engineering review, always on hold for fabrication."""
from __future__ import annotations

import argparse
import csv
from hashlib import sha256
from html import escape
from html.parser import HTMLParser
import json
import os
from pathlib import Path
import posixpath
import re
import shutil
import subprocess
import tempfile
from urllib.parse import unquote, urlsplit
import xml.etree.ElementTree as ET
import zipfile

if __package__:
    from .check_p1 import BOM_POLICY, ROOT, P1, SIZES, TAILS, HALL_X, HALL_Y, population, require, rows
    from . import p1_fixture, p1_limits, p1_optics, p1_quote
else:
    from check_p1 import BOM_POLICY, ROOT, P1, SIZES, TAILS, HALL_X, HALL_Y, population, require, rows
    import p1_fixture
    import p1_limits
    import p1_optics
    import p1_quote

OUT = ROOT / "build-kicad/P1/review"
REPORT = ROOT / "build-verification-p1-review/verification.json"
LAYERS = "F.Cu,B.Cu,F.Mask,B.Mask,F.Paste,B.Paste,F.Silkscreen,B.Silkscreen,Edge.Cuts"
ROLES = {
    "core": ("Controller", 40, "Radio projects 5.4 mm past the right edge. Keep the antenna clear."),
    "light": ("Optical head", 27, "U1 and LED above. Lens below. Verify all three routed openings and the exact kit."),
    "axis": ("Magnetic head", 7, "X takes A2. Y takes B2. Mark the side and address before wiring."),
    "contact": ("Switch", 5, "Retain the dome above the bare ring. Keep the centre vent clear."),
}
ZIPNAME = "PowerFinger-P1-REVIEW-HOLD.zip"
SVG = "{http://www.w3.org/2000/svg}"
MANIFEST = "SHA256SUMS"


def emit(file, fields, data):
    with file.open("w", encoding="utf-8", newline="") as out:
        writer = csv.DictWriter(out, fieldnames=fields, lineterminator="\n")
        writer.writeheader()
        writer.writerows(data)


def classify(name, group, positions, variant):
    """Retain KiCad's top-view axes. Never treat hand parts or probes as SMT picks."""
    result = []
    for pos in positions:
        ref = pos["Ref"]
        part = group[ref]
        require(pos["Val"] == part["value"] and pos["Package"] == part["footprint"]
                and pos["Side"] == "top", f"{name} {ref} unexpected KiCad position")
        mode = "SMT review"
        if name == "light" and ref in ("J2", "U1"):
            mode = "top through-hole by hand"
        elif (name, ref) == ("core", "J4"):
            mode = "bare service pads"
        elif ref.startswith("J"):
            mode = "solder wires by hand"
        elif ref.startswith("TP"):
            mode = "bare test pad"
        elif ref.startswith("SW"):
            mode = "mechanical retainer"
        elif (variant, ref) == ("axis-Y", "U1"):
            require(pos["Val"] == "TMAG5273A2QDBVR", "wrong X sensor")
            pos = dict(pos, Val="TMAG5273B2QDBVR")
        result.append(dict(**pos, Operation=mode))
    require(len(group) == len(result) and {p["Ref"] for p in result} == group.keys(),
            f"{name} missing or duplicate placements")
    return result


def board(root, name, group):
    dest = root / name
    plots = dest / "plots"
    plots.mkdir(parents=True)
    source = P1 / name / name
    pcb = source.with_suffix(".kicad_pcb")

    def kicad(*args):
        subprocess.run(["kicad-cli", *args], check=True, timeout=120, stdout=subprocess.DEVNULL)

    kicad("sch", "export", "pdf", "-o", dest / "circuit.pdf", source.with_suffix(".kicad_sch"))
    kicad("pcb", "export", "gerbers", "-l", LAYERS, "--check-zones", "-o", str(plots)+"/", pcb)
    job = json.loads((plots / f"{name}-job.gbrjob").read_text())
    spec = job["GeneralSpecs"]
    paths = {e["Path"] for e in job["FilesAttributes"]}
    require(len(paths) == 9 and {p.name for p in plots.iterdir()} == paths | {f"{name}-job.gbrjob"},
            f"{name} incomplete plots")
    require(spec["LayerNumber"] == 2 and spec["BoardThickness"] == 1 and
            all(abs(spec["Size"][k] - size) <= .06 for k, size in zip("XY", SIZES[name])),
            f"{name} stack or outline changed")
    report = plots / "drill.txt"
    kicad("pcb", "export", "drill", "--format", "excellon", "--excellon-units", "mm",
          "--excellon-zeros-format", "decimal", "--excellon-separate-th", "--generate-report",
          "--report-path", report, "-o", str(plots)+"/", pcb)
    for kind, plating, count in (("PTH", "plated", ROLES[name][1]), ("NPTH", "unplated", 0)):
        require(f"Total {plating} holes count {count}" in map(str.strip, report.read_text().splitlines()),
                f"{name} unexpected drill report")
        drill = (plots / f"{name}-{kind}.drl").read_text()
        require("METRIC" in drill and len(re.findall(r"^X-?[\d.]+Y-?[\d.]+$", drill, re.M)) == count,
                f"{name} unexpected drill positions")
    for side, prefix in (("top", "F"), ("bottom", "B")):
        kicad("pcb", "render", "--width", "1024", "--height", "768", "--zoom", ".84",
              "--background", "opaque", "--side", side, "-o", dest / f"{side}.png", pcb)
        for kind in ("Mask", "Fab"):
            kicad("pcb", "export", "svg", "-l", f"{prefix}.{kind},Edge.Cuts", "--mode-single",
                  "--page-size-mode", "2", "--exclude-drawing-sheet", "--black-and-white",
                  *(["--sketch-pads-on-fab-layers"] if kind == "Fab" else []),
                  *(["--mirror"] if side == "bottom" else []),
                  "-o", dest / f"{side}-{kind}.svg", pcb)
    raw = dest / "positions.csv"
    kicad("pcb", "export", "pos", "--format", "csv", "--units", "mm", "-o", raw, pcb)
    positions = list(rows(raw))
    raw.unlink()
    variants = ("axis-X", "axis-Y") if name == "axis" else (name,)
    for variant in variants:
        data = classify(name, group, positions, variant)
        emit(dest / f"{variant}-assembly.csv", list(data[0]), data)
        smt = [p for p in data if p["Operation"] == "SMT review"]
        if smt:
            emit(dest / f"{variant}-smt-review.csv", list(smt[0]), smt)


def print_sheet(root):
    """Copy the actual mask plots at native mm coordinates, without rescaling."""
    content = ['<svg xmlns="http://www.w3.org/2000/svg" width="210mm" height="297mm" '
               'viewBox="0 0 210 297" font-family="Arial, sans-serif" fill="#162a38">',
               '<title>PowerFinger P1 physical check sheet. Review only.</title>',
               '<rect width="210" height="297" fill="white"/>']

    def label(x, y, words, size=3.2, weight=400):
        content.append(f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}">'
                       f'{escape(words)}</text>')

    label(15, 16, "POWERFINGER   /   P1     +     REVIEW ONLY", 4, 700)
    label(15, 28, "Physical fit check", 8.2, 700)
    label(15, 37, "A4 portrait, 100% scale. Disable fit, margins, headers and footers. Check both scales first.")
    label(15, 43, "Black shows mask openings. Flip left to right for the underside. Dimensions in millimetres.")
    label(15, 49, "Dashes outline the radio. Crosses mark nominal head centres. Use vendor drawings to approve lands.")
    label(15, 62, "BOARD", 3.4, 700)
    label(81, 62, "TOP  /  1:1", 3.4, 700)
    label(137, 62, "UNDERSIDE  /  1:1", 3.4, 700)
    ET.register_namespace("", SVG[1:-1])
    for i, (name, (title, holes, note)) in enumerate(ROLES.items()):
        xsize, ysize = SIZES[name]
        y = 66 + 41*i
        content.append(f'<path d="M15 {y}h177" stroke="#728389" stroke-width=".2"/>')
        label(15, y+11, title, 4.2, 700)
        label(15, y+18, f"{name}   /   {xsize} × {ysize}   /   {holes} plated")
        label(15, y+36, note)
        for side, x in (("top", 81), ("bottom", 137)):
            svg = ET.parse(root / name / f"{side}-Mask.svg").getroot()
            bounds = [float(s) for s in svg.attrib["viewBox"].split()]
            require(len(bounds) == 4 and max(abs(a-b) for a, b in zip(bounds, (0, 0, xsize, ysize))) < .04
                    and all(svg.get(k, "").endswith("mm") and float(svg.get(k)[:-2]) == size
                            for k, size in zip(("width", "height"), bounds[2:])),
                    f"bad mask plot scale on {name} {side}")
            groups = svg.findall(SVG+"g")
            require(groups and len(groups) + 2 == len(svg), "unexpected KiCad plot contents")
            content.append(f'<g transform="translate({x} {y+6})">')
            content.extend(ET.tostring(g, encoding="unicode") for g in groups)
            if name == "core":
                left = 16.8 if side == "top" else -5.4
                content.append(f'<rect x="{left}" y="3.4" width="16.6" height="13.2" fill="none" '
                               'stroke="#b74414" stroke-width=".18" stroke-dasharray=".8 .4"/>')
            if name in ("light", "axis"):
                cx, cy = (16, 10) if name == "light" else (HALL_X, HALL_Y)
                if side == "bottom":
                    cx = xsize - cx
                content.append(f'<path d="M{cx-1} {cy}h2 M{cx} {cy-1}v2" '
                               'stroke="#b74414" stroke-width=".14"/>')
            content.append("</g>")
    for transform in ("translate(15 246)", "translate(190 230) rotate(90)"):
        content.append(f'<g transform="{transform}" stroke="black" stroke-width=".2">'
                       '<path d="M0 0h50"/>')
        for step in range(51):
            content.append(f'<path d="M{step} 0v{-5 if step%10 == 0 else -2}"/>')
        content.append('</g>')
    label(15, 254, "50 mm horizontal", 3.4, 700)
    label(139, 254, "50 mm vertical →", 3.4, 700)
    label(15, 265, "Contact mask opens the full disk. Check the 2.03 centre, 4.00 / 5.76 ring and 0.41 vent on copper.")
    label(15, 271, "Optical lead locations are provisional. No body, lens, radio or cable clearance is implied.")
    label(15, 282, "CERN-OHL-S-2.0    /    NO FABRICATION RELEASE", 3.2, 700)
    content.append("</svg>")
    (root / "fit.svg").write_text("\n".join(content)+"\n", encoding="utf-8")
    (root / "fit.html").write_text(
        '<!doctype html><html lang="en"><meta charset="utf-8"><title>P1 fit check · print A4 at 100%</title>\n'
        '<style>@page{size:210mm 297mm;margin:0}body{margin:0}img{display:block;width:210mm;height:297mm}</style>\n'
        '<img src="fit.svg" alt="Print at actual size on A4. Check both 50 mm scales. '
        'Physical review only."></html>\n', encoding="utf-8")


def harness(root, parts):
    fields = ("board", "tail", "pin", "signal", "x_from_left_mm", "y_from_top_mm",
              "measured_to", "continuity", "isolation", "checked_by")
    data = []
    for name, tails in TAILS.items():
        for ref, (x, y, dx, dy, count) in tails.items():
            nets = parts[name][ref]["nets_in_pin_order"].split()
            require(len(nets) == count, f"changed tail {name} {ref}")
            for i, net in enumerate(nets):
                data.append(dict(zip(fields, (name, ref, i+1, net, f"{x+i*dx:.3f}", f"{y+i*dy:.3f}"))))
    emit(root / "continuity.csv", fields, data)
    fields = ("form", "route", "from", "to", "cores", "copies", "example_mm_each",
              "measured_mm_each", "wire_id", "jacket_mm", "strain_relief", "bend_radius_mm",
              "continuity", "isolation", "resistance_ohm", "capacitance_pf", "notes")
    schedule = list(rows(P1 / "leads.csv"))
    data = []
    for form in p1_quote.FORMS:
        for row in schedule:
            if int(row[form]):
                data.append(dict(form=form, copies=row[form], **{k: row[k] for k in
                                 ("route", "from", "to", "cores", "example_mm_each")}))
    emit(root / "lead-check.csv", fields, data)


BENCH = "CORE-CONTACT-DFM-HOLD"
BENCH_PLOTS = ("F_Cu.gtl", "B_Cu.gbl", "F_Mask.gts", "B_Mask.gbs", "F_Paste.gtp", "B_Paste.gbp",
               "F_Silkscreen.gto", "B_Silkscreen.gbo", "Edge_Cuts.gm1", "job.gbrjob", "PTH.drl", "NPTH.drl")


def bench_bom(parts, placements):
    """Group the first electrical test by exact fitted manufacturer code. No internal prices."""
    sources = {}
    for line in rows(P1 / "catalog.csv"):
        p1_quote.listing_type(line)
        require(line["item"] not in sources, "duplicate component listing")
        sources[line["item"]] = line
    grouped = {}
    seen = set()
    for pos in placements:
        ref = pos["Ref"]
        part = parts["core"].get(ref)
        require(part and ref not in seen and pos["Operation"] == "SMT review" and pos["Side"] == "top"
                and (part["value"], part["footprint"]) == (pos["Val"], pos["Package"]),
                f"unexpected CORE placement {ref}")
        seen.add(ref)
        item = f"{pos['Val']} / {pos['Package']}"
        require(item in sources, f"missing order code for {item}")
        source = sources[item]
        key = (source["manufacturer"], source["mpn"], item)
        grouped.setdefault(key, []).append(ref)
    require(seen == parts["core"].keys() - {"J1", "J2", "J3", "J4"} and len(seen) == 25
            and len(grouped) == 14, "check first bench SMT population")
    require(parts["contact"].keys() == {"SW1", "J1"} and
            (parts["contact"]["SW1"]["value"], parts["contact"]["SW1"]["footprint"]) ==
            ("RCG05200N", "Dome_5p3"), "check first bench switch")
    fields = ("board", "operation", "refs", "manufacturer", "order_code", "item", "qty_for_1", "qty_for_10")
    result = [dict(zip(fields, (name, "bare PCB", "", "", "", "FR-4 1.0 mm 2 layers", 1, 10)))
              for name in ("core", "contact")]
    for (maker, code, item), refs in grouped.items():
        result.append(dict(zip(fields, ("core", "top SMT", " ".join(refs), maker, code, item,
                                        len(refs), 10 * len(refs)))))
    result.append(dict(zip(fields, ("contact", "optional mechanical", "SW1", "Snaptron", "RCG05200N",
                                    "Dome with removable retainer to be specified", 1, 10))))
    return result


def bench_files(parts):
    # Closed list. No drafts, price sheets, measurements, local settings or other assemblies.
    yield Path("LICENSE-HARDWARE")
    yield Path("bench-bom.csv")
    base = P1.relative_to(ROOT)
    yield base / "PowerFinger.kicad_sym"
    yield Path("core/core-smt-review.csv")
    footprints = set()
    for name in ("core", "contact"):
        for ext in ("pro", "pcb", "sch"):
            yield base / name / f"{name}.kicad_{ext}"
        for table in ("sym-lib-table", "fp-lib-table"):
            yield base / name / table
        footprints.update(p["footprint"] for p in parts[name].values())
        for suffix in BENCH_PLOTS:
            yield Path(name, "plots", f"{name}-{suffix}")
        yield Path(name, "plots", "drill.txt")
        for file in ("circuit.pdf", "top-Fab.svg", "bottom-Fab.svg", "top-Mask.svg", "bottom-Mask.svg"):
            yield Path(name, file)
    for footprint in sorted(footprints):
        require(re.fullmatch(r"[A-Za-z0-9_]+", footprint), "invalid footprint name")
        yield base / "PowerFinger.pretty" / f"{footprint}.kicad_mod"


def bench_packet(root, parts, source):
    """Write a separate, local engineering inquiry using just the two bench designs."""
    bom = bench_bom(parts, rows(root / "core/core-smt-review.csv"))
    emit(root / "bench-bom.csv", list(bom[0]), bom)
    require(re.fullmatch("[0-9a-f]{40}", source["revision"]), "missing source revision")
    version = source["revision"] + (" + local edits" if source["dirty"] else "")
    files = list(bench_files(parts))
    require(len(files) == len(set(files)), "duplicate bench source")
    path = root / f"{BENCH}.zip"
    with zipfile.ZipFile(path, "x", compression=zipfile.ZIP_DEFLATED) as archive:
        cover = f"HOLD. Engineering review only. No order or fabrication.\nSource {version}\n"
        cover = (cover + "\n").encode() + (root / P1.relative_to(ROOT) / "BENCH-DFM.md").read_bytes()
        archive.writestr(f"{BENCH}/START-HERE.md", cover)
        manifest = [f"{sha256(cover).hexdigest()}  START-HERE.md\n"]
        for file in files:
            data = (root / file).read_bytes()
            manifest.append(f"{sha256(data).hexdigest()}  {file.as_posix()}\n")
            archive.writestr(f"{BENCH}/{file.as_posix()}", data)
        archive.writestr(f"{BENCH}/{MANIFEST}", "".join(manifest))
    with zipfile.ZipFile(path) as archive:
        require(archive.testzip() is None, "bench archive verification failed")


def inputs():
    # Never copy local quotes, measurements, browser downloads, user settings or build logs.
    paths = [P1 / file for file in ("parts.csv", "systems.csv", "catalog.csv", "connectors.csv", "leads.csv",
                                    "PowerFinger.kicad_sym",
                                    "README.md", "ELECTRICAL.md", "BRINGUP.md", "SOURCING.md",
                                    "BENCH-DFM.md", "fixture/README.md")]
    paths.extend((P1 / "PowerFinger.pretty").glob("*.kicad_mod"))
    paths.extend((P1 / "fixture").glob("*.scad"))
    for name in ROLES:
        paths.extend(P1 / name / f"{name}.kicad_{suffix}" for suffix in ("pcb", "sch", "pro"))
        paths.extend(P1 / name / file for file in ("sym-lib-table", "fp-lib-table"))
    paths.extend(ROOT / "companion/web/comparison" / f for f in
                 ("index.html", "bench.js", "bench.css", "trial.js", "review.js", "fit.html", "fit.js", "fit.css"))
    paths.append(BOM_POLICY)
    paths.extend(ROOT / path for path in ("LICENSE-HARDWARE", "LICENSE-SOFTWARE", "LICENSE-DOCS",
                                          "docs/BENCH-INPUT-COMPARISON.md", "docs/GO-NO-GO-RUBRIC.md",
                                          "docs/SURFACE-TEST-PROTOCOL.md", "docs/FIRMWARE-VERIFY-LOCAL.md",
                                          "scripts/p1_quote.py", "scripts/p1_optics.py",
                                          "scripts/p1_limits.py", "scripts/check_p1.py", "scripts/p1_fixture.py",
                                          "scripts/p1_trace.py"))
    return paths


def digest(file):
    return sha256(file.read_bytes()).hexdigest()


def readable(root, files, revision, family="P1"):
    """Render the packet's Markdown locally. Rewrite links in Pandoc's parsed tree."""
    bundled = {file.relative_to(ROOT) for file in files}

    def convert(data, *args):
        return subprocess.run(["pandoc", "--fail-if-warnings", *args], check=True, timeout=30,
                              text=True, encoding="utf-8", input=data, stdout=subprocess.PIPE).stdout

    def rewrite(doc, obj):
        if isinstance(obj, list):
            for el in obj:
                rewrite(doc, el)
        elif isinstance(obj, dict):
            if obj.get("t") == "Link":
                link = obj["c"][2]
                url = urlsplit(link[0])
                if not url.scheme and url.path:
                    dest = Path(posixpath.normpath(doc.parent / url.path))
                    require(not dest.is_absolute() and ".." not in dest.parts and (ROOT / dest).is_file(),
                            f"{doc} references missing file {link[0]}")
                    if dest not in bundled:
                        prefix = f"https://github.com/fluffyrabbot/powerfinger/blob/{revision}/"
                        link[0] = prefix + url._replace(path=dest.as_posix()).geturl()
                    elif dest.suffix == ".md":
                        link[0] = url._replace(path=url.path[:-3]+".html").geturl()
            for el in obj.values():
                rewrite(doc, el)
            if obj.get("t") == "Table":
                # A focusable scroll region keeps native table semantics on narrow screens.
                attrs = ["", ["table-scroll"], [["tabindex", "0"], ["role", "region"],
                         ["aria-label", "Table. Scroll horizontally if needed."]]]
                obj.update(t="Div", c=[attrs, [obj.copy()]])

    for doc in sorted(d for d in bundled if d.suffix == ".md"):
        tree = json.loads(convert((root / doc).read_text(encoding="utf-8"), "-f", "gfm", "-t", "json"))
        rewrite(doc, tree)
        page = convert(json.dumps(tree), "-f", "json", "-t", "html5", "--wrap=none", "--toc",
                       "--toc-depth=2", "--template="+str(ROOT / "scripts/p1_read.html"),
                       "-V", "family="+family, "-V", "home="+"../"*len(doc.parent.parts), "-V", "label="+doc.parent.name+
                       " / "+doc.stem, "-V", "original="+doc.name)
        (root / doc.with_suffix(".html")).write_text(page, encoding="utf-8")


def verify_links(root, templates=()):
    """Check static offline destinations and heading anchors without fetching anything."""
    ids = {}
    links = []

    class Page(HTMLParser):
        def handle_starttag(self, tag, attrs):
            for key, value in attrs:
                if key == "id":
                    require(value and value not in ids[file], f"missing or duplicate ID {value} in {file}")
                    ids[file].add(value)
                elif key in ("href", "src"):
                    link = urlsplit(value)
                    if tag == "a" and link.scheme in ("https", "http"):
                        continue
                    require(not link.scheme and not link.netloc, f"nonlocal resource {value} in {file}")
                    target = (file.parent / unquote(link.path)).resolve() if link.path else file
                    links.append((file, target, unquote(link.fragment)))

    root = root.resolve()
    for file in sorted(root.rglob("*.html")):
        if file.relative_to(root) in templates:
            continue
        ids[file] = set()
        parser = Page()
        parser.feed(file.read_text(encoding="utf-8"))
        parser.close()
    for file, target, fragment in links:
        require(root in target.parents and target.exists(), f"broken packet link {file} to {target}")
        if fragment:
            require(fragment in ids.get(target, set()), f"missing anchor {target}#{fragment} from {file}")


def price_case(summary, details, connectors):
    """Only public assumptions. Serialize exact decimal strings for the offline calculator."""
    fields = ("form", "units", "kit_allowance_usd", "pack_allowance_usd", "fitted_limit_usd",
              "panel_and_wire_per_unit_usd", "inline_and_wire_per_unit_usd",
              "panel_and_wire_batch_usd", "inline_and_wire_batch_usd")
    case = {field.replace("_and_wire", ""): str(summary[field]) for field in fields}
    suffix = "-10" if case["units"] == "10" else ""
    case["sheet"] = f"{case['form']}{suffix}-unpriced.csv"
    case["options"] = [[str(change), str(saving), codes]
                       for change, saving, codes in p1_quote.single_options(details, connectors)]
    return case


def price_page(root, cases, *, compact_forms=None):
    forms = compact_forms or p1_quote.FORMS
    expected = {(form, str(n)) for form in forms for n in (1, 10)}
    require(len(cases) == len(expected) and {(s["form"], s["units"]) for s in cases} == expected,
            "incomplete cost comparison")
    page = (ROOT / "scripts/p1_prices.html").read_text(encoding="utf-8")
    data = json.dumps(cases, allow_nan=False, separators=(",", ":")).replace("<", "\\u003c")
    if compact_forms:
        labels = dict(revision="C2", screen="quotes/screen.csv", detail="quotes/breakdown.csv",
                      fixture="", socket="display:none", optic="Optical package", kitName="imager",
                      parts="PAT9125EL-TKIT including integrated optics. Confirm exact suffix and pack size.",
                      extra="quotes/one-of-each.csv", extraLabel="One of each", first="quotes/ring-1.csv")
    else:
        labels = dict(revision="P1", screen="cost-screen.csv", detail="cost-detail.csv",
                      fixture='<option value="fixture">Fixture A–G</option>', socket="",
                      optic="Complete optical kit", kitName="optical kit",
                      parts="PAW3204DB-TJ3L, matching lens, emitter, clip and stops. "
                            "A sensor price alone is incomplete.",
                      extra="connector-detail.csv", extraLabel="Lead quantities", first="ring-unpriced.csv")
    for token, value in labels.items():
        page = page.replace("{{"+token+"}}", value)
    require("{{" not in page and "/* price cases */" in page, "incomplete price page")
    (root / "prices.html").write_text(page.replace("/* price cases */", data), encoding="utf-8")


def cost_table(costs):
    cells = []
    for name in p1_quote.FORMS:
        single, ten = (row for row in costs if row["form"] == name)
        require((single["units"], ten["units"]) == (1, 10), f"missing screen for {name}")
        values = (single["fitted_limit_usd"],
                  single["panel_and_wire_per_unit_usd"], ten["panel_and_wire_per_unit_usd"],
                  single["inline_and_wire_per_unit_usd"], ten["inline_and_wire_per_unit_usd"],
                  single["panel_and_wire_batch_usd"], ten["panel_and_wire_batch_usd"])
        cells.append(f'<tr><th scope="row">{name.capitalize()}</th>' +
                     ''.join(f'<td>{v:.2f}</td>' for v in values) + '</tr>')
    return ''.join(cells)


def home(root, report, costs):
    board_cards = []
    cam = ""
    if (root / "cam.json").exists():
        cam = ('<nav><a href="copper.html" class="primary">Trace a net</a>'
               '<a href="cam.json">Copper checks</a></nav>')
    if (root / "drops.json").exists():
        model = json.loads((root / "drops.json").read_text())
        case = model["cases"][-1]
        nominal, hot = (max(case[k].values()) for k in ("loop_mV", "thin_hot_loop_mV"))
        cam += (f'<p>Estimated CORE loop loss at {model["current_A"]*1000:g} mA on the finer grid, '
                f'larger of two return cases. {nominal:.1f} mV nominal, {hot:.1f} mV with thin, hot copper. '
                'Copper only. No continuous load rating. <a href="drops.json">DC model results</a></p>')
    for name, (title, holes, note) in ROLES.items():
        width, height = SIZES[name]
        links = [("Circuit", "circuit.pdf"), ("Top drawing", "top-Fab.svg"),
                 ("Underside drawing", "bottom-Fab.svg"), ("Back", "bottom.png")]
        for path in sorted((root / name).glob("*.csv")):
            links.append((path.stem.replace("-", " ").replace("smt", "SMT"), path.name))
        links.append(("Plots", "plots/"))
        nav = " ".join(f'<a href="{name}/{file}">{text}</a>' for text, file in links)
        board_cards.append(f"""
        <article><a href="{name}/top.png"><img src="{name}/top.png" width="1024" height="768"
             alt="{title}, bare front circuit board"></a>
        <div><h3>{title}</h3><small>{name.upper()} · {width} × {height} mm · {holes} plated holes</small>
        <p>{note}</p><nav>{nav}</nav></div></article>""")
    quotes = " ".join(
        f'<a href="{name}{suffix}-unpriced.csv">{name.capitalize()} · {qty}</a>'
        for name in p1_quote.FORMS for qty, suffix in ((1, ""), (10, "-10")))
    bench = []
    for name, title in (("ring", "A / B · Floating support"), ("remote", "Remote switch · Three press positions"),
                        ("socket", "Passive switch socket · Split case"), ("low", "E · Low support"),
                        ("low_press", "F / G · Low floating support"),
                        ("pen", "D · Adjustable grip"), ("radio", "Wider radio tray"),
                        ("donor", "Donor mouse option"), ("axis", "One shaft test"),
                        ("ball", "Two shafts · Inspection with lid off"),
                        ("rolling_pen", "Coupling rig · Separate from D"),
                        ("optics", "Lens, aperture, sensor, clip and removable cover"),
                        ("service", "Controller service jig")):
        bench.append(f'<figure><a href="fixture/{name}.png"><img src="fixture/{name}.png" '
                     f'alt="{title}"></a><figcaption>{title}</figcaption></figure>')
    source = report["source"]
    version = escape(source["revision"][:12]) + (" + local edits" if source["dirty"] else "")
    kicad = escape(report["tools"]["kicad-cli"]["version"])
    html = (ROOT / "scripts/p1_review.html").read_text(encoding="utf-8")
    if (root / P1.relative_to(ROOT) / "README.html").exists():
        html = html.replace('.md"', '.html"')
    (root / "index.html").write_text(
        html.replace("<!-- boards -->", "".join(board_cards)).replace("<!-- quotes -->", quotes)
        .replace("<!-- cost rows -->", cost_table(costs))
        .replace("<!-- ring limit -->", f'{p1_quote.BOM_LIMITS["ring"]:.2f}')
        .replace("<!-- views -->", "".join(bench)).replace("<!-- version -->", version)
        .replace("<!-- kicad -->", kicad).replace("<!-- cam -->", cam), encoding="utf-8")


def package(root, with_cam=False, with_reader=False, with_dc=False):
    if with_cam or with_dc:
        if __package__:
            from . import p1_cam
        else:
            import p1_cam
    before = {file: digest(file) for file in inputs()}
    subprocess.run([ROOT / "scripts/verify-firmware-local.sh", "--kicad-only", "--report", REPORT],
                   cwd=ROOT, check=True, timeout=1200)
    report = json.loads(REPORT.read_text())
    require(report["result"] == "pass", "verification did not pass")
    parts = population()
    for name in ROLES:
        print(f"Reviewing {name} plots and positions", flush=True)
        board(root, name, parts[name])
    if with_cam or with_dc:
        p1_cam.export(root, REPORT.parent / "kicad/native", parts, with_dc)
    print_sheet(root)
    harness(root, parts)
    p1_optics.template(root / "light")
    costs, items, connections, cases = [], [], [], []
    for name in p1_quote.FORMS:
        for units in (1, 10):
            suffix = "" if units == 1 else f"-{units}"
            emit(root / f"{name}{suffix}-unpriced.csv", p1_quote.FIELDS, p1_quote.template(name, units))
            summary, details = p1_quote.catalog(name, units)
            costs.append(summary)
            items.extend(details)
            leads = list(p1_quote.connectors(name, units))
            connections.extend(leads)
            cases.append(price_case(summary, details, leads))
    price_page(root, cases)
    emit(root / "cost-screen.csv", list(costs[0]), costs)
    emit(root / "cost-detail.csv", list(items[0]), items)
    emit(root / "connector-detail.csv", list(connections[0]), connections)
    (root / "estimates.txt").write_text("Assumptions and limits in hardware/shared/P1/ELECTRICAL.md\n" +
        "".join(f"{k} = {v:.3f}\n" for k, v in p1_limits.limits(parts).items()), encoding="utf-8")
    p1_fixture.render(root / "fixture", {}, images=True)
    for file in before:
        dest = root / file.relative_to(ROOT)
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(file, dest)
        require(digest(dest) == before[file], f"{file} changed during review")
    bench_packet(root, parts, report["source"])
    if with_reader:
        readable(root, before, report["source"]["revision"])
    home(root, report, costs)
    files = sorted(p.relative_to(root) for p in root.rglob("*") if p.is_file())
    (root / MANIFEST).write_text("".join(f"{digest(root / p)}  {p.as_posix()}\n" for p in files))
    verify_links(root)
    with zipfile.ZipFile(root / ZIPNAME, "x", compression=zipfile.ZIP_DEFLATED) as archive:
        for path in [*files, Path(MANIFEST)]:
            archive.write(root / path, Path("PowerFinger-P1-REVIEW-HOLD") / path)
    with zipfile.ZipFile(root / ZIPNAME) as archive:
        require(archive.testzip() is None, "archive verification failed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=OUT, help="new directory for the local review")
    parser.add_argument("--cam", action="store_true",
                        help="reconstruct plotted nets with local Gerbonara and Shapely")
    parser.add_argument("--dc", action="store_true",
                        help="include --cam and a CORE copper loss model with NumPy and SciPy")
    parser.add_argument("--readable", action="store_true",
                        help="render bundled guides as linked offline pages with local Pandoc")
    args = parser.parse_args()
    dest = args.output.absolute()
    if os.path.lexists(dest):
        parser.error(f"{dest} already exists. Keep your records and choose a new --output.")
    dest.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        folder = Path(tmp) / "packet"
        package(folder, args.cam, args.readable, args.dc)
        folder.rename(dest)
    print(f"Review only. HOLD. Open {dest / 'index.html'}")


if __name__ == "__main__":
    main()
