# SPDX-License-Identifier: MIT
"""Negative controls for P1 release checks, independent of a CAD installation."""
from decimal import Decimal
import math
from pathlib import Path
import tempfile
import unittest
import xml.etree.ElementTree as ET

from scripts import check_p1 as p1


class BoardChecks(unittest.TestCase):
    def test_previous_board_supplier_must_match(self):
        sch = ET.fromstring("""<components><comp ref="U3"><fields><field name="lcsc">C32574</field>
                </fields></comp><comp ref="U4"><fields><field name="lcsc">C841192</field>
                </fields></comp></components>""")
        doc = ET.fromstring("""<assembly><BomItem><RefDes name="U3"/><Characteristics>
            <Textual textualCharacteristicName="lcsc" textualCharacteristicValue="C32574"/>
            </Characteristics></BomItem><BomItem><RefDes name="U4"/><Characteristics>
            <Textual textualCharacteristicName="lcsc" textualCharacteristicValue="C841192"/>
            </Characteristics></BomItem></assembly>""")
        source = ET.Element("export")
        source.append(sch)
        p1.order_codes("r30", source, doc)
        doc.findall(".//Textual")[1].set("textualCharacteristicValue", "wrong-sku")
        with self.assertRaisesRegex(ValueError, "LCSC mismatch"):
            p1.order_codes("r30", source, doc)
        sch.findall(".//field")[1].text = "wrong-sku"
        with self.assertRaisesRegex(ValueError, "LCSC mismatch"):
            p1.order_codes("r30", source, doc)

    def test_review_link_coverage(self):
        from scripts.p1_review import verify_links
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root/"guide.html").write_text('<h1 id="pins">Pins</h1>')
            page = root/"index.html"
            page.write_text('<a href="guide.html#pins">Go</a><a href="https://example.org/">More</a>')
            verify_links(root)
            for link, issue in [('<a href="guide.html#pin">Go</a>', "missing anchor"),
                                ('<img src="https://example.org/x">', "nonlocal resource"),
                                ('<a href="../">Go</a>', "broken packet link"),
                                ('<div id="test"></div><div id="test"></div>', "duplicate ID")]:
                page.write_text(link)
                with self.assertRaisesRegex(ValueError, issue):
                    verify_links(root)

    def test_controller_pins_match_resolved_build_requirements(self):
        from scripts.verify_firmware_local import CAPTURE, p1_expected
        core = p1.population()["core"]
        pads = core["U1"]["nets_in_pin_order"].split()
        self.assertEqual(pads[p1.C3_GPIO_PAD[6]-1], "-")  # no reset pull-up towards VHEAD
        for name in ("ring-p1", "pen", "puck", *CAPTURE):
            expected = p1_expected(name)
            for key, signal in (("SENSOR_POWER_PIN", "HEAD_ON"), ("SENSOR_SCLK_PIN", "CLK_IO"),
                                ("SENSOR_SDIO_PIN", "DAT_IO"), ("DOME_PIN", "KEY_N"),
                                ("BARREL_PIN", "KEY_N"), ("TIP_DOME_PIN", "AUX_N"),
                                ("VBAT_ADC_CHANNEL", "VSENSE")):
                pin = expected.get("CONFIG_POWERFINGER_"+key)
                if pin is not None:
                    self.assertEqual(pads[p1.C3_GPIO_PAD[int(pin)]-1], signal, (name, key))
            if name in CAPTURE:
                for key in ("TX", "RX"):
                    gpio = int(expected[f"CONFIG_ESP_CONSOLE_UART_{key}_GPIO"])
                    self.assertEqual(pads[p1.C3_GPIO_PAD[gpio]-1], key)

    def test_wrong_or_missing_contact_pin(self):
        group = {"J1": p1.population()["axis"]["J1"], "J2": p1.population()["axis"]["J1"]}
        root = ET.fromstring('<export><components/><nets/></export>')
        for ref in group:
            component = ET.SubElement(root.find('components'), 'comp', ref=ref)
            ET.SubElement(component, 'value').text = "TO CORE"
            ET.SubElement(component, 'footprint').text = "PowerFinger_P1:Tail_4"
        for i, name in enumerate(("VHEAD", "GND", "CLK", "DAT"), 1):
            net = ET.SubElement(root.find("nets"), "net", name="/" + name)
            for ref in group:
                ET.SubElement(net, "node", pin=str(i), ref=ref)
        self.assertEqual(len(p1.netlist(root, group)), 8)
        clk = root.find("./nets/net[@name='/CLK']/node")
        dat = root.find("./nets/net[@name='/DAT']/node")
        clk.set("pin", "4")
        dat.set("pin", "3")
        with self.assertRaisesRegex(ValueError, "pin differences"):
            p1.netlist(root, group)
        dat.set("pin", "4")
        with self.assertRaisesRegex(ValueError, "duplicate endpoint"):
            p1.netlist(root, group)

    def test_wrong_regulator_pad_length_or_pitch(self):
        part = ET.fromstring('<Component><Xform rotation="180"/><Location x="5" y="1"/></Component>')
        lands = [("1", 6.3, .05, 1, .7), ("2", 6.3, 1, 1, .7), ("3", 6.3, 1.95, 1, .7),
                 ("4", 3.7, 1.95, 1, .7), ("5", 3.7, .05, 1, .7)]
        p1.check_drawing('U2', part, lands, p1.RT)
        for bad in (("5", 3.7, .05, .65, .45), ("5", 3.7, .5, 1, .7)):
            with self.assertRaisesRegex(ValueError, "land pattern"):
                p1.check_drawing('U2', part, lands[:-1]+[bad], p1.RT)
        part.find("Xform").set("rotation", "45")
        with self.assertRaisesRegex(ValueError, "unsupported"):
            p1.check_drawing('U2', part, lands, p1.RT)

    def test_same_net_via_in_pad(self):
        pad = [('R4.1', 23.9, -13.85, .55, .60)]
        p1.check_vias(pad, [(23.2, -13.85, .3)])
        for holes in ([], [(23.9, -13.85, .3)], [(23.4, -13.85, .3)]):
            with self.assertRaises(ValueError):
                p1.check_vias(pad, holes)

    def test_cost_boundary_and_population(self):
        groups = p1.population()
        self.assertEqual({n: len(g) for n, g in groups.items()},
                         {"core": 29, "light": 10, "axis": 5, "contact": 2})
        budget = p1.targets(groups)
        radio = groups["core"]["U1"]
        at_limit = Decimal(radio["target_each_usd"]) + 15 - budget["ring"]
        radio["target_each_usd"] = str(at_limit)
        self.assertEqual(p1.targets(groups)["ring"], Decimal("15"))
        radio["target_each_usd"] = str(at_limit + Decimal(".0001"))
        with self.assertRaisesRegex(ValueError, "ring target over"):
            p1.targets(groups)


