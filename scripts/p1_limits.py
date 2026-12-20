#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""P1 engineering screens. These are estimates for planning measurements."""
from __future__ import annotations

from itertools import product
import math

if __package__:
    from .check_p1 import HALL_X, HALL_Y, HALL_DEPTH, population, require
else:
    from check_p1 import HALL_X, HALL_Y, HALL_DEPTH, population, require


def switch_limits(*, contact_ohm=1000, pull_ohm=None, leakage_ua=2, cable_pf=2000):
    """Stress case for one sealable dry-contact loop. Input clamp pulses need bench tests."""
    require(all(math.isfinite(x) and x >= 0 for x in (contact_ohm, leakage_ua, cable_pf))
            and (pull_ohm is None or (math.isfinite(pull_ohm) and pull_ohm > 0)), "bad switch assumptions")
    rail = 3.0
    vil, vih = rail*.25, rail*.75
    # LOW is hardest with the strongest parallel pull-up and a GPIO sourcing leakage.
    # P1 disables the internal resistor. Allow a separate sensitivity check.
    series = 2200*1.01
    r_up = 22000*.99
    if pull_ohm is not None:
        r_up = 1/(1/r_up + 1/pull_ohm)
    gpio = 50e-9
    closed = (rail/r_up + gpio)/(1/r_up + 1/(series+contact_ohm))
    contact_limit = vil / ((rail-vil)/r_up + gpio) - series
    # HIGH is hardest with the internal pull disabled. Put leakage and all lumped
    # capacitance at the cable end for a slow 0 V to VIH step.
    r_rise = 22000*1.01 + series
    tvs = 1e-6
    high = rail - r_rise*(tvs + gpio + leakage_ua*1e-6)
    # Lowest dome current with weak external pull, no parallel pull and all
    # leakage sinking at the far end. The RCG05200N starts at 50 microamps.
    minimum_ua = 1e6 * high / (r_rise + contact_ohm)
    require(closed < vil and high > vih, "switch input has no static margin")
    require(minimum_ua >= 50, "insufficient RCG05200N contact current")
    release_us = -math.log1p(-vih/high)*r_rise*(cable_pf+200+2)*1e-6
    return {
        "Switch minimum closed current at 3 V (uA)": minimum_ua,
        "Switch LOW margin at 3 V (mV)": 1000*(vil-closed),
        "Switch HIGH margin at 3 V (mV)": 1000*(high-vih),
        "Switch loop resistance at LOW threshold (ohm)": contact_limit,
        "Additional leakage at HIGH threshold (uA)": ((rail-vih)/r_rise - tvs - gpio)*1e6,
        "Switch lumped rise to HIGH from ground (us)": release_us,
        "Switch held at 3.6 V with zero loop resistance (uA)": 3.6e6/(r_up + 2200*.99),
    }


def cylinder_gains(distance, offset, radius=2, length=2, samples=128):
    """Dimensionless in-plane gains for a uniformly diametric cylinder, in air.

    Sensor at (offset, 0, 0), cylinder along +Z starting at distance.
    Surface pole density on the curved wall is proportional to cos(φ)
    or sin(φ). Integrate axially first, then sample φ by the midpoint rule.
    Both field components oppose the magnetization in this near-axis region.
    All lengths in mm. Not a material, torque or implant safety model.
    """
    require(all(math.isfinite(v) for v in (distance, offset, radius, length)) and
            distance > 0 and 0 <= offset < radius and length > 0 and
            isinstance(samples, int) and 32 <= samples <= 4096, "outside cylinder model")
    radial, tangent = 0., 0.
    for i in range(samples):
        phi = math.tau * (i+.5)/samples
        c, s = math.cos(phi), math.sin(phi)
        x, y = radius*c-offset, radius*s
        lateral2 = x*x + y*y
        a, b = distance, distance+length
        integral = (b/math.sqrt(b*b+lateral2) - a/math.sqrt(a*a+lateral2))/lateral2
        radial += x*c*integral
        tangent += y*s*integral
    require(min(radial, tangent) > 0, "field reversal")
    return radial*radius/(2*samples), tangent*radius/(2*samples)


