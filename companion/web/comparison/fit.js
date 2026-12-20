// SPDX-License-Identifier: MIT
// Draw at native millimetre coordinates. Physical drawing under CERN-OHL-S-2.0.
"use strict";

(() => {
    const get = id => document.getElementById(id);
    const form = get("measure"), svgNS = "http://www.w3.org/2000/svg";
    const green = "#00685a", ink = "#132f39", warm = "#933417";

    // comparison.scad and low_press.scad, nominal dome, feet and optics.
    function heights(h, angle) {
        const slope = Math.tan(angle * Math.PI / 180);
        const travel = .30; // RCG05200N reference. Installed stroke still needs measurement.
        const shoe = 4.8 + travel + 3.7 + 11*slope;
        return {mouseHeight:h + 6 + shoe, high:16.10 + shoe, fixed:.5 + 2.3 + 8.5*slope,
            floating:.5 + 4 + travel + 1.4 + 5*slope};
    }

    function draw(w, h, front, back, finger, angle, grip, tilt) {
        const svg = document.createElementNS(svgNS, "svg");
        svg.setAttribute("viewBox", "0 0 210 297");
        svg.setAttribute("role", "img");
        svg.setAttribute("aria-label", "Full-size mouse envelope, support and angle gauges. Dimensions below.");
        function add(tag, attrs) {
            const e = document.createElementNS(svgNS, tag);
            for (const [k, v] of Object.entries(attrs)) e.setAttribute(k, v);
            svg.append(e);
            return e;
        }
        function label(x, y, text, size=3.5, bold=false, fill=ink, anchor="start") {
            add("text", {x, y, fill, "font-size":size, "font-family":"Arial, sans-serif",
                "font-weight":bold ? 700 : 400, "text-anchor":anchor}).textContent = text;
        }
        function line(x1, y1, x2, y2, stroke=ink, thick=.3, dash="none") {
            add("line", {x1,y1,x2,y2,stroke,"stroke-width":thick,"stroke-dasharray":dash});
        }
        function box(x, y, width, height, rx, dash, stroke, name) {
            add("rect", {x,y,width,height,rx,fill:"none",stroke,"stroke-width":.45,
                "stroke-dasharray":dash, "data-view":name});
        }

        label(14,15,"POWERFINGER  /  P1     +     PAPER FIT CHECK",4,true);
        label(14,27,"Try a support on a familiar mouse",7.5,true);
        label(14,35,"A4 at 100%. Turn off fit, margins and headers. Check both 50 mm scales. Leave the mouse closed and off.");
        label(14,46,"01    TOP VIEW   /   FRONT UP",3.7,true,green);
        label(115,46,"02    WIDTHS AND ANGLES",3.7,true,green);
        // OpenSCAD +Y is away from the palm. SVG +Y is down.
        const cx = 60, top = 51, cy = top + front;
        box(cx-w/2, top, w, front+back, 4, "none", ink, "donor");
        box(cx-19, cy-18, 38, 36, 3, "2 1", green, "deck");
        line(cx, top, cx, cy+back, ink,.2,".8 1");
        line(cx-w/2, cy, cx+w/2, cy, ink,.2,".8 1");
        add("circle", {cx,cy,r:1.5,fill:green});
        for (const x of [cx-w/2,cx+w/2]) for (const y of [cy-10,cy+11]) {
            line(x-2.6,y,x+2.6,y,warm,.6);
            line(x,y-2.6,x,y+2.6,warm,.6);
        }
        label(60,cy-6,"38 × 36",3.4,true,green,"middle");
        label(60,cy+7,"centre",3.3,false,ink,"middle");

        label(115,56,"Open trough with liner   /   "+finger+" mm",3.7,true);
        for (const x of [155-finger/2,155+finger/2]) line(x,61,x,80,ink,.5);
        line(155-finger/2,70.5,155+finger/2,70.5,ink,.25,"1 1");
        label(115,89,"Grip cross section   /   Ø"+grip+" mm",3.7,true);
        add("circle", {cx:155,cy:109,r:grip/2,stroke:ink,"stroke-width":.45,fill:"none"});
        line(155-grip/2,109,155+grip/2,109,ink,.25,"1 1");
        label(115,135,"Side view   /   Above horizontal",3.7,true);
        for (const [x, deg, text] of [[119,angle,"Finger"],[161,tilt,"Pen"]]) {
            line(x,177,x+32,177);
            const rad = Math.PI*deg/180;
            line(x,177,x+32*Math.cos(rad),177-32*Math.sin(rad),green,.75);
            label(x,185,text+"   "+deg+"°",3.55,true);
        }
        const rest = heights(h, angle);
        label(115,192,"Bare finger centre   /   Mouse A, B   "+rest.mouseHeight.toFixed(2),3.3,true);
        label(115,197,"P1 only    E   "+rest.fixed.toFixed(2)+"      F, G   "+rest.floating.toFixed(2),3.3,true);
        line(14,201,195,201,ink,.4);
        label(14,209,"SHELL   /   "+w+" wide, "+h+" high",3.7,true);
        label(14,216,"From centre   "+front+" forward, "+back+" back");
        label(14,223,"Solid outline   Mouse envelope");
        label(14,230,"Dashes   Support edge, clear of buttons");
        label(14,237,"Crosses   Four opposing side contacts");
        label(14,244,"10 ahead and 11 behind, 4.5 below top");
        label(115,209,"CHECK BEFORE MAKING PARTS",3.7,true,warm);
        label(115,217,"□  Flat top and parallel sides");
        label(115,224,"□  Feet and lens unobstructed");
        label(115,231,"□  Buttons, wheel and cable clear");
        label(115,238,"□  Reach is comfortable");
        label(115,245,"□  Support is easy to leave");
        for (let i=0;i<=50;i++) {
            const len = i%10 === 0 ? 5 : (i%5 === 0 ? 3 : 1.8);
            line(15+i,259,15+i,259-len);
            line(193,266-i,193-len,266-i);
        }
        line(15,259,65,259);
        line(193,216,193,266);
        label(15,266,"50 mm horizontal",3.6,true);
        label(152,266,"50 mm vertical",3.6,true);
        label(14,276,"Compare alongside the hand. Do not wrap, bind or load. The drawing cannot confirm fit, force or release.");
        label(14,283,"CERN-OHL-S-2.0    /    REVIEW ONLY    /    DIMENSIONS IN MILLIMETRES",3.2,true);
        return svg;
    }

    function update() {
        const data = Array.from(form.querySelectorAll("input"), el => el.valueAsNumber);
        const [w,h,front,back,finger,angle,grip,tilt] = data;
        const field = form.querySelector("input:invalid");
        const problem = field ? field.labels[0].textContent+" must be between "+field.min+
            " and "+field.max+" in steps of 0.1." : front+back > 145 ?
            "The combined length exceeds 145 mm. Use a larger sheet and draw the outline by hand." : "";
        get("print").disabled = !!problem;
        get("message").textContent = problem;
        get("preview").replaceChildren();
        get("command").textContent = get("summary").textContent = "";
        get("heights").hidden = !!problem;
        get("room").textContent = "";
        if (problem) return;

        get("preview").append(draw(...data));
        const rest = heights(h, angle);
        for (const [id, value] of Object.entries(rest)) get(id).textContent = value.toFixed(2);
        const room = 10 - rest.floating;
        get("room").textContent = room > 0 ?
            "F / G has about "+room.toFixed(2)+" mm left for padding and stack variation at the 10 mm target." :
            "F / G reaches or exceeds the 10 mm target before padding. Check a different angle or support.";
        get("summary").textContent = "All lengths in mm. Shell "+w+" wide, "+h+" high. Centre "+front+
            " from the front and "+back+" from the back. The 38 × 36 support is centred here. "+
            "Check both sides 10 ahead and 11 behind, 4.5 below the top. Open trough "+finger+
            " at "+angle+"°. Grip diameter "+grip+" at "+tilt+"°.";
        const flags = Array.from(form.querySelectorAll("input"), el => "--"+el.name+" "+el.valueAsNumber);
        get("command").textContent = "python3 scripts/p1_fixture.py --images "+flags.join(" ")+
            " --output build-kicad/P1/measured";
    }

    form.addEventListener("input", update);
    get("resetFit").addEventListener("click", () => {
        form.reset();
        update();
    });
    form.addEventListener("submit", e => e.preventDefault());
    get("print").addEventListener("click", () => { if (form.reportValidity()) window.print(); });
    update();
})();