class BenchReview(unittest.TestCase):
    def setUp(self):
        from scripts import p1_review
        self.review = p1_review
        self.parts = p1.population()
        self.picks = [dict(Ref=r, Val=p["value"], Package=p["footprint"], Side="top", Operation="SMT review")
                      for r, p in self.parts["core"].items() if not r.startswith("J")]

    def test_bench_codes_and_quantities(self):
        bom = self.review.bench_bom(self.parts, self.picks)
        smt = {line["order_code"]: line for line in bom if line["operation"] == "top SMT"}
        self.assertEqual(len(smt), 14)
        self.assertEqual(25, sum(line["qty_for_1"] for line in smt.values()))
        self.assertEqual(250, sum(line["qty_for_10"] for line in smt.values()))
        self.assertEqual(smt["PESD5V2S2UT,215"]["refs"], "D1")
        self.assertEqual(smt["CL21A106KPCLQXC"]["qty_for_10"], 30)
        self.assertEqual(bom[-1]["order_code"], "RCG05200N")
        self.assertEqual(len(bom), 17)
        for picks in (self.picks[1:], self.picks + self.picks[:1],
                      [dict(self.picks[0], Ref="J4"), *self.picks[1:]]):
            with self.assertRaises(ValueError):
                self.review.bench_bom(self.parts, picks)
        self.parts["contact"]["SW1"]["value"] = "different"
        with self.assertRaisesRegex(ValueError, "switch"):
            self.review.bench_bom(self.parts, self.picks)

    def test_local_inquiry_excludes_private_and_nonbench_material(self):
        import zipfile
        r = self.review
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = r.P1.relative_to(r.ROOT)
            for name in [*r.bench_files(self.parts), source / "BENCH-DFM.md"]:
                (root / name).parent.mkdir(parents=True, exist_ok=True)
                (root / name).write_text("review")
            for extra in ("ring-unpriced.csv", source / "catalog.csv", "core/draft.txt",
                          "core/plots/private.gbr", source / "core/core.kicad_prl"):
                (root / extra).write_text("private")
            r.emit(root / "core/core-smt-review.csv", list(self.picks[0]), self.picks)
            r.bench_packet(root, self.parts, dict(revision="a"*40, dirty=True))
            with zipfile.ZipFile(root / (r.BENCH + ".zip")) as archive:
                names = archive.namelist()
                self.assertIn(r.BENCH + "/core/plots/core-PTH.drl", names)
                self.assertIn(r.BENCH + "/contact/plots/contact-F_Mask.gts", names)
                self.assertIn(b"local edits", archive.read(r.BENCH + "/START-HERE.md"))
                self.assertFalse(any("axis" in n or "light" in n for n in names))
                self.assertFalse(any(b"private" in archive.read(n) for n in names))
                self.assertNotIn(b"usd", archive.read(r.BENCH + "/bench-bom.csv").lower())


