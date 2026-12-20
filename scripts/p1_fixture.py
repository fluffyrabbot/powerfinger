#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Export the P1 mechanical review and test OpenSCAD's own CSG and STL outputs."""
from __future__ import annotations

import argparse
import csv
from collections import Counter, defaultdict
import json
import math
from pathlib import Path
import struct
import subprocess
import tempfile

if __package__:
    from .p1_limits import field_screen
    from .check_p1 import TAILS, SIZES, DRAWINGS, REGISTRATION, WINDOW, CLIP_X, CLIP_Y, CLIP_RADIUS, CONTACT_VENT
else:
    from p1_limits import field_screen
    from check_p1 import TAILS, SIZES, DRAWINGS, REGISTRATION, WINDOW, CLIP_X, CLIP_Y, CLIP_RADIUS, CONTACT_VENT

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "hardware/shared/P1/fixture/comparison.scad"
PARTS = ("coupon", "light_base", "light_cover", "light_sole", "balance_sole", "donor_base", "ring_plate", "ring_shoe", "puck",
         "low_support", "press_carrier", "press_shoe", "pen_fork", "pen_grip", "core_tray", "axis_base",
         "axis_bridge", "cup", "cap", "knob", "spacer", "service_base", "service_guide",
         "socket_primary", "socket_aux", "socket_lid",
         "remote_base", "remote_paddle", "ball_base", "ball_lid")
# A–G with two independently wired contacts on the same controller. No donor,
# service probes or magnetic shaft coupons are part of this comparison.
COMPARISON = Counter(("coupon", "service_base", "light_base", "light_cover", "light_sole", "balance_sole", "ring_plate", "ring_shoe",
                      "ring_plate", "puck", "low_support", "press_carrier", "press_shoe", "pen_fork", "pen_grip",
                      "remote_base", "remote_paddle", "socket_primary", "socket_lid"))
ROLLING = Counter(("ball_base", "ball_lid", "cup", "cap", "cup", "cap", "pen_fork", "pen_grip",
                   "service_base"))
VIEWS = {
    "family": ("4,-22,30,60,0,338,423", {}),
    "ring": ("3,-16,8,58,0,36,270", {"explode": 5}),
    "remote": ("0,-16,14,52,0,34,282", {"explode": 8}),
    "socket": ("0,16,23,62,0,35,177", {"explode": 9}),
    "donor": ("0,9,2,59,0,35,205", {"on_donor": True, "tact": True}),
    "low": ("0,-13,-4,61,0,33,170", {}),
    "low_press": ("1,-17,-5,53,0,35,201", {"explode": 7}),
    "optics": ("6,-18,-4,73,0,34,273", {"explode": 7}),
    "axis": ("0,0,28,62,0,34,201", {"explode": 3}),
    "ball": ("-5,-5,10,40,0,152,258", {}),
    "rolling_pen": ("-5,-30,70,64,0,115,490", {"explode": 6}),
    "service": ("12,-12,11,53,0,13,137", {"explode": 3}),
    "radio": ("12,-2,4,39,0,314,116", {}),
    "pen": ("0,-32,48,72,0,125,356", {}),
}


