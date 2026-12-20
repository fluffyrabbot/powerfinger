#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check an isolated P1T1 service capture. Never infer HID or user performance."""
from __future__ import annotations

import argparse
from collections import Counter
import json
import math
from pathlib import Path
import re
import sys

if __package__:
    from .check_p1 import require
else:
    from check_p1 import require

HEADS = ("light", "x", "xy")
TESTS = ("inspect", "idle", "x+", "x-", "y+", "y-", "primary", "secondary", "stroke")
MAX_BYTES = 64 * 1024 * 1024
MAX_LINE = 1024
TAG = b"P1T1,"
ONE_TURN = 360 * 16
MIN_RECORDS = 50
ANGLE_SCREEN_DEG = 2.0  # provisional coherence screen, not mechanical accuracy


def records(stream):
    """Only allow boot noise before frame zero. Reject partial or interleaved records."""
    seen = 0
    started = False
    while True:
        line = stream.readline(MAX_LINE+1)
        if not line:
            return
        seen += len(line)
        require(len(line) <= MAX_LINE and seen <= MAX_BYTES, "capture or log line too large")
        if not started and TAG not in line:
            continue
        started = True
        prefix, marker, values = line.partition(TAG)
        require(marker and len(prefix) <= 96 and line.endswith(b"\n") and
                re.fullmatch(rb"(?:-?[0-9]{1,10},){19}-?[0-9]{1,10}\r?\n", values),
                "corrupt, incomplete or non-sample line after capture began")
        yield tuple(map(int, values.split(b",")))


def rolling_stroke(net, travel, counts, move, sleeves, directions):
    """Straight line only. Compare net displacement, lateral error and reversal loss."""
    require(move and sleeves and directions and len(move) == len(sleeves) == len(directions) == 2,
            "supply X/Y movement, measured sleeve diameters and calibrated shaft directions")
    require(all(math.isfinite(v) and abs(v) <= 10000 for v in move) and math.hypot(*move) >= 1
            and all(5.6 <= v <= 6.4 for v in sleeves) and all(v in (-1, 1) for v in directions),
            "invalid stroke, diameter or sign")
    unit = [math.pi*d/counts for d in sleeves]
    vector = [n*u*s for n, u, s in zip(net, unit, directions)]
    error = [m-d for m, d in zip(vector, move)]
    length = math.hypot(*move)
    return dict(commanded_mm=list(move), sleeves_mm=list(sleeves), directions=list(directions),
                expected_counts=[round(m/u*s, 3) for m, u, s in zip(move, unit, directions)],
                estimated_mm=[round(m, 4) for m in vector],
                along_error_mm=round(sum(m*e for m, e in zip(move, error))/length, 4),
                lateral_error_mm=round((move[0]*error[1]-move[1]*error[0])/length, 4),
                opposed_travel_mm=[round((t-abs(n))*u/2, 4) for t, n, u in zip(travel, net, unit)],
                endpoint_error_mm=math.hypot(*error))