class CostChecks(unittest.TestCase):
    def quote(self, items):
        import csv
        import io
        from scripts import p1_quote
        stream = io.StringIO()
        writer = csv.DictWriter(stream, fieldnames=p1_quote.FIELDS)
        writer.writeheader()
        writer.writerows(items)
        stream.seek(0)
        return p1_quote.check(csv.DictReader(stream), "pen", 3)

    def setUp(self):
        from scripts import p1_quote
        self.items = [dict(item, supplier_part="test", quote_reference="local A",
                           alternate_source="local B", quoted_on="2026-01-01",
                           unit_usd=item["target_each_usd"], minimum=1, multiple=1, stock=1000)
                      for item in p1_quote.template("pen", 3)]

    def test_grouping_and_minimums(self):
        from scripts import p1_quote
        a, b = [r for r in self.items if r["item"].startswith("TMAG5273")]
        self.assertIn("A2", a["item"])
        self.assertIn("B2", b["item"])
        self.assertEqual("12", next(r for r in self.items if r["item"].startswith("3k9"))["required"])
        unit, batch = self.quote(self.items)
        self.assertEqual(unit * 3, batch)
        a.update(minimum=6, multiple=4)
        self.assertEqual((unit, batch + 5 * Decimal("1.45")), self.quote(self.items))
        a.update(stock=7)
        with self.assertRaisesRegex(ValueError, "stock"):
            self.quote(self.items)

    def test_complete_unit_limits(self):
        from scripts import p1_quote
        for form, cap in {"ring": 15, "puck": 25, "pen": 25, "fixture": 25}.items():
            with self.subTest(form=form):
                self.assertTrue(p1_quote.under_cap(form, Decimal(cap)))
                self.assertFalse(p1_quote.under_cap(form, Decimal(cap) + Decimal(".00000001")))
                self.assertFalse(p1_quote.under_cap(form, Decimal("-1")))
                for qty in (1, 10):
                    row, _ = p1_quote.catalog(form, qty)
                    self.assertEqual(row["fitted_limit_usd"], cap)
                    for style in ("panel", "inline"):
                        self.assertEqual(row[style+"_margin_usd"] + row[style+"_and_wire_per_unit_usd"], cap)
        with self.assertRaisesRegex(ValueError, "unknown population"):
            p1_quote.under_cap("typo", Decimal("11"))

    def test_fitted_quote_includes_equality_and_excludes_minimums(self):
        import csv
        import io
        from contextlib import redirect_stderr, redirect_stdout
        from scripts import p1_quote
        with tempfile.TemporaryDirectory() as tmp:
            file = Path(tmp) / "quote.csv"
            items = [dict(item, supplier_part="test", quote_reference="local A",
                          alternate_source="local B", quoted_on="2026-01-01",
                          unit_usd=item["target_each_usd"], minimum=1, multiple=1, stock=1000)
                     for item in p1_quote.template("ring", 1)]
            radio, = [r for r in items if r["where"] == "core.U1"]
            others = sum(Decimal(r["unit_usd"]) * int(r["per_device"]) for r in items if r != radio)
            for fitted, code in [("10", 0), ("11.3408", 0), ("15", 0), ("15.00000001", 1)]:
                with self.subTest(usd=fitted):
                    radio.update(minimum=20, unit_usd=str(Decimal(fitted)-others))
                    with file.open("w", newline="") as stream:
                        writer = csv.DictWriter(stream, fieldnames=p1_quote.FIELDS)
                        writer.writeheader()
                        writer.writerows(items)
                    log = io.StringIO()
                    with redirect_stdout(log), redirect_stderr(log):
                        result = p1_quote.main(["ring", "--check", str(file), "--extras-usd", "9",
                                                "--tools-usd", "25"])
                    self.assertEqual(result, code, log.getvalue())
                    self.assertIn("Fitted limit USD 15.00", log.getvalue())
                    self.assertIn("HOLD", log.getvalue())
                    self.assertIn("violates" if code else "Minimums or extras", log.getvalue())

    def test_comparison_fixture_charges_for_both_switches_and_one_radio(self):
        from scripts import p1_quote
        sheet = p1_quote.template("fixture", 2)
        switches, = [row for row in sheet if row["item"].startswith("RCG05200N /")]
        self.assertEqual(switches["required"], "4")
        self.assertEqual(switches["where"], "contact-local.SW1 contact-remote.SW1")
        radio, = [row for row in sheet if row["item"].startswith("ESP32-C3-MINI-1-")]
        self.assertEqual(radio["required"], "2")
        self.assertFalse(any("pack" in row["item"].lower() for row in sheet))
        self.assertEqual(p1.targets(p1.population())["fixture"], Decimal("18.17"))

    def test_catalog_separates_targets_minimums_and_price_breaks(self):
        from scripts.p1_quote import catalog
        seen = set()
        for form in p1.FORMS:
            for units in (1, 10):
                summary, lines = catalog(form, units)
                seen.update(line["item"] for line in lines if line["mpn"])
                for line in lines:
                    self.assertNotEqual(bool(line["mpn"]), bool(line["target_only_per_unit_usd"]))
                    if line["mpn"]:
                        self.assertGreaterEqual(line["buy"], int(line["required"]))
                self.assertGreater(summary["listed_batch_usd"], units*summary["listed_fitted_per_unit_usd"])
                self.assertGreater(summary["target_only_per_unit_usd"], 0)
        self.assertEqual(seen, {line["item"] for line in p1.rows(p1.P1/"catalog.csv")})
        one, lines = catalog("ring", 1)
        ten, _ = catalog("ring", 10)
        self.assertEqual(one["listed_batch_usd"], Decimal("9.5915"))
        self.assertEqual(ten["mixed_fitted_per_unit_usd"], Decimal("9.7576"))
        self.assertEqual(one["digikey_plus_targets_per_unit_usd"], Decimal("14.06"))
        self.assertEqual(one["lower_cash_plus_targets_batch_usd"], Decimal("13.5310"))
        self.assertEqual(ten["lower_cash_plus_targets_batch_usd"], Decimal("99.285"))
        self.assertEqual([r["second_type"] for r in lines].count("same MPN"), 5)
        self.assertEqual([r["second_type"] for r in lines].count("candidate replacement"), 10)
        for r in lines:
            if r["mpn"]:
                self.assertEqual(r["lower_batch_usd"],
                                 min(r["batch_usd"], r["digikey_each_usd"]*int(r["required"])))
        self.assertFalse(next(r for r in lines if r["item"] == "Protected pack")["mpn"])
        self.assertEqual(next(r for r in lines if r["where"] == "core.U2")["catalog_id"], "C841192")
        with self.assertRaises(ValueError):
            catalog("ring", 11)

    def test_catalog_rejects_relabelled_channel_and_swapped_axis(self):
        from scripts.p1_quote import listing_type

        records = list(p1.rows(p1.P1/"catalog.csv"))
        self.assertEqual([listing_type(r) for r in records].count("same MPN"), 7)
        x, = (r for r in records if r["mpn"] == "TMAG5273A2QDBVR")
        y, = (r for r in records if r["mpn"] == "TMAG5273B2QDBVR")
        for bad in (dict(x, second_link=x["link"]), dict(x, second_supplier=x["supplier"]),
                    dict(x, second_mpn=y["mpn"], second_link=y["second_link"]),
                    dict(y, item=x["item"])):
            with self.assertRaises(ValueError):
                listing_type(bad)

    def test_bench_harness_replaces_allowance_and_counts_both_ends(self):
        from scripts.p1_quote import catalog, connectors
        fixture = {r["mpn"]: r for r in connectors("fixture", 1)}
        self.assertEqual(fixture["FE-ADT-331"]["required"], 2)
        self.assertEqual(fixture["FE-ADT-333"]["required"], 1)
        self.assertEqual(fixture["FE-ADT-331"]["usd_each"], Decimal(".98"))
        self.assertEqual(fixture["SYM-001T-P0.6(N)"]["priced_above_demand"], "yes")
        pen = {r["mpn"]: r for r in connectors("pen", 10)}
        self.assertEqual(pen["FE-ADT-331"]["required"], 20)
        self.assertEqual(pen["FE-ADT-331"]["usd_each"], Decimal(".86"))
        self.assertEqual(pen["SYM-001T-P0.6(N)"]["required"], 100)
        self.assertEqual(pen["SHF-001T-0.8BS"]["required"], 80)
        self.assertEqual(pen["SYF-001T-P0.6"]["required"], 20)
        ten, _ = catalog("ring", 10)
        self.assertEqual(ten["mixed_fitted_per_unit_usd"] - ten["harness_target_usd"] + ten["j1_j2_usd"],
                         Decimal("10.0258"))
        self.assertEqual(ten["mixed_with_connectors_before_wire_per_unit_usd"], Decimal("11.6458"))

    def test_switch_alternatives_are_exclusive_and_wire_covers_branches(self):
        from scripts.p1_quote import catalog
        from scripts.p1_review import harness

        with tempfile.TemporaryDirectory() as tmp:
            harness(Path(tmp), p1.population())
            cuts = list(p1.rows(Path(tmp)/"lead-check.csv"))
            self.assertEqual(len(list(p1.rows(Path(tmp)/"continuity.csv"))), 27)
        for name, mm in dict(ring=2300, puck=2300, fixture=3300, pen=4320).items():
            row, _ = catalog(name, 1)
            self.assertEqual(sum(int(c["cores"])*int(c["copies"])*int(c["example_mm_each"])
                                 for c in cuts if c["form"] == name), mm)
            self.assertEqual(row["example_conductor_mm"], mm)
            self.assertEqual(row["example_wire_usd"], Decimal(".0002")*mm)
            self.assertGreater(row["panel_and_wire_batch_usd"], row["panel_and_wire_per_unit_usd"])
        self.assertTrue(all(c["measured_mm_each"] == "" for c in cuts))
        single, _ = catalog("ring", 1)
        self.assertEqual(single["panel_connectors_usd"] - single["j1_j2_usd"], Decimal("0.34"))
        self.assertEqual(single["panel_and_wire_per_unit_usd"], Decimal("11.3408"))
        self.assertEqual(single["panel_and_wire_batch_usd"], Decimal("23.4885"))
        self.assertEqual(single["panel_margin_usd"], Decimal("3.6592"))
        self.assertEqual(single["inline_margin_usd"], Decimal("2.1092"))
        self.assertEqual(single["panel_and_wire_radio_reference_per_unit_usd"], Decimal("9.8808"))
        ten, _ = catalog("pen", 10)
        self.assertEqual(ten["panel_connectors_usd"] - ten["j1_j2_usd"], Decimal("0.68"))
        self.assertEqual(ten["panel_and_wire_per_unit_usd"], Decimal("17.3419"))

    def test_singles_tradeoff_matches_every_subset_at_each_budget(self):
        from itertools import product
        from scripts import p1_quote as q

        one, details = q.catalog("ring", 1)
        self.assertEqual(one["panel_kit_pack_limit_usd"], Decimal("6.8592"))
        self.assertEqual(one["inline_kit_pack_limit_usd"], Decimal("5.3092"))
        self.assertEqual(one["panel_same_mpn_per_unit_usd"], Decimal("12.1617"))
        self.assertEqual(one["panel_same_mpn_batch_usd"], Decimal("21.1930"))
        self.assertEqual(one["same_mpn_batch_saving_usd"], Decimal("2.2955"))
        ten, _ = q.catalog("ring", 10)
        self.assertEqual(ten["panel_kit_pack_limit_usd"], Decimal("7.3742"))
        self.assertEqual(ten["same_mpn_batch_saving_usd"], 0)
        self.assertEqual(ten["same_mpn_to_digikey"], "")
        self.assertEqual(q.catalog("pen", 1)[0]["kit_allowance_usd"], 0)
        self.assertEqual(q.catalog("fixture", 1)[0]["pack_allowance_usd"], 0)
        # All candidate pairs in 0.0001 USD, independently from the one-unit lists.
        # AO3401A costs more in singles even before shipping.
        prices = [(1593, 3235), (938, 4110), (3152, 1040), (561, 2795),
                  (743, 4285), (565, 3575), (657, 3915)]
        possible = [(sum(cost*x for (cost, _), x in zip(prices, mask)),
                     sum(saved*x for (_, saved), x in zip(prices, mask)))
                    for mask in product([0, 1], repeat=len(prices))]
        choices = q.single_options(details, q.connectors("ring", 1))
        for threshold, _ in possible:
            expected = max(gain for cost, gain in possible if cost <= threshold)
            eligible = [(d, s, codes) for d, s, codes in choices if d*10000 <= threshold]
            self.assertEqual(eligible[-1][1]*10000, expected)
        self.assertFalse(any("AO3401A" in codes or "CL21" in codes for _, _, codes in choices))

    def test_only_matching_housings_with_both_rates(self):
        from scripts.p1_quote import housing_price
        rows = list(p1.rows(p1.P1/"connectors.csv"))
        self.assertEqual(housing_price(rows[0], 1), Decimal(".14"))
        self.assertEqual(housing_price(rows[0], 10), Decimal(".121"))
        for case in (dict(rows[0], other_listing=rows[1]["other_listing"]),
                     dict(rows[1], other_usd_ten=""), dict(rows[2], other_usd_one="0.05")):
            with self.assertRaises(ValueError):
                housing_price(case, 1)

    def test_reject_incomplete_or_stale_quotes(self):
        for bad in (self.items[1:], self.items + self.items[:1]):
            with self.assertRaises(ValueError):
                self.quote(bad)
        for key, value in (("unit_usd", "NaN"), ("unit_usd", "0"), ("minimum", "-3"),
                           ("required", "0"), ("quote_reference", ""), ("alternate_source", "local A"),
                           ("quoted_on", "2500-01-01"), ("multiple", "0"), ("form", "ring")):
            with self.subTest(key=key), self.assertRaises(ValueError):
                self.quote([dict(self.items[0], **{key: value})] + self.items[1:])


