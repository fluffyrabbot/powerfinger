// SPDX-License-Identifier: CERN-OHL-S-2.0
// Repositionable dry contact. All patterns look DOWN from the touch side.
// Top conductor is on the INSIDE of the upper sheet. Mirror its printing tool.
// Allowance for leg termination at the end of the tail. Verify process and force.
key_d = 7.2;
key_h = .58;
key_width = 1.36;
function key_len() = form=="pen" ? 6.25 : form=="puck" ? 11.48 : strap_x-.08;

module key_outline(length) {
    union() {
        circle(d=key_d);
        translate([3, -key_width/2]) square([length-3,key_width]);
    }
}
module poles(length) {
    for (s=[1,-1]) scale([1,s,1]) {
        intersection() {
            circle(r=1.92);
            translate([-2,.17]) square(4);
        }
        translate([.68,.17]) square([length-.80,.36]);
    }
}
module key_spacer() {
    difference() {
        circle(d=key_d);
        circle(d=4.84);
        translate([-4,-.20]) square([2,.4]); // vent toward sheltered edge
        translate([1.9,-.62]) square([2,1.24]); // insulate both tracks below
    }
}
module key_pattern(layer,length) {
    if (layer=="base") key_outline(length);
    else if (layer=="poles") poles(length);
    else if (layer=="spacer") key_spacer();
    else if (layer=="bridge") circle(d=3.10);
    else if (layer=="cover") circle(d=key_d);
    else if (layer=="tail") translate([2.24,-key_width/2])
        square([length-3.44,key_width]);
    else if (layer=="target") circle(d=5.5);
    else assert(false,str("Unknown key pattern ",layer));
}
module grip_switch(length) {
    // Disc includes the soft targeting ridge. The narrow tail is insulated
    // up to the joint, then covered after bonding to a stranded pair.
    color(accent) {
        cylinder(h=.38,d=key_d);
        translate([0,0,.36]) cylinder(h=key_h-.36,d1=5.5,d2=4.9);
        translate([3,-key_width/2,0]) cube([length-3,key_width,.23]);
    }
}