def field_screen(dimensions):
    """Sample gap choices and both magnet size tolerances. No extrapolation to a rated part."""
    require((dimensions["hall_x"], dimensions["hall_y"], dimensions["hall_depth"]) ==
            (HALL_X, HALL_Y, HALL_DEPTH), "check active Hall datum")
    # Holder floor plus sensor depth. End play and stack error are explored
    # together at ±0.25 mm. Assumed Br 1.17–1.20 T. See ELECTRICAL.md.
    stack = .8+HALL_DEPTH
    require(abs(dimensions["magnet_face_to_hall"]-dimensions["gap"]-stack) < .001,
            "unexpected magnetic spacing")
    for gap in sorted({.8, 1., 1.25, 1.5, 1.75, 2., 2.5, 3., 4., dimensions["gap"]}):
        for offset in (0., round(math.hypot(.12, .4), 4), .6, 1.):
            gains = [cylinder_gains(gap+stack+dz, offset, r, length)
                     for dz, r, length in product((-.25, 0, .25), (1.975, 2, 2.025), (1.95, 2, 2.05))]
            fields = [k for pair in gains for k in pair]
            # Apply TI table 5.8 at 25 °C. Project independent ±1 mT axis
            # offsets conservatively onto any XY direction.
            low = math.floor(max(0, 250*(1170*min(fields)*.8-math.sqrt(2))))
            high = math.ceil(250*(1200*max(fields)*1.2+math.sqrt(2)))
            error = max(math.degrees(math.asin(abs(x-y)/(x+y))) for x, y in gains)
            nominal = cylinder_gains(gap+stack, offset)
            yield dict(gap_mm=gap, radial_offset_mm=offset,
                       min_nominal_mT=round(1185*min(nominal), 3), max_nominal_mT=round(1185*max(nominal), 3),
                       min_sampled_counts=low, max_sampled_counts=high,
                       field_screen="inside" if low >= 4096 and high <= 30000 else "outside",
                       max_ideal_angle_error_deg=round(error, 4))


def limits(parts, *, cutoff_mv=3700, settle_ms=90, leakage_na=50):
    # See hardware/shared/P1/ELECTRICAL.md for limits and test conditions.
    for board, refs, value in (("core", ("R1", "R2"), "220k 0.1%"),
                               ("core", ("C5",), "100n"),
                               ("core", ("R4", "R5"), "47R"),
                               ("core", ("R6", "R7"), "2k2"),
                               ("core", ("R8", "R9"), "22k"),
                               ("core", ("D1",), "PESD5V2S2UT"),
                               ("axis", ("R1", "R2"), "3k9")):
        require(all(parts[board][r]["value"] == value for r in refs),
                f"re-evaluate the {board} {refs} calculation before changing those parts")
    require(0 <= leakage_na and settle_ms >= 2, "bad measurement assumptions")
    adc_mv = 35
    # At 1 kHz vTaskDelay can be almost one tick short.
    min_wait_ms = settle_ms - 1
    worst_tau, max_error, max_pin = 0, 0, 0
    for a, b, cap, leak, adc, vin in product((.999, 1.001), (.999, 1.001), (.90, 1.1),
                                            (-1, 1), (-1, 1), (cutoff_mv, 4200)):
        r_top, r_bottom = 220000*a, 220000*b
        resistance = r_top*r_bottom/(r_top+r_bottom)
        tau = resistance * 100e-9*cap*1000
        worst_tau = max(worst_tau, tau)
        pin = vin*r_bottom/(r_top+r_bottom) + leak*leakage_na*1e-6*resistance
        for voltage in (pin, pin*(1-math.exp(-min_wait_ms/tau))):
            reading = voltage + adc*adc_mv
            max_error = max(max_error, abs(2*reading-vin))
            max_pin = max(max_pin, reading)
    guard_mv = cutoff_mv-3000-530-max_error
    require(min_wait_ms >= 7*worst_tau, "boot filter has less than seven time constants")
    require(guard_mv > 0 and max_pin <= 2150, "insufficient sense or supply margin")
    result = {
        "Worst divider time constant (ms)": worst_tau,
        "Earliest first read (ms)": min_wait_ms,
        "Maximum modelled VIN error (mV)": max_error,
        "4 V source to sensed VIN loss before possible cutoff (mV)": 4000-cutoff_mv-max_error,
        "Equivalent full path resistance at 500 mA (ohm)": (4000-cutoff_mv-max_error)/500,
        "Maximum modelled ADC reading at 4.20 V (mV)": max_pin,
        "Remaining static guard above 3 V after 530 mV allowance (mV)": guard_mv,
        "Divider current at 3.70 V (uA)": 3.7e6 / 440000,
        "P0 divider pair current at 3.70 V and 3.30 V (uA)": 3.7e6/200000 + 3.3e6/20000,
    }
    for count in (1, 2):
        # Lump the series resistor on the slow side. Assume 1% parts.
        r_max = (3900/count + 47) * 1.01
        c_max_pf = 300e-9 / (.8473*r_max) * 1e12
        ma = 3600 / (3900/count * .99)
        require(ma <= 2, "TMAG5273 sink limit exceeded")
        result[f"{count} axis board(s), worst sink at 3.6 V (mA)"] = ma
        result[f"{count} axis board(s), capacitance for 300 ns rise (pF)"] = c_max_pf
    return {**result, **switch_limits()}


if __name__ == "__main__":
    for metric, value in limits(population()).items():
        print(f"{metric} = {value:.3f}")
