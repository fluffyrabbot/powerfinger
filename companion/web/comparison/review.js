// SPDX-License-Identifier: MIT
// Local comparison of two version 1 exports. Never load scripts or links from a record.
"use strict";

const RunReview = (() => {
    const trial = typeof module === "undefined" ? ClickTrial : require("./trial.js");
    const maxBytes = 2 * 1024 * 1024;
    const tasks = ["link", "word", "phrase", "drag", "alternate"];
    const outcomes = ["Partial or stopped", "Completed independently",
        "Completed with preferred assistance", "Operator intervention"];
    // Digits are the first round, with free and borrowed equipment. Letters are the P1 fixture.
    const firstRound = ["1","2","3","4","5","6","7","8","9"];
    const setups = [...firstRound, "A","B","C","D","E","F","G"];
    const support = k => ({"5":"cuff", "6":"cuff", "7":"finger", "8":"touchpad"})[k] ?? "own pointer";
    const point = p => p && Number.isFinite(p.x) && Number.isFinite(p.y) &&
        Math.abs(p.x) <= 1e6 && Math.abs(p.y) <= 1e6 && time(p.at);
    const time = t => Number.isSafeInteger(t) && t >= 0;
    const list = (value, max) => Array.isArray(value) && value.length <= max;
    const text = (s, n) => typeof s === "string" && s.length <= n;
    const view = v => v && [v.width, v.height, v.pixelRatio, v.scale].every(
        n => Number.isFinite(n) && n > 0 && n <= 1e6);
    const screen = v => v.width+" × "+v.height+" · "+v.pixelRatio+" dppx · "+v.scale+"×";
    const check = (ok, detail) => { if (!ok) throw new Error(detail); };

    function score(b) {
        check(b?.phase === "done" && time(b.ended?.at) &&
            ["limit", "viewport changed", "event limit", "interruption limit", "stopped"].includes(b.ended.reason) &&
            typeof b.overflow === "boolean", "Missing end of trial");
        const t = b.target;
        check(view(t?.viewport) && Number.isFinite(t.limitPx) && t.limitPx >= 0 && t.limitPx <= 10000 &&
            Math.abs(t.radius-36) <= .5 && Number.isFinite(t.radius) &&
            Number.isFinite(t.x) && Number.isFinite(t.y), "Invalid click target or scale");
        check(list(b.attempts, trial.limit) && list(b.between, trial.maxEvents) &&
            list(b.interruptions, trial.maxEvents) && (b.ended.reason !== "limit" || b.attempts.length === trial.limit),
            "Invalid cue or rest count");
        const first = b.attempts[0]?.pre;
        check(first ? point(b.reference) && first.x === b.reference.x && first.y === b.reference.y &&
            Math.hypot(first.x-t.x, first.y-t.y) <= t.radius : b.reference === null, "Invalid starting position");
        let recorded = 0;
        function entries(events, begin, end, between) {
            check(list(events, trial.maxEvents-recorded), "Too many pointer events");
            let last = begin;
            for (const e of events) {
                check(point(e) && e.at >= last && e.at <= end && Number.isInteger(e.id) &&
                    Number.isInteger(e.button) && ["mouse", "touch", "pen", ""].includes(e.type) &&
                    ["up", "down", "cancel"].includes(e.kind) &&
                    (!between || ["waiting", "rest"].includes(e.phase)), "Invalid pointer event");
                ++recorded;
                last = e.at;
            }
        }
        let last = 0;
        for (const a of b.attempts) {
            check(time(a?.at) && a.at >= last && time(a.end) && a.end >= a.at && a.end <= b.ended.at &&
                point(a.pre) && a.pre.at <= a.at && a.pre.type === "mouse", "Invalid cue timing or position");
            entries(a.events, a.at, a.end, false);
            last = a.end;
        }
        entries(b.between, 0, b.ended.at, true);
        check(recorded === b.recorded, "Pointer event count does not match");
        for (const p of b.interruptions) {
            check(time(p?.at) && p.at <= b.ended.at && ["rest", "window blur"].includes(p.reason),
                "Invalid interruption");
        }
        return trial.summary(b);
    }

    function read(raw) {
        check(text(raw, maxBytes), "File too large");
        let run;
        try { run = JSON.parse(raw); } catch { throw new Error("Unreadable JSON"); }
        check(run?.version === 1 && run.units === "CSS pixels and monotonic page milliseconds",
            "Select a PowerFinger version 1 run");
        const s = run.setup;
        check(setups.includes(s?.condition) && text(s.source, 80) &&
            text(s.surface, 80) && text(s.code, 48) && text(s.setup, 2000) &&
            text(run.notes, 4000) && view(s.viewport) && list(run.rounds, 3), "Missing setup or rounds");
        const totals = Object.fromEntries(tasks.map(k => [k, 0]));
        const notices = [];
        if (s.source === "Practice only") notices.push("Practice only");
        if (["E","F","G"].includes(s.condition) && s.source !== "P1 optical")
            notices.push(s.condition + " requires the LIGHT carrier");
        if (s.condition === "9") notices.push("Access box. Confirm the release test passed on this computer type");
        if (!s.code.trim()) notices.push("Missing run code");
        if (!s.setup.trim()) notices.push("No setup details");
        for (const r of [...run.rounds, run.current]) {
            check(list(r?.events, 256) && typeof r.overflow === "boolean" &&
                r.events.every(e => text(e?.kind, 48) && time(e.at)), "Invalid task record");
            if (r.overflow) notices.push("Task event limit reached");
            if (r === run.current) {
                if (r.events.length) notices.push("Unrecorded round in progress");
                continue;
            }
            check(outcomes.includes(r.outcome), "Unknown round outcome");
            for (const k of tasks) {
                const observed = r.events.some(e => e.kind === k);
                check(r.overflow || observed === r[k], "Task flags differ from recorded events");
                if (observed) ++totals[k];
            }
        }
        const stats = run.trial === null ? null : score(run.trial);
        if (stats) {
            const same = Object.entries(stats).every(([key, value]) => {
                const saved = run.summary?.[key];
                return value === saved || (Number.isFinite(value) && Number.isFinite(saved) &&
                    Math.abs(value-saved) < 1e-6);
            });
            if (!same) notices.push("Saved summary differs. Showing recalculated scores");
            if (!stats.completeBlock) notices.push("Incomplete click block");
            if (run.trial.overflow) notices.push("Event limit reached");
            if (screen(s.viewport) !== screen(run.trial.target.viewport)) notices.push("Display changed before clicks");
        } else notices.push("No click trial");
        return {
            setup:s, notes:run.notes, totals, rounds:run.rounds.map(r => r.outcome), stats, notices,
            viewport:screen(run.trial?.target.viewport ?? s.viewport), limit:run.trial?.target.limitPx ?? null,
            end:run.trial?.ended.reason ?? null, rests:run.trial?.interruptions.length ?? null
        };
    }

    function differences(a, b) {
        const warnings = [];
        if (a.setup.code && a.setup.code === b.setup.code) warnings.push("Same run code. Check for duplicate files");
        if (a.setup.source !== b.setup.source) warnings.push("Different motion sources");
        if (a.setup.surface !== b.setup.surface) warnings.push("Different surfaces");
        if (a.viewport !== b.viewport) warnings.push("Different displays or scaling");
        if (a.limit !== b.limit) warnings.push("Different or missing movement limits");
        const first = k => firstRound.includes(k);
        const [p, q] = [a.setup.condition, b.setup.condition];
        const base = k => ["F","G"].includes(k) ? "floating" : k === "E" ? "fixed" : "standard";
        if (first(p) !== first(q)) warnings.push("One run is from the first round and one from the P1 fixture");
        else if (!first(p) && base(p) !== base(q))
            warnings.push("Different carriers. Height, steering or mass can affect this comparison");
        else if (first(p) && support(p) !== support(q))
            warnings.push("Whole arrangements differ. This cannot show which part made the difference");
        return warnings;
    }
    return {read, differences, maxBytes};
})();

