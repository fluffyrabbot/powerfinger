# SPDX-License-Identifier: MIT
"""C2 design regressions. Synthetic quotes and recordings never enter release evidence."""
import csv
from decimal import Decimal
import io
import math
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

from scripts import check_compact as design
from scripts import compact_calibrate as cal
from scripts import compact_cost as cost
from scripts import compact_fit as fit
from scripts import compact_limits as limits
from scripts import p1_quote as quotes


def simulated_quote(entries):
    text = io.StringIO()
    writer = csv.DictWriter(text, quotes.FIELDS)
    writer.writeheader()
    writer.writerows(entries)
    text.seek(0)
    return csv.DictReader(text)


class Cost(unittest.TestCase):
    def synthetic(self):
        return [dict(row, supplier_part="SIM", quote_reference="example A",
                     quoted_on="2026-01-01", alternate_source="example B",
                     unit_usd=row["target_each_usd"], minimum="5", multiple="5", stock="50")
                for row in cost.template("ring", 1)]

    def test_all_fitted_references(self):
        for form in design.FORMS:
            for n in (1, 10):
                totals, rows = cost.screen(form, n)
                self.assertEqual("HOLD", totals["status"])
                self.assertGreaterEqual(totals["margin_usd"], 0)
                self.assertGreater(totals["allowance_per_unit_usd"], 0)
                self.assertEqual(totals["mixed_per_unit_usd"], sum(r["fitted_usd"] for r in rows))
                self.assertGreaterEqual(totals["mixed_batch_usd"], n*totals["mixed_per_unit_usd"])
                self.assertLessEqual(totals["alternate_per_unit_usd"], totals["fitted_limit_usd"])
                self.assertLessEqual(totals["alternate_batch_usd"], totals["mixed_batch_usd"])
                self.assertEqual(form != "puck", any(r["item"] == "Point board" for r in rows))
                self.assertEqual(1, sum(int(r["per_device"]) for r in rows if r["item"] == cost.OPTIC))
                self.assertEqual(1, sum(int(r["per_device"]) for r in rows if r["item"] == cost.PACK))

    def test_inclusive_cap_and_lots(self):
        rows = self.synthetic()
        pack = next(r for r in rows if r["item"] == cost.PACK)
        pack["unit_usd"] = str(Decimal(pack["unit_usd"]) + cost.screen("ring", 1)[0]["margin_usd"])
        fitted, cash = cost.audit(simulated_quote(rows), "ring", 1)
        self.assertEqual(fitted, 15)
        self.assertGreater(cash, fitted)
        pack["unit_usd"] = str(Decimal(pack["unit_usd"]) + Decimal(".0001"))
        with self.assertRaisesRegex(ValueError, "exceeds"):
            cost.audit(simulated_quote(rows), "ring", 1)

    def test_board_lots_and_shared_purchases(self):
        batch = cost.family()
        tip, = [r for r in batch if r["mpn"] == "C2 tip"]
        self.assertEqual((2, 3, 1), (tip["required"], tip["modeled_pieces"], tip["modeled_surplus"]))
        self.assertEqual(Decimal(".63"), tip["modeled_usd"])
        for form in design.FORMS:
            _, triple = cost.board_rate(form)
            line, = [r for r in batch if r["mpn"] == f"C2 {form}"]
            self.assertEqual(triple, line["modeled_usd"])
            self.assertEqual(form, line["forms"])
        separate = [cost.screen(f, 1)[0] for f in design.FORMS]
        self.assertEqual(sum(r["fitted_usd"] for r in batch),
                         sum(r["mixed_per_unit_usd"] for r in separate))
        self.assertLess(sum(r["modeled_usd"] for r in batch),
                        sum(r["mixed_batch_usd"] for r in separate))

    def test_quote_cannot_skip_scope(self):
        rows = self.synthetic()
        for item in ("Harness", "Band and liner", "Presence", cost.OPTIC, cost.PACK):
            with self.assertRaises(ValueError):
                cost.audit(simulated_quote(r for r in rows if r["item"] != item), "ring", 1)
        for edit in (dict(stock="4"), dict(unit_usd=""), dict(required="2"),
                     dict(alternate_source=""), dict(quote_reference="example B")):
            with self.assertRaises(ValueError):
                cost.audit(simulated_quote([dict(rows[0], **edit)] + rows[1:]), "ring", 1)

    def test_missing_allowance_fails(self):
        values = cost.entries(design.BASE/"materials.csv")
        values["Primary"]["ring"] = ""
        with patch.object(cost, "entries", return_value=values), self.assertRaises(ValueError):
            cost.screen("ring", 1)


