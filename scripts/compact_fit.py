#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Run C2 model and release checks in OpenSCAD. No printer or electrical I/O."""

import argparse
import itertools
import json
import math
from pathlib import Path
import struct
import subprocess
import tempfile

if __package__:
    from .check_compact import FORMS, MECHANICS
    from .check_p1 import require, rows
    from .compact_limits import SERIES_OHM
    from .p1_fixture import inspect_mesh, stl_vertices, support_margin
else:
    from check_compact import FORMS, MECHANICS
    from check_p1 import require, rows
    from compact_limits import SERIES_OHM
    from p1_fixture import inspect_mesh, stl_vertices, support_margin

COMMON = ("bezel", "rim", "film", "housing", "lid", "button")
SHELLS = {
    "ring": COMMON + ("tray", "seat", "shoe", "peel", "hinge", "liner"),
    "puck": COMMON + ("tray",),
    "pen": COMMON + ("socket", "sleeve"),
}
# Coincident faces survive CSG as zero-thickness triangle pairs. Imported
# float32 coordinates on those faces can contribute a small signed volume.
VOLUME_EPS = .0005
SOURCE = MECHANICS / "compact.scad"


def render(root, form, part, **params):
    path = root / f"{form}-{part}.stl"
    cmd = ["openscad", "--backend", "Manifold", "--hardwarnings", "--export-format", "binstl"]
    for key, val in dict(form=form, part=part, **params).items():
        cmd += ["-D", f"{key}={json.dumps(val, allow_nan=False)}"]
    path.unlink(missing_ok=True)
    result = subprocess.run([*cmd, "-o", path, SOURCE], text=True, capture_output=True, timeout=90)
    require(not result.returncode and path.is_file() and "ERROR:" not in result.stderr,
            f"{form} {part} {params} failed\n{result.stderr[-1000:]}")
    data = path.read_bytes()
    require(84 <= len(data) <= 12500084 and
            0 < struct.unpack_from("<I", data, 80)[0] == (len(data)-84)/50,
            f"bad STL length for {part}")
    return data


def intersection_volume(data):
    def tetra(a, b, c):
        return (a[0]*(b[1]*c[2]-b[2]*c[1]) + a[1]*(b[2]*c[0]-b[0]*c[2])
                + a[2]*(b[0]*c[1]-b[1]*c[0])) / 6

    witness, overlap = [], []
    for row in struct.iter_unpack("<12fH", data[84:]):
        require(all(math.isfinite(x) and abs(x) < 300 for x in row[:12]), "invalid CSG output")
        a, b, c = row[3:6], row[6:9], row[9:12]
        bucket = witness if a[0] < -45 else overlap
        bucket.append(tetra(a, b, c))
    require(math.isclose(math.fsum(witness), 1), "missing collision witness")
    return math.fsum(overlap)


def positions(form):
    if form == "puck":
        yield {}
    elif form == "ring":
        for finger, angle in itertools.product((14, 18, 26), (20, 30, 40)):
            yield {"finger": finger, "ring_angle": angle}
    else:
        for angle, grip in itertools.product((30, 40, 50, 60, 70), (13, 16, 24)):
            yield {"pen_angle": angle, "grip": grip}


def extent(data):
    axes = tuple(zip(*stl_vertices(data)))
    return tuple((min(ax), max(ax)) for ax in axes)


# Upper design targets, not cable specifications. The preterminated pack uses
# a different wire family. Its leads are included in the protected pack price.
WIRE_OD = {"point": .28, "trunk": .28, "key": .28, "pack": .44}
ADDED_MM = 20  # per loose conductor for the price and resistance scenario only
WIRE_OHM_M = 1.8  # require measured worst-case service resistance at or below this