class EngineeringControls(unittest.TestCase):
    def test_printed_centroid_and_tipping_edge(self):
        import struct
        from scripts.p1_fixture import inspect_mesh, support_margin

        # Offset unit tetrahedron. The signed volume integral must not depend
        # on whether the arbitrary coordinate origin lies inside the part.
        a, b, c, d = (4, -2, 0), (5, -2, 0), (4, -1, 0), (4, -2, 1)
        faces = [(a, c, b), (a, b, d), (a, d, c), (b, c, d)]
        data = bytes(80) + struct.pack("<I", 4)
        for p, q, r in faces:
            data += struct.pack("<12fH", 0, 0, 0, *p, *q, *r, 0)
        _, volume, _, _, center = inspect_mesh(data)
        self.assertAlmostEqual(volume, 1/6)
        for value, expect in zip(center, (4.25, -1.75, .25)):
            self.assertAlmostEqual(value, expect)
        short = [(-15, -14), (25, -14), (25, 14), (-15, 14)]
        long = [(-15, -64), (25, -64), *short[2:]]
        self.assertAlmostEqual(support_margin(3.28, -16.79, short), -2.79)
        self.assertAlmostEqual(support_margin(3.49, -20.02, long), 18.49)
        self.assertAlmostEqual(support_margin(0, -64, long), 0)

    def test_cylinder_matches_on_axis_result(self):
        from scripts.p1_limits import cylinder_gains
        for gap in (1.78, 2.78, 4.53, 5.53):
            for r, length in ((2, 2), (1.975, 2.05), (2.025, 1.95)):
                upper = gap+length
                closed_form = .25*(upper/math.hypot(upper, r)-gap/math.hypot(gap, r))
                for gain in cylinder_gains(gap, 0, r, length):
                    self.assertAlmostEqual(gain, closed_form, places=12)
                for a, b in zip(cylinder_gains(gap, 1, r, length),
                                cylinder_gains(gap, 1, r, length, 512)):
                    self.assertAlmostEqual(a, b, places=12)
        with self.assertRaises(ValueError):
            cylinder_gains(2.78, 2)

    def test_hall_placement_and_gap_sensitivity(self):
        from scripts.p1_limits import field_screen
        dims = dict(gap=1.25, magnet_face_to_hall=2.78, hall_x=4.88, hall_y=4.5, hall_depth=.73)
        screen = {(row["gap_mm"], row["radial_offset_mm"]): row for row in field_screen(dims)}
        for gap, offset, result in ((1.25, 0, "inside"), (1.25, .6, "inside"),
                                    (1.5, .6, "outside"), (4, 0, "outside")):
            self.assertEqual(screen[gap, offset]["field_screen"], result)
        with self.assertRaisesRegex(ValueError, "active Hall"):
            list(field_screen(dict(dims, hall_x=5, hall_y=4.1)))

    def test_dome_face_and_paddle_rest(self):
        from scripts.p1_fixture import check_actuator
        dims = dict(dome_diameter=5.3, dome_tip=1.20, remote_arm=24, remote_hub_radius=3.6,
                    remote_dome_projection=4.12, travel=.30, remote_lift_deg=.733034,
                    remote_tip_shift=.0968017, contact_pcb=1, dome_stack=.33, dome_stop_gap=.03,
                    contact_vent=.41, dome_striker=.57, press_striker=1.57)
        check_actuator(dims)
        for bad in (dict(dome_tip=2), dict(dome_tip=1.326), dict(remote_tip_shift=.05),
                    dict(remote_lift_deg=math.degrees(math.asin(.3/24))), dict(travel=.32),
                    dict(contact_pcb=1.1), dict(contact_pcb=.9), dict(contact_vent=.50),
                    dict(dome_striker=.60), dict(press_striker=1.59), dict(remote_dome_projection=4.0),
                    dict(dome_stack=.30), dict(dome_stop_gap=.04)):
            with self.subTest(change=bad), self.assertRaises(ValueError):
                check_actuator(dims | bad)

    def test_remote_resistance_and_leakage(self):
        from scripts.p1_limits import switch_limits
        margins = switch_limits()
        current = "Switch minimum closed current at 3 V (uA)"
        self.assertAlmostEqual(margins[current], 115.0, delta=.1)
        self.assertLess(switch_limits(contact_ohm=2000)[current], margins[current])
        low = "Switch LOW margin at 3 V (mV)"
        self.assertAlmostEqual(margins[low], 363.3, delta=.1)
        self.assertAlmostEqual(switch_limits(pull_ohm=22500)[low], 73.4, delta=.1)
        self.assertAlmostEqual(margins["Switch HIGH margin at 3 V (mV)"], 675.5, delta=.1)
        rise = "Switch lumped rise to HIGH from ground (us)"
        self.assertTrue(78 < margins[rise] < 80)
        self.assertGreater(switch_limits(cable_pf=4000)[rise], margins[rise])
        for case in (dict(contact_ohm=5100), dict(contact_ohm=1500, pull_ohm=22500), dict(leakage_ua=30),
                     dict(pull_ohm=10000), dict(cable_pf=math.nan)):
            with self.subTest(case=case), self.assertRaises(ValueError):
                switch_limits(**case)

    def test_startup_adc_and_bus(self):
        from scripts.p1_limits import limits
        parts = p1.population()
        self.assertGreater(len(limits(parts)), 9)
        for params in (dict(cutoff_mv=3600), dict(settle_ms=80), dict(leakage_na=200)):
            with self.assertRaises(ValueError):
                limits(parts, **params)
        parts["axis"]["R1"]["value"] = "2k2"
        with self.assertRaises(ValueError):
            limits(parts)

    def test_harness_polarity_and_vent(self):
        data = {"J1": [("1", 4, -11.4, 1.2, 1.8), ("2", 6, -11.4, 1.2, 1.8)]}
        p1.check_tails("contact", data)
        data["J1"][0] = ("1", 6, -11.4, 1.2, 1.8)
        with self.assertRaisesRegex(ValueError, "tail"):
            p1.check_tails("contact", data)
        hole = ET.fromstring('<Hole diameter=".410" platingStatus="PLATED" x="5" y="-5"/>')
        p1.check_bores("contact", [hole], {})
        for holes in ([], [hole, hole]):
            with self.assertRaises(ValueError):
                p1.check_bores("contact", holes, {})
        hole.set("diameter", ".45")
        with self.assertRaises(ValueError):
            p1.check_bores("contact", [hole], {})

    def test_wrong_assigned_copper_net(self):
        layer = ET.fromstring('<Board><LayerFeature layerRef="F.Cu"><Set net="/CLK"><Pad>'
                              '<PinRef componentRef="U1" pin="1"/></Pad></Set></LayerFeature></Board>')
        self.assertEqual(len(list(p1.board_pads(layer, "F.Cu", {("U1", "1"): "CLK"}))), 1)
        with self.assertRaisesRegex(ValueError, "PCB net"):
            list(p1.board_pads(layer, "F.Cu", {("U1", "1"): "DAT"}))