if (typeof module !== "undefined") module.exports = RunReview;
else (() => {
    const $ = id => document.getElementById(id);
    const values = [null, null], pending = [0, 0];
    const inputs = [$("runOne"), $("runTwo")];
    const cell = (tag, value) => {
        const el = document.createElement(tag);
        el.textContent = value === null || value === undefined || value === "" ? "—" : String(value);
        return el;
    };
    function render() {
        const [a, b] = values;
        $("report").hidden = !a && !b;
        $("warnings").textContent = a && b ? RunReview.differences(a, b).join(". ") : "";
        const body = $("scoreRows");
        body.replaceChildren();
        function row(label, get) {
            const tr = document.createElement("tr"), heading = cell("th", label);
            heading.scope = "row";
            tr.append(heading, ...values.map(v => cell("td", v ? get(v) : null)));
            body.append(tr);
        }
        row("Run", v => (v.setup.code || "No code")+" · "+v.setup.condition);
        row("Review first", v => v.notices.join(". "));
        row("Motion source", v => v.setup.source);
        row("Surface", v => v.setup.surface);
        row("Display at trial", v => v.viewport);
        row("Movement limit, CSS px", v => v.limit);
        row("Fixture and settings", v => v.setup.setup);
        row("Participant’s account", v => v.notes);
        for (let r = 0; r < 3; ++r) row("Round "+(r+1), v => v.rounds[r]);
        for (const [task, label] of [["link","Opened link"],["word","Double-clicked word"],
            ["phrase","Selected phrase"],["drag","Dragged"],["alternate","Alternate pickup"]]) {
            row(label+" · rounds", v => v.totals[task]+" / "+v.rounds.length);
        }
        row("Click trial", v => v.stats ? (v.stats.completeBlock ? "Closed at 50" : "Incomplete · "+v.end) : "No trial");
        row("Failed / cued", v => v.stats && v.stats.failed+" / "+v.stats.attempts);
        row("Slips / presses with a release", v => v.stats && v.stats.slipped+" / "+v.stats.pressesWithRelease);
        for (const [key, label] of [["downsMeasured","Measured presses"],["missed","Missed"],
            ["extraDowns","Extra presses"],["offTarget","Off target"],["overLimit","Over limit"],
            ["irregularSequences","Irregular sequences"],["earlyDowns","Before first cue"],["restDowns","During rest"]]) {
            row(label, v => v.stats?.[key]);
        }
        row("Breaks and interruptions", v => v.rests);
        for (const [key, label] of [["meanPressTravelPx","Mean slip"],["maximumPressTravelPx","Largest slip"],["meanFromInitialPx","Mean from start"],["maximumFromInitialPx","Max from start"],
            ["meanFromCuePx","Mean from cue"],["lastFromInitialPx","Last from start"]]) {
            row(label+", CSS px", v => v.stats?.[key]?.toFixed(2));
        }
    }
    function clear(i) {
        ++pending[i];
        values[i] = null;
        $("read"+i).textContent = "";
    }
    inputs.forEach((input, i) => input.addEventListener("change", async () => {
        clear(i);
        render();
        const token = pending[i], file = input.files[0];
        if (!file) return;
        const status = $("read"+i);
        status.textContent = "Reading…";
        try {
            if (file.size > RunReview.maxBytes) throw new Error("File exceeds 2 MiB");
            const result = RunReview.read(await file.text());
            if (token !== pending[i]) return;
            values[i] = result;
            status.textContent = "Loaded setup "+result.setup.condition;
            render();
        } catch (e) {
            if (token === pending[i]) status.textContent = "Could not use this file. "+e.message;
        }
    }));
    $("clearReview").addEventListener("click", () => {
        inputs.forEach((input, i) => {clear(i); input.value = "";});
        render();
        inputs[0].focus();
    });
})();