class Electrical(unittest.TestCase):
    def test_no_power_from_fixture_and_only_one_head(self):
        parts = design.population()
        for form, boards in design.ASSEMBLY.items():
            refs = [ref for board in boards for ref in parts[board]]
            for name in ("J1", "J2", "U1", "U4", "SW1", "U5"):
                self.assertEqual(1, refs.count(name))
            self.assertEqual(0 if form == "puck" else 2, refs.count("J3"))
            self.assertEqual("PACK GND - -", parts[form]["J1"]["nets_in_pin_order"])
            self.assertEqual("KEY GND", parts[form]["J2"]["nets_in_pin_order"])
            self.assertEqual("SEAT GND", parts[boards[-1]]["SW1"]["nets_in_pin_order"])
            self.assertEqual("HEAD_EN GND", parts[form]["R1"]["nets_in_pin_order"])
            self.assertEqual("V3 GND HEAD_EN - START START", parts[form]["U3"]["nets_in_pin_order"])
            self.assertEqual("V3 GND SWDIO SWCLK RESET", parts[form]["J4"]["nets_in_pin_order"])

    def test_corner_cases_and_wrong_resistor(self):
        limits.component_check()
        p = limits.power()
        self.assertGreater(p["head_sensor_budget_mA"], .7)
        self.assertLess(p["r2_short_W"], .33)
        self.assertGreater(p["r2_short_W"], .125)
        self.assertTrue(limits.contact(1000)["inside_logic_levels"])
        self.assertFalse(limits.contact(8000)["inside_logic_levels"])
        self.assertTrue(limits.transient(2.85, 5, 20, 100)["below_2V7"])
        self.assertFalse(limits.transient(2.85, 20, 2, 10)["below_2V7"])
        parts = design.population()
        parts["ring"]["R2"]["value"] = "47R"
        with patch.object(limits, "population", return_value=parts), self.assertRaises(ValueError):
            limits.component_check()

    def test_measured_contact_intervals(self):
        thin = (305, 345, 280, 390, 410)
        selected = (460, 500, 280, 590, 610)
        for args, stock, margin in ((thin, 400, 5), (selected, 600, 30)):
            result = limits.bridge(*args, margin, stock=stock)
            self.assertEqual(result["max_loss_for_min_compression_um"], margin)
            self.assertTrue(result["inside_targets"])
            self.assertFalse(limits.bridge(*args, margin+1, stock=stock)["inside_targets"])
        for args in ((380, 580, 300, 600, 600), (460, 500, 269, 590, 610)):
            self.assertFalse(limits.bridge(*args)["inside_targets"])
        with self.assertRaises(ValueError):
            limits.bridge(500, 460, 280, 590, 610)
        for loss in (-1, 281, True):
            with self.assertRaises(ValueError):
                limits.bridge(*selected, loss)

    def test_wire_reserves_and_price_limit(self):
        runs = [("pack", .98, 6), ("point", 1.36, 10), ("trunk", 1.36, 3), ("key", .73, 12),
                ("point", 1.39, 14), ("trunk", 1.39, 27), ("key", .66, 4)]
        result = fit.loom_case("ring", runs, .30)
        self.assertEqual(result["point_mm"], 54)
        self.assertEqual(result["key_mm"], 46)
        self.assertEqual(result["scenario_signal_m"], .576)
        self.assertAlmostEqual(result["head_pair_ohm"], .2664)
        self.assertAlmostEqual(result["max_usd_m_before_terminations"], .5208)
        for i, edit in ((0, ("pack", .85, 6)), (1, ("point", 1.36, 100)),
                        (2, ("trunk", .92, 3)), (6, ("key", .55, 4))):
            with self.assertRaises(ValueError):
                fit.loom_case("ring", runs[:i]+[edit]+runs[i+1:], .30)
        with self.assertRaises(ValueError):
            fit.loom_case("ring", runs[:-1], .30)

    def test_centre_to_tipping_line(self):
        points = [(2, 1), (-2, 1), (-2, -1), (2, -1), (0, 0), (2, 0), (2, 1)]
        self.assertAlmostEqual(fit.footprint_radius(points), 1)
        self.assertAlmostEqual(fit.footprint_radius([(x+3, y) for x, y in points]), -1)
        with self.assertRaises(ValueError):
            fit.footprint_radius([(1, 0), (2, 0), (-1, 0)])

    def test_tilt_competes_with_other_fixed_edges(self):
        # A support 1 mm beyond the contact circle at 1 mm elevation.
        pen = [(3, 4, 1), (0, 0, .1), (4, 0, .25)]
        self.assertAlmostEqual(fit.first_interference(pen, 4, 0), 45)
        fixed = pen + [(0, 7, 0)]
        self.assertEqual(fit.first_interference(fixed, 4, 0), 0)
        self.assertAlmostEqual(fit.first_interference(fixed, 4, .03), math.degrees(math.atan(.01)))
        for bad in ([(4, 0, 0)], [(7, 0, -.001)], [(7, 0, float("nan"))]):
            with self.assertRaises(ValueError):
                fit.first_interference(bad, 4, 0)

    def test_grip_moment_and_reaction_direction(self):
        # A 60° shaft 40 mm from the point puts the grip 20 mm behind it.
        # Weight 10 mm behind the grip and reaction at the point add.
        torque, contact = fit.pitch(60, 40, 8, -30, 1.25, .2)
        self.assertAlmostEqual(torque, .980665)
        self.assertAlmostEqual(contact, 4)
        ahead, lifted = fit.pitch(60, 40, 8, -10, 1.25, 0)
        self.assertAlmostEqual(ahead, -torque)
        self.assertEqual(lifted, 0)
        for index, replacement in enumerate((29, 48, 0, math.nan, -1, -.001)):
            case = [60, 40, 8, -30, 1.25, .2]
            case[index] = replacement
            with self.assertRaises(ValueError):
                fit.pitch(*case)


