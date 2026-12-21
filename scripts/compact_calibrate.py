#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Turn isolated C2 bench captures into a candidate mapping. No radio or HID access."""
from __future__ import annotations

import argparse
import csv
import json
import math
from pathlib import Path
import statistics
import struct
import sys

if __package__:
    from .check_compact import FORMS, require
else:
    from check_compact import FORMS, require

SURFACES = ("wood", "glass", "fabric", "paper", "glossy-magazine", "matte-plastic")
DIRECTIONS = {"right": (1, 0), "left": (-1, 0), "down": (0, 1), "up": (0, -1), "still": (0, 0)}
RUNS = ("A", "B", "check")
FIELDS = ("form", "surface", "run", "direction", "travel_mm", "before_hex", "after_hex")
PHASES = ("locked", "release", "ready", "warming", "tracking", "fault")
MODES = ("locked", "capture", "pointer")
BITS = ("seated", "primary", "pressed", "capture", "notify", "primary_seen")
Q = 256
MAX_ERROR = .10  # repeatability screen for a guided stroke, not an accessibility threshold


def worksheet(form, surface):
    for run in RUNS:
        for direction in DIRECTIONS:
            yield dict(form=form, surface=surface, run=run, direction=direction,
                       travel_mm="0" if direction == "still" else "", before_hex="", after_hex="")


def templates(path):
    path.mkdir(parents=True, exist_ok=False)
    for form in FORMS:
        for surface in SURFACES:
            with (path/f"{form}-{surface}.csv").open("x", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, FIELDS, lineterminator="\n")
                writer.writeheader()
                writer.writerows(worksheet(form, surface))
    print("Blank sheets only. No surface has been verified. Keep each device and setup separate.")


def snapshot(text):
    require(isinstance(text, str) and len(text) <= 80, "expected one hex diagnostic read")
    payload = bytes.fromhex(text)
    require(len(payload) == 20, "expected 20 status bytes")
    version, mode, phase, flags, stroke, x, y, frames, faults, clipped = struct.unpack(
        "<BBBBIiiHBB", payload)
    require(version == 1 and mode < len(MODES) and phase < len(PHASES)
            and flags < 1 << len(BITS), "unknown status format")
    require(all(-2048*frames <= n <= 2047*frames for n in (x, y)), "impossible 12-bit sum")
    return dict(mode=MODES[mode], phase=PHASES[phase], stroke=stroke, x=x, y=y, frames=frames,
                faults=faults, clipped=clipped, **{k: bool(flags & (1 << i)) for i, k in enumerate(BITS)})


def sample(row):
    start, end = (snapshot(row[k]) for k in ("before_hex", "after_hex"))
    for s in (start, end):
        require(s["mode"] == "capture" and s["phase"] == "tracking" and s["seated"]
                and s["capture"] and not any(s[k] for k in
                    ("primary", "pressed", "notify", "primary_seen", "faults", "clipped")),
                "need clean, seated tracking in the capture image, primary untouched")
    require(end["stroke"] == start["stroke"] and start["stroke"] != 0, "interrupted stroke")
    frames = end["frames"]-start["frames"]
    v = tuple(end[a]-start[a] for a in ("x", "y"))
    require(frames >= 0 and all(-2048*frames <= n <= 2047*frames for n in v),
            "impossible frame history")
    travel = float(row["travel_mm"])
    if row["direction"] == "still":
        require(travel == 0, "stationary trial must specify zero travel")
    else:
        require(math.isfinite(travel) and .1 <= travel <= 1000 and frames and math.hypot(*v) >= 16,
                "need a measurable stroke and its actual distance in millimetres")
    return start["stroke"], travel, v