class OpticsEvidence(unittest.TestCase):
    @staticmethod
    def example():
        # Synthetic, not measurements of the kit. The hypothetical focus range
        # has 0.05 mm each side of 2.45 after intersecting the project range.
        from scripts.p1_optics import features, HEIGHTS
        samples = dict(zip(HEIGHTS, [(.98, 1.02), (.95, 1.05), (5.99, 6.01),
                                    (.49, .51), (4.04, 4.06), (2.3, 2.5)]))
        for name, kind, x, y, dia in features():
            size = (28, 8.484) if dia is None else (3, 3) if kind == "circle" else (.46, .25)
            samples[name] = (x, y, *size, .05)
        return samples

    def test_corner_relief_lead_splay_post_offset_and_focus(self):
        from scripts.p1_optics import margins, window_gap
        self.assertAlmostEqual(window_gap(18.95, 10, 28, 8.484), .25/math.sqrt(2))
        self.assertAlmostEqual(window_gap(18.95, 10, 27, 8.484), .35)
        good = self.example()
        self.assertAlmostEqual(min(dict(margins(good)).values()), .02)
        for change in [{"U1.1": (14, 16.40, .46, .25, .001)}, {"window": (18.95, 10, 28, 8.484, .18)},
                       {"post 1": (42.11, 2.456, 3, 3, .04)}, {"kit PCB range": (1., 1.1)},
                       {"compressed glide and shims": (.45, .55)}, {"kit focus range": (2.1, 2.39)}]:
            with self.subTest(change=change):
                self.assertLess(min(dict(margins(good | change)).values()), 0)
        for change in [{"post 2": (42.01, 17.544, 3, 3.1, .05)}, {"finished PCB": (.86, .91)},
                       {"J2.1": (43.15, 8.80, .35, .25, 0)}, {"kit PCB range": (1., 1.)}]:
            with self.assertRaises(ValueError):
                list(margins(good | change))

    def test_no_release_from_a_blank_partial_or_moved_template(self):
        import csv
        from scripts.p1_optics import blanks, measurements, template, margins
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            template(folder)
            with self.assertRaises(ValueError):
                measurements(folder)
            with self.assertRaises(FileExistsError):
                template(folder)
            samples = self.example()
            for filename, fields, records in blanks():
                with (folder/filename).open("w", newline="") as stream:
                    writer = csv.writer(stream)
                    writer.writerow(fields)
                    for record in records:
                        writer.writerow([*record, *(f"{v:.6f}" for v in samples[record[0]]), "synthetic"])
            self.assertEqual(len(dict(margins(measurements(folder)))), 17)
            sheet = folder/"LIGHT-xy.csv"
            data = sheet.read_text()
            for damaged in (data.replace("U1.1", "U1.2"), data.replace("16.172,", "16.173,"),
                            data.replace(".050000", ".0e-4"), data.replace("synthetic", ""),
                            data[:data.index("post 1")]):
                sheet.write_text(damaged)
                with self.assertRaises(ValueError):
                    measurements(folder)


