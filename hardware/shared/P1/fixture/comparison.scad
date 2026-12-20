// SPDX-License-Identifier: CERN-OHL-S-2.0
// PowerFinger P1. Millimetres. +Y points away from the palm. Z=0 at the
// four top mounting faces on either motion base. See README before making.
part = "family";
finger = 18;       // fitted width including soft liner [14..26]
ring_angle = 30;   // degrees above the surface [20..40]
grip = 21;         // cylindrical grip diameter [16..32]
pen_angle = 52;    // actual pivot angle, degrees above surface [30..70]
grip_length = 60;  // straight holding region [45..100]
fit = 0.25;        // clearance PER EDGE, measure a coupon
donor_width = 46;  // measured parallel side faces
donor_back = 22;   // deck centre to rear stop
donor_height = 18; // representative envelope, not a qualified mouse
donor_front = 48;
drop = 4.05;          // provisional PCB underside to optical reference
feet = 0.5;        // compressed pad + shim
focus = 2.45;      // provisional midpoint of 2.4–2.5 mm overlap, verify exact kit
tact = false;       // true for the removable six mm pushbutton alternative
tact_height = 4.3;  // measured housing base to relaxed plunger top
tact_stroke = 0.25;
travel = 0.30;     // RCG05200N reference only. Replace with verified installed stroke to stop.
contact_pcb = 1;   // Measured thickness under the dome, independent of the optical board.
contact_vent = 0.41;
dome_diameter = 5.3;
dome_tip = 1.20;   // Flat centred face. Check maximum finished diameter, including tolerance.
dome_stack = 0.33; // replace with actual dome plus retainer
gap = 1.25;        // package top to retained cup underside
chip = 1.45;       // measured DBV package above soldered board
pin = 3;           // nonmagnetic shaft diameter
magnet = 4;        // diameter of diametrically magnetized cylinder
magnet_t = 2;
explode = 0;
on_donor = false;

$fn = 56;
eps = 0.02;
pcb = 1;
deck = 4.8;
seat = -pcb - 8.6;
surface = seat - drop - focus;
pilot = 2.1;  // tap M2.5 on coupon first
sand = "#e6d9be";
navy = "#294056";
top = "#38a798";
accent = "#eb9443";
board = "#156a55";
metal = "#c7d1d8";
dark = "#24333a";
rose = "#bf5b4b";
assert(fit>=0.15 && fit<=0.45);
assert(finger>=14 && finger<=26 && ring_angle>=20 && ring_angle<=40);
assert(grip>=16 && grip<=32 && pen_angle>=30 && pen_angle<=70);
assert(grip_length>=45 && grip_length<=100);
assert(donor_width>=40 && donor_back>=19 && donor_front>=22 && donor_height>12);
assert(drop>=4 && drop<=9 && feet>=0.25 && feet<=1.2 && focus>=2.4 && focus<=3.2);
assert(contact_pcb>=0.90 && contact_pcb<=1.10);
assert(dome_tip>0 && dome_tip<=dome_diameter/4, "Dome actuator exceeds a quarter diameter");
assert(travel>=0.15 && travel<dome_stack && dome_stack<=0.55);
assert(gap>=0.8 && gap<=4 && chip>=1 && chip<=1.6);
assert(pin==3 && magnet==4 && magnet_t==2);

module slab(w,d,h,r=0) {
    if(r==0) translate([-w/2,-d/2,0]) cube([w,d,h]);
    else linear_extrude(h) offset(r=r) square([w-2*r,d-2*r],center=true);
}
module bore(d,h) {translate([0,0,-eps]) cylinder(d=d,h=h+2*eps);}
module across(d,l) {rotate([0,90,0]) cylinder(d=d,h=l,center=true);}
module corners() {for(x=[-15,15], y=[-14,14]) translate([x,y,0]) children();}
module pilots() {corners() translate([0,0,-5.5]) bore(pilot,5.5);}
module interface(h=deck) {
    difference() {
        slab(38,36,h,3);
        corners() {
            bore(2.9,h);
            translate([0,0,h-2.7]) bore(5.6,2.7);
        }
    }
}
heel_y = -64;
module pad_sites(extended) {
    for(x=[-15,25], y=extended?[heel_y,-14,14]:[-14,14])
        translate([x,y,surface]) children();
}

