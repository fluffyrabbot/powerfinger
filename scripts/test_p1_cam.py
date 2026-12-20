# SPDX-License-Identifier: MIT
"""Mutation tests with real plots. Run explicitly in the optional local CAM environment."""
from contextlib import redirect_stdout
from importlib.util import find_spec
import io
from pathlib import Path
import shutil
import tempfile
import unittest

from scripts import check_p1, p1_review


@unittest.skipUnless(find_spec("gerbonara") and find_spec("shapely") and shutil.which("kicad-cli"),
                     "needs the optional P1 CAM environment and KiCad")
class PlotTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        from scripts import p1_cam
        cls.cam = p1_cam
        tmp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(tmp.cleanup)
        cls.root = Path(tmp.name)
        cls.parts = check_p1.population()["contact"]
        base = check_p1.SOURCES["contact"]
        check_p1.export(cls.root/"contact.xml", "sch", "export", "netlist", "--format", "kicadxml",
                        base.with_suffix(".kicad_sch"))
        check_p1.export(cls.root/"contact-ipc.xml", "pcb", "export", "ipc2581", "--version", "C",
                        "--units", "mm", base.with_suffix(".kicad_pcb"))
        p1_review.board(cls.root, "contact", cls.parts)

    def mutate(self, suffix, before, after):
        path, = (self.root/"contact"/"plots").glob("*"+suffix)
        original = path.read_text()
        self.assertIn(before, original)
        path.write_text(original.replace(before, after))
        self.addCleanup(path.write_text, original)

    def audit(self):
        with redirect_stdout(io.StringIO()):
            return self.cam.audit(self.root, self.root, "contact", self.parts)[0]

    def test_good_even_if_gerber_net_names_lie(self):
        self.mutate(".gtl", "%TO.N,/KEY_EXT*%", "%TO.N,/GND*%")
        self.assertEqual(self.audit()["net_endpoints"], 4)

    def test_contact_vent_is_distinct_from_tented_vias(self):
        values = self.audit()
        self.assertEqual(values["min_bore_gap_mm"], 2.75)
        self.assertEqual(values["min_via_to_other_net_mm"], .3505)
        self.assertEqual(values["min_pad_bore_to_other_net_mm"], 1.0105)
        self.assertEqual(values["min_via_to_mask_opening_mm"], .5351)
        self.assertEqual(values["min_outer_edge_mm"], .2805)

    def test_via_wall_exposure_on_either_side(self):
        box = self.cam.geo.box
        layers = [[("A", box(-1, -1, 1, 1))], [("B", box(2, -1, 4, 1))]]
        drills = [("A", 0, 0, .25), ("B", 3, 0, .25)]
        values = self.cam.bore_clearances(layers, drills, [[box(.25, 0, .5, 1)], []])
        self.assertEqual(values["min_via_to_mask_opening_mm"], .125)
        self.assertIsNone(values["min_pad_bore_to_other_net_mm"])
        for openings in ([[box(.12, 0, .5, 1)], []], [[], [box(.12, 0, .5, 1)]]):
            with self.assertRaisesRegex(ValueError, "mask opening over a via"):
                self.cam.bore_clearances(layers, drills, openings)

    def test_trace_break(self):
        self.mutate(".gtl", "X4000000Y-11400000D01*", "X4000000Y-9300000D01*")
        with self.assertRaisesRegex(ValueError, "plotted open"):
            self.audit()

    def test_bridge(self):
        self.mutate(".gtl", "X4000000Y-11400000D01*",
                    "X4000000Y-11400000D01*\nX6000000Y-11400000D01*")
        with self.assertRaisesRegex(ValueError, "short"):
            self.audit()

    def test_orphan(self):
        self.mutate(".gtl", "M02*", "D15*\nX5000000Y-6500000D03*\nM02*")
        with self.assertRaisesRegex(ValueError, "unidentified copper"):
            self.audit()

    def test_dome_gap_bridged_partway_by_ground(self):
        self.mutate(".gtl", "M02*", "D15*\nX5000000Y-7350000D02*\nX5000000Y-6700000D01*\nM02*")
        with self.assertRaisesRegex(ValueError, "copper in dome gap"):
            self.audit()

    def test_drill_shift(self):
        self.mutate("-PTH.drl", "X5.0Y-5.0", "X5.1Y-5.0")
        with self.assertRaisesRegex(ValueError, "drill locations"):
            self.audit()

    def test_lost_plating(self):
        self.mutate("-PTH.drl", "Plated,1,2,PTH", "NonPlated,1,2,NPTH")
        with self.assertRaisesRegex(ValueError, "plating"):
            self.audit()

    def test_mask_polarity(self):
        self.mutate(".gts", "FilePolarity,Negative", "FilePolarity,Positive")
        with self.assertRaisesRegex(ValueError, "layer function"):
            self.audit()

    def test_extra_mask_opening(self):
        self.mutate(".gts", "M02*", "%ADD19C,0.5*%\nD19*\nX8000000Y-1300000D03*\nM02*")
        with self.assertRaisesRegex(ValueError, "solder mask|silk over mask"):
            self.audit()

    def test_unapproved_stencil(self):
        self.mutate(".gtp", "M02*", "%ADD19C,0.5*%\nD19*\nX4000000Y-11400000D03*\nM02*")
        with self.assertRaisesRegex(ValueError, "paste geometry"):
            self.audit()

    def test_missing_optical_window_and_clip(self):
        directory = self.root / "optics"
        directory.mkdir()
        # Only the Gerber is needed for the independent outline check
        import subprocess
        subprocess.run(["kicad-cli", "pcb", "export", "gerbers", "-l", "Edge.Cuts", "-o",
                        str(directory)+"/", check_p1.SOURCES["light"].with_suffix(".kicad_pcb")],
                       check=True, capture_output=True, timeout=60)
        shape = self.cam.profile(directory, "light")
        self.assertFalse(shape.contains(self.cam.geo.Point(16, -10)))
        artwork, = directory.glob("*.gm1")
        full = artwork.read_text()
        start = full.index("X4600000Y-5858000D02*")
        end = full.index("X43636000Y-2456000D02*")
        artwork.write_text(full[:start]+full[end:])
        with self.assertRaisesRegex(ValueError, "edge plot"):
            self.cam.profile(directory, "light")
        artwork.write_text(full[:end]+full[full.index("X43636000Y-17544000D02*"):])
        with self.assertRaisesRegex(ValueError, "clip openings"):
            self.cam.profile(directory, "light")


