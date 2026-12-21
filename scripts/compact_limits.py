#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""C2 tolerance and transient screens. All values are conditional, never release tests."""
from __future__ import annotations

import argparse
import csv
import json
import math
from pathlib import Path

if __package__:
    from .check_compact import ASSEMBLY, population, require
else:
    from check_compact import ASSEMBLY, population, require

# Explicit modelling assumptions. The detector endpoints apply at 25 C.
TRIP = 3.30
VLD_MIN = 2.70
R_HEAD = 47
R_BUS = 4700
R_IRQ = 100000
R_DRY = 2200
R_BIAS = 22000
TOL = .01
# Resistance allocations in ohms, including the longer pen loom. Check measured
# hot resistances and regulator response independently. These are not ratings.
SERIES_OHM = {"switch": .4, "board_loops": .4, "wire_pair": .5, "joints": .2}
EXTRA = sum(SERIES_OHM.values())
V_LOW, V_HIGH = 2.85, 3.15  # sensitivity range, not a guaranteed regulator tolerance


def component_check():
    groups = population()
    for form, boards in ASSEMBLY.items():
        expected = {
            "U2": "RT9080-30GJ5", "U3": "TPS22919DCKR", "U4": "XC61CC3302MR-G",
            "U5": "PAT9125EL-TKIT", "R2": "47R 0.33W", "R3": "4k7", "R4": "4k7",
            "R5": "100k", "R6": "2k2", "R7": "2k2", "R8": "22k", "R9": "22k",
            "C1": "10u", "C2": "10u", "C5": "10u", "C6": "100n", "C7": "10u",
            "C8": "100n", "C9": "4u7",
        }
        for ref, value in expected.items():
            require([groups[b][ref]["value"] for b in boards if ref in groups[b]] == [value],
                    f"recheck limits for {form} {ref}")


def power():
    r_min = R_HEAD*(1-TOL)
    r_max = R_HEAD*(1+TOL)+EXTRA
    r_bus = R_BUS*(1-TOL)
    rise_s = 1e-6
    # Reserve all three pulled-up lines low at once. Solve conductance at VLD_MIN.
    g = 2/r_bus + 1/(R_IRQ*(1-TOL))
    capacity = 1000*((V_LOW-VLD_MIN)/r_max - VLD_MIN*g)
    require(capacity > 0, "no current available for the imager")
    return dict(
        trip_low_V=TRIP*.98, trip_high_V=TRIP*1.02,
        restart_low_V=TRIP*.98*1.02, restart_high_V=TRIP*1.02*1.08,
        min_hysteresis_V=TRIP*.98*.02,
        conditional_V3_range_V=[V_LOW, V_HIGH],
        head_series_allocations_ohm=SERIES_OHM,
        head_path_assumed_max_ohm=r_max,
        head_sensor_budget_mA=capacity,
        max_bus_pulldown_per_line_mA=V_HIGH*1000/r_bus,
        max_line_capacitance_pF=rise_s*1e12/(.8473*R_BUS*(1+TOL)),
        rise_180pF_ns=.8473*R_BUS*(1+TOL)*180e-3,
        charge_or_short_bound_mA=V_HIGH*1000/r_min,
        r2_short_W=V_HIGH**2/r_min,
        head_steady_0_7mA_V=(V_LOW/r_max-.7e-3)/(1/r_max+g),
        qod_nominal_5ms_residual_fraction=math.exp(-5000/((24+R_HEAD)*20.2)),
        r2_nominal_cap_energy_mJ=.5*20.2e-3*V_HIGH**2,
        turn_on_with_30mA_other_load_mA=V_HIGH*1000/r_min+30,
        # Simplified RC decay only. TPS22919 QOD 24 ohms typical. Exclude VDDA.
        nominal_discharge_to_1pct_ms=math.log(100)*(24+R_HEAD)*20.2e-3)


def transient(v3, capacitance_uF, pulse_mA, pulse_us):
    """One square current pulse from a 0.7 mA baseline, simultaneous pull-downs.
    The laser peak current, pulse shape and effective capacitance are unknown.
    Treat the input as stiff. Omit ESR, ESL and regulator dynamics.
    """
    require(all(math.isfinite(x) and x > 0 for x in (v3, capacitance_uF, pulse_mA, pulse_us))
            and pulse_mA >= .7, "invalid pulse")
    path = R_HEAD*(1+TOL)+EXTRA
    r_eq = 1/(1/path + 2/(R_BUS*(1-TOL)) + 1/(R_IRQ*(1-TOL)))
    rest = (v3/path - .7e-3)*r_eq
    droop = (pulse_mA-.7)*.001*r_eq*(-math.expm1(-pulse_us/(r_eq*capacitance_uF)))
    return dict(V3_V=v3, effective_uF=capacitance_uF, total_sensor_mA=pulse_mA,
                width_us=pulse_us, start_V=rest, end_V=rest-droop, step_mV=1000*droop,
                below_2V7=rest-droop < VLD_MIN, step_above_100mV=droop > .1)