// Common hardware origin = optical axis. The 46 x 20 board runs from
// X=-16 to +30. Y points forward, flipped from KiCad's page coordinates.
cover_h=1.5;
cover_z=-cover_h-.1;
sole_h=2;
sole_z=surface+feet;
flange_z=focus-feet;
module sole_bolts() {for(x=[-9,17],y=[-12.1,12.1]) translate([x,y,0]) children();}
module cover_plan(h, extra=0) {
    translate([7,0,0]) slab(48+2*extra,22.4+2*extra,h,1.15+extra);
}
module light_cover() {cover_plan(cover_h);}
// Removable optical insert, below the chassis. Seat against an assumed
// inactive shoulder only. Verify the ray envelope and clip before building.
module light_sole(extended=false) {
    difference() {
        union() {
            translate([7,0,0]) slab(54,36,sole_h,3);
            translate([2.95,0,0]) slab(33,14,flange_z+1,1.5);
            // Same heel on A–D. The low E support has its own rear glides.
            if(extended) {
                translate([5,(heel_y-18)/2,0]) slab(48,-heel_y-8,sole_h,5);
                for(x=[-15,25]) hull() {
                    for(y=[heel_y,-21]) translate([x,y,sole_h+1.5]) sphere(d=4);
                    translate([x,(heel_y-21)/2,sole_h-.5]) slab(4,-heel_y-21,.5,.8);
                }
            }
        }
        translate([2.95,0,flange_z]) slab(30+2*fit,11+2*fit,3,1+fit);
        translate([2.95,0,-eps]) slab(27.6,8.8,5,.8);
        // Keep the harness tie above the sliding surface.
        translate([-18,0,sole_h-.9]) slab(2.6,17.6,1,.5);
        sole_bolts() {
            bore(2.3,sole_h);
            translate([0,0,-eps]) cylinder(d1=4.7+2*eps,d2=2.3,h=1.2+eps);
        }
    }
}
module light_base() {
    z = sole_z+sole_h;
    difference() {
        translate([7,0,z]) slab(54,36,-z,3);
        // Bearing ledge on unpopulated edges. Clear posts, leads and optics.
        translate([7,0,z-eps]) slab(43.6,17.6,-z+2*eps,1);
        for(y=[-7.544,7.544]) translate([26.01,y,z-eps]) bore(4.1,-z+eps);
        translate([7,0,seat]) slab(46+2*fit,20+2*fit,-seat+eps,.45);
        translate([0,0,cover_z]) cover_plan(-cover_z+eps,fit);
        // Harness exits left under the removable cover. Strap through the
        // vertical slots. Keep the centre of each glide fully supported.
        translate([-18,0,seat+pcb]) slab(7,10,7.1);
        for(sign=[-1,1]) {
            translate([-18,sign*7,z-eps]) slab(1.6,3.2,-z+2*eps,.55);
            translate([0,sign*15.1,z-eps]) slab(21,2.5,-z+2*eps,.8);
        }
        sole_bolts() translate([0,0,z-eps]) bore(1.65,3.6);
        pilots();
    }
}
// Provisional projection from the older family drawing. Confirm the kit.
// Window corners have 0.45 chamfers. Clip holes are routed, not plated.
module optical_pcb() {
    translate([0,0,seat]) difference() {
        translate([7,0,0]) slab(46,20,pcb);
        translate([0,0,-eps]) linear_extrude(pcb+2*eps)
          polygon([[-11.4,4.142],[-11.4,-4.142],[-10.95,-4.592],[16.85,-4.592],
                   [17.3,-4.142],[17.3,4.142],[16.85,4.592],[-10.95,4.592]]);
        for(y=[-7.544,7.544]) translate([26.01,y,0]) bore(3.252,pcb);
        for(i=[0:3]) {
            translate([-2+2*i,-6.172,0]) bore(.72,pcb);
            translate([-3+2*i,6.172,0]) bore(.72,pcb);
        }
        for(y=[-1.194,1.194]) translate([27.153,y,0]) bore(.72,pcb);
    }
}
module optic_bottom() {
    translate([2.95,0,seat-drop]) slab(30,11,drop-.1,1);
    translate([2.95,0,seat-.11]) slab(28,8.484,pcb+.11,1);
}
module optic_top() {
    translate([.5,0,seat+pcb]) slab(9.9,9.1,3.18);
    translate([26.8,0,seat+pcb+1.5]) rotate([0,-90,0]) cylinder(d=3,h=9);
}
module clip_envelope() {
    translate([11.9,0,seat+pcb+3.18]) slab(34,10.5,3.2,1);
    for(y=[-7.544,7.544]) {
        translate([26.01,y,seat-2]) cylinder(d=3,h=pcb+2+3.8);
        translate([26.01,y/2,seat+pcb+3.35]) slab(4.6,11,2,1);
    }
}
module light_model(extended=true,lift=explode) {
    light_leads();
    color(sand) translate([0,0,sole_z-2*lift]) light_sole(extended);
    color(board) optical_pcb();
    color(metal) translate([0,0,-lift]) optic_bottom();
    color(dark) translate([0,0,lift]) optic_top();
    color(accent) translate([0,0,2*lift]) clip_envelope();
    color(navy) translate([0,0,cover_z+3*lift]) light_cover();
    color(sand) translate([0,0,-2*lift]) pad_sites(extended) cylinder(h=feet,d=6);
}