def inspect_mesh(data):
    """Only binary STL emitted by OpenSCAD. Reject disconnected/non-closed shells."""
    if len(data) < 84:
        raise ValueError("missing binary STL header")
    count, = struct.unpack_from("<I", data, 80)
    if not 4 <= count <= 250000 or len(data) != 84 + 50 * count:
        raise ValueError("invalid binary STL length")
    edges = Counter()
    neighbors = defaultdict(set)
    volume = 0.0
    moment = [0., 0., 0.]
    for row in struct.iter_unpack("<12fH", data[84:]):
        if row[-1] or not all(math.isfinite(v) and abs(v) <= 1000 for v in row[:-1]):
            raise ValueError("bad coordinate, normal or attributes")
        a, b, c = row[3:6], row[6:9], row[9:12]
        u, v, w = (b[i] - a[i] for i in range(3))
        x, y, z = (c[i] - a[i] for i in range(3))
        normal = (v*z-w*y, w*x-u*z, u*y-v*x)
        if not any(normal):
            raise ValueError("zero-area facet")
        tetra = sum(p*q for p, q in zip(a, normal)) / 6
        volume += tetra
        for i in range(3):
            moment[i] += tetra * (a[i]+b[i]+c[i]) / 4
        for start, end in ((a, b), (b, c), (c, a)):
            edges[start, end] += 1
            neighbors[start].add(end)
    if volume <= 0 or any(n != 1 or edges[b, a] != 1 for (a, b), n in edges.items()):
        raise ValueError("inverted volume or non-manifold edges")
    stack, visited = [next(iter(neighbors))], set()
    while stack:
        vertex = stack.pop()
        if vertex not in visited:
            visited.add(vertex)
            stack.extend(neighbors[vertex] - visited)
    if len(visited) != len(neighbors):
        raise ValueError("multiple disconnected shells")
    axes = list(zip(*visited))
    return count, volume, tuple(map(min, axes)), tuple(map(max, axes)), tuple(v/volume for v in moment)


def support_margin(x, y, polygon):
    """Signed distance to the nearest supporting line, counterclockwise pad centres."""
    def distance(a, b):
        u, v = b[0]-a[0], b[1]-a[1]
        return (u*(y-a[1])-v*(x-a[0])) / math.hypot(u, v)
    return min(distance(a, b) for a, b in zip(polygon, polygon[1:]+polygon[:1]))


def balance(printed, d):
    """Uniform full solids, default CONTACT plate. No hardware, cables or hand."""
    def placed(name, z=0):
        volume, x, y, height = printed[name]
        return volume, x, y, height+z

    base = [placed("light_base"), placed("light_cover", -d["cover_below_deck"])]
    extended = [*base, placed("balance_sole", -d["sole_below_deck"])]
    compact = [*base, placed("light_sole", -d["sole_below_deck"])]
    nose = [(-15, -14), (25, -14), (25, 14), (-15, 14)]
    heel = -d["heel_behind"]
    long_feet = [(-15, heel), (25, heel), *nose[2:]]
    half, rear = d["low_foot_half"], -d["low_heel_behind"]
    low_feet = [nose[0], (-half, rear), (half, rear), *nose[1:]]

    def row(label, bodies, pads, input_z, angle=None):
        volume = sum(body[0] for body in bodies)
        x, y, z = (sum(b[0]*b[axis] for b in bodies)/volume for axis in (1, 2, 3))
        edge = support_margin(x, y, pads)
        grams = volume*1.25/1000
        # Equate gravity and horizontal overturning moments at each edge.
        force = max(0, edge)*grams*.00980665/input_z
        return dict(condition=label, angle_deg=angle, full_solid_g=round(grams, 2),
                    centroid_x_mm=round(x, 2), centroid_y_mm=round(y, 2),
                    height_mm=round(z+d["optical_z"], 2), edge_margin_mm=round(edge, 2),
                    rear_margin_mm=round(y-min(p[1] for p in pads), 2),
                    assumed_push_height_mm=round(input_z, 2), least_tip_force_N=round(force, 3),
                    measured_g="", breakaway_N="", first_lift_N="", surface="", cable_pull="", notes="")

    yield row("A and B", [*extended, placed("ring_plate"), placed("ring_shoe", d["deck"]+d["travel"])],
              long_feet, d["finger_centre_rest"])
    yield row("C", [*extended, placed("puck")], long_feet, d["puck_centre"])
    yield row("E", [*compact, placed("low_support")], low_feet, d["low_centre_rest"])
    half, rear = d["press_foot_half"], -d["press_heel_behind"]
    v, x, y, z = placed("press_shoe", -d["sole_below_deck"]+d["press_stop"]+d["travel"])
    yield row("F and G", [*compact, placed("press_carrier"), (v, x, y-d["press_offset"], z)],
              [nose[0], (-half, rear), (half, rear), *nose[1:]], d["press_centre_rest"])
    v, x, y, z = printed["pen_grip"]
    for angle in sorted({30, 40, 52, 60, 70, d["pen_angle_deg"]}):
        tilt = math.radians(90-angle)
        c, s = math.cos(tilt), math.sin(tilt)
        grip = (v, x, d["pivot_y"] + c*y - s*z, d["pivot_z"] + s*y + c*z)
        height = d["optical_z"] + d["pivot_z"] + (22+d["grip_length"]/2)*c
        top = [placed("pen_fork"), grip]
        yield row("D", extended+top, long_feet, height, angle)
        yield row("short sole control only", compact+top, nose, height, angle)


