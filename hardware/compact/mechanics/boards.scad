// SPDX-License-Identifier: CERN-OHL-S-2.0
// Millimetres. B copper sits at local z=0. Packages include a solder allowance.
// Use the actual placement list, including underside parts, for fit checks.
include <placements.scad>

pcb_t = 0.80;
contact_proud = .035; // measured height of SW1 lands above the seating plane
radio_h = 2.25;
module_w = 12.15;
antenna = 4.09;
pack = [18.5, 12.6, 4.4]; // Proposed protected POUCH AND PCM envelope, wires separate.

function poses(k) = k=="tip" ? tip_parts : k=="puck" ? puck_parts :
                    k=="pen" ? pen_parts : ring_parts;
function outline(k) = k=="puck" ? puck_outline : k=="pen" ? pen_outline : ring_outline;

module slab(dim, z=0) {
    translate([-dim.x/2,-dim.y/2,z]) cube(dim);
}
module soft_box(dim, r, z=0) {
    translate([0,0,z]) linear_extrude(dim.z)
        offset(r=r) square([dim.x-2*r,dim.y-2*r],center=true);
}
module pcb_outline(k, delta=0) {
    if (k=="tip") circle(r=4.5+delta);
    else offset(delta=delta) polygon(outline(k));
}
module radio_pkg(rf_only=false) {
    if (rf_only)
        translate([0,antenna/2,0]) slab([module_w,antenna,radio_h]);
    else {
        color(board_color) translate([0,-3.885,0]) slab([module_w,15.95,0.76]);
        color(metal) translate([0,-5.97,0.76]) slab([10.55,11.35,radio_h-.76]);
        color(copper) for (i=[-1,1]) for (j=[0:8])
            translate([i*5.65,-.86-1.27*j,0]) slab([1.70,.72,.14]);
    }
}
// Conservative prisms per fitted package. SW1 and the solder tails are copper lands.
function envelope(k) =
    k=="C0805" ? [2.30,1.55,1.55] :
    k=="C0603" ? [1.9,1.1,1.10] :
    k=="R0603" ? [1.9,1.1,.70] :
    k=="SOT23" ? [3.2,3.1,1.42] :
    k=="TPS22919_DCK" ? [2.60,2.25,1.22] :
    k=="RT9080_J5" ? [3.2,3.1,1.25] :
    k=="JST_ACH_2" ? [4.35,4.55,1.60] :
    k=="PAT9125EL" ? [3.60,3.30,1.20] :
    k=="Link" ? [6.3,1.12,.68] :
    k=="Click" ? [2.6,1.30,.68] :
    k=="SWD" ? [5.90,.80,.04] :
    k=="Travel" ? [2.3,1.1,contact_proud] : undef;

module package_model(k) {
    if (k=="MS50SFA1") radio_pkg();
    else if (k=="Arc")
        color(copper) for (i=[0:5])
            translate([(i-2.5)*1.1, -[2.1,2.72,3,3,2.72,2.1][i],0])
                slab([.75,1,.72]);
    else {
        size=envelope(k);
        assert(!is_undef(size),str("No package dimensions for ",k));
        if (k=="Travel")
            color(copper) for (i=[-1,1])
                translate([i*.675,0,0]) slab([.95,1.1,contact_proud]);
        else color(k=="PAT9125EL" ? "#181815" : k=="JST_ACH_2" ? porcelain :
                   k=="Click"||k=="Link"||k=="SWD" ? copper : metal) slab(size);
    }
}
module placed(k, ref="") {
    for (p=poses(k)) if (ref=="" || p[0]==ref)
        translate([p[3],p[4],p[2]=="F" ? pcb_t : 0])
            rotate([0,0,p[5]])
                rotate([0,p[2]=="B" ? 180 : 0,0]) package_model(p[1]);
}
module assembly_board(k) {
    color(board_color) linear_extrude(pcb_t) pcb_outline(k);
    placed(k);
}
module antenna_space() {
    // Keep the top and bottom of the radiating section open by at least 4.
    for (h=[pcb_t-4,pcb_t+radio_h])
        translate([0,antenna/2,h]) slab([module_w,antenna,4]);
}
module pack_gauge() {
    color("#b2bac3") slab(pack);
}
// A circumscribed wire reserve. Inflate polyhedron vertices so flat facets
// cannot understate the requested bundle diameter. Branch lengths are
// centre lines, before fanout, bending, termination and service allowances.
function span(points,i=1) = i>=len(points) ? 0 : norm(points[i]-points[i-1])+span(points,i+1);
measure_leads = part=="loom";
module lead(group,points,d) {
    facets=20;
    if (measure_leads) echo([group,d,span(points)]);
    color("#bc753b") for (n=[0:len(points)-2]) hull()
        for (i=[n,n+1]) translate(points[i]) sphere(d=d/pow(cos(180/facets),2),$fn=facets);
}