// Use the hard rear shell and unmodified factory feet. No material below
// donor, no loading of its buttons. Use opposite pairs of soft-tipped screws.
module donor_base() {
    width=donor_width+2*fit;
    depth=donor_back+18+fit;
    h=6;
    difference() {
        union() {
            translate([0,18-depth/2,-h]) slab(width+9,depth,h,1.5);
            for(s=[-1,1]) translate([s*(width/2+2),18-depth/2-1.45,-h-9])
                slab(4,depth+2.3,10,0.7);
            translate([0,-donor_back-fit-1.5,-h-7]) slab(width+4,3,10,1);
        }
        for(y=[-11,10]) translate([0,y,-h-4.5]) across(2.5,width+10);
        for(x=[-9,9]) translate([x,0,-h-eps]) slab(5.5,18,h+2*eps,2);
        translate([0,-donor_back/2,-h-eps]) slab(8,donor_back+6,h+2*eps,1);
        pilots();
    }
}
module donor_model() {
    color("#9aabba") translate([0,(donor_front-donor_back)/2,-6-donor_height])
        slab(donor_width,donor_back+donor_front,donor_height,4);
    color(dark) translate([0,donor_front-2,-6-donor_height/2])
        rotate([-90,0,0]) cylinder(d=3,h=12);
}