def opening(points, radius, label):
    angles = sorted(math.atan2(y, x) for x, y in points if abs(math.hypot(x, y)-radius) < 1e-4)
    if len(angles) < 32 or max(b-a for a, b in zip(angles, angles[1:]+[angles[0]+2*math.pi])) > .2:
        raise ValueError(f"missing or displaced opening at {label}")


def stl_vertices(data):
    return {row[i:i+3] for row in struct.iter_unpack("<12fH", data[84:]) for i in (3, 6, 9)}


def check_guide(data, height, bore, tail):
    """Require concentric circular openings at both faces of each J4 sleeve."""
    x, y, step, _, count = tail
    vertices = stl_vertices(data)
    for pin in range(count):
        cx = x + step*pin
        for z in (0, height):
            opening(((u-cx, v+y) for u, v, w in vertices if abs(w-z) < 1e-4),
                    bore/2, f"J4.{pin+1} at Z={z}")


def check_rolling(data, params):
    """Measure the four ends of each bearing pair and both faces of the retaining lip."""
    vertices = stl_vertices(data)
    ball = params.get("ball_diameter", 25)/2
    height = ball - params.get("feet", .5)
    radius = ball + params.get("roller_diameter", 6)/2
    bore = params.get("roller_bore", 3.06)/2
    for axis in range(2):
        for end in (-13, -5.5, 5.5, 8.5):
            opening(((p[axis]-radius, p[2]-height) for p in vertices if abs(p[1-axis]-end) < 1e-4),
                    bore, f"shaft {axis} at {end}")
    lip = math.sqrt(ball**2-(height-2.2)**2)+.7
    for face in (0, 2.2):
        opening(((x, y) for x, y, z in vertices if abs(z-face) < 1e-4), lip, f"ball seat at {face}")


def check_optics(data, part):
    """Compare actual OpenSCAD vertices to the PCB drawings, centred on the lens."""
    points = stl_vertices(data)
    z0 = min(z for _, _, z in points)
    if part != "light_registration":
        sections = [(0, .825)] if part == "light_base" else [(0, 2.35), (2, 1.15)]
        for dz, radius in sections:
            for u in (-9, 17):
                for v in (-12.1, 12.1):
                    opening(((x-u, y-v) for x, y, z in points if abs(z-z0-dz) < 1e-4),
                            radius, f"{part} screw seat at {(u, v, dz)}")
        return
    _, cx, cy = REGISTRATION["light"]
    width, height = SIZES["light"]
    ax, ay, dx, dy, count = TAILS["light"]["J2"]
    holes = [(x, -y, .36) for _, x, y, _, _ in DRAWINGS["light"]["U1"]]
    holes.extend((ax+i*dx-cx, cy-ay-i*dy, .36) for i in range(count))
    holes.extend((CLIP_X-cx, cy+y, CLIP_RADIUS) for y in CLIP_Y)
    outside = [(0, 0), (0, -height), (width, -height), (width, 0)]
    for face in (z0, z0+1):
        vertices = [(x, y) for x, y, z in points if abs(z-face) < 1e-4]
        for u, v in WINDOW+outside:
            if not any(math.hypot(x+cx-u, y-cy-v) < 1e-4 for x, y in vertices):
                raise ValueError(f"optical outline mismatch at {(u, v)}")
        for u, v, r in holes:
            opening(((x-u, y-v) for x, y in vertices), r, f"optical registration at {(u, v, face)}")