def describe(stream, head, test="inspect", counts=240, *, move=None, sleeves=None,
             directions=None, tolerance=None):
    require(head in HEADS and test in TESTS and 24 <= counts <= 1440, "unknown head, test or scale")
    if test == "stroke":
        require(head == "xy" and tolerance is not None and math.isfinite(tolerance) and tolerance > 0,
                "a stroke needs both shafts and a positive finite endpoint tolerance in mm")
    else:
        require(all(v is None for v in (move, sleeves, directions, tolerance)),
                "distance arguments require --test stroke")
    n = HEADS.index(head)
    require(not (n == 1 and test in ("y+", "y-")), "Y head missing from X-only jig")
    require(not (n == 0 and test == "secondary"), "light profile has one switch")
    issues = Counter()
    previous = [None, None]
    angles = [None, None]
    remainder = [0, 0]
    span = [[math.inf, -math.inf] for _ in range(n)]
    reference = [None, None]
    angular_error = [[0., 0.] for _ in range(n)]
    motion, travel = [0, 0], [0, 0]
    down, up = [0, 0], [0, 0]
    mv_min = quality_min = math.inf
    mv_max = quality_max = max_gap = samples = last_buttons = started = last = 0
    for data in records(stream):
        kind, frame, now, mv, buttons, settling, rc, dx, dy, quality, *raw = data
        require(kind == n and frame == samples, f"head change, reset or lost UART row at {samples}")
        require(0 <= now <= 0xffffffff and 0 <= rc <= 8 and 0 <= quality <= 255 and
                0 <= buttons <= (3 if n else 1) and 0 <= settling <= (3 if n else 1) and
                all(-32768 <= v <= 32767 for v in (dx, dy)), f"bad reading at {frame}")
        if samples:
            gap = now - last
            require(gap > 0, f"non-monotonic timestamp at {frame}")
            max_gap = max(gap, max_gap)
            if n and gap > 12:
                issues["roller rebase interval"] += 1
                previous = [None, None]
                angles = [None, None]
        else:
            started = now
            if buttons:
                issues["button down at start"] += 1
        last = now
        samples += 1
        if mv < 3700 or mv > 4300 or mv % 2:
            issues["supply outside monitor range"] += 1
        mv_min, mv_max = min(mv, mv_min), max(mv, mv_max)
        for i, value in enumerate((dx, dy)):
            if (last_buttons ^ buttons) & (1 << i):
                (down if buttons & (1 << i) else up)[i] += 1
            motion[i] += value
            travel[i] += abs(value)
        last_buttons = buttons
        if rc:
            issues[f"sensor HAL status {rc}"] += 1
            previous = [None, None]
            angles = [None, None]
            continue
        quality_min, quality_max = min(quality_min, quality), max(quality_max, quality)
        if n < 2:
            require(not any(raw[5:]), f"unexpected second channel at {frame}")
        if not n:
            x, y, angle, status, error = raw[:5]
            require(not angle and not error and 0 <= status <= 255 and
                    all(-128 <= v <= 127 for v in (x, y)), f"bad optical frame {frame}")
            if (dx, dy) != (-y, -x):
                issues["default optical mapping"] += 1
            if status & 0x18 or (not status & 0x80 and (x or y)):
                issues["suspect optical motion byte"] += 1
            continue
        if quality != 255 or (n == 1 and dy):
            issues["invalid roller output"] += 1
        for i in range(n):
            x, y, angle, status, error = raw[i*5:i*5+5]
            require(0 <= status <= 255 and 0 <= error <= 255 and 0 <= angle <= ONE_TURN and
                    all(-32768 <= v <= 32767 for v in (x, y)), f"invalid angle or field at {frame}")
            if (status & 0x13) != 1 or error & 0xf:
                issues["diagnostic, reset or conversion failure"] += 1
            if previous[i] is not None and status >> 5 != (previous[i]+1) % 8:
                issues["conversion counter discontinuity"] += 1
            previous[i] = status >> 5
            # Compare changes in the raw field vector with the reported angle.
            # Preserve both choices of handedness across the entire sweep.
            field = math.degrees(math.atan2(y, x))
            if angles[i] is None:
                reference[i] = angle/16, field
            start, origin = reference[i]
            for j, sign in enumerate((1, -1)):
                residual = (angle/16 - start) - sign*(field-origin)
                angular_error[i][j] = max(angular_error[i][j], abs(math.remainder(residual, 360)))
            # Reconstruct the default signed count stream from angles, including
            # rollover and fractional movement. C division truncates toward zero.
            if angles[i] is None:
                remainder[i] = 0
                expected = 0
            else:
                delta = (angle - angles[i] + ONE_TURN//2) % ONE_TURN - ONE_TURN//2
                if abs(delta) > ONE_TURN//3:
                    issues["impossible roller step"] += 1
                total = delta*counts + remainder[i]
                expected = math.trunc(total/ONE_TURN)
                remainder[i] = total - expected*ONE_TURN
            if (dx, dy)[i] != expected:
                issues["angle and reported counts disagree"] += 1
            angles[i] = angle
            radius = math.hypot(x, y)
            span[i][0] = min(span[i][0], radius)
            span[i][1] = max(span[i][1], radius)
            if not 4096 <= radius <= 30000:
                issues["field outside provisional band"] += 1
    require(samples >= MIN_RECORDS, f"need at least {MIN_RECORDS} records from frame 0")
    if last_buttons or settling:
        issues["unreleased or unsettled switch at stop"] += 1
    for i in range(n):
        if min(angular_error[i]) > ANGLE_SCREEN_DEG:
            issues["field vector and angle disagree"] += 1
    if test == "idle" and (any(travel) or any(down)):
        issues["unexpected motion or press at rest"] += 1
    if test in ("primary", "secondary"):
        target = [1, 0] if test == "primary" else [0, 1]
        if down != target or up != target:
            issues["expected exactly one press and release"] += 1
    if test in ("x+", "x-", "y+", "y-"):
        i = int(test[0] == "y")
        signed = motion[i] * (1 if test[-1] == "+" else -1)
        if n and (abs(signed-counts) > 1 or travel[i] > counts+1 or travel[1-i] > 1):
            issues["expected one signed turn with other roller stationary"] += 1
        if not n and signed <= abs(motion[1-i]):
            issues["optical direction not dominant"] += 1
    stroke = None
    if test == "stroke":
        stroke = rolling_stroke(motion, travel, counts, move, sleeves, directions)
        stroke["tolerance_mm"] = tolerance
        if stroke["endpoint_error_mm"] > tolerance or any(down):
            issues["stroke endpoint exceeds tolerance or switch pressed"] += 1
    return dict(head=head, test=test, samples=samples, duration_ms=last-started, max_gap_ms=max_gap,
                reported_vin_mv=[mv_min, mv_max], presses=down, releases=up, net_counts=motion,
                absolute_counts=travel, optical_quality=[quality_min, quality_max]
                if n == 0 and math.isfinite(quality_min) else None,
                radial_raw=[[round(lo, 1), round(hi, 1)] if math.isfinite(lo) else None for lo, hi in span],
                angle_field_residual_deg=[round(min(err), 3) if math.isfinite(span[i][0]) else None
                                          for i, err in enumerate(angular_error)],
                counts_per_turn=counts if n else None, stroke=stroke,
                issues=dict(issues), scope="service samples only, no HID or fabrication qualification")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--head", required=True, choices=HEADS)
    parser.add_argument("--test", choices=TESTS, default="inspect")
    parser.add_argument("--counts", type=int, default=240, help="roller counts per turn before user gain")
    parser.add_argument("--move-mm", type=float, nargs=2, metavar=("DX", "DY"))
    parser.add_argument("--sleeves-mm", type=float, nargs=2, metavar=("X", "Y"))
    parser.add_argument("--directions", type=int, nargs=2, choices=(-1, 1), metavar=("X", "Y"),
                        help="sign of raw counts for positive physical travel on each axis")
    parser.add_argument("--tolerance-mm", type=float, help="predeclared straight stroke endpoint limit")
    args = parser.parse_args()
    try:
        with args.log.open("rb") as stream:
            result = describe(stream, args.head, args.test, args.counts, move=args.move_mm,
                              sleeves=args.sleeves_mm, directions=args.directions, tolerance=args.tolerance_mm)
        print(json.dumps(result, indent=2, allow_nan=False))
        return int(bool(result["issues"]))
    except (OSError, ValueError) as error:
        print(f"Incomplete evidence. {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