// The floating shoe stops against the flat deck, never against the PCB.
// Adjust the replaceable thin centre striker and shoulder shims after testing.
button_deck=tact ? 6.4 : deck;
stroke=tact ? tact_stroke : travel;
striker_d=tact ? 2 : dome_tip;
floor_z=tact ? 1.5 : 3.2;
striker=button_deck+stroke-floor_z-(tact ? tact_height : contact_pcb+dome_stack);
assert(tact_height>=3.8 && tact_height<=4.8 && tact_stroke>=0.1 && tact_stroke<=0.4);
assert(striker>0);
module guides() {for(x=[-15,15],y=[-8.5,8.5]) translate([x,y,0]) children();}
module ring_plate() {
    difference() {
        interface(button_deck);
        if(tact) {
            translate([0,0,floor_z]) slab(6+2*fit,6+2*fit,button_deck,0.35);
            for(s=[-1,1]) translate([s*4,-7,0.9]) slab(2.6,23,7,0.5);
        } else {
            translate([0,-1.5,floor_z]) slab(10+2*fit,13+2*fit,deck,0.4);
            translate([0,0,-eps]) cylinder(h=deck+2*eps,d=3);
            translate([0,-9,-eps]) slab(4.5,19,1.35-vent_error); // lateral vent under plate
            translate([0,-12,1.1]) slab(6,14,5); // recessed wire exit
        }
        guides() translate([0,0,0.7]) bore(1.65,button_deck);
        for(s=[-1,1]) translate([s*17,0,button_deck-1.5]) slab(7,12,1.6,0.7);
    }
}
module contact_model(use_tact=tact,base=floor_z) {
    if(!use_tact) contact_leads(base);
    if(use_tact) {
        color(dark) translate([0,0,floor_z]) slab(6,6,3.5,0.3);
        color(accent) translate([0,0,floor_z+3.5]) cylinder(d=3,h=tact_height-3.5);
    } else {
        color(board) translate([0,0,base]) difference() {
            translate([0,-1.5,0]) slab(10,13,contact_pcb);
            bore(contact_vent,contact_pcb);
        }
        color(metal) translate([0,0,base+contact_pcb]) cylinder(d1=dome_diameter,d2=1.6,h=dome_stack);
    }
}
// Keep a continuous test path through the finished hole and under the plate.
// The lateral passage opens behind the support, even on a flat mounting face.
vent_error = 0;
module plate_vent_check() {
    if(!tact) intersection() {
        union() {ring_plate(); contact_model(); remote_base();}
        union() {
            translate([0,0,0.55]) cylinder(d=0.30,h=floor_z+contact_pcb-0.55-eps);
            translate([0,-9.5,0.45]) slab(0.30,19.2,0.30);
        }
    }
}
module ring_shoe() {
    // Cylinder axis is parallel to the slope. Width is a fit parameter,
    // independent of the retention band. Two separate hook-and-loop tabs.
    r=finger/2;
    rise=tan(ring_angle);
    z0=3.7+11*rise;
    difference() {
        union() {
            slab(38,22,2.6,2);
            intersection() {
                slab(23,22,32,2);
                translate([0,0,z0+3.7]) rotate([-ring_angle,0,0])
                    translate([0,0,-40]) slab(45,70,40);
            }
        }
        translate([0,0,z0+r/cos(ring_angle)]) rotate([90-ring_angle,0,0])
            cylinder(r=r,h=90,center=true);
        guides() bore(2.6,3);
        // Rear solder tails need clearance even at full stroke.
        translate([0,-8,-eps]) slab(11,8,1.4,0.5);
        for(s=[-1,1]) translate([s*15,0,-eps]) slab(2.8,10,3,1.2);
    }
}
module button_model() {
    translate([0,0,button_deck+stroke]) {
        color(accent) translate([0,0,-striker]) cylinder(h=striker,d=striker_d);
        color(top) ring_shoe();
    }
}

module puck() {
    difference() {
        union() {
            interface();
            hull() {
                translate([0,0,deck-1]) slab(34,22,1,3);
                translate([0,0,deck+4]) scale([1.25,1,1]) cylinder(r=12,h=1);
            }
        }
        translate([0,0,deck+12]) scale([1.24,1,1]) sphere(r=10.5);
        // Tool access at all four corners even with a large fingertip.
        corners() translate([0,0,deck-0.1]) cylinder(h=12,d=6);
    }
}

// Optional lower remote-switch trial. The optics, feet and cabling stay in
// the same nose. The hand and its bearing pads move 39 mm behind the lens.
// Include the compressed liner when checking the height constraint.
offset_y=-39;
low_mid=2.3+8.5*tan(ring_angle);
low_width=max(25,finger+3);
module low_pad_sites() {
    for(s=[-1,1]) translate([s*(low_width/2-3),offset_y-4,surface]) children();
}
module low_bridge() {
    z=surface+feet;
    difference() {
        interface();
        translate([0,0,-eps]) slab(20,22,deck+2*eps,4);
    }
    // Brace outside the back wall of LIGHT without obstructing its left exit.
    translate([0,-21,z]) slab(21,5,deck-z,0.65);
    translate([0,-19,0]) slab(21,6,deck,1);
}
module low_support() {
    z=surface+feet;
    r=finger/2;
    union() {
        low_bridge();
        translate([0,-31,z]) slab(20,22,2,1);
        translate([0,offset_y,z]) difference() {
            union() {
                slab(low_width+12,17,2.25,2);
                intersection() {
                    slab(low_width,17,26,2);
                    translate([0,0,low_mid+3.2]) rotate([-ring_angle,0,0])
                        translate([0,0,-36]) slab(42,58,36);
                }
            }
            translate([0,0,low_mid+r/cos(ring_angle)]) rotate([90-ring_angle,0,0])
                cylinder(r=r,h=90,center=true);
            for(s=[-1,1]) translate([s*(low_width/2+2.5),0,-eps]) slab(2.4,10,3,1);
            // Keep loops above the glide plane.
            for(s=[-1,1]) translate([s*(low_width/2+5),0,-eps]) slab(5,11,1.05);
        }
    }
}
module low_model() {
    color(navy) light_base();
    light_model(false);
    color(sand) low_pad_sites() cylinder(h=feet,d=5);
    color(top) low_support();
}