def snap(n, x=0, y=0, flags=9, phase=4, frames=10, faults=0, mode=1):
    return struct.pack("<BBBBIiiHBB", 1, mode, phase, flags, n, x, y, frames, faults, 0).hex()


def trials(right=(100, 100), down=(-100, 100)):
    rows = list(cal.worksheet("pen", "paper"))
    for i, row in enumerate(rows, start=1):
        dx, dy = cal.DIRECTIONS[row["direction"]]
        x, y = [dx*u+dy*v for u, v in zip(right, down)]
        row.update(travel_mm="10" if dx or dy else "0", before_hex=snap(i, frames=0),
                   after_hex=snap(i, x, y))
    return rows


class Calibration(unittest.TestCase):
    def test_packet_matches_c_oblique_grip(self):
        profile = cal.fit(trials(), 254, 254, 0, 1, 1)
        self.assertEqual("010001018000800080ff8000", profile["candidate_hex"])
        self.assertLess(max(profile["endpoint_error_fraction"].values()), .02)
        mirror = cal.fit(trials((100, 0), (0, -100)), 254, 508, 20, 0, 0)
        self.assertEqual([256, 0, 0, -512], mirror["matrix_q8_8"])

    def test_hand_angles(self):
        for angle in range(0, 360, 5):
            dx = round(400*math.cos(math.radians(angle)))
            dy = round(400*math.sin(math.radians(angle)))
            for sign in (-1, 1):
                result = cal.fit(trials((dx, dy), (-dy*sign, dx*sign)), 1016, 762, 25, 1, 0)
                self.assertLess(max(result["endpoint_error_fraction"].values()), .02)

    def test_bad_recordings(self):
        for change in (dict(before_hex=""), dict(before_hex=snap(99)), dict(form="puck"),
                       dict(surface="glass"), dict(after_hex=snap(1, flags=41)),
                       dict(after_hex=snap(1, mode=2)), dict(after_hex=snap(1, phase=2)),
                       dict(after_hex=snap(1, faults=1)), dict(after_hex=snap(1, x=100, frames=0)),
                       dict(after_hex=snap(1, x=-120, y=-128)), dict(travel_mm="NaN")):
            rows = trials()
            rows[0].update(change)
            with self.subTest(change=change), self.assertRaises(ValueError):
                cal.fit(rows, 254, 254, 0, 0, 0)
        for rows in (trials()[:-1], trials()+trials(), trials(down=(200, 200)),
                     trials(down=(68, 100)), trials(right=(0, 0))):
            with self.assertRaises(ValueError):
                cal.fit(rows, 254, 254, 0, 0, 0)

    def test_validation_run_never_fitted(self):
        data = trials()
        data[-5]["after_hex"] = snap(11, x=125, y=90)
        with self.assertRaisesRegex(ValueError, "check right endpoint"):
            cal.fit(data, 254, 254, 0, 0, 0)
        data = trials()
        data[-1]["after_hex"] = snap(15, x=-3)
        with self.assertRaisesRegex(ValueError, "resting"):
            cal.fit(data, 254, 254, 0, 0, 0)

    def test_blank_sheets_are_protected(self):
        with tempfile.TemporaryDirectory() as folder:
            dest = Path(folder)/"measure"
            cal.templates(dest)
            self.assertEqual(18, len(list(dest.glob("*.csv"))))
            with self.assertRaises(FileExistsError):
                cal.templates(dest)
            with (dest/"pen-glass.csv").open() as f, self.assertRaises(ValueError):
                cal.fit(csv.DictReader(f), 254, 254, 0, 0, 0)
