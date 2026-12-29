// SPDX-License-Identifier: MIT
// Classic script so the fixture opens from a local folder without a server.
"use strict";

const ClickTrial = (() => {
    const limit = 50;
    const maxEvents = 2048;
    const distance = (a, b) => Math.hypot(a.x - b.x, a.y - b.y);
    const mean = (values) => values.length ? values.reduce((a, b) => a + b, 0) / values.length : null;

    function start(target) {
        const limitPx = target.limitPx ?? 3;
        if (!Number.isFinite(limitPx) || limitPx < 0 || limitPx > 10000) throw new RangeError("Invalid limit");
        return {
            target: {...target, limitPx}, reference: null, attempts: [], between: [], interruptions: [],
            phase: "waiting", ended: null, overflow: false, recorded: 0
        };
    }

    function pause(trial, at, reason) {
        if (trial.ended) return;
        if (trial.phase === "cue") trial.attempts.at(-1).end = at;
        if (trial.phase !== "rest" && trial.interruptions.length >= maxEvents) {
            trial.overflow = true;
            finish(trial, at, "interruption limit");
            return;
        }
        if (trial.phase !== "rest") {
            trial.interruptions.push({at, reason});
        }
        trial.phase = "rest";
    }

    function finish(trial, at, reason) {
        if (trial.ended) return;
        if (trial.phase === "cue") trial.attempts.at(-1).end = at;
        trial.phase = "done";
        trial.ended = {at, reason};
    }

    // Only an operator cue creates an attempt. A missing down is still a trial.
    function next(trial, pre, at) {
        if (trial.ended) return false;
        if (trial.attempts.length === limit) {
            finish(trial, at, "limit");
            return true;
        }
        if (!pre || !Number.isFinite(pre.x) || !Number.isFinite(pre.y)) return false;
        if (trial.phase === "cue") trial.attempts.at(-1).end = at;
        trial.phase = "cue";
        if (!trial.reference) trial.reference = {...pre};
        trial.attempts.push({at, pre: {...pre}, events: [], end: null});
        return true;
    }

    function record(trial, event) {
        if (trial.ended) return;
        if (trial.recorded >= maxEvents) {
            trial.overflow = true;
            finish(trial, event.at, "event limit");
            return;
        }
        ++trial.recorded;
        if (trial.phase === "cue") trial.attempts.at(-1).events.push(event);
        else trial.between.push({...event, phase: trial.phase});
    }

    function summary(trial) {
        const first = [], before = [], travel = [];
        let slipped = 0, missed = 0, extras = 0, offTarget = 0, incomplete = 0, failed = 0, overLimit = 0;
        const primary = e => e.kind === "down" && e.button === 0 && e.type === "mouse";
        for (const attempt of trial.attempts) {
            const events = attempt.events;
            const downs = events.filter(e => e.kind === "down");
            const down = downs.find(primary);
            const up = events[1];
            const pair = events.length === 2 && down && events[0] === down &&
                up.kind === "up" && up.button === 0 && down.id === up.id && down.type === up.type;
            if (!down) ++missed;
            extras += downs.length - Number(Boolean(down));
            const displacement = down && distance(down, trial.reference);
            const over = down && displacement > trial.target.limitPx;
            if (down) {
                first.push(displacement);
                before.push(distance(down, attempt.pre));
            }
            if (over) ++overLimit;
            // A slip is movement between pressing and letting go, whatever the aim was.
            const release = down && events.slice(events.indexOf(down) + 1).find(
                e => e.kind === "up" && e.button === 0 && e.id === down.id);
            if (release) {
                travel.push(distance(down, release));
                if (travel.at(-1) > trial.target.limitPx) ++slipped;
            }
            const outside = events.some(e => e.kind !== "cancel" && distance(e, trial.target) > trial.target.radius);
            if (outside) ++offTarget;
            if (events.length && !pair) ++incomplete;
            if (!pair || outside || over) ++failed;
        }
        const last = trial.attempts.at(-1)?.events.find(primary);
        return {
            attempts: trial.attempts.length, downsMeasured: first.length, failed, slipped, missed,
            extraDowns: extras, offTarget, overLimit, irregularSequences: incomplete,
            restDowns: trial.between.filter(e => e.phase === "rest" && e.kind === "down").length,
            earlyDowns: trial.between.filter(e => e.phase === "waiting" && e.kind === "down").length,
            meanFromInitialPx: mean(first), maximumFromInitialPx: first.length ? Math.max(...first) : null,
            pressesWithRelease: travel.length, meanPressTravelPx: mean(travel),
            maximumPressTravelPx: travel.length ? Math.max(...travel) : null,
            meanFromCuePx: mean(before), lastFromInitialPx: last ? distance(last, trial.reference) : null,
            completeBlock: trial.attempts.length === limit && trial.ended?.reason === "limit" && !trial.overflow
        };
    }

    return {limit, maxEvents, start, pause, finish, next, record, summary};
})();
if (typeof module !== "undefined") module.exports = ClickTrial;
