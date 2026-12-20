// SPDX-License-Identifier: CERN-OHL-S-2.0
// Passive paddle. The same contact carrier bolts onto a stationary base.
// Reference pose is fully down on four stops. Adjust the M2 polymer tip
// to the measured switch stroke. The switch must never be the hard stop.
arm = 24;
stop_z = 8.35;
hub_r = 3.6;
paddle_h = 4.4;
remote_pivot_z = stop_z + hub_r;
arm_bore = 3.05;  // finished bore around a smooth 3 mm axle
plate_gap = stop_z-button_deck;
projection = striker + plate_gap;
// At rest the lower edge of the tilted flat tip just reaches the unloaded plane.
// Solve a sin(theta) + b (1-cos(theta)) = stroke using tan(theta/2).
tip_arm = arm-striker_d/2;
tip_depth = hub_r+projection;
lift_angle = 2*atan(stroke/(tip_arm+sqrt(tip_arm*tip_arm+stroke*(2*tip_depth-stroke))));
tip_shift = abs(arm*(1-cos(lift_angle))-tip_depth*sin(lift_angle));
tip_step = 0.8;    // Reduced nose of captive M2 adjuster, clear of the switch.
assert(tip_step>stroke && projection-tip_step>1);
module remote_adjuster() {
    translate([0,0,-projection]) {
        cylinder(d=striker_d,h=tip_step+eps);
        translate([0,0,tip_step]) cylinder(d=2,h=7-tip_step);
    }
}
remote_error = 0; // displaced stop for the interference test only
assert(arm_bore>=3 && arm_bore<=3.25);
assert(plate_gap>=1.8 && projection>1.4 && projection<5);

module remote_axis() {translate([0,arm,remote_pivot_z]) children();}
module remote_base() {
    difference() {
        union() {
            translate([0,-17,-5.8]) slab(54,100,5.8,4);
            for(s=[-1,1]) {
                translate([s*(21.5+fit),arm,-1]) slab(5,10,remote_pivot_z+6,1);
                for(y=[-23,-52]) translate([s*14,y,-1])
                    slab(7,6,stop_z+1+remote_error,1);
            }
        }
        pilots();
        remote_axis() across(arm_bore,60);
        // Soft strap slots anchor the base to a table pad or support.
        for(x=[-23,23],y=[-39,5]) translate([x,y,-6]) slab(3,14,7,1.4);
        // Open space between the pairs of stops. Leave the plate seat intact.
        translate([0,-39,-6]) slab(17,35,7,4);
    }
}

module remote_paddle() {
    difference() {
        union() {
            translate([0,-19,0]) slab(38,86,paddle_h,4);
            translate([0,arm,hub_r]) across(2*hub_r,38);
            // Extra thread depth below the central screw, above either switch.
            translate([0,0,-1]) cylinder(d=5,h=1+eps);
            // One, two or three marks at both edges. Cushion the whole face.
            for(i=[1:3], s=[-1,1], j=[1:i])
                translate([s*15,arm*(1-i)+3*(j-(i+1)/2),paddle_h-eps])
                    slab(4,1.4,0.45+eps,0.65);
        }
        translate([0,arm,hub_r]) across(arm_bore,43);
        translate([0,0,-1]) bore(1.65,paddle_h+1); // tap M2
    }
}

module press_pose(angle=0) {
    remote_axis() rotate([-angle,0,0]) translate([0,-arm,-hub_r]) children();
}
module remote() {
    color(navy) remote_base();
    color(sand) translate([0,0,explode]) ring_plate();
    translate([0,0,2*explode]) contact_model();
    translate([0,0,3*explode]) press_pose(lift_angle) {
        color(top) remote_paddle();
        color(accent) remote_adjuster();
    }
    color(metal) translate([0,0,3*explode]) remote_axis() across(3,53);
}
module remote_collisions() {
    intersection() {remote_base(); translate([0,0,eps]) ring_plate();}
    for(a=[0,lift_angle/2,lift_angle]) {
        intersection() {
            union() {remote_base(); ring_plate(); contact_model();}
            translate([0,0,eps]) press_pose(a) remote_paddle();
        }
    }
    // Check the swept tip against the carrier. Contact with the dome is intended.
    intersection() {
        ring_plate();
        for(a=[0,lift_angle/2,lift_angle])
            press_pose(a) remote_adjuster();
    }
}
