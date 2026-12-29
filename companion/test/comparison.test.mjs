// SPDX-License-Identifier: MIT
import test from "node:test";
import assert from "node:assert/strict";
import trial from "../web/comparison/trial.js";

const center = {x: 10, y: 20};
const start = () => trial.start({...center, radius: 36});
const event = (t, kind, p = {}) => trial.record(t, {kind, ...center, button: 0, type: "mouse", id: 1, ...p});
const click = (t, p) => { event(t, "down", p); event(t, "up", p); };

test("a cue with silence, a repeat and an interrupted hold remain three failed attempts", () => {
    const t = start();
    assert.equal(trial.next(t, null, 0), false);
    click(t);
    trial.next(t, center, 10);
    trial.next(t, center, 20);
    click(t);
    click(t);
    trial.next(t, center, 30);
    event(t, "down");
    trial.pause(t, 35, "window blur");
    event(t, "up");
    click(t);
    trial.finish(t, 50, "stopped");
    assert.deepEqual(trial.summary(t), {
        attempts: 3, downsMeasured: 2, failed: 3, slipped: 0, missed: 1, extraDowns: 1,
        offTarget: 0, overLimit: 0, irregularSequences: 2, restDowns: 1, earlyDowns: 1,
        pressesWithRelease: 1, meanPressTravelPx: 0, maximumPressTravelPx: 0,
        meanFromInitialPx: 0, maximumFromInitialPx: 0, meanFromCuePx: 0,
        lastFromInitialPx: 0, completeBlock: false
    });
});

test("calibrated movement is independent of aiming radius and excludes touch interference", () => {
    assert.throws(() => trial.start({...center, limitPx: NaN}), RangeError);
    const t = trial.start({...center, radius: 36, limitPx: 5});
    for (const p of [{x:13, y:24}, {x:14, y:24}, {type:"touch"}, {x:60}]) {
        trial.next(t, center, 0);
        click(t, p);
    }
    const s = trial.summary(t);
    assert.equal(s.downsMeasured, 3);
    assert.equal(s.failed, 3);
    assert.equal(s.missed, 1);
    assert.equal(s.overLimit, 2);
    assert.equal(s.offTarget, 1);
});

test("the initial reference stays fixed across rests and cue movements", () => {
    const t = start();
    trial.next(t, center, 0);
    click(t, {x: 13, y: 24});
    trial.pause(t, 10, "rest");
    trial.next(t, {x: 10, y: 30}, 20);
    click(t, {x: 10, y: 32});
    const stats = trial.summary(JSON.parse(JSON.stringify(t)));
    assert.equal(stats.meanFromInitialPx, 8.5);
    assert.equal(stats.meanFromCuePx, 3.5);
    assert.equal(stats.lastFromInitialPx, 12);
    trial.next(t, center, 30);
    assert.equal(trial.summary(t).lastFromInitialPx, null);
});

test("outside release, wrong button, cancellation and different pointers do not score as a hit", () => {
    const t = start();
    for (const [kind, detail] of [["up",{x:47}], ["up",{button:2}], ["cancel",{}], ["up",{id:3}]]) {
        trial.next(t, center, 0);
        event(t, "down");
        event(t, kind, detail);
    }
    trial.next(t, center, 0);
    click(t, {button: 2});
    const stats = trial.summary(t);
    assert.equal(stats.failed, 5);
    assert.equal(stats.offTarget, 1);
    assert.equal(stats.missed, 1);
    assert.equal(stats.extraDowns, 1);
});

test("50 operator cues are required and the final attempt must close", () => {
    const t = start();
    for (let i = 0; i < 50; ++i) {
        trial.next(t, center, i);
        click(t);
    }
    assert.equal(trial.summary(t).completeBlock, false);
    trial.next(t, center, 50);
    click(t);
    assert.equal(trial.next(t, center, 51), false);
    assert.equal(trial.summary(t).completeBlock, true);
    assert.equal(trial.summary(t).failed, 0);
    assert.equal(t.recorded, 100);
});

test("an early stop or overflow never produces a complete block or fabricated mean", () => {
    const t = start();
    trial.next(t, center, 0);
    trial.finish(t, 1, "stopped");
    assert.equal(trial.summary(t).meanFromInitialPx, null);
    assert.equal(trial.summary(t).meanFromCuePx, null);
    assert.equal(trial.summary(t).completeBlock, false);
    const extra = start();
    for (let i = 0; i < 4000; ++i) click(extra);
    assert.equal(extra.overflow, true);
    assert.equal(extra.phase, "done");
    assert.equal(extra.between.length, 2048);
    assert.equal(trial.summary(extra).completeBlock, false);
});

test("a slip is movement between press and release, apart from aim and drift", () => {
    const t = trial.start({...center, radius: 36, limitPx: 12});
    const press = (from, to, extra = {}) => {
        trial.next(t, center, 0);
        event(t, "down", from);
        if (to) event(t, "up", {...to, ...extra});
    };
    press({x: 10, y: 20}, {x: 22, y: 20});           // exactly at the limit
    press({x: 10, y: 20}, {x: 10, y: 32.5});         // slipped, still on the dot
    press({x: 40, y: 20}, {x: 40, y: 20});           // poor aim, steady press
    press({x: 10, y: 20}, null);                     // never let go
    press({x: 10, y: 20}, {x: 60, y: 20}, {id: 2});  // another pointer's release
    trial.finish(t, 50, "stopped");
    const s = trial.summary(t);
    assert.equal(s.slipped, 1);
    assert.equal(s.pressesWithRelease, 3);
    assert.equal(s.overLimit, 1);
    assert.equal(s.maximumPressTravelPx, 12.5);
    assert.equal(s.meanPressTravelPx, 24.5 / 3);
});

