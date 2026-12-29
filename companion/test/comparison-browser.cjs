// SPDX-License-Identifier: MIT
// Optional integration test. Requires a local Playwright install and its browsers.
// node companion/test/comparison-browser.cjs [chromium firefox webkit]
"use strict";

const fs = require("node:fs");
const path = require("node:path");
const {pathToFileURL} = require("node:url");
const assert = require("node:assert/strict");
const playwright = require("playwright");
const file = path.resolve(__dirname, "../web/comparison/index.html");

async function exercise(engine) {
    const browser = await playwright[engine].launch({headless: true, timeout: 30000});
    try {
        const page = await browser.newPage({acceptDownloads: true, offline: true});
        const issues = [];
        page.setDefaultTimeout(8000);
        page.on("console", m => {
            if (m.type() === "error") issues.push(m.text().slice(0, 200));
        });
        page.on("pageerror", e => issues.push(e.message.slice(0, 200)));
        page.on("request", r => {
            if (!r.url().startsWith("file:")) issues.push("Network request");
        });
        const byId = id => page.locator("#" + id);
        const click = id => byId(id).click();
        const key = k => page.keyboard.press(k);
        async function download() {
            const [item] = await Promise.all([page.waitForEvent("download"), click("save")]);
            return JSON.parse(fs.readFileSync(await item.path(), "utf8"));
        }
        async function trial() {
            await click("start");
            const rect = await byId("target").boundingBox();
            const x = Math.round(rect.x + rect.width / 2);
            const y = Math.round(rect.y + rect.height / 2);
            await page.mouse.move(x, y);
            return [x, y];
        }
        // Use visible text extents to drive real mouse events in each font engine.
        const textSpan = words => byId("sample").evaluate((el, words) => {
            const range = document.createRange();
            const pos = el.textContent.indexOf(words);
            range.setStart(el.firstChild, pos);
            range.setEnd(el.firstChild, pos + words.length);
            const r = range.getBoundingClientRect();
            return [r.left + 1, r.right - 1, r.top + r.height / 2];
        }, words);

        await page.goto(pathToFileURL(file).href);
        for (const [width, height] of [[320, 568], [480, 816], [1280, 886]]) {
            await page.setViewportSize({width, height});
            assert(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
        }
        await page.getByLabel("Run code").fill("bench-1");
        assert.equal((await download()).setup.condition, "1");
        for (const [name, k] of [["4 · Borrowed adapter", "4"], ["5 · Forearm cuff", "5"], ["9 · Access box", "9"]]) {
            await page.getByLabel(name).check();
            assert.equal((await download()).setup.condition, k);
        }
        for (const low of ["F", "G"]) {
            await page.getByLabel(low + " · Low ring").check();
            assert.equal((await download()).setup.condition, low);
        }
        await page.getByLabel("D · Pen grip").check();
        await click("link");
        const [a, b, line] = await textSpan("river");
        await page.mouse.dblclick((a+b)/2, line);
        const [start, end, y] = await textSpan("the wooden bridge");
        await page.mouse.move(start, y);
        await page.mouse.down();
        await page.mouse.move(end, y, {steps: 10});
        await page.mouse.up();
        const from = await byId("piece").boundingBox(), to = await byId("drop").boundingBox();
        await page.mouse.move(from.x+24, from.y+24);
        await page.mouse.down();
        await page.mouse.move(to.x+24, to.y+20, {steps: 5});
        await page.mouse.up();
        assert.match(await byId("progress").textContent(), /link · word · phrase · drag/);
        await click("keep");
        await byId("piece").focus();
        await key("Space");
        assert(await byId("drop").evaluate(el => el === document.activeElement));
        await key("Enter");
        assert.match(await byId("progress").textContent(), /alternate/);
        await click("keep");
        await click("keep");

        await byId("limit").fill("5");
        const [tx, ty] = await trial();
        await key("Space");
        await page.mouse.click(tx+3, ty+4);
        await key("Space");
        await key("p");
        await page.mouse.click(tx, ty);
        await key("Space");
        await page.mouse.click(tx+62, ty);
        await page.mouse.click(tx, ty);
        await key("Escape");
        await byId("notes").fill("stopped by request");
        const data = await download();
        assert.equal(data.notes, "stopped by request");
        assert.equal(data.setup.condition, "D");
        assert.equal(data.rounds.length, 3);
        assert(data.rounds[0].drag && !data.rounds[0].alternate);
        assert(data.rounds[1].alternate && !data.rounds[1].drag);
        assert.equal(data.trial.target.limitPx, 5);
        for (const [name, value] of Object.entries({attempts: 3, missed: 1, failed: 2,
            restDowns: 1, extraDowns: 1, offTarget: 1, overLimit: 1, completeBlock: false})) {
            assert.equal(data.summary[name], value, name);
        }
        await page.reload();
        assert.equal(await byId("notes").inputValue(), "");
        assert.equal(await byId("limit").inputValue(), "3");
        const point = await trial();
        for (let i = 0; i < 50; ++i) {
            await key("Space");
            await page.mouse.click(...point);
        }
        await key("Space");
        const full = await download();
        assert.equal(full.summary.completeBlock, true);
        assert.equal(full.summary.failed, 0);
        assert.equal(full.notes, "");
        assert.equal(full.summary.attempts, 50);

        const load = (id, object) => byId(id).setInputFiles({
            name: "run.json", mimeType: "application/json", buffer: Buffer.from(JSON.stringify(object))
        });
        await load("runOne", data);
        await load("runTwo", full);
        await page.getByText("Loaded setup D", {exact:true}).waitFor();
        await page.getByText("Loaded setup 1", {exact:true}).waitFor();
        assert.match(await byId("scoreRows").textContent(), /stopped by request/);
        assert.match(await byId("scoreRows").textContent(), /Incomplete · stopped/);
        assert.match(await byId("scoreRows").textContent(), /2 \/ 30 \/ 50/);
        assert.match(await byId("warnings").textContent(), /movement limits/);
        await load("runOne", {wrong: true});
        await page.getByText(/Could not use this file/).waitFor();
        assert.doesNotMatch(await byId("scoreRows").textContent(), /stopped by request/);
        assert.match(await byId("scoreRows").textContent(), /Closed at 50/);
        await click("clearReview");
        assert(await byId("report").isHidden());
        assert.deepEqual(await download(), full);

        await page.reload();
        await page.setViewportSize({width: 320, height: 568});
        await trial();
        await key("Space");
        await page.setViewportSize({width: 355, height: 602});
        await byId("trial").waitFor({state: "hidden"});
        assert.equal((await download()).trial.ended.reason, "viewport changed");
        await load("runOne", {...data, notes:"<strong>private</strong>"});
        await page.getByText("Loaded setup D", {exact:true}).waitFor();
        assert.equal(await page.locator("#scoreRows strong").count(), 0);
        assert(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth));

        await page.goto(pathToFileURL(path.join(path.dirname(file), "fit.html")).href);
        const field = name => page.locator('[name="' + name + '"]');
        const donor = page.locator('[data-view="donor"]');
        const deck = page.locator('[data-view="deck"]');
        for (const width of [320, 900, 1270]) {
            await page.setViewportSize({width, height: 900});
            assert(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
        }
        assert.equal(await donor.getAttribute("width"), "46");
        for (const [id, value] of Object.entries({mouseHeight:"39.15", high:"31.25", fixed:"7.71", floating:"9.09"}))
            assert.equal(await byId(id).textContent(), value);
        assert.match(await byId("room").textContent(), /0\.91 mm/);
        await field("ring-angle").fill("40");
        assert.equal(await byId("floating").textContent(), "10.40");
        assert.match(await byId("room").textContent(), /exceeds/);
        await field("donor-width").fill("39");
        assert(await byId("heights").isHidden());
        assert(await byId("print").isDisabled());
        assert.equal(await donor.count(), 0);
        assert.equal(await byId("command").textContent(), "");
        await field("donor-width").fill("86");
        await field("donor-front").fill("86");
        await field("donor-back").fill("60");
        assert.match(await byId("message").textContent(), /145 mm/);
        await field("donor-back").fill("59");
        await field("pen-angle").fill("69.9");
        assert(await byId("print").isEnabled());
        assert.equal(await donor.getAttribute("height"), "145");
        assert.equal(await deck.getAttribute("width"), "38");
        assert.equal(await deck.getAttribute("height"), "36");
        assert.equal(+await deck.getAttribute("y") + 18 - +await donor.getAttribute("y"), 86);
        assert.match(await byId("command").textContent(), /--donor-back 59 .*--pen-angle 69\.9/);
        await page.emulateMedia({media:"print"});
        const paper = await page.locator("#preview svg").boundingBox();
        assert(Math.abs(paper.width * 25.4/96 - 210) < .2);
        assert(Math.abs(paper.height * 25.4/96 - 297) < .2);
        await page.emulateMedia({media:"screen"});
        await page.getByRole("button", {name:"Reset"}).click();
        assert.equal(await donor.getAttribute("height"), "70");
        assert.deepEqual(issues, []);
        console.log(engine, "PASS");
    } finally {
        await browser.close();
    }
}

(async () => {
    const engines = process.argv.slice(2);
    for (const engine of engines.length ? engines : ["chromium", "firefox", "webkit"]) {
        try {
            await exercise(engine);
        } catch (error) {
            console.error(engine, error);
            process.exitCode = 1;
        }
    }
})();