def check_matrix(m):
    a, b, c, d = m
    u, v = a*a+b*b, c*c+d*d
    require(all((Q//16)**2 <= n <= (16*Q)**2 for n in (u, v)), "scale outside firmware limits")
    require(4*(a*c+b*d)**2 <= u*v, "axes too nearly parallel")


def fit(rows, cpi_x, cpi_y, quiet_ms, slack_x, slack_y):
    require(all(type(i) is int and 0 < i <= 64000 for i in (cpi_x, cpi_y)),
            "specify desired positive output counts per inch along both axes")
    require(type(quiet_ms) is int and 0 <= quiet_ms <= 150 and all(
        type(n) is int and 0 <= n <= 32 for n in (slack_x, slack_y)), "invalid guard or slack")
    measured, strokes, conditions = {}, set(), set()
    for row in rows:
        require(tuple(row) == FIELDS and None not in row.values() and row["form"] in FORMS
                and row["surface"] in SURFACES, "unexpected worksheet")
        conditions.add((row["form"], row["surface"]))
        key = row["run"], row["direction"]
        require(key[0] in RUNS and key[1] in DIRECTIONS and key not in measured,
                f"unexpected or duplicate {key}")
        stroke, distance, v = sample(row)
        require(stroke not in strokes, "use one uninterrupted closure per measurement")
        strokes.add(stroke)
        if key[1] == "still":
            require(abs(v[0]) <= slack_x and abs(v[1]) <= slack_y,
                    f"resting displacement {v} outside chosen slack")
        measured[key] = distance, v
    require(len(conditions) == 1 and len(measured) == len(RUNS)*len(DIRECTIONS),
            "use one complete sheet, setup and session")
    form, surface = conditions.pop()

    def response(axis):
        values = []
        for (run, direction), (distance, v) in measured.items():
            sign = DIRECTIONS[direction][axis]
            if sign and run != "check":
                values.append([sign*k/distance for k in v])
        return [statistics.median(col) for col in zip(*values)]

    # Two measured response columns map physical mm to chip counts. Invert them
    # before applying the chosen output gain. This supports a fixed oblique grip.
    (a, c), (b, d) = response(0), response(1)
    det = a*d-b*c
    require(math.isfinite(det) and abs(det) > 1e-9, "motion does not span two dimensions")
    gx, gy = cpi_x/25.4, cpi_y/25.4
    matrix = [round(k*Q/det) for k in (d*gx, -b*gx, -c*gy, a*gy)]
    check_matrix(matrix)
    errors = {}
    for (run, direction), (distance, vector) in measured.items():
        if direction == "still":
            continue
        # Simulate one monotone stroke including the initial take-up. Endpoints
        # cannot demonstrate speed, mid-stroke jitter, reversals or dropouts.
        x, y = (math.copysign(max(abs(v)-s, 0), v) for v, s in zip(vector, (slack_x, slack_y)))
        mx = math.trunc((matrix[0]*x+matrix[1]*y)/Q) / gx
        my = math.trunc((matrix[2]*x+matrix[3]*y)/Q) / gy
        dx, dy = DIRECTIONS[direction]
        error = math.hypot(mx/distance-dx, my/distance-dy)
        require(error <= MAX_ERROR, f"{run} {direction} endpoint error {error:.1%}")
        errors[f"{run} {direction}"] = round(error, 6)
    profile = struct.pack("<BBBBhhhh", 1, quiet_ms, slack_x, slack_y, *matrix)
    return dict(form=form, surface=surface, candidate_hex=profile.hex(),
                output_counts_per_inch=[cpi_x, cpi_y], matrix_q8_8=matrix,
                endpoint_error_fraction=errors, status="HOLD. Guided endpoints only. No radio I/O.")


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    task = ap.add_mutually_exclusive_group(required=True)
    task.add_argument("--templates", type=Path, help="write 18 blank worksheets to a new directory")
    task.add_argument("--decode", help="read one hex snapshot")
    task.add_argument("--fit", type=Path, help="screen one completed worksheet")
    ap.add_argument("--cpi", nargs=2, type=int, metavar=("X", "Y"))
    ap.add_argument("--quiet-ms", type=int)
    ap.add_argument("--slack", nargs=2, type=int, metavar=("X", "Y"))
    args = ap.parse_args()
    try:
        options = (args.cpi, args.quiet_ms, args.slack)
        if not args.fit:
            require(all(v is None for v in options), "tuning options require --fit")
            if args.templates:
                templates(args.templates)
                return 0
            result = snapshot(args.decode)
        else:
            require(all(v is not None for v in options), "specify --cpi X Y --quiet-ms N --slack X Y")
            require(args.fit.stat().st_size <= 32768, "worksheet too large")
            with args.fit.open(encoding="utf-8-sig", newline="") as f:
                rows = csv.DictReader(f, strict=True)
                require(tuple(rows.fieldnames or ()) == FIELDS, "different column headers")
                result = fit(rows, *args.cpi, args.quiet_ms, *args.slack)
        print(json.dumps(result, indent=2, allow_nan=False))
        return 0
    except (OSError, csv.Error, ValueError) as e:
        print(f"HOLD. {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
