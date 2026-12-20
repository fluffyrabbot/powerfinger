// SPDX-License-Identifier: CERN-OHL-S-2.0
// Normal-axis encoder coupon. One A2 first, duplicate for the orthogonal B2.
// No ball contact is implied by this test. The index ring divides one turn.
// TI Fig. 6-2, from the pin-one corner, nominal 1.60 x 2.90 body.
// The PCB origin is the upper left. Centre the shaft on the Hall elements.
hall_x=5-.8+.68;
hall_y=4.1-1.45+1.85;
hall_depth=.73;
axis_seat=4;
axis_surface=axis_seat+pcb+chip;
cup_floor=axis_surface+gap;
cup_h=magnet_t+0.8;
hub_h=8.4;
bridge_z=23;
end_play=0.2;
spacer_h=bridge_z-cup_floor-cup_h-hub_h-end_play;
dial=bridge_z+11;
bearing=pin+0.3;
assert(spacer_h>=0.99);
module spacer() {
    difference() {
        cylinder(d=6,h=spacer_h);
        bore(pin+0.5,spacer_h);
    }
}
module posts() {for(x=[-15,15]) translate([x,0,0]) children();}
module axis_base() {
    difference() {
        union() {
            translate([0,-2,0]) slab(42,34,axis_seat,3);
            posts() cylinder(d=8,h=bridge_z);
            translate([5-hall_x,hall_y-6,axis_seat-eps]) slab(15,17,1+eps,1);
        }
        translate([5-hall_x,hall_y-6,axis_seat]) slab(10+2*fit,12+2*fit,2,0.4);
        translate([0,-13,1.8]) slab(10,14,4);
        for(x=[-7,7]) translate([x,-12,0]) bore(2.3,5);
        posts() translate([0,0,bridge_z-7]) bore(pilot,8);
        for(x=[-16,16],y=[-13,10]) translate([x,y,0]) bore(3.4,5);
    }
}
module axis_model() {
    color(board) translate([5-hall_x,hall_y-6,axis_seat]) slab(10,12,pcb);
    color(dark) translate([5-hall_x,hall_y-4.1,axis_seat+pcb]) slab(3,3.05,chip,0.3);
}
module axis_bridge() {
    difference() {
        union() {
            slab(38,9,4,2);
            cylinder(d=24,h=4);
            cylinder(d=8,h=11);
            difference() {
                cylinder(d=24,h=10);
                translate([0,0,-eps]) cylinder(d=19,h=11);
            }
        }
        posts() bore(2.9,5);
        bore(bearing,12);
        // Long cuts every quarter, short ticks every 15 degrees.
        for(i=[0:23]) rotate([0,0,i*15]) translate([0,11.9,9])
            slab(i%6==0 ? 1.3:0.6,i%6==0 ? 5:2.5,1.5);
    }
}
// Closed underside with a 0.8 mm keeper. Fit nonmagnetic M2 fasteners.
module cup() {
    difference() {
        cylinder(d=16,h=cup_h);
        translate([0,0,0.8]) cylinder(d=magnet+0.4,h=magnet_t+eps);
        for(x=[-5.25,5.25]) translate([x,0,0]) bore(1.65,cup_h);
    }
}
module cap() {
    difference() {
        union() {
            cylinder(d=16,h=2.4);
            cylinder(d=6,h=hub_h);
        }
        // Allow height tolerance and a measured nonmagnetic shim at the
        // back of the magnet. Keep its active face against the cup floor.
        bore(magnet+.4,.2);
        translate([0,0,2]) bore(pin,hub_h);
        for(x=[-5.25,5.25]) translate([x,0,0]) bore(2.3,3);
        translate([0,2,hub_h-2.6]) rotate([90,0,0]) cylinder(d=1.65,h=4,center=true);
    }
}
module knob() {
    difference() {
        union() {
            cylinder(d=7,h=7);
            translate([0,0,2]) cylinder(d=14,h=7);
            translate([0,8,2]) slab(1.6,8,2,0.5);
        }
        bore(pin+0.1,10);
        translate([4,0,5.5]) across(1.65,8);
        for(i=[0:11]) rotate([0,0,i*30]) translate([0,7,4]) cylinder(d=1.8,h=6);
    }
}
module roller() {
    color(navy) axis_base();
    translate([0,0,explode]) axis_leads();
    translate([0,0,explode]) axis_model();
    color(accent) translate([0,0,cup_floor+2*explode]) cup();
    color(metal) translate([0,0,cup_floor+0.8+3*explode]) cylinder(h=magnet_t,d=magnet);
    color(top) translate([0,0,cup_floor+cup_h+4*explode]) cap();
    color(sand) translate([0,0,cup_floor+cup_h+hub_h+5*explode]) spacer();
    color(sand) translate([0,0,bridge_z+6*explode]) axis_bridge();
    color(accent) translate([0,0,dial+7*explode]) knob();
    color(dark) translate([0,0,cup_floor+cup_h+2+4*explode])
        cylinder(d=pin,h=dial+7-cup_floor-cup_h-2+3*explode);
}