def export(path, part, params, camera=None, *, dimensions=None):
    args = ["openscad", "--backend", "Manifold", "--hardwarnings", "-o", str(path)]
    if camera:
        args += ["--render", "--projection=ortho", "--imgsize=1548,1152",
                 "--camera=" + camera, "--colorscheme=Tomorrow"]
        if part in ("ring", "pen") or any(key in params for key in ("grip", "grip_length", "finger", "pen_angle")):
            args += ["--autocenter", "--viewall"]
    else:
        args += ["--export-format", "binstl"]
    for name, value in dict(part=part, **params).items():
        args += ["-D", f"{name}={json.dumps(value, allow_nan=False)}"]
    path.unlink(missing_ok=True)
    process = subprocess.run([*args, str(SOURCE)], capture_output=True, text=True, timeout=90)
    if process.returncode or not path.is_file() or not path.stat().st_size:
        raise ValueError(f"{part} {params}: {process.stderr[-1500:]}")
    if dimensions is not None:
        marker = 'ECHO: "P1-DIM", '
        line, = [s for s in process.stderr.splitlines() if s.startswith(marker)]
        measured = dict(json.loads(line[len(marker):]))
        if not all(math.isfinite(v) and v > 0 for v in measured.values()):
            raise ValueError("invalid assembly dimensions")
        dimensions.update(measured)
    if not camera:
        try:
            data = path.read_bytes()
            measures = inspect_mesh(data)
            if part in ("light_registration", "light_base", "light_sole", "balance_sole"):
                check_optics(data, part)
            if part == "service_guide":
                check_guide(data, params.get("guide_h", 6), params.get("probe_bore", 1.05),
                            TAILS["core"]["J4"])
            if part == "ball_base":
                check_rolling(data, params)
            return measures
        except ValueError as error:
            raise ValueError(f"{part} {params}: {error}") from error


def check_actuator(data, tact=False):
    """Check flat-tip geometry independently of the OpenSCAD half-angle equation."""
    if data["dome_diameter"] != 5.3 or not 0 < data["dome_tip"] <= 5.3 / 4:
        raise ValueError("RCG05200N actuator diameter")
    board = data["contact_pcb"]
    gap = data["dome_stack"] - data["travel"]
    if not (.9 <= board <= 1.1 and data["contact_vent"] == CONTACT_VENT
            and gap > 0 and abs(gap - data["dome_stop_gap"]) < 1e-5):
        raise ValueError("CONTACT thickness, dome stroke or open vent")
    for field, deck, floor in (("dome_striker", 4.8, 3.2), ("press_striker", 4, 1.4),
                               ("remote_dome_projection", 8.35, 3.2)):
        at_stop = deck - floor - board - data[field]
        if not (at_stop > 0 and abs(at_stop - gap) < 1e-5):
            raise ValueError(f"check CONTACT stack at stop for {field}")
    arm = data["remote_arm"]
    radius = 1 if tact else data["dome_tip"] / 2
    height = data["remote_hub_radius"] + data["remote_tact_projection" if tact else "remote_dome_projection"]
    stroke = data["tact_stroke" if tact else "travel"]
    angle = math.radians(data["remote_lift_deg"])
    shift = abs(arm * (1 - math.cos(angle)) - height * math.sin(angle))
    edge = (arm - radius) * math.sin(angle) + height * (1 - math.cos(angle))
    # OpenSCAD echoes dimensions rounded to six significant figures.
    if not (0 < angle < math.pi/2 and abs(shift-data["remote_tip_shift"]) < 1e-5
            and abs(edge-stroke) < 1e-5):
        raise ValueError("remote tip does not meet the relaxed switch")


