// SPDX-License-Identifier: CERN-OHL-S-2.0
// Removable split shell for a stationary 3.5 mm passive switch input.
// Tayda A-865 drawing. Front at Y=0. Both halves export flat side down.
// Locate the rectangular body, independent of the unconfirmed thread pitch.
socket_floor = 13.5;
socket_roof = 8.5;
socket_face = 2.6;
socket_y = socket_face+fit;
socket_error = 0; // deliberate bushing displacement for the collision test
module socket_hardware() {
    // Single bounding solid for body plus clearance envelopes of all terminals.
    color(dark) translate([0,socket_y+4.5,socket_floor-4.5]) slab(9,9,10.5);
    color(metal) translate([0,socket_y,socket_floor]) rotate([90,0,0])
        difference() {cylinder(d=6,h=5.5); bore(3.6,5.5);}
    color(metal) {
        translate([0,socket_y+11.5,socket_floor-3.8]) slab(2,6,8.8);
        translate([0,socket_y+.7,socket_floor-9.2]) slab(2,.8,5);
    }
}
module socket_fasteners() {
    for(x=[-8,8], y=[5.4,27.6]) translate([x,y,0]) children();
}
module socket_shell(lid=false,auxiliary=false) {
    h = lid?socket_roof:socket_floor;
    // Support the socket around the solder tags, limit axial play and
    // remove it vertically after undoing the cover screws.
    difference() {
        translate([0,16.5,0]) slab(22,33,h,2.2);
        translate([0,16.5,2]) slab(10.5,33-2*socket_face,h,0);
        for(y=[0,33]) translate([0,y,h]) rotate([90,0,0])
            cylinder(d=y==0 ? 6+2*fit : 5.6,h=6,center=true);
        socket_fasteners() bore(lid?2.9:pilot,h);
        if(!lid) {
            // Slots in the floor for a removable soft cable tie.
            for(s=[-1,1]) translate([s*3.7,23,-eps]) slab(1.9,4.4,3,.5);
            translate([0,23,-eps]) slab(9.6,4.8,1.1,.5);
            // One or two fingertip grooves on both sides near the plug.
            for(x=[-11,11],y=auxiliary?[10,15]:[10])
                translate([x,y,0]) bore(2.8,h);
        }
    }
    // Cradle shoulders. A central channel clears the downward terminal
    // and both rear terminals. Shim against the measured insulating body.
    for(s=[-1,1]) {
        translate([s*4,socket_face+5,1]) slab(3,10.4,h-(lid?6:4.5)-fit-1);
        translate([s*4,socket_face+10.5+2*fit,1]) slab(3,3,h-1);
        translate([s*(5.15+fit),socket_face+4.5+fit,1]) slab(1.3,9+2*fit,h-1);
    }
    if(!lid) difference() {
        translate([0,23,1.5]) slab(11,6,h-3.5);
        for(s=[-1,1]) translate([s*3.7,23,1]) slab(1.9,4.4,h,.5);
    }
}
module socket_top() {
    translate([0,0,socket_floor+socket_roof]) mirror([0,0,1]) socket_shell(true);
}
module socket_assembly() {
    color(navy) socket_shell();
    translate([0,0,explode]) socket_hardware();
    color(top) translate([0,0,3*explode]) socket_top();
}
module socket_checks() {
    intersection() {
        translate([socket_error,0,0]) socket_hardware();
        union() {socket_shell(); socket_top();}
    }
    intersection() {socket_shell(false,true); translate([0,0,eps]) socket_top();}
    // Dummy pair and screw envelopes, absent the intentional thread contact.
    intersection() {
        union() {
            translate([0,29,socket_floor]) slab(3.6,14,1.8);
            socket_fasteners() translate([0,0,socket_floor+eps]) cylinder(d=2.5,h=10);
        }
        union() {socket_shell(); socket_top();}
    }
}
