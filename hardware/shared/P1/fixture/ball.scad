// SPDX-License-Identifier: CERN-OHL-S-2.0
// Off-body coupling test AFTER both independent shafts have passed.
// The ball and sleeves are purchased/measured surfaces. No printed bearing
// or wheel surface is assumed to have the required friction or concentricity.
ball_diameter=25;
roller_diameter=6;
roller_bore=3.06;
ball_error=0;              // raised floor for the negative control
ball_r=ball_diameter/2;
roller_r=roller_diameter/2;
axle_x=ball_r+roller_r;    // ideal uncompressed tangent
ball_z=ball_r-feet;        // datum is the bottom of the frame
base_t=2.2;
lip_r=sqrt(ball_r*ball_r-pow(ball_z-base_t,2))+0.7;
rear_edge=-13;
cup_y=rear_edge-end_play-hub_h-cup_h;
card_y=cup_y-gap-chip-pcb;
rod_end=11.25;
rod_start=cup_y+cup_h+2;
rod_length=rod_end-rod_start;
lid_z=ball_z+ball_r+1.2;
lid_t=6.2;
roof_z=lid_z+lid_t;
assert(ball_diameter>=24 && ball_diameter<=26);
assert(roller_diameter>=5.6 && roller_diameter<=6.4);
assert(roller_bore>=3 && roller_bore<=3.25);
assert(lip_r<ball_r-1 && ball_z-8>base_t+0.4);
assert(axle_x-3>rod_end+0.4 && card_y>-32.5);

// X displacement turns the +Y shaft. Y displacement turns the +X shaft.
// Each board faces its own magnet. Local PCB +Y runs downward in the rig.
module axle_frame(i) {
    if(i==0) translate([axle_x,0,ball_z]) children();
    else translate([0,axle_x,ball_z]) rotate([0,0,-90]) children();
}
module along_shaft() {rotate([-90,0,0]) children();}
module return_frame() {rotate([0,0,135]) translate([0,0,ball_z]) children();}
module lid_bolts() {for(x=[-37,27],y=[-37,27]) translate([x,y,0]) children();}
module ball_outline(h) {translate([-5,-5,0]) slab(76,76,h,5);}
module ball_feet() {for(x=[-37,27],y=[-37,27]) translate([x,y,-feet]) cylinder(d=6,h=feet);}

