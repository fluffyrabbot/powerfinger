#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check a measured LIGHT assembly against P1's provisional drawing. Never authorizes fabrication."""
from __future__ import annotations

import argparse
import csv
import math
from pathlib import Path
import re
import sys

if __package__:
    from .check_p1 import CLIP_RADIUS, CLIP_X, CLIP_Y, DRAWINGS, LIGHT_BORE, REGISTRATION, TAILS, WINDOW, require
else:
    from check_p1 import CLIP_RADIUS, CLIP_X, CLIP_Y, DRAWINGS, LIGHT_BORE, REGISTRATION, TAILS, WINDOW, require


XY = ("feature", "envelope", "board_x_mm", "board_y_mm", "opening_mm", "x_mm", "y_mm",
      "width_mm", "height_mm", "inset_mm", "source")
Z = ("dimension", "min_mm", "max_mm", "source")
HEIGHTS = ("finished PCB", "kit PCB range", "PCB underside to glide seat",
           "compressed glide and shims", "lens datum below PCB", "kit focus range")
# Coordinates here are from the top left of the finished board, +Y down.
OUTLINE = tuple((x, -y) for x, y in WINDOW)
CLEARANCE = .000001  # mm, numeric guard at an exact contact, not a fit allowance


def features():
    ref, cx, cy = REGISTRATION["light"]
    require(ref == "U1", "unknown optical origin")
    for pin, x, y, _, _ in DRAWINGS["light"]["U1"]:
        yield "U1."+pin, "rectangle", cx+x, cy+y, LIGHT_BORE
    x, y, dx, dy, n = TAILS["light"]["J2"]
    for i in range(n):
        yield f"J2.{i+1}", "rectangle", x+i*dx, y+i*dy, LIGHT_BORE
    for i, y in enumerate(CLIP_Y):
        yield f"post {i+1}", "circle", CLIP_X, -y, 2*CLIP_RADIUS
    yield "window", "rectangle", sum(x for x, _ in OUTLINE)/8, sum(y for _, y in OUTLINE)/8, None


def blanks():
    def fixed(name, kind, x, y, diameter):
        return name, kind, f"{x:.3f}", f"{y:.3f}", f"{diameter:.3f}" if diameter else "octagon"
    yield "LIGHT-xy.csv", XY, [fixed(*f) for f in features()]
    yield "LIGHT-z.csv", Z, [(k,) for k in HEIGHTS]


def template(folder):
    for name, fields, fixed in blanks():
        with (folder/name).open("x", newline="", encoding="utf-8") as stream:
            writer = csv.writer(stream, lineterminator="\n")
            writer.writerow(fields)
            for row in fixed:
                writer.writerow([*row, *([""]*(len(fields)-len(row)))])


def measurements(folder):
    result = {}
    for name, fields, fixed in blanks():
        remaining = {r[0]: r for r in fixed}
        with (folder/name).open(newline="", encoding="utf-8-sig") as stream:
            reader = csv.reader(stream, strict=True)
            require(tuple(next(reader, ())) == fields, f"check {name} header")
            for row in reader:
                require(len(row) == len(fields), f"{name} row {reader.line_num}: wrong field count")
                key = row[0]
                ref = remaining.pop(key, None)
                require(ref and tuple(row[:len(ref)]) == ref, f"{name}: unexpected, repeated or changed {key}")
                require(row[-1].strip(), f"{key} missing source reference")
                values = row[len(ref):-1]
                require(all(re.fullmatch(r"\d{1,2}(?:\.\d{1,6})?", s) for s in values),
                        f"{key} needs finite nonnegative measurements in mm")
                result[key] = tuple(map(float, values))
        require(not remaining, f"{name} missing {list(remaining)}")
    return result


def window_gap(x, y, w, h):
    """Signed shortest inward half-plane margin of an axis-aligned box in the convex octagon."""
    distances = []
    for (a, b), (u, v) in zip(OUTLINE, OUTLINE[1:]+OUTLINE[:1]):
        dx, dy = u-a, v-b
        depth = dy*(x-a)-dx*(y-b)
        projection = (abs(dy)*w + abs(dx)*h)/2
        distances.append((depth-projection)/math.hypot(dx, dy))
    return min(distances)


def margins(samples):
    """Use envelopes over the *whole* insertion path, independent worst-case intervals."""
    for name, kind, u, v, dia in features():
        x, y, width, height, inset = samples[name]
        require(min(width, height, inset) > 0, f"{name} needs positive extents and fabrication inset")
        if dia is None:
            gap = window_gap(x, y, width, height)
        elif kind == "circle":
            require(width == height, f"{name} needs equal diameters")
            gap = dia/2 - math.hypot(x-u, y-v) - width/2
        else:
            gap = dia/2 - math.hypot(abs(x-u)+width/2, abs(y-v)+height/2)
        yield name, gap-inset

    for name in HEIGHTS:
        low, high = samples[name]
        require(0 < low < high, f"{name} needs an ordered positive tolerance interval")
    board, allowed, seat, pads, lens, focus = (samples[k] for k in HEIGHTS)
    require(board[0] <= 1 <= board[1], "finished PCB range does not include P1's 1 mm nominal")
    yield "PCB above kit minimum", board[0]-allowed[0]
    yield "PCB below kit maximum", allowed[1]-board[1]
    near = seat[0]+pads[0]-lens[1]
    far = seat[1]+pads[1]-lens[0]
    yield "working distance above lower bound", near-max(2.4, focus[0])
    yield "working distance below upper bound", min(3.2, focus[1])-far


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--template", type=Path, help="create a new directory with two blank CSVs")
    mode.add_argument("--check", type=Path, help="check both filled CSVs in this directory")
    args = parser.parse_args(argv)
    try:
        if args.template:
            args.template.mkdir()
            template(args.template)
            print("Blank LIGHT evidence sheets. HOLD.")
        else:
            result = list(margins(measurements(args.check)))
            for label, mm in result:
                print(f"{label}: {mm:+.6f} mm" + (" (conflict)" if mm <= CLEARANCE else ""))
            require(all(v > CLEARANCE for _, v in result), "insufficient insertion, thickness or focus clearance")
            print("Positive geometric margins under entered bounds. HOLD for drawing, process and physical review.")
        return 0
    except (ValueError, OSError, csv.Error) as exc:
        print(f"HOLD. {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
