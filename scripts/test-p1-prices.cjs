// SPDX-License-Identifier: MIT
// Optional offline test. Run with Playwright and a generated review directory.
"use strict";
const assert = require("node:assert/strict");
const path = require("node:path");
const {pathToFileURL} = require("node:url");
const playwright = require("playwright");
const file = path.resolve(process.argv[2] || "build-kicad/P1/review", "prices.html");

async function exercise(engine) {
    const browser = await playwright[engine].launch({headless: true, timeout: 30000});
    try {
        const page = await browser.newPage({offline:true, viewport:{width:360, height:780}});
        const issues = [];
        page.setDefaultTimeout(8000);
        page.on("pageerror", error => issues.push(error.message));
        page.on("request", req => { if (!req.url().startsWith("file:")) issues.push(req.url()); });
        const text = id => page.locator("#" + id).innerText();
        const check = async (id, word) => assert.ok((await text(id)).includes(word), id + " should include " + word);
        const fill = (id, value) => page.locator("#" + id).fill(value);
        const choose = (id, value) => page.locator("#" + id).selectOption(value);
        await page.goto(pathToFileURL(file).href);
        await check("fitted", "$11.3408");
        await check("cash", "$23.4885");
        await check("room", "$6.8592");
        await check("recommendation", "$21.193");
        await page.locator("#kit").focus();
        await page.keyboard.press("Tab");
        assert.equal(await page.evaluate(() => document.activeElement.id), "kitMin");
        await fill("kit", "5");
        await check("recommendation", "$1.868");
        await check("codes", "TPS22919DCKR");
        await fill("pack", "1.8592");
        assert.equal(await text("difference"), "$0.00");
        await check("comparison", "Room left");
        assert.equal(await text("codes"), "");
        await fill("pack", "1.85920001");
        await check("comparison", "Over");
        assert.equal(await text("difference"), "$0.00000001");
        await fill("pack", "1.5");
        await fill("kitMin", "15");
        await fill("kitStep", "4");
        await check("buy", "16 × optical kit");
        await check("cash", "$101.7885");
        await check("fitted", "$14.6408");
        for (const [field, invalid] of [["kitStep", "0"], ["kitMin", "-1"], ["pack", "0"],
                                        ["pack", "1.010000009"], ["kit", "1e4"], ["kit", "NaN"]]) {
            await fill(field, invalid);
            assert.equal(await page.locator("#"+field).getAttribute("aria-invalid"), "true");
            assert.equal(await page.locator("#totals").isVisible(), false);
            await fill(field, "");
        }
        await fill("kit", "5");
        await choose("units", "10");
        await check("room", "$7.3742");
        await fill("kit", "5.8742");
        assert.equal(await text("difference"), "$0.00");
        await choose("socket", "inline");
        await check("comparison", "Over");
        await choose("form", "pen");
        assert.equal(await page.locator("#kit").isVisible(), false);
        await check("roomTitle", "protected pack");
        await choose("form", "fixture");
        assert.equal(await page.locator("#pack").isVisible(), false);
        await check("roomTitle", "optical kit");
        assert.equal(await page.locator("#sheet").getAttribute("href"), "fixture-10-unpriced.csv");
        await choose("form", "ring");
        await choose("units", "1");
        assert.equal(await page.inputValue("#kit"), "5");
        await page.locator("#reset").click();
        await check("fitted", "$12.8908");
        for (const form of ["ring","puck","pen","fixture"]) {
            await choose("form", form);
            for (const count of ["1","10"]) {
                await choose("units", count);
                for (const socket of ["panel","inline"]) {
                    await choose("socket", socket);
                    assert.equal(await text("error"), "");
                    assert.equal(await page.locator("#totals").isVisible(), true);
                    assert.ok(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
                }
            }
        }
        assert.deepEqual(issues, []);
        console.log(engine + " passed");
    } finally {
        await browser.close();
    }
}
(async () => {
    for (const engine of ["chromium","firefox","webkit"]) {
        try { await exercise(engine); }
        catch (error) { console.error(engine, error); process.exitCode = 1; }
    }
})();
