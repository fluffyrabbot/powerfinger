// SPDX-License-Identifier: CERN-OHL-S-2.0
// Only the 9 mm optical circuit is under the pad. A soft open band carries the
// controller on the back of the finger. The left side peels away independently.
seat_h = 9.15;
key_recess = .54; // feel through the centre. Rest on a separate concave liner.
key_z = seat_h-key_recess-key_h;
finger_r = finger / 2;
strap_x = max(finger_r+1.20,8.45);
band_y = -4.35;
ring_front = 7.88;
ring_b = 4.26;
ring_shelf = 7.58;
ring_seam = 12.98;
deck_w = 17.72;
deck_l = 27.70;
module finger_frame() {
    translate([0,0,seat_h+finger_r]) rotate([-ring_angle,0,0]) children();
}
module deck() {
    finger_frame() translate([0,band_y,finger_r+1.36]) children();
}
module ring_mount() {
    deck() translate([0,ring_front,ring_b]) children();
}
module ring_board() {ring_mount() assembly_board("ring");}
module ring_rf() {ring_mount() antenna_space();}
module ring_cell() {
    deck() translate([0,-2.05,ring_shelf+.69]) rotate([0,0,90]) pack_gauge();
}
module finger_gauge(clear=0) {
    finger_frame() hull() for (s=[0,-30]) translate([0,s,0]) sphere(r=finger_r+clear);
}
module ring_cup() {
    // Split seam outside the battery bay. The wire port opens on the fixed side.
    difference() {
        soft_box([deck_w,deck_l,ring_seam],2.30);
        soft_box([deck_w-2.16,deck_l-2.16,ring_seam],1.30,.93);
        translate([8.25,-4.8,1.24]) soft_box([4,3.6,2.54],.72);
    }
    difference() {
        for (s=[-1,1]) {
            // Side supports include ledges at the PCB and shelf datums.
            translate([s*7.46,-2,0]) slab([1.22,11,ring_b-.85],.85);
            translate([s*7.78,-2,0]) slab([.70,12,ring_shelf-.85],.85);
        }
        translate([8.25,-4.8,1.24]) soft_box([4,3.6,2.54],.72);
    }
    // End stops register two board edges. No support under the radiator.
    for (s=[-1,1])
        translate([s*7.52,8.34,3.30]) slab([1.76,.60,1.68]);
    translate([0,-11.19,.87]) slab([8,.82,4.25]);
}
module ring_tray() {
    difference() {
        union() {
            translate([0,-2.10,0]) soft_box([15.27,20.47,.55],1.00,ring_shelf);
            for (s=[-1,1]) {
                // Opposed rails trap the PCB between its bottom seat and the roof.
                translate([s*6.94,-1.8,0])
                    slab([.76,11,ring_seam-takeup-ring_shelf-.52],ring_shelf+.52);
                translate([s*6.88,-1.8,0])
                    slab([.64,6,ring_shelf-ring_b-pcb_t-board_pad+.12],ring_b+pcb_t+board_pad);
                translate([s*4.8,-11.89,0]) slab([2.7,.6,1.32],ring_shelf+.52);
            }
            translate([0,7.68,0]) slab([9,.42,1.32],ring_shelf+.52);
        }
        translate([0,-13,0]) slab([5.3,3.50,11]);
        translate([0,8.86,0]) slab([16,2.10,11]);
    }
}
module ring_shims() {
    head_liner();
    deck() for (s=[-1,1]) {
        translate([s*6.88,-1.8,0]) slab([.64,6,board_pad],ring_b+pcb_t);
        translate([s*6.94,-1.8,0]) slab([.76,11,takeup],ring_seam-takeup);
        translate([s*7.315,-1.8,0]) slab([.23,4,.65],ring_b+.05);
        translate([s*6.92,7.96,0]) slab([.48,.16,.62],ring_b+.05);
    }
    deck() translate([0,-10.65,0]) slab([6,.26,.65],ring_b+.05);
}
module ring_lid() {
    hull() {
        soft_box([deck_w,deck_l,.60],2.30,ring_seam);
        soft_box([deck_w-1.08,deck_l-1.08,.52],2.14,ring_seam+.72);
    }
    // Find forward with a fingertip without looking at the dorsal case.
    translate([0,8.6,ring_seam+1.23]) linear_extrude(.36)
        offset(r=.52) polygon([[-3,-.9],[0,.9],[3,-.9],[0,-.28]]);
}
module ring_footprint(d,z) {
    translate([0,0,z]) soft_box([strap_x*2-1.16,16.8,d],3.62);
}
module ring_base() {
    // A fixed perimeter and three skates carry the load past the imager.
    difference() {
        ring_footprint(4.93,.25);
        cylinder(r=bezel_r+.12,h=6);
        translate([0,0,1.14]) soft_box([strap_x*2-3.7,14.30,3.12],2.60);
    }
    difference() {
        translate([0,0,stop_z]) cylinder(r=6.53,h=cap_datum-stop_z);
        cylinder(r=5.52,h=6);
    }
    socket_wall();
}
module ring_feet() {
    // Equally spaced at the midpoint between socket cutout and leading edge.
    // Keep the whole bonded face on the shoe at the narrowest size too.
    for (a=[90,210,330]) rotate([0,0,a]) translate([7.11,0,0])
        cylinder(d=2.20,h=.25);
}
module ring_contour() {
    intersection() {
        ring_footprint(5.35,5.18);
        hull() {
            ring_footprint(3.22,5.18);
            translate([0,-4.2,9.24]) soft_box([strap_x*2-1.25,7.50,1.29],2.20);
        }
    }
}
module ring_liner() {
    // Removable soft annulus takes the resting load outside the primary.
    difference() {
        intersection() {
            ring_contour();
            finger_gauge(.27);
        }
        finger_gauge();
        cylinder(r=4.1,h=12);
    }
}
module ring_seat() {
    difference() {
        ring_contour();
        finger_gauge(.27);
        cylinder(r=4.1,h=12);
        head_cap_bore();
        // Captured optical loom crosses the seam on the fixed side only.
        translate([strap_x/2,-2.85,5.50]) slab([strap_x+1,2.35,1.89]);
        translate([strap_x/2,0,key_z]) slab([strap_x+1,1.60,.64]);
    }
    // Leave the six-conductor fanout clear below the switch backing.
    translate([0,0,key_z-.66]) cylinder(r=4.36,h=.66);
}
module ring_primary() {
    translate([0,0,key_z]) grip_switch(key_len());
}
module band_arc(a,b,width=6.6,offset=.54,depth=.68) {
    translate([0,band_y+3.3,0]) rotate([90,0,0]) rotate([0,0,a])
        rotate_extrude(angle=b-a)
            translate([finger_r+offset,0]) square([depth,width]);
}
module band_anchor(a) {
    // A short section inside the arch keeps the tapered ends well connected.
    rotate([0,-a,0]) translate([finger_r+.88,band_y,0]) cube([.50,6.38,.36],center=true);
}
module ring_band(side) {
    // A textile width reserve. One end is a peel tab. No closed rigid loop.
    scale([side,1,1]) {
        translate([strap_x-.24,-3.65,7.52]) soft_box([.68,5.20,3.53],.20);
        hull() {
            translate([strap_x-.24,-3.65,10.69]) soft_box([.68,5.20,.41],.20);
            finger_frame() band_anchor(2.8);
        }
        finger_frame() {
            band_arc(0,74);
            // Grab the free end toward the knuckle without a pinch at the seam.
            if (side<0) translate([0,-5.64,0]) band_arc(22,66,6.60,.63,.72);
            hull() {
                band_anchor(70);
                translate([2.78,band_y,finger_r+.77]) soft_box([4.42,6.24,.59],.33);
            }
        }
    }
}
function anchor_on_deck(x,y,z) =
    [x,(band_y+y)*cos(ring_angle)+(finger_r+1.36+z)*sin(ring_angle),
     seat_h+finger_r-(band_y+y)*sin(ring_angle)+(finger_r+1.36+z)*cos(ring_angle)];