def contact(resistance, leakage_uA=1):
    require(all(math.isfinite(x) and x >= 0 for x in (resistance, leakage_uA)),
            "invalid switch assumption")
    series = R_DRY*(1+TOL)+resistance
    pull = R_BIAS*(1-TOL)
    # Source leakage into the closed input. Sink leakage from the open input.
    low = (V_LOW/pull+leakage_uA*1e-6)/(1/pull+1/series)
    high = V_LOW-R_BIAS*(1+TOL)*leakage_uA*1e-6
    return dict(wire_and_contact_ohm=resistance, leakage_uA=leakage_uA,
                low_V=low, high_V=high, low_limit_V=.3*V_LOW, high_limit_V=.7*V_LOW,
                inside_logic_levels=low <= .3*V_LOW and high >= .7*V_LOW,
                nominal_closed_uA=3e6/(R_BIAS+R_DRY+resistance))


def bridge(gap_min, gap_max, travel_min, cap_min, cap_max, lost_um=0, *, stock=600):
    """Integer micrometres between the bare carrier and SW1 at the hard stop.
    Allow compression of 10–27.5% of nominal stock and 120 µm of release.
    Lost travel is an upper bound on failure to reach the hard stop in use.
    Still require clearance on full release and clearance from overload at
    the actual hard stop. Check material force, creep and bounce separately.
    """
    require(all(type(x) is int and 0 < x < 2000 for x in
                (gap_min, gap_max, travel_min, cap_min, cap_max))
            and gap_min <= gap_max and cap_min <= cap_max, "invalid measured interval")
    require(type(lost_um) is int and 0 <= lost_um <= travel_min, "invalid lost travel")
    require(type(stock) is int and 0 < stock < 2000, "invalid nominal cap stock")
    low, high = (stock+9)//10, stock*11//40
    least, most = cap_min-gap_max-lost_um, cap_max-gap_min
    free = travel_min-most
    return dict(stock_um=stock, compression_target_um=[low, high],
                compression_min_um=least, compression_max_um=most,
                released_min_um=free, inside_targets=least >= low and most <= high and free >= 120,
                evaluated_loss_um=lost_um, max_loss_for_min_compression_um=cap_min-gap_max-low,
                cap_min_required_um=gap_max+low+lost_um,
                cap_max_allowed_um=gap_min+min(high, travel_min-120))


def write(path, entries):
    with path.open("w", newline="", encoding="utf-8") as file:
        writer = csv.DictWriter(file, fieldnames=entries[0], lineterminator="\n")
        writer.writeheader()
        writer.writerows(entries)


def export(out):
    component_check()
    p = power()
    p["contacts"] = [contact(x) for x in (0, 1000, 6000, 8000)]
    p["bridge_nominal"] = bridge(480, 480, 300, 600, 600)
    p["bridge_if_100um_stack_error"] = bridge(380, 580, 300, 600, 600)
    p["bridge_if_matched"] = bridge(460, 500, 280, 590, 610, 30)
    p["matched_if_31um_lost"] = bridge(460, 500, 280, 590, 610, 31)
    p["comparison"] = [bridge(t-s-20, t-s+20, 280, t-10, t+10, stock=t)
                       for t, s in ((400, 75), (500, 100), (600, 120), (700, 140), (800, 160))]
    require(p["r2_short_W"] < .33 and p["contacts"][1]["inside_logic_levels"]
            and p["bridge_nominal"]["inside_targets"] and p["bridge_if_matched"]["inside_targets"], "revisit nominal design")
    require(not p["matched_if_31um_lost"]["inside_targets"] and
            not p["bridge_if_100um_stack_error"]["inside_targets"] and
            not p["contacts"][-1]["inside_logic_levels"], "negative controls failed")
    print(f"Conditional sensor allowance {p['head_sensor_budget_mA']:.3f} mA. "
          f"R2 short {p['r2_short_W']:.3f} W. 100 kHz rise limit {p['max_line_capacitance_pF']:.1f} pF.")
    print("HOLD. Check start, dropout, dynamic loads, cap matching, heat and surfaces independently.")
    if out:
        out.mkdir(exist_ok=True, parents=True)
        (out / "limits.json").write_text(json.dumps(p, indent=2, allow_nan=False)+"\n")
        write(out / "pulses.csv", [transient(v, c, i, w) for v in (2.85, 2.94, 3.0)
                                    for c in (5, 10, 20.2) for i in (1, 2, 5, 10, 20, 40)
                                    for w in (10, 50, 100, 500, 1000)])
        write(out / "bridges.csv", [dict(seated_gap_um=g, **bridge(g, g, 300, 600, 600))
                                     for g in range(355, 606, 5)])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, help="write numerical sweeps and assumptions")
    parser.add_argument("--bridge", type=int, nargs=5,
                        metavar=("GAP_MIN", "GAP_MAX", "TRAVEL_MIN", "CAP_MIN", "CAP_MAX"),
                        help="screen measured worst-case intervals in micrometres")
    parser.add_argument("--lost-um", type=int, help="worst loss of seated travel off the stop")
    args = parser.parse_args()
    if args.lost_um is not None and not args.bridge:
        parser.error("--lost-um requires --bridge")
    export(args.output)
    if args.bridge:
        result = bridge(*args.bridge, lost_um=args.lost_um or 0)
        print(json.dumps(result, indent=2))
        if not result["inside_targets"]:
            raise SystemExit(1)
