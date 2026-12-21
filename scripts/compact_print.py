#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Make full-size C2 paper checks from compact_fit.py meshes. Optional ReportLab and Shapely."""
import argparse
import json
from math import cos, radians, sin
from pathlib import Path
import struct

import reportlab
from reportlab.lib import pagesizes
from reportlab.lib.colors import HexColor
from reportlab.lib.units import mm
from reportlab.lib.utils import simpleSplit
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen.canvas import Canvas
from shapely import Polygon, get_parts, union_all


def project(root, form, axis):
    """Union front-facing triangles at a one micron coordinate grid."""
    triangles = []
    data = (root / f"{form}-assembled.stl").read_bytes()
    if not 84 <= len(data) <= 12500084 or 50*struct.unpack_from("<I", data, 80)[0] != len(data)-84:
        raise ValueError("bad binary STL length")
    for row in struct.iter_unpack("<12fH", data[84:]):
        a, b, c = [(row[i+axis[0]], row[i+axis[1]]) for i in (3, 6, 9)]
        if (b[0]-a[0])*(c[1]-a[1]) > (b[1]-a[1])*(c[0]-a[0]):
            triangles.append(Polygon((a, b, c)))
    shape = union_all(triangles, grid_size=.001)
    spans = json.loads((root / "fit.json").read_text())[form]["bounds_mm"]
    expected = [spans[i][end] for end in (0, 1) for i in axis]
    if shape.is_empty or any(abs(x-y) > .003 for x, y in zip(shape.bounds, expected)):
        raise ValueError(f"projection and checked mesh disagree for {form}")
    return shape


INK, TEAL, MINT = "#123640", "#08645F", "#D7EFE7"
DEEP, SOFT, ORANGE = "#485F65", "#B7CDCA", "#B43F19"


class Sheet:
    def __init__(self, output, size):
        fonts = Path(reportlab.__file__).parent / "fonts"
        for name, path in (("Plain", "Vera.ttf"), ("Heavy", "VeraBd.ttf")):
            pdfmetrics.registerFont(TTFont(name, str(fonts / path)))
        self.page = Canvas(str(output), pagesize=size, pageCompression=1, invariant=True)
        self.page.setTitle("PowerFinger C2 | Full-size fit check")
        self.page.setAuthor("PowerFinger")
        self.left = (size[0]/mm - 182)/2
        self.height = size[1]/mm

    def point(self, x, y):
        return (x+self.left)*mm, (self.height-y)*mm

    def text(self, x, y, words, pts=10, color=INK, bold=False, width=182):
        face = "Heavy" if bold else "Plain"
        self.page.setFillColor(HexColor(color))
        self.page.setFont(face, pts)
        for line in simpleSplit(words, face, pts, width*mm):
            if x + pdfmetrics.stringWidth(line, face, pts)/mm > 182.1:
                raise ValueError(f"text outside sheet: {line}")
            self.page.drawString(*self.point(x, y), line)
            y += pts*.47
        return y

    def line(self, x, y, xx, yy, color=SOFT, width=.23):
        self.page.setStrokeColor(HexColor(color))
        self.page.setLineWidth(width*mm)
        self.page.line(*self.point(x, y), *self.point(xx, yy))

    def circle(self, x, y, d, color, fill=False):
        self.page.setLineWidth(.23*mm)
        self.page.setStrokeColor(HexColor(color))
        self.page.setFillColor(HexColor(color))
        self.page.circle(*self.point(x, y), d*mm/2, stroke=1, fill=int(fill))

    def shape(self, shape, ox, oy):
        self.page.setFillColor(HexColor(MINT))
        self.page.setStrokeColor(HexColor(TEAL))
        self.page.setLineWidth(.22*mm)
        self.page.setLineJoin(1)
        path = self.page.beginPath()
        for polygon in get_parts(shape):
            # A stroke around sub-printable voids at coincident STL faces
            # exaggerates them. Preserve the full outside and real openings.
            for ring in [polygon.exterior, *(hole for hole in polygon.interiors
                                             if Polygon(hole).area > .04)]:
                for i, (x, y) in enumerate(ring.coords):
                    (path.lineTo if i else path.moveTo)(*self.point(ox+x, oy-y))
                path.close()
        self.page.drawPath(path, fill=1, stroke=1, fillMode=0)

    def header(self, number, title):
        self.text(0, 17, f"POWERFINGER     /     C2      •      FIT     {number} / 2", 9, TEAL, True)
        self.text(0, 31, title, 21, INK, True)
        self.text(0, 41, "Print at 100% or Actual size. Turn off Fit to page. Measure the line before using either sheet.", 10)
        self.text(132, 17, "50 mm check", 9, ORANGE, True)
        self.line(132, 25, 182, 25, INK, .45)
        for x in range(132, 183, 10):
            self.line(x, 22, x, 28 if x in (132, 182) else 25, INK)
        self.line(0, 47, 182, 47)

    def footer(self):
        self.line(0, 255, 182, 255)
        self.text(0, 262, "C2   /   PAPER ONLY     •     Unbuilt. Keep all pieces loose. No fitting to skin or powered tests.", 9, TEAL, True)
        self.text(0, 268, "Nominal CAD dimensions in mm     /     Hardware CERN-OHL-S-2.0     /     PowerFinger", 8, DEEP)
        self.page.showPage()