// Sacrificial pilot, tap, clearance and layered board-seat sample.
module coupon() {
    difference() {
        slab(46,20,6,2);
        for(i=[0:5]) translate([-18+7*i,5,0]) bore([1.65,2.1,2.5,2.9,3.3,3.4][i],6);
        for(i=[0:2]) translate([-14+14*i,-4,4]) slab(10+2*fit+0.2*(i-1),7,3);
        translate([-23,-4,0]) bore(3,6);
    }
}
include <pen.scad>
include <service.scad>
include <socket.scad>
include <remote.scad>
include <roller.scad>
include <ball.scad>
include <leads.scad>
include <low_press.scad>

// Report the same evaluated parameters used to build the meshes.
if(part=="interference") echo("P1-DIM", [
    ["finger",finger], ["ring_angle_deg",ring_angle], ["grip",grip],
    ["pen_angle_deg",pen_angle], ["grip_length",grip_length], ["fit_per_edge",fit],
    ["pivot_y",pivot_y], ["pivot_z",pivot_z], ["heel_behind",-heel_y],
    ["low_foot_half",low_width/2-3], ["low_heel_behind",4-offset_y],
    ["press_foot_half",press_foot_x], ["press_heel_behind",-press_foot_y],
    ["press_offset",-press_y], ["press_stop",press_stop], ["press_striker",press_striker],
    ["press_centre_rest",feet+press_stop+travel+press_mid],
    ["deck",deck], ["cover_below_deck",-cover_z], ["sole_below_deck",-sole_z],
    ["donor_width",donor_width], ["donor_back",donor_back], ["donor_height",donor_height],
    ["donor_front",donor_front], ["drop",drop], ["feet",feet], ["focus",focus],
    ["optical_z",-surface], ["optical_board_width",46], ["optical_board_depth",20],
    ["optical_cover_clearance",cover_z-seat-pcb-6.38],
    ["optical_flange_above_sole",flange_z], ["optical_board_top",focus+drop+pcb],
    ["dome_diameter",dome_diameter], ["dome_tip",dome_tip],
    ["contact_pcb",contact_pcb], ["contact_vent",contact_vent],
    ["dome_stop_gap",dome_stack-travel],
    ["remote_lift_deg",lift_angle], ["remote_tip_shift",tip_shift],
    ["travel",travel], ["dome_stack",dome_stack], ["tact_height",tact_height],
    ["tact_stroke",tact_stroke], ["gap",gap], ["chip",chip], ["probe_bore",probe_bore],
    ["guide_h",guide_h], ["dome_striker",deck+travel-3.2-contact_pcb-dome_stack],
    ["switch_striker",6.4+tact_stroke-1.5-tact_height],
    ["remote_arm",arm], ["remote_hub_radius",hub_r], ["remote_axle_bore",arm_bore],
    ["socket_bore",6+2*fit], ["socket_bushing_out",5.5-socket_y],
    ["wire_envelope",wire_d], ["coupled_bend_radius",bend_r],
    ["coupled_loom_to_lid",lid_z-ball_z-arc_z-bend_r-wire_d/2],
    ["remote_dome_projection",stop_z+travel-3.2-contact_pcb-dome_stack],
    ["remote_tact_projection",stop_z+tact_stroke-1.5-tact_height],
    ["remote_far_travel_dome",3*travel], ["remote_far_travel_tact",3*tact_stroke],
    ["ball_diameter",ball_diameter], ["sleeve_diameter",roller_diameter],
    ["coupled_axle_radius",axle_x], ["coupled_axle_height",ball_z],
    ["coupled_bore",roller_bore], ["coupled_shaft",rod_length], ["coupled_lip_d",2*lip_r],
    ["coupled_board_offset",-card_y], ["coupled_pivot_above_surface",roof_z+pivot_z+feet],
    ["finger_centre_rest",-surface+deck+travel+3.7+11*tan(ring_angle)],
    ["puck_centre",-surface+deck+12-10.5], ["low_centre_rest",feet+low_mid],
    ["low_yaw_shift_at_3deg",abs(offset_y)*sin(3)], ["spacer",spacer_h],
    ["shaft",dial+7-cup_floor-cup_h-2], ["magnet_face_to_chip",gap+0.8],
    ["hall_x",hall_x], ["hall_y",hall_y], ["hall_depth",hall_depth],
    ["magnet_face_to_hall",gap+0.8+hall_depth],
    ["neighbour_magnet_to_hall",norm([axle_x-cup_y-.8-magnet_t/2,axle_x-cup_y+gap+hall_depth])]
]);