def loom_case(form, runs, allowance):
    """Ideal straight bundle inside each routed envelope, before flex testing."""
    expected = {"pen": ["key", "point", "pack", "point"], "puck": ["pack", "key"],
                "ring": ["pack", "point", "trunk", "key", "point", "trunk", "key"]}
    require([tag for tag, _, _ in runs] == expected[form], f"{form} missing or unexpected lead")
    # Two jackets side by side. Six tangent round jackets around a void.
    # Eight as a central jacket, with seven spaced around it.
    widths = {"pack": 2, "key": 2, "point": 3, "trunk": 1+1/math.sin(math.pi/7)}
    lengths = {k: 0 for k in widths}
    margins = {}
    for tag, diameter, length in runs:
        require(0 < diameter < 2 and 0 < length < 160, f"{form} invalid loom")
        space = diameter - widths[tag] * WIRE_OD[tag]
        require(space > 0, f"{form} {tag} bundle wider than clearance")
        lengths[tag] += length
        margins[tag] = round(min(space, margins.get(tag, math.inf)), 4)
    head = lengths["point"] + lengths["trunk"]
    click = lengths["key"] + lengths["trunk"]
    optical_m = (head+ADDED_MM)/1000 if head else 0
    total_m = optical_m*6 + 2*(click+ADDED_MM)/1000
    head_ohm = 2*optical_m*WIRE_OHM_M
    require(head_ohm <= SERIES_OHM["wire_pair"], "point pair exceeds the series allocation")
    return dict(key_mm=round(click, 3), point_mm=round(head, 3), pack_route_mm=round(lengths["pack"], 3),
                spare_diameter_mm=margins, scenario_signal_m=round(total_m, 4),
                head_pair_ohm=round(head_ohm, 4), max_usd_m_before_terminations=round(allowance/total_m, 4))


def harness(temp, form):
    harness_row, = (r for r in rows(MECHANICS.parent/"materials.csv") if r["item"] == "Harness")
    records = []
    for options in positions(form):
        path = temp / "route.echo"
        path.unlink(missing_ok=True)
        cmd = ["openscad", "--hardwarnings", "-o", path]
        for k, v in dict(form=form, part="loom", **options).items():
            cmd += ["-D", f"{k}={json.dumps(v)}"]
        subprocess.run([*cmd, SOURCE], check=True, timeout=30)
        require(0 < path.stat().st_size <= 4096, "unexpected loom echo")
        runs = []
        for line in path.read_text().splitlines():
            require(line.startswith("ECHO: "), f"unexpected loom diagnostic {line}")
            runs.append(json.loads(line[6:]))
        records.append(dict(options=options, **loom_case(form, runs, float(harness_row[form]))))
    return dict(wire_od_max_mm=WIRE_OD, assumed_added_mm=ADDED_MM, assumed_ohm_m=WIRE_OHM_M, cases=records)


def footprint_radius(points):
    """Distance from the origin to the closest side of the contact hull."""
    ordered = sorted(set(points))
    require(len(ordered) >= 3, "too few supporting points")

    def chain(vertices):
        edge = []
        for x, y in vertices:
            while len(edge) > 1:
                a, b = edge[-2]
                u, v = edge[-1]
                if (u-a)*(y-b) > (v-b)*(x-a):
                    break
                edge.pop()
            edge.append((x, y))
        return edge[:-1]

    hull = chain(ordered) + chain(reversed(ordered))
    require(len(hull) >= 3, "collinear contacts")
    return support_margin(0, 0, hull)


def glides(temp, form):
    """Planar, rigid support only. No assertion about friction or human force."""
    feet = stl_vertices(render(temp, form, "feet"))
    radius = footprint_radius((x, y) for x, y, z in feet if z == 0)
    key = stl_vertices(render(temp, form, "button"))
    extent_x = max(abs(x) for x, y, z in key if x < 0)  # disk opposite its +X tail
    height = max(z for x, y, z in key)
    require(abs(extent_x-3.60) < .001 and radius > extent_x, "key outside passive support")
    probes = []
    for finger in ((14, 18, 26) if form == "ring" else (18,)):
        missing = intersection_volume(render(temp, form, "feet_check", finger=finger))
        require(abs(missing) < 1e-6, f"{form} unsupported adhesive")
        probes.append(dict(finger=finger if form == "ring" else None, unsupported_mm3=missing))
    oversize = intersection_volume(render(temp, form, "feet_check", foot_margin=2.0))
    require(oversize > .01, f"{form} missed overhanging skate")
    return dict(fixed_hull_radius_mm=round(radius, 4), key_edge_reserve_mm=round(radius-extent_x, 4),
                ideal_lateral_over_vertical=round((radius-extent_x)/height, 4),
                footprint_allowance_mm=.10, attachment=probes,
                oversized_negative_control_mm3=round(oversize, 4))


