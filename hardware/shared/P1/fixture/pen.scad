// SPDX-License-Identifier: CERN-OHL-S-2.0
// Adjustable friction joint. Use the pen without the tray for posture trials.
pivot_y=5;
pivot_z=13;
tang=10;
ear=4;
radio_start=grip_length+39;
module at_pivot() {
    translate([0,pivot_y,pivot_z+explode]) rotate([90-pen_angle,0,0]) children();
}
module pen_fork() {
    difference() {
        union() {
            interface();
            for(s=[-1,1])
                translate([s*((tang+ear)/2+fit),pivot_y,0]) hull() {
                    translate([0,0,deck-1]) slab(ear,15,1);
                    translate([0,0,pivot_z]) across(12,ear);
                }
        }
        translate([0,pivot_y,pivot_z]) across(3.4,30);
    }
}

module pen_grip() {
    // The pivot cheeks carry compression, independent of grip diameter.
    difference() {
        union() {
            hull() {
                across(12,tang);
                translate([0,0,14]) slab(tang,12,1,1);
            }
            hull() {
                translate([0,0,14]) slab(tang,12,1,1);
                translate([0,0,22]) cylinder(h=grip_length,d=grip);
            }
            // Rise to a 26 mm open radio support. This land sits BEHIND
            // the tray tab, completely outside the component envelope.
            hull() {
                translate([0,0,22+grip_length-1]) cylinder(h=1,d=grip);
                translate([0,-3,radio_start-11]) slab(26,6,1,1);
            }
            translate([0,-3,radio_start-11]) slab(26,6,11,1);
        }
        across(3.4,14);
        for(x=[-7,7]) translate([x,-3,radio_start-5]) rotate([90,0,0])
            cylinder(d=2.9,h=10,center=true);
        // Hollow, closed-bottom grip. The transverse lightening port is a
        // service opening for a removable wireless head tether. No cell is housed here.
        translate([0,0,25]) cylinder(d=grip-6,h=grip_length-7);
        translate([0,0,26]) rotate([90,0,0]) cylinder(d=5,h=grip+4,center=true);
    }
}

module at_radio() {
    // PCB length -> local Z, width -> X, top side -> Y.
    translate([0,explode,radio_start])
        multmatrix([[0,1,0,0],[0,0,1,0],[1,0,0,0],[0,0,0,1]]) children();
}

// Bench tray. Origin at the harness end of the 28 x 20 PCB. It locates on
// a centre pedestal, clear below all solder tails. No material beyond x=28.
module core_tray() {
    difference() {
        union() {
            translate([9,0,0]) slab(38,26,2.4,2);
            translate([14,0,2.2]) slab(18,11,2,1);
            for(s=[-1,1]) translate([14,s*(11.5+fit/2),2.2]) slab(27,3-fit,3.4,0.65);
            // Keep both stops below the top of the PCB. In particular,
            // the two supply conductors need the full width above J1.
            for(s=[-1,1]) translate([-1-fit,s*7.8,2.2]) slab(2,3.5,2.7,0.45);
            // Lower tie landings under the outboard corners. Use a removable strap.
            for(s=[-1,1]) translate([27,s*9.6,2.2]) slab(2,2.5,1.6,0.4);
        }
        for(y=[-7,7]) translate([-5,y,0]) bore(2.9,3);
        // Route switch, head and service cables without trapping the tails.
        translate([11,-11,3.6]) slab(25,6,3);
        for(y=[-1,1]) translate([9,y*7.8,-eps]) slab(5,1.8,3,0.6);
    }
}
module core_model() {
    color(board) translate([14,0,4.2]) slab(28,20,pcb);
    color(metal) translate([22.4,0,5.2]) slab(11.2,13.2,2.4);
    color(dark) translate([30.7,0,5.2]) slab(5.4,13.2,0.95);
    // Active parts on left. Bottom 3.3 mm reserved for J2 tails and the bare J4 pads.
    color(dark) translate([8.25,1.4,5.2]) slab(16.5,16.2,1.6);
}
