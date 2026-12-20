// SPDX-License-Identifier: CERN-OHL-S-2.0
// Straight tail clearance from the pad centres. Allow 1.50 mm per wire
// against a candidate 1.38 mm maximum OD. No solder fillet or boot implied.
wire_d=1.50;
wire_z=wire_d/2+eps;
wire_error=0;    // deliberate lift into the moving contact shoe
bend_r=4;        // assumed static centreline radius in the coupled encoder
arc_z=8.25;      // relative to the shaft centre
lead_colour="#a75743";

module core_leads() {
    color(lead_colour) {
        for(y=[8.45,6.45,3.6,1.6,-.4]) translate([-3.5,y,5.2+eps]) slab(10,wire_d,wire_d);
        for(x=[1.6:2:7.6]) translate([x,-13.55,5.2+eps]) slab(wire_d,10,wire_d);
    }
}
module light_leads() {
    color(lead_colour) for(y=[-3:2:3]) translate([-21.45,y,seat+pcb+eps]) slab(14,wire_d,wire_d);
}
module contact_leads(base) {
    color(lead_colour) for(x=[-1,1])
        translate([x,-14.4,base+contact_pcb+eps+wire_error]) slab(wire_d,16,wire_d);
}
module axis_leads() {
    color(lead_colour) for(i=[2:2:8])
        translate([i-hall_x,hall_y-10.45-8,axis_seat+pcb+eps]) slab(wire_d,16,wire_d);
}

// Continuous ribbon envelope over the upper end of a vertical AXIS board,
// behind its slot, then down to the exit in the rear wall. The path must
// remain clear even with the cover on and through a complete shaft turn.
function bend_top(r) = [for(t=[0:5:180]) [bend_r*(cos(t)-1)+r*cos(t),arc_z+(bend_r+r)*sin(t)]];
function bend_out(r,z) = [for(t=[0:5:90]) [(bend_r-r)*cos(t)-3*bend_r,z+bend_r-(bend_r-r)*sin(t)]];
function lead_face(r,z) = concat([[r,10.45-hall_y]],bend_top(r),bend_out(r,z),[[-24,z+r]]);
module bend_bundle() {
    low=base_t+1.55-ball_z;
    outer=lead_face(wire_d/2,low);
    inner=lead_face(-wire_d/2,low);
    color(lead_colour) translate([5-hall_x,card_y+pcb+wire_z,0])
        multmatrix([[0,0,1,0],[1,0,0,0],[0,1,0,0]])
            linear_extrude(6+wire_d,center=true)
                polygon(concat(outer,[for(i=[len(inner)-1:-1:0]) inner[i]]));
}
module lead_checks() {
    intersection() {light_leads(); union() {
        light_base(); translate([0,0,cover_z]) light_cover(); clip_envelope(); optic_top();
    }}
    if(!tact) intersection() {contact_leads(floor_z); union() {
        ring_plate(); translate([0,0,button_deck]) ring_shoe();
        press_pose() remote_paddle();
    }}
    intersection() {core_leads(); core_tray();}
    intersection() {
        translate([0,-10,stand-4.2]) core_leads();
        union() {service_base(); translate([0,0,guide_z]) service_guide();}
    }
    intersection() {axis_leads(); union() {
        axis_base(); translate([0,0,cup_floor]) cylinder(d=16.5,h=cup_h+hub_h);
    }}
}