@unittest.skipUnless(all(find_spec(k) for k in ("shapely", "numpy", "scipy")),
                     "needs the optional DC environment")
class CopperScreens(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        from scripts import p1_dc
        cls.dc = p1_dc

    def test_rectangular_strip_and_reciprocity(self):
        dc = self.dc
        layers = [[("A", dc.geo.box(0, -1, 4.05, 0))], []]
        grid, links, x, y = dc.mesh(layers, [], "A", .05, (4.05, 1))
        left, right = [grid[0, :, 0]], [grid[0, :, -1]]
        values, diag = dc.solve(dc.laplace(grid, links), left[0][0], [(left, right), (right, left)])
        self.assertEqual((len(x), len(y)), (81, 20))
        for r in values:
            self.assertAlmostEqual(r, 4*1.7241e-8/35e-6, places=12)
        self.assertEqual(diag["ignored_nodes"], 0)

    def test_barrel_between_layers(self):
        dc = self.dc
        hole = dc.geo.Point(.5, -.5).buffer(.125)
        metal = [("A", dc.geo.box(0, -1, 1, 0).difference(hole))]
        grid, links, _, _ = dc.mesh([metal, metal], [("A", .5, -.5, .25)], "A", .04, (1, 1))
        (a, b, _), = links
        pads = ([dc.np.array([a])], [dc.np.array([b])])
        result, _ = dc.solve(dc.laplace(grid, links), b, [pads])
        self.assertAlmostEqual(result[0], .0010975933, places=8)

    def test_severed_path(self):
        dc = self.dc
        metal = [("A", dc.geo.box(0, -1, 1, 0)), ("A", dc.geo.box(1.2, -1, 2, 0))]
        grid, links, x, y = dc.mesh([metal, []], [], "A", .05, (2, 1))
        pads = [dc.terminal(grid[0], x, y, [(cx, -.5)]) for cx in (.5, 1.5)]
        with self.assertRaisesRegex(ValueError, "open mesh"):
            dc.solve(dc.laplace(grid, links), pads[0][0][0], [pads])
        with self.assertRaisesRegex(ValueError, "missing copper"):
            dc.terminal(grid[0], x, y, [(1.1, -.5)])
