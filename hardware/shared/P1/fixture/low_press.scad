// SPDX-License-Identifier: CERN-OHL-S-2.0
// Optional matched low pair, local press and remote press.
// Coordinates in the floor frame. Positive Y points to the optical carrier.
// Reuse the CONTACT, four smooth guides and short sole. No extra PCB.
press_floor=1.4;
press_stop=4;
press_ear=2.6;
press_striker=press_stop+travel-press_floor-contact_pcb-dome_stack;
low_vent_error=0; // displace the underside bore in the collision control
press_front=5;
press_mid=1.4+press_front*tan(ring_angle);
press_y=offset_y;
press_foot_x=14;
press_foot_y=press_y-7;
press_error=0;
assert(press_striker>0);
module at_press() {translate([0,press_y,sole_z]) children();}
module press_guides() {for(x=[-19,19],y=[-7.5,7.5]) translate([x,y,0]) children();}
module press_pads() {
    for(x=[-press_foot_x,press_foot_x]) translate([x,press_foot_y,surface]) children();
}
module press_carrier() {
    difference() {
        union() {
            low_bridge();
            at_press() {
                slab(45,22,press_stop,2);
                translate([0,13,0]) slab(20,10,2,1);
            }
        }
        at_press() {
            // Flat annular support under the copper. Keep the vent open.
            translate([0,-1.5,press_floor]) slab(10+2*fit,13+2*fit,5,.4);
            translate([low_vent_error,0,0]) bore(3,press_stop);
            translate([0,-9,1]) slab(6,8,4);
            press_guides() translate([0,0,.7]) bore(1.65,press_stop);
            for(s=[-1,1]) translate([s*19,0,press_stop-1.6]) slab(9,10,2,.6);
        }
    }
}
module press_shoe() {
    difference() {
        union() {
            for(s=[-1,1]) translate([s*17,0,0]) slab(11,21,press_ear,1.8);
            intersection() {
                translate([0,(press_front-9.5)/2,0]) slab(29,press_front+9.5,25,1);
                translate([0,0,press_mid+3.2]) rotate([-ring_angle,0,0])
                    translate([0,0,-40]) slab(45,66,40);
            }
        }
        translate([0,0,press_mid+(finger/2)/cos(ring_angle)]) rotate([90-ring_angle,0,0])
            cylinder(d=finger,h=80,center=true);
        // Recess around insulating sleeves. No solder or pull on the actuator.
        translate([0,-8,-eps]) slab(8,8,1.1,.5);
        press_guides() bore(2.6,press_ear);
        for(s=[-1,1]) translate([s*17,0,-eps]) slab(2.6,8,5,.9);
    }
}
module press_actuator() {
    color(top) press_shoe();
    color(accent) translate([0,0,-press_striker]) cylinder(d=dome_tip,h=press_striker);
}
module low_press() {
    color(navy) light_base();
    light_model(false,0);
    color(sand) press_pads() cylinder(h=feet,d=5);
    color(sand) press_carrier();
    at_press() {
        translate([0,0,explode]) contact_model(false,press_floor);
        translate([0,0,press_stop+travel+2*explode]) press_actuator();
    }
}
module press_checks() {
    // At the lowest allowed pad stack a Ø0.30 path can turn into a 0.15 high
    // slot above the flat surface and exit laterally between the pads.
    intersection() {
        union() {
            press_carrier();
            at_press() contact_model(false,press_floor);
            press_pads() cylinder(d=5,h=feet);
        }
        at_press() {
            translate([0,0,-0.12]) cylinder(d=0.30,h=press_floor+contact_pcb+0.12-eps);
            translate([12,0,-0.20]) slab(24.2,0.30,0.15);
        }
    }
    intersection() {press_carrier(); translate([0,0,-eps]) light_base();}
    intersection() {press_carrier(); translate([0,0,sole_z]) light_sole();}
    difference() {
        translate([0,0,feet+eps]) press_pads() cylinder(h=eps,d=5);
        press_carrier();
    }
    intersection() {
        press_carrier();
        at_press() {
            translate([press_error,0,eps]) contact_model(false,press_floor);
            translate([0,0,press_stop+eps]) press_actuator();
        }
    }
    // Only the removable striker may touch the dome. The whole flat shoe
    // including its tail recess must clear the relaxed switch at full stroke.
    at_press() intersection() {
        contact_model(false,press_floor);
        translate([0,0,press_stop]) press_shoe();
    }
}
