// SPDX-License-Identifier: CERN-OHL-S-2.0
// The grip and barrel rise directly out of the optical point. No detachable shoe.
// Local +Z runs along the pen. Choose the elbow before making the two shell halves.
axis_z = 6.0;
tail = 116;
shoulder = 105;
guide_y = 1.90;
barrel_r = 10;
bore_r = 8.32;
sleeve_r = grip/2;
key_port = 39.65; // behind the active area. Keep solid material under the key.

module pen_axis() {
    translate([0,0,axis_z]) rotate([90-pen_angle,0,0]) children();
}
module pen_mount() {
    pen_axis() translate([0,guide_y,shoulder]) rotate([90,0,0]) children();
}
module pen_board() {
    pen_mount() assembly_board("pen");
}
module pen_rf() {
    pen_mount() antenna_space();
}
module pen_cell() {
    pen_axis() translate([0,pack.z/2,67.85]) rotate([0,-90,90]) pack_gauge();
}
module axial(lo,hi,r,r2=undef) {
    translate([0,0,lo]) cylinder(r1=r,r2=is_undef(r2)?r:r2,h=hi-lo);
}
module pen_outside() {
    // Smooth flare from the replaceable head to the grip, then the radio.
    intersection() {
        translate([0,0,cap_datum]) slab([60,60,40]);
        hull() {
            translate([0,0,cap_datum]) cylinder(r=bezel_r,h=1.95);
            pen_axis() axial(12,13,5.5);
        }
    }
    pen_axis() {
        axial(12.5,49,5.50);
        axial(49,58,5.50,barrel_r);
        // Ease the tail between the raised band seats. The inside, longitudinal
        // rails and band roots stay fixed. Use tail_relief=0 for the straight control.
        axial(57.9,68.5,barrel_r);
        axial(68.5,72.5,barrel_r,barrel_r-tail_relief);
        axial(72.5,106.0,barrel_r-tail_relief);
        axial(106.0,110.0,barrel_r-tail_relief,barrel_r);
        axial(110.0,tail-1.45,barrel_r);
        axial(tail-1.5,tail,barrel_r,8.6);
    }
}
module pen_bore() {
    head_cap_bore();
    hull() {
        translate([0,0,6.60]) cylinder(r=3.96,h=.28);
        pen_axis() axial(11.8,13,3.94);
    }
    pen_axis() {
        axial(12,49,3.94);
        axial(49,58,3.94,bore_r);
        axial(57.9,tail-1.65,bore_r);
        // Low-voltage dry-contact pair enters under the replaceable sleeve.
        translate([0,4.5,key_port]) rotate([90,0,0]) cylinder(d=2.2,h=4,center=true);
    }
}
module pen_channel() {
    // Two longitudinal rails grip the PCB edge, clear of antenna and solder.
    intersection() {
        axial(56,108,8.77);
        union() {
            for (s=[-1,1]) scale([s,1,1]) {
                translate([7.55,1.4,85.95]) slab([.56,3.2,19.65]);
                for (dy=[.54,2.45]) translate([7.72,dy,86.4]) slab([1.86,.80,18.6]);
                translate([7.6,1.5,105.18]) slab([1.76,1.95,.80]);
                translate([7.55,1.5,82.4]) slab([2.34,1.95,1.5]);
            }
            // Raised skirts carry the battery by its edges with a separate loom channel.
            for (s=[-1,1]) {
                translate([s*7.44,0,58.25]) slab([1.72,6,19.35]);
                translate([0,s*3.00,58.25]) slab([16.4,1.10,19.35]);
            }
            for (z=[57.40,77.39])
                for (s=[-1,1]) translate([s*5.75,0,z]) slab([4.55,5.6,.82]);
        }
    }
}
module band_cut(z,r) {
    difference() {
        axial(z,z+2.4,r+.2);
        axial(z-.1,z+2.5,r-.48);
    }
}
module pen_bands() {
    pen_axis() for (q=[[14,5.5],[65,barrel_r],[111,barrel_r]]) {
        difference() {
            axial(q[0]+.1,q[0]+2.3,q[1]+.2);
            axial(q[0],q[0]+2.4,q[1]-.48);
        }
    }
}
module pen_shell() {
    difference() {
        pen_outside();
        pen_bore();
        pen_axis() for (q=[[14,5.5],[65,barrel_r],[111,barrel_r]]) band_cut(q[0],q[1]);
    }
    pen_axis() pen_channel();
}
module pen_half(side) {
    intersection() {
        pen_shell();
        translate([side*18,0,0]) slab([36,300,165]);
    }
}
module pen_sleeve() {
    pen_axis() difference() {
        union() {
            axial(18,20,sleeve_r-.65,sleeve_r);
            axial(20,45,sleeve_r);
            axial(45,47,sleeve_r,sleeve_r-.65);
            // Flat target for the peelable primary contact.
            translate([0,sleeve_r,34]) rotate([90,0,0]) cylinder(d=7.65,h=1.40);
            translate([0,sleeve_r-.45,34]) slab([2.34,.9,6.95]);
        }
        axial(17,48,5.61);
        translate([0,-sleeve_r/2,17]) slab([1.2,sleeve_r+2,32]);
        translate([0,sleeve_r/2,key_port]) rotate([90,0,0]) cylinder(d=2.2,h=sleeve_r+2,center=true);
        // Low ribs at each end locate the grip by touch.
        for (t=[21,23.1,25.2,42.2,44.3])
            translate([0,0,t]) rotate_extrude() translate([sleeve_r+.20,0]) circle(r=.47,$fn=18);
    }
}
module pen_primary() {
    pen_axis() translate([0,sleeve_r,34]) rotate([-90,0,0]) rotate([0,0,-90])
        grip_switch(key_len());
}
module pen_harness() {
    // Dry-contact pair, six insulated nose conductors, and separate battery pair.
    pen_axis() {
        lead("key",[[5.15,3.06,103.30],[5.15,4.32,102],[4.52,4.40,80],
              [3.44,4.39,76],[3.44,4.39,59],[.94,2.65,48],
              [0,2.55,41],[0,3.6,key_port],[0,sleeve_r-.38,key_port]],.75);
        lead("point",[[0,3.30,83],[0,4.97,80],[0,4.97,58.65],[0,.17,46.7],[0,0,12]],1.37);
        lead("pack",[[0,.26,87.19],[0,-.52,84],[0,-.52,77.67]],1.06);
    }
    // Guide the loom up the elbow, keeping it out of the optical aperture.
    lead("point",[[0,-2.8,6.63],[0,-2.45,7.6],[0,-12*cos(pen_angle),axis_z+12*sin(pen_angle)]],1.36);
}
module pen_view() {
    color(graphite) bezel();
    color(ink) socket_wall();
    sliding_parts(seated);
    head_board();
    color(mist) head_liner();
    translate([-explode,0,0]) color(ink) pen_half(-1);
    translate([explode,0,0]) color(porcelain) pen_half(1);
    pen_board();
    pen_cell();
    if (explode==0) pen_harness();
    translate([0,0,explode]) {
        color(mist) pen_sleeve();
        pen_primary();
        color(graphite) pen_bands();
    }
}
