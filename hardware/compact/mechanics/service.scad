// SPDX-License-Identifier: CERN-OHL-S-2.0
// Swept clearances. Hull each rigid package separately to avoid inventing
// a block of solid material between devices. All three outlines are convex.
// Soft leads, compressed liners, spring force and tool access need physical checks.
insert_offset = 0;
module sweep(v) {
    hull() {
        children();
        translate(v) children();
    }
}
module board_sweep(k,v) {
    translate([insert_offset,0,0]) {
        sweep(v) linear_extrude(pcb_t) pcb_outline(k);
        for (p=poses(k)) sweep(v) placed(k,p[0]);
    }
}
module insert_checks() {
    translate([-51,0,0]) cube(1);
    if (form=="ring") {
        intersection() {
            ring_mount() board_sweep("ring",[0,0,17]);
            deck() ring_cup();
        }
        intersection() {
            deck() ring_tray();
            // Move the board down relative to the descending tray.
            ring_mount() board_sweep("ring",[0,0,-17]);
        }
        intersection() {
            deck() ring_tray();
            deck() sweep([0,0,16]) translate([0,-2.05,ring_shelf+.69])
                rotate([0,0,90]) pack_gauge();
        }
    }
    if (form=="puck") {
        intersection() {
            puck_cup();
            translate([0,6.4,under]) board_sweep("puck",[0,0,17]);
        }
        intersection() {
            puck_tray();
            translate([0,6.4,under]) board_sweep("puck",[0,0,-17]);
        }
        intersection() {
            puck_tray();
            sweep([0,0,16]) puck_cell();
        }
    }
    if (form!="puck") {
        // Drop the 9 mm point board into the open socket before closing the top.
        intersection() {
            socket_wall();
            translate([0,0,under]) board_sweep("tip",[0,0,12]);
        }
    }
    if (form=="pen") {
        for (s=[1,-1]) intersection() {
            pen_half(s);
            union() {
                pen_mount() board_sweep("pen",[-s*16,0,0]);
                sweep([-s*16,0,0]) pen_cell();
                translate([0,0,under]) board_sweep("tip",[-s*16,0,0]);
            }
        }
    }
}