def first_interference(vertices, radius, loss):
    """Min tilt in any azimuth for a fixed surface to cost 'loss' mm of rim travel.

    In the downhill direction a fixed point reaches the plane through the
    moving contact circle when tan(angle)*(r - radius) = z + loss. Each
    vertex has its worst direction radially outward. Check the minimum
    over the fixed mesh. The film radius models the nominal analytic circle.
    """
    require(math.isfinite(radius) and radius > 0 and math.isfinite(loss) and loss >= 0, "bad tilt inputs")
    slopes = []
    for x, y, z in vertices:
        require(math.isfinite(x+y+z) and z >= -1e-6, "fixed point below plane")
        d = math.hypot(x, y) - radius
        if d > 0:
            slopes.append((max(0, z)+loss)/d)
    require(slopes, "missing fixed support")
    return math.degrees(math.atan(min(slopes)))


def support(temp, form):
    radius = max(math.hypot(x, y) for x, y, z in stl_vertices(render(temp, form, "film")) if z == 0)
    require(abs(radius-3.83) < .001, "check wear ring radius")
    results = []
    for options in positions(form):
        fixed = stl_vertices(render(temp, form, "stance", **options))
        floor = min(z for x, y, z in fixed)
        require(abs(floor-(.25 if form == "pen" else 0)) < .001, f"{form} support plane")
        # 30 µm is the illustrative matched-stack loss budget. Nominal
        # squeeze is gone at 120 µm. The slider reaches full travel at 300.
        angles = [first_interference(fixed, radius, um/1000) for um in (0, 30, 120, 300)]
        require(angles == sorted(angles) and all(a > 0 for a in angles[1:]), "tilt ordering")
        results.append(dict(options=options, **{f"at_{d}um_deg": round(a, 4)
                                              for d, a in zip((0, 30, 120, 300), angles)}))
    return results


def pitch(angle, station, volume_cm3, centroid_y, density, reaction):
    """N mm about the grip. +X tips the tail down. Only the two shell halves.

    The point is at y=0. Normal force there acts up. Gravity acts down at
    the uniform shell centroid. Both can rotate the pen in the same sense.
    """
    require(all(math.isfinite(x) for x in (angle, station, volume_cm3, centroid_y, density, reaction))
            and 30 <= angle <= 70 and 18 <= station <= 47 and volume_cm3 > 0
            and density > 0 and reaction >= 0, "invalid pen load scenario")
    grip_y = -station*math.cos(math.radians(angle))
    gravity = (grip_y-centroid_y)*volume_cm3*density*.00980665
    point = -grip_y*reaction
    require(math.isfinite(gravity+point), "pen load overflow")
    return gravity, point


def pen_balance(temp):
    """Hold the axial grip station fixed. Compare the actual halves in both profiles."""
    station = 34  # along the centreline at the primary key, measured from the elbow
    result = []
    for angle in sorted({p["pen_angle"] for p in positions("pen")}):
        cases = {}
        for label, args in (("straight", {"tail_relief": 0}), ("reduced", {})):
            halves = [inspect_mesh(render(temp, "pen", part, pen_angle=angle, **args))
                      for part in ("housing", "lid")]
            volume = sum(h[1] for h in halves)
            centroid = [sum(h[1]*h[4][i] for h in halves)/volume for i in range(3)]
            require(abs(centroid[0]) < .001, "asymmetric pen halves")
            torque, _ = pitch(angle, station, volume/1000, centroid[1], 1, 0)
            cases[label] = dict(volume_cm3=round(volume/1000, 6), centroid_mm=[round(v, 6) for v in centroid],
                                unit_density_n_mm=round(torque, 6))
        require(0 < cases["reduced"]["unit_density_n_mm"] < cases["straight"]["unit_density_n_mm"],
                "tail relief no longer reduces grip moment")
        result.append(dict(angle=angle, **cases))
    return dict(station_mm=station, density_g_cm3=1, cases=result)


