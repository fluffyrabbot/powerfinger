// SPDX-License-Identifier: MIT
// Run against a fresh folder made by compact_review.py. All pages use local files.
"use strict";
const assert = require("node:assert/strict");
const path = require("node:path");
const {pathToFileURL} = require("node:url");
const playwright = require("playwright");
const folder = path.resolve(process.argv[2] || "build-kicad/c2-review");
const url = name => pathToFileURL(path.join(folder, name)).href;
const prices = {
  ring:["$14.3161","$23.3465","$14.2351","$146.159"],
  pen:["$15.7128","$25.1365","$15.6318","$160.519"],
  puck:["$13.8561","$22.7265","$13.7751","$141.399"]
};

async function exercise(engine) {
  const browser = await playwright[engine].launch({headless:true, timeout:30000});
  try {
    const page=await browser.newPage({offline:true, viewport:{width:360,height:790}});
    const issues=[];
    page.setDefaultTimeout(8000);
    page.on("pageerror", error => issues.push(error.message));
    page.on("request", request => {if (!request.url().startsWith("file:")) issues.push(request.url());});
    const text = id => page.locator("#"+id).textContent();
    const fit = async () => assert.ok(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
    const drawing = () => page.evaluate(async () => {
      await new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve)));
      const c=document.getElementById("model");
      const p=c.getContext("2d").getImageData(0,0,c.width,c.height).data;
      let count=0;
      for(let i=3;i<p.length;i+=4) if(p[i]) count++;
      return count;
    });
    for(const [form,values] of Object.entries(prices)) {
      await page.goto(url("index.html"));
      await page.locator('[data-form="'+form+'"]').focus();
      await page.keyboard.press("Enter");
      await fit();
      assert.equal(await page.isVisible("#balance"),form==="pen");
      if (form==="pen") {
        await page.click("#balance summary");
        assert.match(await text("material"),/8\.50 g.*9\.87 g/);
        assert.match(await text("torque"),/1\.70 N·mm.*2\.18 N·mm/);
        await page.selectOption("#lean","60");
        for (const [id,value] of [["station",40],["density",1.25],["force",200]]) {
          await page.locator("#"+id).evaluate((element,val)=>{
            element.value=val;
            element.dispatchEvent(new Event("input",{bubbles:true}));
          },value);
        }
        assert.match(await text("normal"),/4\.00 N·mm/);
        assert.match(await text("material"),/10\.64 g/);
        await fit();
        await page.click("#restartLoad");
        assert.match(await text("normal"),/0\.00 N·mm.*1\.70 N·mm/);
        await page.click("#balance summary");
      }
      const closed=await drawing();
      assert.ok(closed>1000);
      await page.click("#open");
      assert.notEqual(await drawing(),closed);
      await page.click("#right");
      for (const layer of ["inside","point","key"]) {
        await page.selectOption("#layer",layer);
        await page.click("#under");
        assert.ok(await drawing()>1000, form+" / "+layer);
      }
      await page.click("#reset");
      assert.equal(await drawing(),closed);
      await page.click("#calc");
      await page.waitForURL(url("prices.html")+"#"+form);
      assert.equal(await page.inputValue("#form"),form);
      assert.ok(await page.locator("#socket").isHidden());
      assert.equal(await text("fitted"),values[0]);
      assert.equal(await text("cash"),values[1]);
      await page.selectOption("#units","10");
      assert.equal(await text("fitted"),values[2]);
      assert.equal(await text("cash"),values[3]);
      assert.equal(await page.getAttribute("#sheet","href"),"quotes/"+form+"-10.csv");
      await fit();
    }
    await page.selectOption("#form","ring");
    await page.selectOption("#units","1");
    assert.match(await text("room"),/\$6\.1339/);
    assert.match(await text("recommendation"),/\$21\.801/);
    await page.fill("#pack","3.4839");
    assert.equal(await text("fitted"),"$15.00");
    assert.equal(await text("difference"),"$0.00");
    await page.fill("#pack","3.48390001");
    assert.match(await text("comparison"),/Over/);
    assert.equal(await text("difference"),"$0.00000001");
    await page.fill("#pack","2.80");
    await page.fill("#kitMin","3");
    await page.fill("#kitStep","2");
    assert.equal(await text("cash"),"$31.2965");
    await page.fill("#pack","0");
    assert.ok(await page.locator("#totals").isHidden());
    await page.click("#reset");
    assert.equal(await text("cash"),prices.ring[1]);

    await page.goto(url("circuits/copper.html"));
    for(const form of ["ring","pen","puck","tip"]) {
      await page.selectOption("#board",form);
      await page.selectOption("#net","HEAD");
      assert.match(await text("pins"),/U5\.1|J3\.1/);
      await page.selectOption("#side","1");
      await page.check("#flip");
      await page.check("#mask");
      await page.check("#paste");
      assert.match(await text("view"),/Viewed from below/);
      await page.uncheck("#flip");
      await fit();
    }
    assert.deepEqual(issues,[]);
    console.log(engine+" passed");
  } finally {await browser.close();}
}
(async () => {
  for(const engine of ["chromium","firefox","webkit"]) {
    try {await exercise(engine);}
    catch(error) {console.error(engine,error); process.exitCode=1;}
  }
})();