def check_fits(directory, params, dimensions):
    probe = directory / "interference.stl"
    export(probe, "light_registration", params)
    cases = [params]
    for angle in (30, 40, 52, 60, 70):
        for large in (False, True):
            cases.append(dict(fit=.45 if large else .15, finger=26 if large else 14,
                              grip=32 if large else 16, grip_length=100 if large else 45, pen_angle=angle, tact=large,
                              ring_angle=40 if large else 20, gap=4 if large else .8,
                              contact_pcb=.9 if angle < 50 else 1.1,
                              donor_width=40 if large else 65, drop=9 if large else 4, focus=3.2 if large else 2.4,
                              ball_diameter=26 if large else 24, feet=1.2 if angle <= 40 else .25,
                              chip=1.6 if large else 1, roller_bore=3.25 if large else 3,
                              roller_diameter=6.4 if angle >= 52 else 5.6))
    for i, case in enumerate(cases):
        measured = dimensions if i == 0 else {}
        _, volume, lo, hi, _ = export(probe, "interference", case, dimensions=measured)
        check_actuator(measured, case.get("tact", False))
        if lo != (100,)*3 or hi != (101,)*3 or abs(volume-1) > 1e-5:
            raise ValueError(f"unexpected overlap in {case}")
        _, volume, lo, hi, _ = export(probe, "ball_test", case)
        if lo != (100,)*3 or hi != (101,)*3 or abs(volume-1) > 1e-5:
            raise ValueError(f"ball carriage overlap in {case}")
        if i:
            export(probe, "ball_base", case)
            export(probe, "ball_lid", case)
    # Re-run with a displaced board and a raised stop. The witness and the collision must now
    # be distinct solids. A missing intersection test cannot pass silently.
    for change in ({"probe_error": 1}, {"lens_error": .8}, {"remote_error": .4},
                   {"pad_error": 3}, {"ball_error": 1}, {"socket_error": 1}, {"wire_error": 1},
                   {"bend_r": 5.5}, {"press_error": 1}, {"vent_error": 1.05}, {"low_vent_error": 2}):
        try:
            export(probe, "ball_test" if {"ball_error", "bend_r"} & change.keys() else "interference", change)
        except ValueError as error:
            if "multiple disconnected shells" not in str(error):
                raise
        else:
            raise ValueError(f"failed to detect interference with {change}")
    for large in (False, True):
        for part in ("ring_shoe", "low_support", "light_base", "light_sole", "pen_grip", "donor_base",
                     "service_guide", "service_base", "spacer", "remote_base", "remote_paddle",
                     "socket_primary", "socket_aux", "socket_lid", "press_carrier", "press_shoe"):
            export(probe, part, dict(finger=26 if large else 14, grip=32 if large else 16,
                                     ring_angle=40 if large else 20, donor_width=40 if large else 65,
                                     probe_bore=1.10 if large else .85, guide_h=10 if large else 4,
                                     chip=1.6 if large else 1, gap=4 if large else .8,
                                     arm_bore=3.25 if large else 3, fit=.45 if large else .15))
    return cases