def check_form(temp, form, keep):
    volumes, checks = {}, []
    for part in SHELLS[form]:
        data = render(temp, form, part)
        _, volume, _, _, _ = inspect_mesh(data)
        if part == "button" and form == "ring":
            require(8.60 < extent(data)[2][1] < 8.62, "ring recessed key height")
        volumes[part] = round(volume, 3)
        if keep:
            (keep / f"{form}-{part}.stl").write_bytes(data)
    for part in ("assembled", "cell", "board", "leads", "antenna", "window", "shims"):
        data = render(temp, form, part)
        spans = extent(data)
        require(all(math.isfinite(x) and 0 < b-a < 160 for a, b in spans for x in (a,b)),
                f"absent envelope {form} {part}")
        if part == "assembled":
            assembly = spans
            require(abs(spans[2][0]) < .001, f"{form} rest plane")
            if form == "puck":
                require(all(abs(b-a-target) < .01 for (a, b), target in zip(spans, (28,28,15))),
                        "disc envelope changed")
            if keep:
                (keep / f"{form}-assembled.stl").write_bytes(data)
        if keep and part == "shims":
            (keep / f"{form}-shims.stl").write_bytes(data)
    for on in (False, True):
        for options in positions(form):
            collision = intersection_volume(render(temp, form, "check", seated=on, **options))
            require(abs(collision) < VOLUME_EPS, f"{form} seated={on} {options} clash {collision} mm³")
            checks.append(dict(options, seated=on, overlap_mm3=round(collision, 8)))
        floor = extent(render(temp, form, "film", seated=on))[2][0]
        contact = extent(render(temp, form, "bridge", seated=on))[2][1]
        require(abs(floor-(0 if on else -.30)) < .001 and
                abs(contact-(4.165 if on else 3.985)) < .001, "check travel and SW1 gap")
    # Grip and finger diameter do not affect the insertion paths in service.scad.
    inserted = []
    for options in positions(form):
        if options.get("finger", 18) != 18 or options.get("grip", 16) != 16:
            continue
        collision = intersection_volume(render(temp, form, "insert", **options))
        require(abs(collision) < VOLUME_EPS, f"{form} insertion {options} clash {collision} mm³")
        inserted.append(dict(options, overlap_mm3=round(collision, 8)))
    # Bounding cases for different finished PCB builds. Select board shims for
    # the measured height. The rigid housing, tray and cap datums stay put.
    stocks = []
    for board, proud in ((.74, .01), (.96, .07)):
        for part in ("check", "insert"):
            v = intersection_volume(render(temp, form, part, pcb_t=board, contact_proud=proud))
            require(abs(v) < VOLUME_EPS, f"{form} {part} at {board} mm clash {v} mm³")
            stocks.append(dict(test=part, pcb_t=board, contact_proud=proud, overlap_mm3=round(v, 8)))
    controls = {"shifted_insertion": intersection_volume(render(temp, form, "insert", insert_offset=1.2))}
    require(controls["shifted_insertion"] > .25, f"missed shifted insertion for {form}")
    for label, params in (("window_offset", {"probe_shift": 1.0}),
                          ("oversize_pack", {"pack": [18.5, 12.6, 6.4]})):
        v = intersection_volume(render(temp, form, "check", **params))
        require(v > .25, f"negative control missed {form} {label}")
        controls[label] = round(v, 4)
    loom = harness(temp, form)
    lean = support(temp, form)
    skates = glides(temp, form) if form != "pen" else None
    balance = pen_balance(temp) if form == "pen" else None
    print(f"{form}: {len(lean)} tilt screens, {len(volumes)} closed parts, {len(checks)} cases, {len(inserted)} insertions, "
          f"{len(controls)} negative controls detected")
    return {"bounds_mm": assembly, "part_mm3": volumes, "cases": checks,
            "insertions": inserted, "loom": loom, "tilt": lean, "skates": skates, "balance": balance,
            "thickness": stocks, "negative_control_mm3": controls}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--output", type=Path, help="keep nominal review meshes and measurement JSON")
    args = ap.parse_args()
    if args.output:
        args.output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        data = {form: check_form(Path(tmp), form, args.output) for form in FORMS}
    if args.output:
        (args.output / "fit.json").write_text(json.dumps(data, indent=2)+"\n", encoding="utf-8")
    print("Nominal geometry only. No tolerance, safety, optical or ergonomic approval.")


if __name__ == "__main__":
    main()