module assembly(style, donor=on_donor) {
    if(donor) {color(navy) donor_base(); donor_model();}
    else {color(navy) light_base(); light_model();}
    translate([0,0,donor?explode:4*explode]) {
        if(style=="ring") {
            color(sand) ring_plate();
            translate([0,0,explode]) contact_model();
            translate([0,0,2*explode]) button_model();
        }
        if(style=="puck") color(top) puck();
        if(style=="pen") {
            color(sand) pen_fork();
            at_pivot() {
                color(top) pen_grip();
                if(part=="pen") at_radio() {
                    color(navy) core_tray();
                    core_model();
                }
            }
        }
    }
}

if(part=="low_support") low_support();
else if(part=="low") low_model();
else if(part=="press_carrier") press_carrier();
else if(part=="press_shoe") press_shoe();
else if(part=="low_press") low_press();
else if(part=="coupon") coupon();
else if(part=="light_base") light_base();
else if(part=="light_cover") light_cover();
else if(part=="light_sole") light_sole();
else if(part=="balance_sole") light_sole(true);
else if(part=="light_registration") optical_pcb();
else if(part=="optics") {color(navy) light_base(); light_model();}
else if(part=="donor_base") donor_base();
else if(part=="ring_plate") ring_plate();
else if(part=="ring_shoe") ring_shoe();
else if(part=="puck") puck();
else if(part=="pen_fork") pen_fork();
else if(part=="pen_grip") pen_grip();
else if(part=="core_tray") core_tray();
else if(part=="axis_base") axis_base();
else if(part=="axis_bridge") axis_bridge();
else if(part=="cup") cup();
else if(part=="cap") cap();
else if(part=="knob") knob();
else if(part=="spacer") spacer();
else if(part=="service") service();
else if(part=="socket") socket_assembly();
else if(part=="socket_primary") socket_shell();
else if(part=="socket_aux") socket_shell(false,true);
else if(part=="socket_lid") socket_shell(true);
else if(part=="remote") remote();
else if(part=="remote_base") remote_base();
else if(part=="remote_paddle") remote_paddle();
else if(part=="service_base") service_base();
else if(part=="service_guide") service_guide();
else if(part=="axis") roller();
else if(part=="ball_base") ball_base();
else if(part=="ball_lid") ball_lid();
else if(part=="ball") ball_assembly(false);
else if(part=="rolling_pen") ball_assembly();
else if(part=="ball_test") {
    translate([100,100,100]) cube(1);
    ball_checks();
}
else if(part=="radio") {color(navy) core_tray(); core_model(); core_leads();}
else if(part=="ring" || part=="sled" || part=="pen") assembly(part=="sled"?"puck":part);
else if(part=="family") {
    translate([-59,0,0]) assembly("ring");
    assembly("puck");
    translate([59,0,0]) assembly("pen");
}
else if(part=="interference") include_collision_checks();
else assert(false,str("unknown part ",part));
