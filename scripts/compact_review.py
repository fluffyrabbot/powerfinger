#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build the local C2 engineering review in a fresh folder. No purchase or fabrication files."""
from __future__ import annotations

import argparse
from base64 import b64encode
import json
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import zipfile

if __package__:
    from . import compact_calibrate, compact_cam, compact_cost, compact_fit, compact_limits, compact_print
    from .check_compact import ROOT, BASE, FORMS, BOARDS, population, require
    from .p1_review import digest, readable, price_page, verify_links
else:
    import compact_calibrate, compact_cam, compact_cost, compact_fit, compact_limits, compact_print
    from check_compact import ROOT, BASE, FORMS, BOARDS, population, require
    from p1_review import digest, readable, price_page, verify_links

ARCHIVE = "PowerFinger-C2-REVIEW-HOLD"
EXTRA = {
    "ring": ("tip", "feet"),
    "puck": ("feet",),
    "pen": ("tip", "bands"),
}


def inputs():
    # Copy an allowlist. Never include local letters, reports, quotes, binary
    # builds, operator history, CAD editor settings or files from a previous review.
    paths = [BASE / name for name in ("Compact.kicad_sym", "README.md", "ELECTRICAL.md",
             "MECHANICAL.md", "BRINGUP.md", "SOURCING.md", "parts.csv", "catalog.csv", "materials.csv")]
    for group in population().values():
        paths.extend(BASE / "Compact.pretty" / (part["footprint"] + ".kicad_mod") for part in group.values())
    paths.extend(BASE / "mechanics" / (name + ".scad") for name in
                 ("boards", "compact", "optics", "pen", "placements", "primary", "puck", "ring", "service"))
    for name in BOARDS:
        paths.extend(BASE / name / f"{name}.kicad_{suffix}" for suffix in ("pcb", "sch", "pro"))
        paths.extend(BASE / name / table for table in ("fp-lib-table", "sym-lib-table"))
    fw = ROOT / "firmware/compact"
    paths.extend(fw / f for f in ("README.md", "CMakeLists.txt", "Kconfig", "prj.conf", "capture.conf",
                                  "pointer.conf", "src/main.c"))
    paths.extend(fw / "forms" / (form+".conf") for form in FORMS)
    paths.extend(fw / "src" / (name+ext) for name in ("input", "pat", "link") for ext in (".c", ".h"))
    paths.extend(fw / "boards/powerfinger/pf_c2" / name for name in (
        "board.yml", "Kconfig.pf_c2", "pf_c2.dtsi", "pf_c2_nrf52810.dts",
        "pf_c2_nrf52832.dts", "pf_c2_nrf52810_defconfig", "pf_c2_nrf52832_defconfig"))
    paths.extend(ROOT / f for f in ("firmware/shared/hid_mouse.h", "hardware/shared/P1/catalog.csv",
                 "hardware/contracts/prototype-bom.json", "LICENSE-SOFTWARE", "LICENSE-HARDWARE", "LICENSE-DOCS",
                 "scripts/p1_cam.html"))
    paths.extend(ROOT / "companion/web/comparison" / f for f in
                 ("index.html", "bench.js", "bench.css", "trial.js", "review.js", "fit.html", "fit.js", "fit.css"))
    paths.extend(ROOT / "scripts" / (name+".py") for name in (
        "check_p1", "p1_fixture", "p1_limits", "p1_quote", "p1_cam", "p1_dc", "check_compact", "verify_compact",
        "compact_calibrate", "compact_cam", "compact_cost", "compact_fit", "compact_limits", "compact_print"))
    return sorted(set(paths))


def prices(root):
    cases = []
    for form in FORMS:
        for units in (1, 10):
            summary, rows = compact_cost.screen(form, units)
            values = {row["item"]: row["target_each_usd"] for row in rows}
            case = {k: str(summary[k]) for k in ("form", "units", "fitted_limit_usd",
                                                 "mixed_per_unit_usd", "mixed_batch_usd")}
            case.update(kit_allowance_usd=values[compact_cost.OPTIC],
                        pack_allowance_usd=values[compact_cost.PACK], sheet=f"quotes/{form}-{units}.csv",
                        options=[[str(cost), str(saving), codes]
                                 for cost, saving, codes in compact_cost.single_options(rows)])
            cases.append(case)
    price_page(root, cases, compact_forms=FORMS)