module ring_harness() {
    deck() {
        lead("pack",[[0,-9.84,5.78],[0,-10.94,5.78],[0,-12.03,6.95],
              [0,-12.03,9.20],[0,-11.84,10.0]],.98);
        lead("point",[[0,-9.52,2.87],[4.83,-9.54,2.48],[6.06,-7.11,2.36],
              [6.06,-4.80,2.36]],1.36);
        lead("trunk",[[6.06,-4.80,2.36],[8.86,-4.80,2.36]],1.36);
        lead("key",[[5.15,6.18,3.19],[5.15,5.32,1.95],[5.15,-4.8,1.95],[6.06,-4.80,2.36]],.73);
    }
    // Loom follows the fixed textile edge. It never crosses the opening side.
    hx=max(strap_x+1.43,10.15);
    join=[hx,-2.85-1.46*(9.45-7.17)/(seat_h+finger_r-7.17),9.45];
    lead("point",[[0,-2.77,6.63],[strap_x,-2.85,6.63],[hx,-2.85,7.17],join],1.39);
    lead("trunk",[join,
          [hx,-4.31,seat_h+finger_r],anchor_on_deck(hx,-4.8,2.36),
          anchor_on_deck(8.86,-4.8,2.36)],1.39);
    lead("key",[[strap_x+.27,0,key_z+.14],[hx,-.18,8.38],[hx,-2.25,9.45],join],.66);
}
module ring_view() {
    color(ink) ring_base();
    color(graphite) {
        bezel();
        ring_feet();
    }
    sliding_parts(seated);
    translate([0,0,explode]) head_board();
    if (explode==0) color(mist) ring_shims();
    translate([0,0,2*explode]) {
        color(porcelain) ring_seat();
        color(mist) ring_liner();
        ring_primary();
    }
    color(mist) for (s=[-1,1]) ring_band(s);
    color(ink) deck() ring_cup();
    translate([0,0,explode]) ring_board();
    translate([0,0,2*explode]) color(mist) deck() ring_tray();
    translate([0,0,3*explode]) ring_cell();
    translate([0,0,4*explode]) color(porcelain) deck() ring_lid();
    if (explode==0) ring_harness();
}