lens_error=0;
pad_error=0; // shift the long set of glide pads in a negative control
probe_error=0; // deliberate misregistration for the negative control only
module include_collision_checks() {
    // Nonzero 1 mm³ witness lets the exporter distinguish a checked empty
    // intersection from a failed render. All other geometry is a collision.
    translate([100,100,100]) cube(1);
    service_collisions();
    socket_checks();
    lead_checks();
    press_checks();
    plate_vent_check();
    remote_collisions();
    intersection() {low_support(); translate([0,0,-eps]) light_base();}
    intersection() {low_support(); translate([0,0,sole_z]) light_sole();}
    intersection() {light_base(); translate([0,0,sole_z-eps]) light_sole();}
    intersection() {light_base(); translate([0,0,sole_z-eps]) light_sole(true);}
    // Check the full adhesive face of each glide against the actual sole.
    for(extended=[true,false]) difference() {
        translate([0,extended?-pad_error:0,feet+eps]) pad_sites(extended) cylinder(h=eps,d=6);
        translate([0,0,sole_z]) light_sole(extended);
    }
    difference() {
        translate([0,0,feet+eps]) low_pad_sites() cylinder(h=eps,d=5);
        low_support();
    }
    intersection() {translate([0,lens_error,0]) optic_bottom();
                    translate([0,0,sole_z-eps]) light_sole();}
    intersection() {light_base(); translate([probe_error,0,eps]) {
        optical_pcb();
        optic_bottom();
        optic_top();
        clip_envelope();
        translate([0,0,cover_z]) light_cover();
    }}
    intersection() {optical_pcb(); translate([0,lens_error,0]) optic_bottom();}
    intersection() {optical_pcb(); clip_envelope();}
    intersection() {translate([0,0,cover_z]) light_cover(); clip_envelope();}
    intersection() {donor_base(); translate([0,0,-eps]) donor_model();}
    intersection() {ring_plate(); translate([0,0,eps]) contact_model();}
    intersection() {ring_plate(); translate([0,0,button_deck+eps]) ring_shoe();}
    intersection() {pen_fork(); at_pivot() pen_grip();}
    intersection() {pen_grip(); at_radio() translate([0,0,eps]) {core_tray(); core_model();}}
    intersection() {core_tray(); translate([0,0,eps]) core_model();}
    intersection() {axis_base(); translate([0,0,eps]) axis_model();}
    intersection() {axis_base(); translate([0,0,cup_floor]) cylinder(d=16.5,h=cup_h+hub_h);}
    intersection() {axis_model(); translate([0,0,cup_floor]) cylinder(d=16.5,h=cup_h+hub_h);}
    // Hypothetical +0.05 mm diameter and length, held against the cup floor.
    intersection() {
        union() {cup(); translate([0,0,cup_h]) cap();}
        translate([0,0,.8+eps]) cylinder(d=magnet+.05,h=magnet_t+.05-eps);
    }
    intersection() {translate([0,0,bridge_z]) axis_bridge();
                    translate([0,0,cup_floor]) cylinder(d=16.5,h=cup_h+hub_h);}
}