def triangles(data):
    """Flat triangles at 0.01 mm for the viewer only. No quantizing the geometry checks."""
    packed = bytearray()
    for row in struct.iter_unpack("<12fH", data[84:]):
        packed += struct.pack("<9h", *(round(v * 100) for v in row[3:12]))
    require(packed and len(packed) == 18 * struct.unpack_from("<I", data, 80)[0], "bad preview mesh")
    return b64encode(packed).decode("ascii")


def home(root, tmp, fits):
    models = {}
    for form in FORMS:
        parts = {}
        for part in (*compact_fit.SHELLS[form], *EXTRA[form],
                     "dots", "bridge", "board", "cell", "leads", "shims"):
            saved = root / "geometry" / f"{form}-{part}.stl"
            mesh = saved.read_bytes() if saved.is_file() else compact_fit.render(tmp, form, part)
            parts[part] = triangles(mesh)
        cost, _ = compact_cost.screen(form, 1)
        models[form] = dict(parts=parts, fitted=str(cost["mixed_per_unit_usd"]),
                            cap=str(cost["fitted_limit_usd"]), margin=str(cost["margin_usd"]))
    template = Path(__file__).with_suffix(".html").read_text(encoding="utf-8")
    models["pen"]["balance"] = fits["pen"]["balance"]
    data = json.dumps(models, separators=(",", ":"), allow_nan=False).replace("<", "\\u003c")
    require(template.count("/* models */") == 1, "missing model placeholder")
    (root / "index.html").write_text(template.replace("/* models */", data), encoding="utf-8")


def archive(root):
    entries = sorted(p.relative_to(root) for p in root.rglob("*") if p.is_file())
    manifest = root / "SHA256SUMS"
    manifest.write_text("".join(f"{digest(root/p)}  {p.as_posix()}\n" for p in entries), encoding="utf-8")
    verify_links(root, templates=(Path("scripts/p1_cam.html"),))
    path = root / (ARCHIVE+".zip")
    with zipfile.ZipFile(path, "x", compression=zipfile.ZIP_DEFLATED) as out:
        for p in [*entries, Path(manifest.name)]:
            out.write(root / p, ARCHIVE+"/"+p.as_posix())
    with zipfile.ZipFile(path) as check:
        require(check.testzip() is None and len(check.namelist()) == len(entries)+1, "review ZIP error")
    print(f"{len(entries)} files checked. HOLD. Open index.html in the review folder.")


def package(root, tmp):
    before = {src: digest(src) for src in inputs()}
    report = tmp / "audit/verification.json"
    subprocess.run([ROOT / "scripts/verify-firmware-local.sh", "--hardware-only", "--report", report],
                   cwd=ROOT, check=True, timeout=1200)
    require(json.loads(report.read_text())["result"] == "pass", "hardware verifier failed")
    compact_cam.review(root / "circuits", with_dc=True, parent=True)
    compact_cost.export(root / "quotes")
    prices(root)
    compact_calibrate.templates(root / "calibration")
    compact_limits.export(root / "limits")
    geometry = root / "geometry"
    geometry.mkdir()
    fits = {form: compact_fit.check_form(tmp, form, geometry) for form in FORMS}
    (geometry / "fit.json").write_text(json.dumps(fits, indent=2, allow_nan=False)+"\n", encoding="utf-8")
    (root / "review").mkdir()
    for label, size in (("Letter", compact_print.pagesizes.LETTER), ("A4", compact_print.pagesizes.A4)):
        compact_print.draw(geometry, root / "review" / f"Fit-{label}.pdf", size)
    home(root, tmp, fits)
    for src, fingerprint in before.items():
        target = root / src.relative_to(ROOT)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(src, target)
        require(digest(target) == fingerprint, f"{src} changed during review")
    readable(root, before, "main", family="C2")
    archive(root)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--output", required=True, type=Path, help="fresh folder for review masters only")
    target = ap.parse_args().output.resolve()
    target.parent.mkdir(parents=True, exist_ok=True)
    require(not target.exists(), "use a new path to protect existing worksheets")
    with tempfile.TemporaryDirectory(dir=target.parent) as stage, tempfile.TemporaryDirectory() as tmp:
        packet = Path(stage) / "review"
        packet.mkdir()
        package(packet, Path(tmp))
        packet.rename(target)
    print(f"Review ready in {target}")


if __name__ == "__main__":
    main()