module shaft_stands() {
    // Finished coaxial bores. Drill through both supports in one setup.
    difference() {
        union() {
            translate([0,-9.25,-ball_z+base_t-eps]) slab(7,7.5,ball_z-base_t+3.5+eps,0.6);
            translate([0,7,-ball_z+base_t-eps]) slab(7,3,ball_z-base_t+3.5+eps,0.6);
        }
        translate([0,-14,0]) along_shaft() cylinder(d=roller_bore,h=26);
    }
    // A vertical card slides down against its Y=0 edge. Leads exit above.
    translate([5-hall_x,card_y+pcb/2,0]) difference() {
        translate([0,0,-ball_z+base_t-eps])
            slab(15,pcb+2*fit+2.4,ball_z-base_t+7.4+eps,0.45);
        translate([0,0,-hall_y]) slab(10+2*fit,pcb+2*fit,13);
        translate([0,2,-hall_y]) slab(8.9,4,13);
    }
}
module ball_base() {
    difference() {
        union() {
            ball_outline(base_t);
            lid_bolts() cylinder(d=7,h=lid_z);
            for(i=[0,1]) axle_frame(i) shaft_stands();
            return_frame() translate([0,ball_r+7,-ball_z+base_t-eps])
                slab(8,8,ball_z-base_t+4+eps,1);
        }
        // Only the lower spherical cap protrudes. The plate retains a lifted ball.
        bore(2*(lip_r-ball_error),base_t);
        lid_bolts() translate([0,0,lid_z-7]) bore(pilot,8);
        return_frame() translate([0,ball_r+1,0]) along_shaft() cylinder(d=2.5,h=13);
    }
}
module ball_lid() {
    difference() {
        translate([0,0,base_t+0.15]) ball_outline(roof_z-base_t-0.15);
        translate([-5,-5,base_t]) slab(71.6,71.6,lid_z-base_t,3);
        lid_bolts() {
            translate([0,0,lid_z-eps]) bore(2.9,lid_t+eps);
            translate([0,0,roof_z-2.7]) bore(5.6,2.8);
        }
        // Blind pilot holes for the same pen fork as in condition D.
        translate([0,0,roof_z]) pilots();
        // Downward-open exits under the rear wall. Fit cable grommets.
        for(i=[0,1]) axle_frame(i)
            translate([0,-42,base_t-ball_z]) slab(9,5,3.1,0.4);
    }
}
module ball_model() {translate([0,0,ball_z]) sphere(r=ball_r,$fn=96);}
module encoder_card() {
    translate([0,card_y,0]) along_shaft() translate([0,0,-axis_seat]) axis_model();
}
module spindle() {
    translate([0,cup_y,0]) along_shaft() {
        color(accent) cup();
        color(metal) translate([0,0,0.8]) cylinder(h=magnet_t,d=magnet);
        color(top) translate([0,0,cup_h]) cap();
    }
    color(metal) translate([0,rod_start,0]) along_shaft() cylinder(d=pin,h=rod_length);
    color(dark) translate([0,-4,0]) along_shaft() cylinder(d=roller_diameter,h=8);
    color(accent) translate([0,8.5,0]) along_shaft() cylinder(d=6,h=2.5);
}
module turning_space() {
    // Envelope through a complete turn, including flush fasteners.
    translate([0,cup_y,0]) along_shaft() cylinder(d=16,h=cup_h+2.4);
    translate([0,cup_y+cup_h+2.4,0]) along_shaft() cylinder(d=6,h=hub_h-2.4);
    translate([0,rod_start,0]) along_shaft() cylinder(d=pin-eps,h=rod_length);
    translate([0,-4,0]) along_shaft() cylinder(d=roller_diameter,h=8);
    translate([0,8.5+eps,0]) along_shaft() cylinder(d=6,h=2.5-eps);
}
module ball_assembly(show_cap=true) {
    color(navy) ball_base();
    color(metal) ball_feet();
    for(i=[0,1]) axle_frame(i) {
        translate([0,0,explode]) encoder_card();
        translate([0,0,explode]) bend_bundle();
        spindle();
    }
    color(sand) translate([0,0,explode*0.45]) ball_model();
    color(rose) return_frame() translate([0,ball_r,0]) along_shaft() cylinder(d=3,h=14);
    if(show_cap) {
        color(sand) translate([0,0,2*explode]) ball_lid();
        translate([0,0,roof_z+3*explode]) {
            color(navy) pen_fork();
            at_pivot() color(top) pen_grip();
        }
    }
}
module ball_checks() {
    intersection() {ball_model(); ball_base();}
    intersection() {ball_model(); ball_lid();}
    intersection() {ball_base(); translate([0,0,eps]) ball_lid();}
    intersection() {ball_lid(); translate([0,0,roof_z+eps]) pen_fork();}
    intersection() {axle_frame(0) turning_space(); axle_frame(1) turning_space();}
    for(i=[0,1]) {
        intersection() {
            axle_frame(i) bend_bundle();
            union() {
                ball_base(); ball_lid(); ball_model();
                axle_frame(i) encoder_card(); axle_frame(i) turning_space();
            }
        }
        intersection() {ball_base(); axle_frame(i) translate([0,eps,eps]) encoder_card();}
        intersection() {ball_lid(); axle_frame(i) encoder_card();}
        intersection() {ball_base(); axle_frame(i) turning_space();}
        intersection() {ball_lid(); axle_frame(i) turning_space();}
        intersection() {axle_frame(i) turning_space(); axle_frame(i) encoder_card();}
        intersection() {axle_frame(i) turning_space(); ball_model();}
    }
}
