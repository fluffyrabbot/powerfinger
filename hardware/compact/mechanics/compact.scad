// SPDX-License-Identifier: CERN-OHL-S-2.0
// PowerFinger C2. Engineering models only. No person, cell or fabrication release.
// Millimetres. Z=0 is the desk. +Y points away from the user. Pick a form and part.
form = "puck";       // [puck,ring,pen]
part = "assembled";
key_layer = "base";  // [base,poles,spacer,bridge,cover,tail,target] with part="pattern"
finger = 18;         // fitted diameter including soft liner, 14 to 26
ring_angle = 30;     // fitted degrees above desk, 20 to 40
pen_angle = 50;      // fixed nose angle, 30 to 70
grip = 16;           // outer diameter of split sleeve, 13 to 24
tail_relief = .60;   // radial cut between pen bands, 0 for straight control
seated = true;
explode = 0;
detail = 80;

$fn = detail;
porcelain = "#edece4";
graphite = "#243438";
ink = "#19534f";
mist = "#aad6c4";
accent = "#ed8d55";
board_color = "#086656";
copper = "#d19a3f";
metal = "#b7b9b6";
include <boards.scad>
include <primary.scad>
include <optics.scad>
include <puck.scad>
include <pen.scad>
include <ring.scad>
include <service.scad>

assert(finger>=14 && finger<=26 && ring_angle>=20 && ring_angle<=40);
assert(grip>=13 && grip<=24 && pen_angle>=30 && pen_angle<=70);
assert(tail_relief>=0 && tail_relief<=.60);
assert(form=="ring" || form=="pen" || form=="puck");

module show(part) {
    if (part=="assembled" || part=="stance") {
        if (form=="puck") puck_view();
        if (form=="pen") pen_view();
        if (form=="ring") ring_view();
    } else if (part=="bezel") bezel();
    else if (part=="rim") translate([0,0,lift_mm(seated)]) traveller();
    else if (part=="film") translate([0,0,lift_mm(seated)]) wear_ring();
    else if (part=="dots") return_pads(seated);
    else if (part=="bridge") bridge(seated);
    else if (part=="slider") sliding_parts(seated);
    else if (part=="window") nose_check();
    else if (part=="pattern") key_pattern(key_layer,key_len());
    else if (part=="tip") head_board();
    else if (part=="socket") socket_wall();
    else if (part=="shims") {
        if (form=="puck") puck_shims();
        if (form=="ring") ring_shims();
        if (form=="pen") head_liner();
    }
    else if (form=="puck") {
        if (part=="housing") puck_cup();
        else if (part=="lid") puck_lid();
        else if (part=="tray") puck_tray();
        else if (part=="feet") puck_feet();
        else if (part=="board") puck_board();
        else if (part=="cell") puck_cell();
        else if (part=="antenna") puck_rf();
        else if (part=="button") puck_primary();
        else if (part=="leads") puck_harness();
        else assert(false,str("Unknown puck part ",part));
    } else if (form=="pen") {
        if (part=="housing") pen_half(-1);
        else if (part=="lid") pen_half(1);
        else if (part=="board") pen_board();
        else if (part=="cell") pen_cell();
        else if (part=="antenna") pen_rf();
        else if (part=="button") pen_primary();
        else if (part=="leads") pen_harness();
        else if (part=="sleeve") pen_sleeve();
        else if (part=="bands") pen_bands();
        else assert(false,str("Unknown pen part ",part));
    } else if (form=="ring") {
        if (part=="housing") deck() ring_cup();
        else if (part=="lid") deck() ring_lid();
        else if (part=="tray") deck() ring_tray();
        else if (part=="shoe") ring_base();
        else if (part=="seat") ring_seat();
        else if (part=="liner") ring_liner();
        else if (part=="feet") ring_feet();
        else if (part=="board") ring_board();
        else if (part=="cell") ring_cell();
        else if (part=="antenna") ring_rf();
        else if (part=="button") ring_primary();
        else if (part=="leads") ring_harness();
        else if (part=="strap") for (s=[-1,1]) ring_band(s);
        else if (part=="peel") ring_band(-1);
        else if (part=="hinge") ring_band(1);
        else if (part=="gauge") finger_gauge();
        else assert(false,str("Unknown ring part ",part));
    } else assert(false,str("Unknown form or part ",part));
}

// Instrument assemblies with keep-clear volumes. The separate witness cube
// gives an empty intersection a measurable result. Its position is outside
// every form including the 26 mm finger gauge and the entire sloping pen.
probe_shift = 0;
parts = concat(["bezel","rim","film","dots","bridge","board","housing","lid","shims",
                "cell","button","leads","window","antenna"],
               form=="puck" ? ["feet","tray"] :
               form=="ring" ? ["tip","shoe","seat","feet","tray","strap","gauge","liner"] :
               ["tip","socket","bands","sleeve"]);
module test_item(k) {
    if (k=="window") translate([probe_shift,0,0]) nose_check();
    else show(k);
}
module clash_check() {
    translate([-51,0,0]) cube(1);
    for (i=[0:len(parts)-2]) intersection() {
        test_item(parts[i]);
        union() for (j=[i+1:len(parts)-1]) test_item(parts[j]);
    }
}

// A glide can clear the aperture but still lack a bonding surface. Check the
// complete adhesive footprint, including a placement allowance, inside the shell.
foot_margin = .10;
module foot_check() {
    assert(form!="pen");
    translate([-51,0,0]) cube(1);
    difference() {
        translate([0,0,.255]) linear_extrude(.10) offset(r=foot_margin)
            projection() show("feet");
        if (form=="ring") ring_base(); else puck_cup();
    }
}
if (part=="loom") show("leads");
else if (part=="feet_check") foot_check();
else if (part=="check") clash_check();
else if (part=="insert") insert_checks();
else show(part);
