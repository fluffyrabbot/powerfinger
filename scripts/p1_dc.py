#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Optional low-frequency sensitivity screen of the controller's plotted metal.

All coordinates are in Gerber mm. Four-neighbour square-cell model. Excludes
component, cable, solder and contact resistance, head load and all dynamics.
Run via p1_review.py --dc. See hardware/shared/P1/ELECTRICAL.md for limits.
"""
from __future__ import annotations

import json
import math

import numpy as np
import scipy
from scipy.sparse import coo_matrix, csgraph
from scipy.sparse.linalg import splu
import shapely as geo

if __package__:
    from .check_p1 import SIZES, require
else:
    from check_p1 import SIZES, require

RHO = 1.7241e-8  # ohm metre, standard annealed copper at 20 °C
SHEET = RHO / 35e-6  # ohms per square, assumed finished thickness
LOAD = .5  # A. Sensitivity point only.
STRESS = 2 * (1 + .00393 * (60 - 20))  # half all thicknesses, hot
RADIUS = .15  # mm, disk at each contacted pad centre


def barrel_r(d_mm, thickness_mm=1, wall_um=20):
    """Thin-walled cylindrical shell with a nominal 20 µm wall by default."""
    return RHO * thickness_mm * .001 / (math.pi * d_mm * .001 * wall_um * 1e-6)


def mesh(layers, holes, net, step, size, thickness_mm=1, wall_um=20):
    """Create sparse node numbers for all occupied cells. Short each via rim."""
    x = np.arange(step/2, size[0], step)
    y = -np.arange(step/2, size[1], step)
    grid = np.full((2, len(y), len(x)), -1, dtype=np.int32)
    for level, side in enumerate(layers):
        metal = geo.union_all([p for label, p in side if label == net])
        geo.prepare(metal)
        grid[level][geo.contains_xy(metal, x[None, :], y[:, None])] = 0
    occupied = grid >= 0
    nodes = np.arange(occupied.sum(), dtype=np.int32)
    grid[occupied] = nodes
    edges, touched = [], set()
    for label, cx, cy, d in holes:
        if label != net:
            continue
        rim = np.hypot(x[None, :]-cx, y[:, None]-cy) <= d/2 + step
        ends = []
        for level in grid:
            ids = level[rim & (level >= 0)]
            require(len(ids) and touched.isdisjoint(ids), f"{net} ambiguous rim. Refine the grid")
            touched.update(ids)
            nodes[ids] = ids[0]
            ends.append(ids[0])
        edges.append((*ends, 1/barrel_r(d, thickness_mm, wall_um)))
    _, inverse = np.unique(nodes, return_inverse=True)
    grid[occupied] = inverse
    links = [(inverse[a], inverse[b], g) for a, b, g in edges]
    return grid, links, x, y


def laplace(grid, links, sheet=SHEET):
    """Conductance matrix in siemens. Ignore empty space and shorted edges."""
    pairs = []
    for a, b in ((grid[:, 1:], grid[:, :-1]), (grid[:, :, 1:], grid[:, :, :-1])):
        keep = (a >= 0) & (b >= 0) & (a != b)
        pairs.append((a[keep], b[keep], np.full(keep.sum(), 1/sheet)))
    if links:
        pairs.append(tuple(map(np.array, zip(*links))))
    row, col, g = (np.concatenate(blocks) for blocks in zip(*pairs))
    count = int(grid.max()) + 1
    adjacency = coo_matrix((g, (row, col)), shape=(count, count)).tocsr()
    return csgraph.laplacian(adjacency+adjacency.T).tocsc()


def terminal(front, x, y, centres):
    """Equal current per physical pad, uniform over a central disk."""
    require(centres, "absent terminal")
    cells = []
    for cx, cy in centres:
        inside = np.hypot(x[None, :]-cx, y[:, None]-cy) <= RADIUS
        ids = front[inside]
        require(len(ids) and ids.min() >= 0, f"missing copper under terminal {(cx, cy)}")
        cells.append(ids)
    return cells


def solve(matrix, anchor, legs):
    """One unit current test per column. Return ohms from weighted node voltages."""
    n, group = csgraph.connected_components(matrix, directed=False)
    keep = group == group[anchor]
    require(all(keep[ids].all() for leg in legs for pads in leg for ids in pads),
            "open mesh between current terminals")
    rhs = np.zeros((matrix.shape[0], len(legs)))
    for i, (sources, sinks) in enumerate(legs):
        for sign, pads in ((1, sources), (-1, sinks)):
            for ids in pads:
                np.add.at(rhs[:, i], ids, sign/(len(pads)*len(ids)))
    require(np.max(np.abs(rhs.sum(axis=0))) < 1e-10, "unbalanced terminal current")
    keep[anchor] = False
    voltage = np.zeros_like(rhs)
    voltage[keep] = splu(matrix[keep][:, keep].tocsc(), permc_spec="MMD_AT_PLUS_A").solve(rhs[keep])
    residual = float(np.max(np.abs(matrix @ voltage - rhs)))
    ohms = (voltage*rhs).sum(axis=0)
    require(residual < 1e-7 and np.isfinite(ohms).all() and (ohms > 0).all(), "bad DC solution")
    return ohms.tolist(), dict(nodes=int(keep.sum()+1), ignored_nodes=int((~keep).sum()-1),
                              isolated_fragments=n-1, max_error_A=residual)


def run(layers, points, holes, step):
    drops, stats = {}, {}
    for net, paths in {
            "PACK": [("J1.1", "Q1.3")],
            "VIN": [("Q1.2", "U2.1")],
            "V3": [("U2.5", "U1.3")],
            "GND": [("U1.49", "J1.2"), ("U1.2", "J1.2")],
    }.items():
        grid, links, x, y = mesh(layers, holes, net, step, SIZES["core"])

        def contact(name):
            centres = [(cx, cy) for label, key, cx, cy in points if label == net and ".".join(key) == name]
            require(len(centres) == (9 if name == "U1.49" else 1), f"unexpected {name} population")
            return terminal(grid[0], x, y, centres)

        legs = [(contact(a), contact(b)) for a, b in paths]
        result, stats[net] = solve(laplace(grid, links), legs[0][1][0][0], legs)
        for (a, b), ohms in zip(paths, result):
            drops[f"{net} {a} to {b}"] = 1000 * LOAD * ohms
    sums = {k.split()[1]: sum(v for key, v in drops.items() if key == k or not key.startswith("GND"))
            for k in drops if k.startswith("GND")}
    return dict(grid_mm=step, ideal_mV=drops, loop_mV=sums,
                thin_hot_loop_mV={k: v*STRESS for k, v in sums.items()}, diagnostics=stats)


def export(root, layers, points, holes):
    data = dict(method="Orthogonal resistor mesh of CORE Gerber metal. Central 0.30 mm contact disks. "
                "GND via U1.49 (nine equal currents) or U1.2 alone. Copper only. No thermal rating.",
                numpy=np.__version__, scipy=scipy.__version__, reference_celsius=20,
                thickness_um=35, via_wall_um=20, length_mm=1, resistivity_ohm_m=RHO,
                current_A=LOAD, thin_hot_factor=STRESS, cases=[])
    for h in (.0625, .04):
        case = run(layers, points, holes, h)
        data["cases"].append(case)
        print("CORE", h, "mm. Loop losses (mV)", case["loop_mV"], flush=True)
    (root / "drops.json").write_text(json.dumps(data, indent=2, allow_nan=False)+"\n", encoding="utf-8")
