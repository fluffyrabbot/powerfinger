# SPDX-License-Identifier: MIT
"""Local plot fault injection for the two-sided C2 point. Requires the optional CAM tools."""
from contextlib import redirect_stdout
from importlib.util import find_spec
import io
from pathlib import Path
import re
import shutil
import tempfile
import unittest

from scripts import check_compact as design


@unittest.skipUnless(find_spec("gerbonara") and find_spec("shapely") and shutil.which("kicad-cli"),
                     "install the optional CAM libraries and KiCad")
class CompactPlots(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        from scripts import compact_cam as cam
        cls.cam = cam
        tmp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(tmp.cleanup)
        cls.root = Path(tmp.name)
        cls.group = design.population()["tip"]
        base = design.BASE/"tip"/"tip"
        design.export(cls.root/"tip.xml", "sch", "export", "netlist", "--format", "kicadxml",
                      base.with_suffix(".kicad_sch"))
        design.export(cls.root/"tip-ipc.xml", "pcb", "export", "ipc2581", "--version", "C",
                      "--units", "mm", base.with_suffix(".kicad_pcb"))
        cam.plot(cls.root/"tip", cls.root, "tip")

    def mutate(self, suffix, before, after):
        file, = (self.root/"tip").glob("*"+suffix)
        data = file.read_bytes()
        self.addCleanup(file.write_bytes, data)
        self.assertIn(before, data)
        file.write_bytes(data.replace(before, after, 1))

    def read_plot(self):
        with redirect_stdout(io.StringIO()):
            result, _ = self.cam.inspect_board(self.root, "tip", self.group)
        return result["stats"]

    def test_clean(self):
        stats = self.read_plot()
        self.assertEqual(26, stats["net_endpoints"])
        self.assertEqual(27, stats["samples"])
        self.assertGreater(stats["sampled_bridge_min_per_land_mm2"], .3)
        self.assertGreater(stats["min_via_to_mask_opening_mm"], .1)

    def test_bare_board_plan(self):
        with redirect_stdout(io.StringIO()):
            _, (bounds, _, points, _) = self.cam.inspect_board(self.root, "tip", self.group)
        pads, pairs = self.cam.witnesses("tip", bounds, points)
        by_name = {row["pad"]: row for row in pads}
        self.assertEqual(len(by_name), 26)
        self.assertEqual(by_name["SW1.1"]["side"], "B")
        for row in pads:
            x = row["front_view_right_mm"]
            self.assertAlmostEqual(row["face_view_right_mm"], 9-x if row["side"] == "B" else x)
            if row["same_net_anchor"]:
                anchor = by_name[row["same_net_anchor"]]
                self.assertEqual(anchor["net"], row["net"])
                self.assertFalse(anchor["same_net_anchor"])
        nets = set(row["net"] for row in pads)
        self.assertEqual(len(pairs), len(nets)*(len(nets)-1)//2)
        self.assertTrue(all(row["result"] == "unmeasured" for row in pads+pairs))
        for row in pairs:
            self.assertNotEqual(row["net_a"], row["net_b"])
            for end in ("a", "b"):
                self.assertEqual(by_name[row["pad_"+end]]["net"], row["net_"+end])

    def test_plugged_switch_gap(self):
        self.mutate(".gbl", b"M02*", b"D10*\nX50000000Y-52950000D03*\nM02*")
        with self.assertRaisesRegex(ValueError, "short"):
            self.read_plot()

    def test_stencil_pastes_the_switch(self):
        self.mutate(".gbp", b"M02*", b"D10*\nX50675000Y-52950000D03*\nM02*")
        with self.assertRaisesRegex(ValueError, "stencil"):
            self.read_plot()

    def test_back_pin_shift(self):
        self.mutate(".gbl", b"X48800000Y-48985000D03*", b"X48700000Y-48985000D03*")
        with self.assertRaisesRegex(ValueError, "plotted pins moved"):
            self.read_plot()

    def test_profile_radius_changed(self):
        self.mutate(".gm1", b"X54500000Y-50000000D02*", b"X54400000Y-50000000D02*")
        with self.assertRaisesRegex(ValueError, "half circles"):
            self.read_plot()

    def test_via_diameter_changed(self):
        self.mutate("-PTH.drl", b"C0.300", b"C0.200")
        with self.assertRaisesRegex(ValueError, "plotted drill"):
            self.read_plot()

    def test_unconnected_test_point_cannot_be_routed(self):
        # Extend existing U5.4 (GND) into pad 9. Copper remains connected and
        # no other net is shorted, so only the isolated-site test should trip.
        data, = (self.root/"tip").glob("*.gbl")
        aperture = re.search(rb"%ADD(\d+)C,0\.160000\*%", data.read_bytes())
        self.assertIsNotNone(aperture)
        line = b"D"+aperture[1]+b"*\nX51200000Y-48985000D02*\nX51100000Y-50000000D01*\n"
        self.mutate(".gbl", b"M02*", line+b"M02*")
        with self.assertRaisesRegex(ValueError, "factory test"):
            self.read_plot()