class ServiceEvidence(unittest.TestCase):
    @staticmethod
    def capture(head, edit=None, test="inspect", **options):
        from io import BytesIO
        from scripts.p1_trace import describe
        packet = BytesIO(b"boot noise\r\n")
        for index in range(61):
            status = (index % 8) * 32 + 1
            if head == "light":
                row = [0, index, 500+index*4, 4000, 0, 0, 0, 0, 0, 53] + [0]*10
            else:
                angle = (index*96+96) % 5760
                radians = math.radians(angle/16)
                row = [1 if head == "x" else 2, index, 500+index*6, 4000,
                       0, 0, 0, 4 if index else 0, 0, 255,
                       round(12345*math.cos(radians)), round(12345*math.sin(radians)), angle, status, 16]
                row += [0]*5 if head == "x" else [0, -9000, 100, status, 16]
            if edit:
                edit(index, row)
            packet.write(("I (42) bench: P1T1," + ",".join(map(str, row)) + "\r\n").encode())
        packet.seek(0)
        return describe(packet, head, test, **options)

    def test_turn_and_interleaved_release(self):
        for head in ("x", "xy"):
            result = self.capture(head, test="x+")
            self.assertFalse(result["issues"])
            self.assertEqual(result["net_counts"], [240, 0])
            self.assertTrue(self.capture(head, test="x-")["issues"])
        self.assertFalse(self.capture("light", test="idle")["issues"])
        click = lambda i, row: row.__setitem__(4, int(30 <= i <= 40))
        self.assertFalse(self.capture("light", click, "primary")["issues"])
        self.assertTrue(self.capture("light", click, "idle")["issues"])

    def test_optical_direction_and_mirror(self):
        for direction, x, y in (("x+", 0, -1), ("x-", 0, 1), ("y+", -1, 0), ("y-", 1, 0)):
            def stroke(i, row):
                row[7:9] = [-y, -x]
                row[10:12] = [x, y]
                row[13] = 128
            self.assertFalse(self.capture("light", stroke, direction)["issues"])

        def mirror(i, row):
            row[7] = row[11] = 1
            row[13] = 128
        self.assertIn("default optical mapping", self.capture("light", mirror, "x+")["issues"])
        self.assertIn("suspect optical motion byte", self.capture(
            "light", lambda i, row: row.__setitem__(13, 0x88), "idle")["issues"])

    def test_counter_angle_supply_status_and_line_failures(self):
        for column, value in ((3, 3650), (4, 1), (5, 1), (6, 3), (7, 50), (10, 0),
                              (12, 5), (13, 0x11), (14, 1), (18, 0x61)):
            def change(i, row):
                if i == 60:
                    row[column] = value
            with self.subTest(column=column):
                self.assertTrue(self.capture("xy", change)["issues"])
        with self.assertRaisesRegex(ValueError, "lost UART"):
            self.capture("light", lambda i, row: row.__setitem__(1, i+1))
        with self.assertRaisesRegex(ValueError, "incomplete"):
            self.capture("light", lambda i, row: row.pop())

    def test_incoherent_field_and_reversed_shaft(self):
        def skew(i, row):
            if i == 9:
                row[10], row[11] = row[11], -row[10]
        result = self.capture("xy", skew)
        self.assertIn("field vector and angle disagree", result["issues"])
        self.assertAlmostEqual(90, result["angle_field_residual_deg"][0], delta=.01)
        def reflect(i, row):
            row[11] *= -1
        self.assertFalse(self.capture("xy", reflect)["issues"])

    def test_known_distance_and_direction(self):
        opts = dict(move=(-6*math.pi, 0), sleeves=(6, 6), directions=(-1, 1), tolerance=.1)
        result = self.capture("xy", test="stroke", **opts)
        self.assertFalse(result["issues"])
        self.assertEqual(result["stroke"]["expected_counts"], [240, 0])
        self.assertAlmostEqual(result["stroke"]["endpoint_error_mm"], 0.)
        for change in (dict(move=(0, 20)), dict(directions=(1, 1)), dict(move=(-20, 0))):
            self.assertTrue(self.capture("xy", test="stroke", **(opts | change))["issues"])
        for change in (dict(tolerance=math.nan), dict(move=(0, 0)), dict(sleeves=(6, 0)),
                       dict(directions=(0, 1)), dict(directions=None)):
            with self.assertRaises(ValueError):
                self.capture("xy", test="stroke", **(opts | change))
        with self.assertRaises(ValueError):
            self.capture("x", test="stroke", **opts)

    def test_placement_filter(self):
        from scripts.p1_review import classify
        for board in ("core", "light", "axis", "contact"):
            group = p1.population()[board]
            raw = [dict(Ref=r, Val=p["value"], Package=p["footprint"], Side="top", Rot="0")
                   for r, p in group.items()]
            placed = classify(board, group, raw, "axis-Y" if board == "axis" else board)
            smt = {p["Val"] for p in placed if p["Operation"] == "SMT review"}
            if board == "core":
                ops = {p["Ref"]: p["Operation"] for p in placed}
                self.assertEqual("bare service pads", ops["J4"])
                self.assertEqual({"J1", "J2", "J3"}, {r for r, op in ops.items() if op == "solder wires by hand"})
                self.assertEqual(25, list(ops.values()).count("SMT review"))
            if board == "light":
                self.assertNotIn(group["U1"]["value"], smt)
                self.assertEqual({p["Ref"] for p in placed if p["Side"] == "top" and
                                  p["Operation"] == "top through-hole by hand"}, {"U1", "J2"})
            if board == "axis":
                self.assertIn("TMAG5273B2QDBVR", smt)
                self.assertNotIn("TMAG5273A2QDBVR", smt)
            if board == "contact":
                self.assertFalse(smt)
            with self.assertRaisesRegex(ValueError, "missing"):
                classify(board, group, raw[1:], board)
