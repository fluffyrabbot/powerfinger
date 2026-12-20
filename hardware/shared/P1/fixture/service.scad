// SPDX-License-Identifier: CERN-OHL-S-2.0
// P1 controller service cradle. Board TOP view, Y down the PCB is -Y here.
// Align the left and lower board edges against the two hard datums. The
// overhanging antenna and all three wire bundles have separate open exits.
probe_bore=1.05;  // finished sleeve bore, select from the actual spring probe
guide_h=6;
stand=3;
guide_z=stand+pcb+0.35;
assert(probe_bore>=0.85 && probe_bore<=1.1);
assert(guide_h>=4 && guide_h<=10);
module service_bolts() {for(x=[12,25]) translate([x,-23.5,0]) children();}
module service_pins() {for(i=[0:5]) translate([17.25+i*1.6,-18.62,0]) children();}
module key_boss() {translate([16,-23.5,0]) children();}
module service_base() {
    difference() {
        union() {
            translate([12,-13,0]) slab(32,32,stand,1.4);
            // Two contact datums. Only the back and right stops have clearance.
            translate([-1.5,-14.2,2]) slab(3,3.4,2.2);
            translate([18.5,-23.6,2]) slab(19,7.2,guide_z-2,0.7);
            for(x=[6,22]) translate([x,fit+1.2,2]) slab(6,2.4,2,0.5);
            translate([28.5,-18.6,0]) slab(5,4.2,stand,0.45);
            translate([28+fit+1.15,-18.6,2]) slab(2.3,2.4,2,0.4);
            // Positive key prevents reversed installation of the probe guide.
            key_boss() translate([0,0,guide_z-eps]) cylinder(d=2,h=1.5+eps);
        }
        service_bolts() translate([0,0,-eps]) bore(pilot,guide_z+1);
        // Access to lift the unpowered board without prying on the module.
        translate([12,-10,-eps]) slab(10,11,stand+2*eps,2);
        for(x=[-1,5]) translate([x,-25.5,-eps]) slab(2,5,stand+2*eps,0.8);
    }
}
module service_guide() {
    difference() {
        translate([18.5,-22.15,0]) slab(19,10,guide_h,0.7);
        service_bolts() bore(2.9,guide_h);
        key_boss() bore(2.3,guide_h);
        service_pins() bore(probe_bore,guide_h);
        // Tactile notch beside pad 1 (BOOT).
        translate([15.4,-17.1,0]) bore(1.9,guide_h);
    }
}
module service() {
    color(navy) service_base();
    translate([0,-10,stand-4.2+explode]) core_model();
    color(top) translate([0,0,guide_z+3*explode]) service_guide();
    // Location only. Select and retain shrouded spring contacts separately.
    color(accent) service_pins() translate([0,0,stand+pcb+5*explode])
        cylinder(d=0.5,h=guide_h+4);
}
module service_collisions() {
    intersection() {service_base(); translate([eps,-10+eps,stand-4.2+eps]) core_model();}
    intersection() {service_base(); translate([0,0,guide_z+eps]) service_guide();}
    intersection() {translate([0,0,guide_z]) service_guide();
                    translate([0,-10,stand-4.2]) core_model();}
}
