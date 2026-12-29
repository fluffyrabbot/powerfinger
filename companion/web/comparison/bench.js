// SPDX-License-Identifier: MIT
"use strict";

(() => {
    const get = id => document.getElementById(id);
    const time = () => Math.round(performance.now());
    const place = e => ({x: e.clientX, y: e.clientY, at: time(), type: e.pointerType, id: e.pointerId});
    const condition = () => Object.fromEntries(new FormData(get("meta")));
    const viewport = () => ({width: innerWidth, height: innerHeight, pixelRatio: devicePixelRatio,
        scale: window.visualViewport?.scale ?? 1, language: document.documentElement.lang});
    const blank = () => ({events: [], overflow: false, link: false, word: false, phrase: false,
        drag: false, alternate: false});
    const run = {version: 1, units: "CSS pixels and monotonic page milliseconds",
        setup: null, rounds: [], current: blank(), trial: null};
    let selected = false, drag = null, last = null;
    function lock() {
        if (run.setup) return;
        run.setup = {...condition(), viewport: viewport()};
        get("setup").disabled = true;
        get("locked").textContent = "Setup locked. Save this run before reloading with a new setup.";
    }
    function task(kind, details = {}) {
        if (run.rounds.length === 3) return;
        lock();
        if (run.current.events.length < 256) run.current.events.push({kind, at: time(), ...details});
        else run.current.overflow = true;
        if (["link", "word", "phrase", "drag", "alternate"].includes(kind)) run.current[kind] = true;
        const labels = ["link", "word", "phrase", "drag", "alternate"].filter(k => run.current[k]);
        get("progress").textContent = run.current.overflow ? "Event limit reached. Save as incomplete." :
            labels.length ? "Observed " + labels.join(" · ") : "Waiting for input";
    }

    const sample = get("sample"), piece = get("piece"), drop = get("drop");
    get("link").addEventListener("click", e => task("link", {method: e.detail ? "pointer" : "keyboard or assistive"}));
    function selectedText() {
        const range = getSelection();
        if (!range || !sample.contains(range.anchorNode) || !sample.contains(range.focusNode)) return "";
        return range.toString().trim();
    }
    sample.addEventListener("dblclick", () => task(selectedText() === "river" ? "word" : "other double click"));
    get("tasks").addEventListener("pointerdown", e => task("down", {...place(e), button: e.button}));
    get("tasks").addEventListener("pointerup", e => {
        task("up", {...place(e), button: e.button});
        if (sample.contains(e.target) && selectedText() === "the wooden bridge") task("phrase");
    });
    function pickup(value) {
        selected = value;
        piece.setAttribute("aria-pressed", String(value));
        drop.classList.toggle("hit", value);
        get("alternate").textContent = value ? "Cancel pickup" : "Pick up without dragging";
    }
    function release() {
        drag = null;
        piece.style.transform = "";
        pickup(false);
    }
    function pickWithButton() {
        if (drag) return;
        pickup(!selected);
        task(selected ? "picked with button" : "put back");
        if (selected) drop.focus();
    }
    get("alternate").addEventListener("click", pickWithButton);
    piece.addEventListener("click", e => {
        if (e.detail === 0) pickWithButton();
    });
    drop.addEventListener("click", () => {
        if (selected && !drag) {
            task("alternate");
            release();
        }
    });
    piece.addEventListener("pointerdown", e => {
        if (e.button !== 0 || drag) return;
        drag = place(e);
        piece.setPointerCapture(e.pointerId);
        pickup(true);
    });
    piece.addEventListener("pointermove", e => {
        if (drag?.id !== e.pointerId) return;
        piece.style.transform = "translate(" + (e.clientX-drag.x) + "px," + (e.clientY-drag.y) + "px)";
    });
    piece.addEventListener("pointerup", e => {
        if (drag?.id !== e.pointerId) return;
        const rect = drop.getBoundingClientRect();
        const hit = e.clientX >= rect.left && e.clientX <= rect.right &&
            e.clientY >= rect.top && e.clientY <= rect.bottom;
        task(hit ? "drag" : "dropped outside", place(e));
        release();
    });
    function cancelDrag() {
        if (drag || selected) {
            task("cancelled pickup");
            release();
        }
    }
    piece.addEventListener("lostpointercapture", cancelDrag);
    piece.addEventListener("pointercancel", cancelDrag);
    get("keep").addEventListener("click", () => {
        cancelDrag();
        task("recorded");
        run.rounds.push({...run.current, outcome: get("outcome").value});
        run.current = blank();
        get("outcome").selectedIndex = 0;
        if (run.rounds.length === 3) {
            get("round").textContent = "Three rounds recorded";
            get("keep").disabled = true;
            get("outcome").disabled = true;
            get("tasks").inert = true;
            get("progress").textContent = "Rounds saved in this tab.";
        } else {
            get("round").textContent = "Round " + (run.rounds.length + 1) + " of 3";
            get("progress").textContent = "Waiting for input";
        }
    });

    const trial = get("trial");
    const active = () => Boolean(run.trial && !run.trial.ended);
    const decimals = n => n === null ? "—" : n.toFixed(2);
    function display() {
        const block = run.trial, count = block.attempts.length;
        trial.classList.toggle("live", block.phase === "cue");
        if (!block.ended) {
            get("counter").textContent = block.phase === "rest" ? "Resting · " + count + " recorded" :
                count ? "Attempt " + count + " of 50" : "Waiting for the first cue";
            if (count === 50 && block.phase === "cue") {
                get("hint").textContent = "After the final release, press Space to close the block.";
            }
            return;
        }
        trial.hidden = true;
        get("work").hidden = false;
        get("start").disabled = true;
        const stats = ClickTrial.summary(block);
        const lead = document.createElement("p");
        lead.textContent = (stats.completeBlock ? "Block finished" : "Incomplete block") +
            ". Recorded " + stats.attempts + " attempts and measured " + stats.downsMeasured +
            " first mouse presses. Mean distances exclude attempts without a primary press. " +
            "The movement limit was " + block.target.limitPx + " CSS px. A slip moves further than that between pressing and letting go. A failed attempt counts once.";
        const grid = document.createElement("div");
        grid.className = "metrics";
        for (const [label, value] of [
            ["Slips", stats.slipped], ["Presses with a release", stats.pressesWithRelease],
            ["Failed attempts", stats.failed], ["Missing presses", stats.missed],
            ["Extra presses", stats.extraDowns], ["Off target", stats.offTarget],
            ["Over movement limit", stats.overLimit], ["Irregular sequences", stats.irregularSequences],
            ["Before first cue", stats.earlyDowns], ["Rest activations", stats.restDowns],
            ["Mean slip, px", decimals(stats.meanPressTravelPx)],
            ["Largest slip, px", decimals(stats.maximumPressTravelPx)],
            ["Mean from start, px", decimals(stats.meanFromInitialPx)],
            ["Max from start, px", decimals(stats.maximumFromInitialPx)],
            ["Mean from cue, px", decimals(stats.meanFromCuePx)],
            ["Last from start, px", decimals(stats.lastFromInitialPx)]
        ]) {
            const cell = document.createElement("div"), number = document.createElement("b");
            number.textContent = value;
            cell.append(number, label);
            grid.appendChild(cell);
        }
        get("results").replaceChildren(lead, grid);
        get("results").scrollIntoView({block: "nearest"});
        get("notes").focus({preventScroll: true});
    }

    get("start").addEventListener("click", () => {
        if (run.trial || !get("limit").reportValidity()) return;
        const limitPx = get("limit").valueAsNumber;
        get("limit").disabled = true;
        cancelDrag();
        lock();
        get("work").hidden = true;
        trial.hidden = false;
        trial.focus();
        const rect = get("target").getBoundingClientRect();
        run.trial = ClickTrial.start({x: rect.x + rect.width/2, y: rect.y + rect.height/2,
            radius: rect.width/2, viewport: viewport(), limitPx});
        display();
    });
    function end(reason) {
        if (!active()) return;
        ClickTrial.finish(run.trial, time(), reason);
        display();
    }
    get("stop").addEventListener("click", () => end("stopped"));
    window.addEventListener("keydown", e => {
        if (!active()) {
            if (e.key === "Escape") cancelDrag();
            return;
        }
        if (e.ctrlKey || e.altKey || e.metaKey) return;
        if (e.key === "Escape") return end("stopped");
        if (e.key !== " " && e.key.toLowerCase() !== "p") return;
        if (e.target === get("stop") && e.key === " ") return;
        e.preventDefault();
        if (e.repeat) return;
        if (e.key === " ") {
            const target = run.trial.target;
            if ((!run.trial.reference && last && Math.hypot(last.x-target.x, last.y-target.y) > target.radius) ||
                !ClickTrial.next(run.trial, last, time())) {
                get("counter").textContent = run.trial.reference ?
                    "Move the pointer slightly, then cue" : "Move the pointer onto the dot first";
                return;
            }
        } else {
            ClickTrial.pause(run.trial, time(), "rest");
        }
        display();
    });
    trial.addEventListener("pointermove", e => {
        if (active() && e.pointerType === "mouse") last = place(e);
    });
    trial.addEventListener("contextmenu", e => {
        if (active() && e.target !== get("stop")) e.preventDefault();
    });
    for (const kind of ["down", "up", "cancel"]) {
        trial.addEventListener("pointer"+kind, e => {
            if (!active() || e.target === get("stop")) return;
            const point = place(e);
            if (e.pointerType === "mouse") last = point;
            ClickTrial.record(run.trial, {...point, kind, button: e.button});
            if (!active()) display();
        });
    }
    window.addEventListener("blur", () => {
        cancelDrag();
        if (active()) {
            ClickTrial.pause(run.trial, time(), "window blur");
            last = null;
            display();
        }
    });
    function changed() {
        if (!active()) return;
        const before = run.trial.target.viewport;
        if (JSON.stringify(before) !== JSON.stringify(viewport())) end("viewport changed");
    }
    window.addEventListener("resize", changed);
    window.visualViewport?.addEventListener("resize", changed);

    function save() {
        const result = {...run, setup: run.setup ?? {...condition(), viewport: viewport()},
            notes: get("notes").value, summary: run.trial ? ClickTrial.summary(run.trial) : null};
        const link = document.createElement("a");
        const file = new Blob([JSON.stringify(result, null, 2)], {type: "application/json"});
        const code = result.setup.code.replace(/[^A-Za-z0-9_-]/g, "") || "practice";
        link.download = "powerfinger-" + code + "-" + result.setup.condition + ".json";
        link.href = URL.createObjectURL(file);
        link.click();
        setTimeout(() => URL.revokeObjectURL(link.href), 30000);
    }
    get("save").addEventListener("click", save);
    get("download").addEventListener("click", save);
})();
