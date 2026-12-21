// SPDX-License-Identifier: CERN-OHL-S-2.0
// The small sliding rim is part of the device. It holds no sensor or radio.
// Desk Z0, +Y forward. The focus reference is the package face, pending data.
under = 4.20;
pad_z = under-contact_proud;
stroke = .30;
stop_z = 1.76;
lip_z = .78;
bezel_r = 5.70;
return_r = 4.00;
return_angle = [20,160,200,340];
cap_datum = 5.18;
takeup = .18; // compressed nominal. Select to measured stack, never over a cell.
board_pad = cap_datum-under-pcb_t;
cap_free = .60; // candidate free bridge including its backing
post_z = 3.685; // 0.480 seated gap to nominal SW1. Same overall point envelope.
assert(pad_z>post_z && pad_z<post_z+cap_free && post_z+cap_free-stroke<pad_z);
assert(board_pad>.01 && board_pad<=.28 && contact_proud>0 && contact_proud<=.07);
function lift_mm(on) = on ? 0 : -stroke;
module through(h, z=0) {
    // Clear both the emitter and the receiver. Corners are rounded inside the rim.
    soft_box([4.90,4.32,h],.56,z);
}
module guide_slot() {
    translate([0,-2.95,0]) slab([2.68,1.28,5.6]);
}
module spring_pockets(h, z) {
    for (a=return_angle)
        rotate([0,0,a]) translate([return_r,0,z]) cylinder(d=.98,h=h);
}
module seat_stop() {
    // Integral top stop. The shoulder takes force before the PCB.
    difference() {
        translate([0,0,stop_z]) cylinder(r=bezel_r,h=.65);
        cylinder(r=3.47,h=4);
        guide_slot();
        spring_pockets(.43,stop_z-.02);
    }
}
module bezel() {
    // Removable lower keeper, retained from outside. Wear film sits proud.
    difference() {
        translate([0,0,.25]) cylinder(r1=4.96,r2=bezel_r,h=stop_z-.25);
        cylinder(r=4.13,h=3);
        translate([0,0,lip_z]) cylinder(r=4.64,h=3);
    }
}
module traveller() {
    difference() {
        union() {
            translate([0,0,.15]) cylinder(r=3.92,h=1.20);
            translate([0,0,lip_z+stroke]) cylinder(r=4.47,h=stop_z-lip_z-stroke);
            // Guided shoulder keys the moving ring and carries the contact.
            translate([0,-2.95,1.38]) slab([2.28,.91,post_z-1.38]);
        }
        through(4.1);
    }
}
module wear_ring() {
    difference() {
        cylinder(r=3.83,h=.15);
        through(.4,-.1);
    }
}
module return_pads(on) {
    // Four replaceable compliant dots, 0.71 free, 0.41 at the travel stop.
    for (a=return_angle)
        rotate([0,0,a]) translate([return_r,0,stop_z+lift_mm(on)])
            cylinder(d=.74,h=.41-lift_mm(on));
}
module bridge(on) {
    // Conductive elastomer cap floats across both SW1 lands only at contact.
    translate([0,-2.95,post_z+lift_mm(on)])
        slab([2.1,.82,on ? pad_z-post_z : cap_free]);
}
module sliding_parts(on) {
    // The stance model retains every fixed surface so even an incidental
    // shell or sleeve strike can limit travel when the body tilts.
    if (part!="stance") {
        translate([0,0,lift_mm(on)]) {
            color(accent) traveller();
            color(graphite) wear_ring();
        }
        color(copper) bridge(on);
        color(graphite) return_pads(on);
    }
}
module socket_wall() {
    // Lens board drops in from above. Perimeter support is clear of the lands.
    difference() {
        translate([0,0,stop_z]) cylinder(r=bezel_r,h=cap_datum-stop_z);
        cylinder(r=4.09,h=6);
        translate([0,0,under]) cylinder(r=4.68,h=2);
        guide_slot();
        spring_pockets(.43,stop_z-.02);
    }
    seat_stop();
}
module head_board() {
    translate([0,0,under]) assembly_board("tip");
}
module head_liner() {
    // Nonconductive side wrap and a separate top annulus under the cap.
    // Install on the board edge. Leave the top-side fanout and all optics free.
    difference() {
        translate([0,0,under]) cylinder(r=4.68,h=cap_datum-under);
        translate([0,0,under-.02]) cylinder(r=4.5,h=pcb_t+.02);
        cylinder(r=4.14,h=6);
    }
}
module head_cap_bore() {
    translate([0,0,under-.02]) cylinder(r=4.68,h=.99);
    translate([0,0,under+.93]) cylinder(r=4.08,h=1.85);
}
module nose_check() {
    // Optical window gauge for contact and release. It does not model beam angle.
    soft_box([4.50,4.08,3.23],.45,-.34);
}