def render(output, params, images=False):
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output) as tmp:
        folder = Path(tmp)
        table = []
        printed = {}
        for name in (*PARTS, "tact_plate"):
            options = dict(params)
            if name == "tact_plate":
                options["tact"] = True
            part = name if name != "tact_plate" else "ring_plate"
            count, volume, lo, hi, centre = export(folder / (name+".stl"), part, options)
            printed[name] = (volume, *centre)
            table.append([name, count, round(volume, 2), *(round(b-a, 3) for a, b in zip(lo, hi))])
        dimensions = {}
        fits = check_fits(folder, params, dimensions)
        stability = list(balance(printed, dimensions))
        if any(row["edge_margin_mm"] <= 0 for row in stability if row["condition"] != "short sole control only"):
            raise ValueError("printed centre of mass outside comparison support")
        with (folder / "balance.csv").open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=list(stability[0]), lineterminator="\n")
            writer.writeheader()
            writer.writerows(stability)
        screen = list(field_screen(dimensions))
        with (folder / "field-screen.csv").open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=list(screen[0]), lineterminator="\n")
            writer.writeheader()
            writer.writerows(screen)
        if images:
            for name, (camera, options) in VIEWS.items():
                export(folder / (name+".png"), "ring" if name == "donor" else name,
                       {**params, **options}, camera)
        volume = sum(COMPARISON[row[0]] * row[2] for row in table)
        rolling_volume = sum(ROLLING[row[0]] * row[2] for row in table)
        with (folder / "solids.csv").open("w", newline="") as stream:
            writer = csv.writer(stream, lineterminator="\n")
            writer.writerow(["solid", "triangles", "volume_mm3", "X_mm", "Y_mm", "Z_mm",
                             "comparison_copies", "rolling_experiment_copies"])
            writer.writerows([*row, COMPARISON[row[0]], ROLLING[row[0]]] for row in table)
        with (folder / "switch-check.csv").open("w", newline="") as stream:
            writer = csv.writer(stream, lineterminator="\n")
            writer.writerow(["site", "arm_mm", "ideal_force_ratio", "nominal_stroke_mm",
                             "nominal_dome_tip_mm", "model_projection_mm", "actual_pcb_mm",
                             "actual_dome_stack_mm", "actual_projection_mm", "actual_stop_gap_mm",
                             "vent_clear", "actual_tip_mm", "max_offset_mm", "stroke_limit_source",
                             "switch_and_retainer", "orientation", "actual_stroke_mm", "trip_N", "release_N",
                             "force_at_rest_N", "returns_freely", "stops_verified", "single_click", "notes"])
            for site, marks in (("local A", 0), ("paddle 1", 1), ("paddle 2", 2), ("paddle 3", 3), ("local F", 0)):
                key = "remote_dome_projection" if marks else "press_striker" if site == "local F" else "dome_striker"
                writer.writerow([site, marks*dimensions["remote_arm"], round(1/max(marks, 1), 3),
                                 round(dimensions["travel"]*max(marks, 1), 3), dimensions["dome_tip"],
                                 dimensions[key], *([""]*18)])
        (folder / "fits.json").write_text(json.dumps({
            "license": "CERN-OHL-S-2.0", "status": "unbuilt engineering review",
            "overrides": params, "dimensions_mm_unless_deg": dimensions,
            "comparison_pieces": sum(COMPARISON.values()), "comparison_solid_cm3": round(volume/1000, 3),
            "rolling_pieces": sum(ROLLING.values()), "rolling_solid_cm3": round(rolling_volume/1000, 3),
            "openSCAD": subprocess.check_output(
                ["openscad", "--version"], stderr=subprocess.STDOUT, timeout=10, text=True).strip(),
            "collision_cases": fits, "offset_control_detected_mm": 1, "lens_shift_detected_mm": .8, "raised_stop_detected_mm": .4,
            "undersize_lip_detected_mm": 1, "glide_overhang_detected_at_displacement_mm": 3,
            "socket_shift_detected_mm": 1, "low_contact_shift_detected_mm": 1,
            "contact_cable_lift_detected_mm": 1, "overlarge_bend_detected_radius_mm": 5.5,
            "vent_depth_loss_detected_mm": 1.05, "low_vent_shift_detected_mm": 2,
            "scope": "Idealized rigid envelopes with 0.02 mm separation at intended contacts. "
                     "Includes wire exit envelopes. Excludes flex, fasteners, retention and human fit.",
        }, indent=2) + "\n")
        for path in folder.iterdir():
            if path.name != "interference.stl":
                path.replace(output / path.name)
    print(f"{len(table)} closed parts, {len(fits)} fit cases, eleven collision controls detected. {output}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "build-kicad/P1/fixture")
    parser.add_argument("--images", action="store_true", help="also render nominal assembly views")
    for arg in ("finger", "ring-angle", "grip", "grip-length", "pen-angle", "fit",
                "donor-width", "donor-back", "donor-height", "donor-front", "drop",
                "feet", "focus", "travel", "contact-pcb", "dome-stack", "tact-height", "tact-stroke", "gap", "chip",
                "probe-bore", "guide-h", "arm-bore", "ball-diameter", "roller-diameter", "roller-bore"):
        parser.add_argument("--"+arg, type=float)
    args = vars(parser.parse_args())
    output, images = args.pop("output"), args.pop("images")
    render(output, {k: v for k, v in args.items() if v is not None}, images)


if __name__ == "__main__":
    main()