import review from "../web/comparison/review.js";

function savedRun() {
    const viewport = {width: 960, height: 640, pixelRatio: 1, scale: 1};
    const setup = {code:"B20", condition:"B", source:"Practice only", surface:"Wood", setup:"Switch", viewport};
    const record = {events:[], overflow:false, link:false, word:false, phrase:false, drag:false, alternate:false};
    const p = {...center, type:"mouse", id:5, at:5};
    const t = trial.start({...center, radius:36, viewport});
    trial.next(t, p, 10);
    trial.record(t, {...p, at:11, kind:"down", button:0});
    trial.record(t, {...p, at:20, kind:"up", button:0});
    trial.next(t, p, 25);
    trial.finish(t, 26, "stopped");
    return {version:1, units:"CSS pixels and monotonic page milliseconds", setup, rounds:[{
        ...record, events:[{kind:"link", at:1}], link:true, outcome:"Partial or stopped"
    }], current:record, trial:t, notes:"rested", summary:trial.summary(t)};
}

test("review recalculates a stopped run and separates missing scores from zero", () => {
    const run = savedRun();
    run.summary.failed = 0;
    const a = review.read(JSON.stringify(run));
    assert.equal(a.stats.failed, 1);
    assert.equal(a.stats.lastFromInitialPx, null);
    assert.equal(a.stats.meanFromCuePx, 0);
    assert.equal(a.totals.link, 1);
    assert.match(a.notices.join(" "), /Practice only.*differs.*Incomplete/);
    const b = review.read(JSON.stringify({...run, trial:null, summary:null,
        setup:{...run.setup, condition:"E", surface:"Glass", source:"Wired donor"}}));
    assert.equal(b.stats, null);
    assert.match(b.notices.join(" "), /LIGHT/);
    assert.match(review.differences(a,b).join(" "), /duplicate.*sources.*surfaces.*limits/);
});

test("review rejects unbounded, incompatible or inconsistent files before scoring", () => {
    for (const change of [
        r => r.version++, r => r.units = "mm", r => r.rounds[0].link = false, r => r.setup.condition = "FG",
        r => r.trial.target.limitPx = -1, r => r.trial.reference.y++,
        r => r.trial.attempts[0].events[1].at = 200, r => r.trial.recorded++,
        r => r.trial.ended.reason = "limit", r => r.trial.attempts.length = 51,
        r => r.trial.attempts[1].pre.type = "pen", r => r.trial.between.length = 2049,
        r => r.notes = "x".repeat(4001), r => r.rounds[0].outcome = "automatic pass"
    ]) {
        const data = savedRun();
        change(data);
        assert.throws(() => review.read(JSON.stringify(data)), Error);
    }
    assert.throws(() => review.read("x".repeat(review.maxBytes+1)), /too large/);
    assert.throws(() => review.read("null"), /version 1/);
    assert.throws(() => review.read("{"), /Unreadable/);
});

test("only the low floating pair keeps both carrier and switch travel unchanged", () => {
    const record = (condition, source = "P1 optical") => {
        const data = savedRun();
        Object.assign(data.setup, {condition, code:condition + "02", source});
        return review.read(JSON.stringify(data));
    };
    const f = record("F"), g = record("G");
    assert.deepEqual(review.differences(f, g), []);
    assert.deepEqual(review.differences(record("A"), record("B")), []);
    for (const other of ["A", "B", "C", "D", "E"])
        assert.match(review.differences(g, record(other)).join(" "), /carriers/);
    for (const k of ["E", "F", "G"])
        assert.match(record(k, "Wired donor").notices.join(" "), /LIGHT/);
});

test("first-round setups load, and mixed or unlike arrangements are called out", () => {
    const record = condition => {
        const data = savedRun();
        Object.assign(data.setup, {condition, code:"R" + condition, source:"Own pointer"});
        return review.read(JSON.stringify(data));
    };
    for (const k of ["1", "2", "3", "4", "5", "6", "7", "8", "9"]) assert.equal(record(k).setup.condition, k);
    for (const k of ["0", "10", "H", ""]) assert.throws(() => record(k), /Missing setup/);
    for (const other of ["2", "3", "4", "9"]) assert.deepEqual(review.differences(record("1"), record(other)), []);
    assert.deepEqual(review.differences(record("5"), record("6")), []);
    for (const other of ["5", "7", "8"])
        assert.match(review.differences(record("1"), record(other)).join(" "), /Whole arrangements/);
    assert.match(review.differences(record("1"), record("A")).join(" "), /first round.*P1 fixture/);
    assert.match(record("9").notices.join(" "), /release test/);
    assert.doesNotMatch(record("8").notices.join(" "), /release test|LIGHT/);
});