def draw(source, output, size):
    pen = project(source, "pen", (1, 2))
    ring = project(source, "ring", (1, 2))
    front = project(source, "ring", (0, 2))
    disc = project(source, "puck", (0, 1))
    side = project(source, "puck", (0, 2))
    sheet = Sheet(output, size)
    t, line, shape, dot = sheet.text, sheet.line, sheet.shape, sheet.circle
    sheet.header(1, "See the actual size")
    t(0, 57, "01   /   Pen", 13, TEAL, True)
    t(98, 57, "02   /   Ring", 13, TEAL, True)
    line(93, 54, 93, 212)
    shape(pen, 83, 169)
    line(4, 169, 90, 169, DEEP)
    a = radians(50)
    line(83, 169, 83, 163, ORANGE, .45)
    line(83, 163, 83-116*cos(a), 163-116*sin(a), TEAL)
    dot(83-34*cos(a)+8*sin(a), 163-34*sin(a)-8*cos(a), 2.2, ORANGE, True)
    t(0, 136, "50°", 12, TEAL, True)
    t(0, 143, "Fixed bend", 9, DEEP)
    t(0, 161, "11.4 mm nose", 9, INK, True)
    line(30, 160, 62, 160, SOFT)
    line(62, 160, 78, 166, SOFT)
    t(0, 181, "The point stays on the desk.", 11, INK, True)
    t(0, 190, "Try the 16 mm grip outline first. The radio section is up to 20 mm across, plus the bands. "
      "The dot shows the separate click surface.", 10, DEEP, width=85)
    shape(ring, 114, 114)
    shape(front, 161, 114)
    sheet.page.setDash(2, 2)
    dot(114, 114-18.15, 18, ORANGE)
    sheet.page.setDash()
    line(99, 114, 180, 114, DEEP)
    t(99, 121, "Side", 8, DEEP, True)
    t(148, 121, "Front", 8, DEEP, True)
    t(98, 130, "The dashed circle is an 18 mm finger pad at 30°. The click surface is 9.15 mm up. "
      f"The back rises to {ring.bounds[3]:.1f} mm above the desk.", 10, DEEP, width=83)
    line(98, 148, 182, 148)
    t(98, 159, "03   /   Puck", 13, TEAL, True)
    shape(disc, 116, 178)
    dot(116, 178, 7.2, ORANGE)
    shape(side, 161, 192)
    line(143, 192, 179, 192, DEEP)
    t(98, 201, "28 mm across and 15 mm high. The centre target marks the click area.", 10, DEEP, width=83)
    line(0, 217, 182, 217)
    t(0, 229, "Check reach before choosing a shape", 13, INK, True)
    t(0, 238, "Rest the sheet on the surface you use. Compare your natural grip, finger angle and space beside nearby fingers. "
      "Mark any edge that would force a reach, pinch or change of posture.", 11, DEEP, width=178)
    sheet.footer()

    sheet.header(2, "Compare the options")
    t(0, 58, "Pen   /   Which diameter feels possible?", 13, TEAL, True)
    t(0, 66, "Compare with a pen or grip you already find comfortable. These circles show the outside diameter.", 10, DEEP, width=180)
    for x, d in zip((13, 46, 81, 120, 161), (13, 16, 20, 24, 20.4)):
        dot(x, 89, d, TEAL)
        t(x-6, 108, f"{d:g}", 10, TEAL, True)
    t(0, 115, "Split grip sizes", 9, DEEP)
    t(140, 115, "Radio with band", 9, DEEP)
    line(0, 122, 182, 122)
    t(0, 133, "Ring   /   Leave room for the liner", 13, TEAL, True)
    t(0, 142, "Hold a finger beside the gauges without squeezing. Mark the closest diameter, including soft padding. "
      "Avoid closed paper loops. A circular gauge cannot predict pressure.", 10, DEEP, width=180)
    for x, d in zip((13, 46, 81, 120, 161), (14, 16, 18, 22, 26)):
        dot(x, 169, d, TEAL)
        t(x-3, 189, str(d), 10, TEAL, True)
    line(0, 196, 182, 196)
    t(0, 207, "Puck   /   Compare support and travel", 13, TEAL, True)
    shape(disc, 16, 230)
    dot(16, 230, 7.2, ORANGE)
    sheet.page.setDash(2, 2)
    dot(56, 230, 28, TEAL)
    sheet.page.setDash()
    line(16, 230, 56, 230, TEAL)
    t(30.6, 223, "40 mm", 8, TEAL, True)
    t(80, 219, "Point to both centres with your hand supported. Use a shorter distance if you prefer. "
      "Record your comfortable range and whether a separate switch would help.", 10, DEEP, width=99)
    t(80, 246, "Comfortable travel", 9, INK, True)
    line(118, 246, 163, 246, DEEP)
    t(166, 246, "mm", 9)
    sheet.footer()
    sheet.page.save()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("geometry", type=Path)
    parser.add_argument("pdf", type=Path)
    parser.add_argument("--a4", action="store_true")
    args = parser.parse_args()
    draw(args.geometry, args.pdf, pagesizes.A4 if args.a4 else pagesizes.LETTER)
