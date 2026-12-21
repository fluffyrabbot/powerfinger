// SPDX-License-Identifier: CERN-OHL-S-2.0
// The PCB, cell bay and click surface all travel with the 28 mm disc.
disc_r = 14;
disc_inside = 12.98;
lid_z = 12.94;
shelf_z = 7.51;
module puck_board() {
    translate([0,6.4,under]) assembly_board("puck");
}
module puck_rf() {
    translate([0,6.4,under]) antenna_space();
}
module puck_cell() {
    translate([0,-1.04,8.21]) pack_gauge();
}
module puck_feet() {
    for (a=[90,210,330]) rotate([0,0,a]) translate([10.55,0,0])
        cylinder(r=1.55,h=.25);
}
module puck_bed() {
    // Three locating surfaces and opposed shelf supports. The board enters axially.
    for (s=[-1,1]) scale([s,1,1]) {
        translate([11.02,-.50,.91]) slab([4.6,5,under-.91]);
        translate([9.39,-1.67,.91]) slab([2.30,2.66,under-.91]);
        translate([11.20,-.50,under]) slab([4.04,5,.78]);
        translate([11.94,-2,.93]) slab([2.28,2,shelf_z-.93]);
        // Two positive forward stops, outboard of the radio keep-clear.
        translate([7.39,6.88,.90]) slab([1.08,.60,under+.80-.90]);
    }
    translate([0,-11.99,.91]) slab([4.7,2.38,under-.91]);
    translate([0,-12.15,under]) slab([4.7,1.74,.78]);
}
module puck_cup() {
    intersection() {
        translate([0,0,.25]) cylinder(r=disc_r,h=lid_z-.25);
        union() {
            difference() {
                translate([0,0,.25]) cylinder(r=disc_r,h=lid_z-.25);
                translate([0,0,.96]) cylinder(r=disc_inside,h=lid_z);
                // Relief below the antenna even at the thin-board limit.
                translate([0,8.45,.84]) slab([12.6,4.62,1.2]);
                cylinder(r=bezel_r+.12,h=3);
            }
            difference() {
                translate([0,0,.81]) cylinder(r=6.22,h=1.60);
                cylinder(r=bezel_r+.12,h=stop_z);
                cylinder(r=5.42,h=3);
            }
            seat_stop();
            puck_bed();
        }
    }
}
module puck_tray() {
    // Tray bears on shoulders at the wall. A separate roof spans the full bay.
    difference() {
        union() {
            intersection() {
                cylinder(r=12.72,h=9);
                translate([0,-1.04,0]) slab([26,13.94,.60],shelf_z);
            }
            for (s=[-1,1]) {
                // Stiff path to the lid, beside the cell. Hold down blank board edges.
                translate([s*11.30,-1.95,shelf_z+.49])
                    slab([1.36,1.15,lid_z-takeup-shelf_z-.49]);
                translate([s*8.18,-1.55,cap_datum]) slab([1.35,2.36,shelf_z-cap_datum+.10]);
                translate([s*9.92,-1,0]) slab([.72,4.60,1.28],shelf_z+.55);
                translate([0,s*6.65-1.04,0]) slab([6,.60,1.28],shelf_z+.55);
            }
        }
        // Open service channels at the cable end of the pack and at the switch.
        translate([-11.50,-5.2,0]) slab([3.95,4.9,10]);
        translate([11,1.7,0]) slab([2.5,5.7,10]);
    }
}
module puck_shims() {
    for (s=[-1,1]) {
        translate([s*8.18,-1.55,under+pcb_t]) slab([1.35,2.36,board_pad]);
        translate([s*11.30,-1.95,lid_z-takeup]) slab([1.36,1.15,takeup]);
        translate([s*9.09,-1.55,under+.05]) slab([takeup,2.36,.66]);
        translate([s*7.39,6.49,under+.05]) slab([1.08,takeup,.66]);
    }
    translate([0,-11.19,under+.05]) slab([3,takeup,.66]);
}
module puck_lid() {
    difference() {
        translate([0,0,lid_z]) hull() {
            cylinder(r=disc_r,h=14.35-lid_z);
            cylinder(r=13.28,h=15-lid_z);
        }
        translate([0,0,14.20]) cylinder(r1=4.3,r2=13.0,h=.88);
        translate([7.10,0,14.20]) slab([8,2,1.6]);
        translate([10.85,0,12.75]) slab([1.6,2,3.1]);
        for (x=[-1.72,0,1.72])
            translate([x,10.54,14.32]) soft_box([.95,x==0 ? 4.3 : 2.85,1.2],.44);
    }
}
module puck_primary() {
    translate([0,0,14.20]) grip_switch(key_len());
}
module puck_harness() {
    // Swept reserves for the two insulated pairs. No adhesive over a pouch.
    lead("pack",[[0,-11.25,5.7],[0,-11.62,5.7],[-3.1,-11.54,5.7],[-7.05,-10.02,5.9],
          [-9.57,-7.51,6.34],[-10.42,-5.95,7.47],[-10.29,-4.96,9.35],
          [-9.78,-4.28,10.1]],1.01);
    lead("key",[[6.82,4.7,3.09],[9.95,4.55,3.00],[10.89,3.60,4.5],
          [10.85,2.25,7.4],[10.85,0,10.65],[10.85,0,13.80]],.80);
}
module puck_view() {
    color(graphite) puck_feet();
    color(ink) puck_cup();
    color(graphite) bezel();
    sliding_parts(seated);
    translate([0,0,explode]) puck_board();
    if (explode==0) color(mist) puck_shims();
    translate([0,0,2*explode]) color(mist) puck_tray();
    translate([0,0,3*explode]) puck_cell();
    translate([0,0,4*explode]) {
        color(porcelain) puck_lid();
        puck_primary();
    }
    if (explode==0) puck_harness();
}
