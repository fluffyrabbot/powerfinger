// SPDX-License-Identifier: MIT
// Zero-dependency browser E2E test using Playwright's bundled Chrome for Testing
// via CDP over Node's built-in WebSocket. Skips cleanly when Chrome for Testing
// is not installed and never launches /Applications/Google Chrome.app.
import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import { existsSync, mkdtempSync, readFileSync, readdirSync, rmSync, statSync } from "node:fs";
import http from "node:http";
import { homedir, tmpdir } from "node:os";
import path from "node:path";
import { after, before, test } from "node:test";
import { setTimeout as wait } from "node:timers/promises";
import { fileURLToPath, pathToFileURL } from "node:url";

const HERE = path.dirname(fileURLToPath(import.meta.url));
const WEB_DIR = path.resolve(HERE, "../web");
const PLAYWRIGHT = path.join(homedir(), "Library/Caches/ms-playwright");
const bundled = (existsSync(PLAYWRIGHT) ? readdirSync(PLAYWRIGHT) : [])
    .filter((name) => /^chromium-\d+$/.test(name))
    .sort((a, b) => Number(b.slice(9)) - Number(a.slice(9)))
    .map((name) => path.join(
        PLAYWRIGHT,
        name,
        "chrome-mac-arm64/Google Chrome for Testing.app/Contents/MacOS/Google Chrome for Testing",
    ));
const CHROME = process.env.CHROME ?? [...bundled, "/usr/bin/google-chrome"].find(existsSync);
const skip = CHROME ? false : "Chrome for Testing is not installed";
const limits = { skip, timeout: 30000 };

const MIME = {
    ".html": "text/html; charset=utf-8",
    ".mjs": "text/javascript; charset=utf-8",
    ".js": "text/javascript; charset=utf-8",
    ".css": "text/css; charset=utf-8",
};

let server, baseUrl, chrome, profileDir, socket;
let callId = 0;
const pending = new Map();
const pageErrors = [];

async function cdp(method, params = {}) {
    const id = ++callId;
    socket.send(JSON.stringify({ id, method, params }));
    const reply = await new Promise((resolve) => pending.set(id, resolve));
    if (reply.error) throw new Error(`${method}: ${reply.error.message}`);
    return reply.result;
}

async function evaluate(expression) {
    const { result, exceptionDetails } = await cdp("Runtime.evaluate", {
        expression,
        awaitPromise: true,
        returnByValue: true,
    });
    if (exceptionDetails) {
        throw new Error(exceptionDetails.exception?.description ?? expression);
    }
    return result.value;
}

async function waitFor(expression, maxSteps = 200) {
    for (let i = 0; i < maxSteps; i++) {
        const value = await evaluate(expression);
        if (value) return value;
        await wait(15);
    }
    throw new Error(`Timed out waiting for: ${expression}`);
}

async function goto(url) {
    pageErrors.length = 0;
    const loaded = new Promise((resolve) => {
        const previous = socket.onmessage;
        socket.onmessage = (event) => {
            previous(event);
            const msg = JSON.parse(event.data);
            if (msg.method === "Page.loadEventFired") {
                socket.onmessage = previous;
                resolve();
            }
        };
    });
    await cdp("Page.navigate", { url });
    await loaded;
}

before(async () => {
    if (skip) return;
    server = http.createServer((req, res) => {
        const pathname = new URL(req.url, "http://127.0.0.1").pathname;
        const rel = pathname === "/" ? "index.html" : pathname.replace(/^\/+/, "");
        const target = path.resolve(WEB_DIR, rel);
        if (!target.startsWith(WEB_DIR + path.sep) || !statSync(target, { throwIfNoEntry: false })?.isFile()) {
            res.writeHead(404).end("not found");
            return;
        }
        const ext = path.extname(target);
        res.writeHead(200, { "Content-Type": MIME[ext] ?? "application/octet-stream" });
        res.end(readFileSync(target));
    });
    await new Promise((resolve) => server.listen(0, "127.0.0.1", resolve));
    baseUrl = `http://127.0.0.1:${server.address().port}`;

    profileDir = mkdtempSync(path.join(tmpdir(), "powerfinger-web-e2e-"));
    chrome = spawn(CHROME, [
        "--headless=new",
        "--remote-debugging-port=0",
        `--user-data-dir=${profileDir}`,
        "--no-first-run",
        "--no-default-browser-check",
        "--disable-background-networking",
        "--disable-sync",
        "--window-size=1280,900",
        "about:blank",
    ], { stdio: "ignore" });

    const portFile = path.join(profileDir, "DevToolsActivePort");
    for (let i = 0; i < 400 && !existsSync(portFile); i++) await wait(20);
    await wait(50);
    const [debugPort] = readFileSync(portFile, "utf8").split("\n");
    const targets = await (await fetch(`http://127.0.0.1:${debugPort}/json/list`)).json();
    const tab = targets.find((item) => item.type === "page");
    socket = new WebSocket(tab.webSocketDebuggerUrl);
    await new Promise((resolve) => { socket.onopen = resolve; });
    socket.onmessage = ({ data }) => {
        const message = JSON.parse(data);
        if (message.id && pending.has(message.id)) {
            pending.get(message.id)(message);
            pending.delete(message.id);
        } else if (message.method === "Runtime.exceptionThrown") {
            pageErrors.push(message.params.exceptionDetails.exception?.description ?? "exception");
        } else if (message.method === "Page.javascriptDialogOpening") {
            cdp("Page.handleJavaScriptDialog", { accept: true });
        }
    };
    await cdp("Runtime.enable");
    await cdp("Page.enable");
    await cdp("Browser.setDownloadBehavior", { behavior: "allow", downloadPath: profileDir });
});

after(async () => {
    if (socket) socket.close();
    if (chrome && chrome.exitCode === null && chrome.signalCode === null) {
        const exited = new Promise((resolve) => chrome.once("exit", resolve));
        chrome.kill("SIGKILL");
        await exited;
    }
    if (server) {
        await new Promise((resolve) => server.close(resolve));
    }
    if (profileDir) {
        rmSync(profileDir, { recursive: true, force: true, maxRetries: 10, retryDelay: 100 });
    }
});

test("companion Web Serial UI enforces CSP, canonicalizes lowercase MACs, and resets cleanly", limits, async () => {
    const mockSerial = `(() => {
        let dpi = 10;
        let holdCommand = null;
        window.__holdCommand = (prefix) => { holdCommand = prefix; };
        const enc = new TextEncoder();
        const dec = new TextDecoder();
        const makePort = () => {
            let rxController;
            let buf = "";
            const send = (text) => rxController.enqueue(enc.encode(text));
            const respond = (line) => {
                const upper = line.trim().toUpperCase();
                if (holdCommand && upper.startsWith(holdCommand)) {
                    holdCommand = null;
                    return;
                }
                if (upper === "GET_HUB_INFO") {
                    send("+ fw=0.1.0\\n+ hw=DEVBOARD-S3\\n+ rings=1\\n+ max_rings=4\\n+ usb_poll_ms=1\\n+ scan_policy=1\\n+ expected_rings=2\\nOK\\n");
                } else if (upper === "GET_RINGS") {
                    send("+ AA:BB:CC:DD:EE:01 CURSOR connected\\nOK\\n");
                } else if (upper.startsWith("GET_RING_INFO ")) {
                    send("+ mac=AA:BB:CC:DD:EE:01\\n+ role=CURSOR\\n+ connected=1\\n+ rssi_dbm=-58\\nOK\\n");
                } else if (upper === "GET_GESTURES") {
                    send("+ 0x01 0x00 cursor+scroll=disabled\\nOK\\n");
                } else if (upper.startsWith("SET_RING_DPI ")) {
                    dpi = Number(line.trim().split(/\\s+/)[2]);
                    send("OK\\n");
                } else if (upper.startsWith("GET_RING_SETTINGS ")) {
                    send("+ mac=AA:BB:CC:DD:EE:01\\n+ dpi_multiplier=" + dpi + "\\n+ dead_zone_time_ms=50\\n+ dead_zone_distance=10\\n+ firmware_version=0.1.0\\nOK\\n");
                } else {
                    send("ERR 400 unknown_command\\n");
                }
            };
            return {
                open: async () => {},
                close: async () => { try { rxController?.close(); } catch {} },
                readable: new ReadableStream({ start(c) { rxController = c; } }),
                writable: new WritableStream({
                    write(chunk) {
                        buf += dec.decode(chunk, { stream: true });
                        let nl;
                        while ((nl = buf.indexOf("\\n")) !== -1) {
                            const line = buf.slice(0, nl);
                            buf = buf.slice(nl + 1);
                            respond(line);
                        }
                    },
                }),
            };
        };
        Object.defineProperty(navigator, "serial", {
            configurable: true,
            value: {
                requestPort: async () => makePort(),
                addEventListener: () => {},
            },
        });
    })();`;
    const { identifier } = await cdp("Page.addScriptToEvaluateOnNewDocument", { source: mockSerial });
    try {
        await goto(`${baseUrl}/index.html`);
        await waitFor(`document.querySelector("#support-hint").textContent.includes("Web Serial available")`);

        // Verify strict CSP blocks outbound fetch.
        const directive = await evaluate(`new Promise((resolve) => {
            document.addEventListener("securitypolicyviolation", (e) => resolve(e.effectiveDirective), { once: true });
            fetch("https://example.com/").then(() => resolve("allowed"), () => {});
        })`);
        assert.equal(directive, "connect-src");

        // Connect and verify initial hub + ring snapshot loads.
        await evaluate(`document.querySelector("#connect-button").click()`);
        await waitFor(`document.querySelector("#status-note").textContent === "Snapshot refreshed from the hub."`);
        assert.match(await evaluate(`document.querySelector("#role-cards").textContent`), /AA:BB:CC:DD:EE:01/);

        // Issue manual SET_RING_DPI with lowercase MAC; verify the uppercase role card updates.
        await evaluate(`(() => {
            document.querySelector("#command-input").value = "set_ring_dpi aa:bb:cc:dd:ee:01 24";
            document.querySelector("#command-form").requestSubmit();
        })()`);
        await waitFor(`document.querySelector('[data-setting-input="dpiMultiplier"][data-setting-mac="AA:BB:CC:DD:EE:01"]')?.value === "24"`);
        assert.match(await evaluate(`document.querySelector("#transcript-output").textContent`), /set_ring_dpi aa:bb:cc:dd:ee:01 24/);

        // Disconnect while an in-flight command is pending; status must remain neutral user disconnect.
        await evaluate(`(() => {
            window.__holdCommand("GET_HUB_INFO");
            document.querySelector("#command-input").value = "GET_HUB_INFO";
            document.querySelector("#command-form").requestSubmit();
            document.querySelector("#connect-button").click();
        })()`);
        await waitFor(`document.querySelector("#connection-state").textContent === "Disconnected"`);
        await wait(50);
        assert.equal(await evaluate(`document.querySelector("#status-note").textContent`), "Disconnected by user.");
        assert.ok(await evaluate(`document.querySelector("#status-note").classList.contains("meta-pill-neutral")`));

        // Reconnect and verify old transcript lines were cleared rather than retained.
        await evaluate(`document.querySelector("#connect-button").click()`);
        await waitFor(`document.querySelector("#status-note").textContent === "Snapshot refreshed from the hub."`);
        assert.doesNotMatch(await evaluate(`document.querySelector("#transcript-output").textContent`), /set_ring_dpi/);

        // Disconnect while a post-write follow-up refresh (GET_RING_SETTINGS) is in flight;
        // finishSuccessfulAction must not overwrite neutral disconnect with a warning banner.
        await evaluate(`(() => {
            window.__holdCommand("GET_RING_SETTINGS");
            document.querySelector("#command-input").value = "SET_RING_DPI AA:BB:CC:DD:EE:01 30";
            document.querySelector("#command-form").requestSubmit();
        })()`);
        await waitFor(`document.querySelector("#transcript-output").textContent.includes("GET_RING_SETTINGS AA:BB:CC:DD:EE:01")`);
        await evaluate(`document.querySelector("#connect-button").click()`);
        await waitFor(`document.querySelector("#connection-state").textContent === "Disconnected"`);
        await wait(50);
        assert.equal(await evaluate(`document.querySelector("#status-note").textContent`), "Disconnected by user.");
        assert.ok(await evaluate(`document.querySelector("#status-note").classList.contains("meta-pill-neutral")`));
        assert.deepEqual(pageErrors, []);
    } finally {
        await cdp("Page.removeScriptToEvaluateOnNewDocument", { identifier });
    }
});

test("comparison practice page records tasks, trials, and escapes notes in review", limits, async () => {
    const url = pathToFileURL(path.join(WEB_DIR, "comparison/index.html")).href;
    await goto(url);
    await waitFor(`Boolean(document.querySelector("#start"))`);

    // Select condition D, click reading link, complete accessible two-button drag/drop alternative.
    await evaluate(`(() => {
        document.querySelector('input[name="condition"][value="D"]').click();
        document.querySelector("#link").click();
        document.querySelector("#alternate").click();
        document.querySelector("#drop").click();
    })()`);
    assert.match(await evaluate(`document.querySelector("#progress").textContent`), /link · alternate/);
    await evaluate(`document.querySelector("#keep").click()`);
    assert.equal(await evaluate(`document.querySelector("#round").textContent`), "Round 2 of 3");

    // Review a crafted run with HTML in notes and verify no raw markup is injected.
    const safeHtml = await evaluate(`(async () => {
        const run = {
            version: 1,
            units: "CSS pixels and monotonic page milliseconds",
            setup: {
                code: "D01", condition: "D", source: "Practice only",
                surface: "Wood", setup: "Switch",
                viewport: { width: 960, height: 640, pixelRatio: 1, scale: 1 },
            },
            rounds: [{
                events: [{ kind: "link", at: 1 }],
                overflow: false, link: true, word: false, phrase: false,
                drag: false, alternate: false, outcome: "Partial or stopped",
            }],
            current: {
                events: [], overflow: false, link: false, word: false,
                phrase: false, drag: false, alternate: false,
            },
            trial: null,
            summary: null,
            notes: "<strong>private</strong>",
        };
        const dt = new DataTransfer();
        dt.items.add(new File([JSON.stringify(run)], "run.json", { type: "application/json" }));
        const input = document.querySelector("#runOne");
        input.files = dt.files;
        input.dispatchEvent(new Event("change", { bubbles: true }));
        await new Promise((r) => setTimeout(r, 100));
        return {
            strongCount: document.querySelectorAll("#scoreRows strong").length,
            text: document.querySelector("#scoreRows").textContent,
        };
    })()`);
    assert.equal(safeHtml.strongCount, 0);
    assert.match(safeHtml.text, /<strong>private<\/strong>/);

    await evaluate(`document.querySelector("#clearReview").click()`);
    assert.equal(await evaluate(`document.querySelector("#report").hidden`), true);
    assert.deepEqual(pageErrors, []);
});

test("P1 fit sheet enforces geometry limits, updates heights, and resets cleanly", limits, async () => {
    const url = pathToFileURL(path.join(WEB_DIR, "comparison/fit.html")).href;
    await goto(url);
    await waitFor(`document.querySelector("#mouseHeight")?.textContent === "39.15"`);

    assert.equal(await evaluate(`document.querySelector("#floating").textContent`), "9.09");
    assert.match(await evaluate(`document.querySelector("#room").textContent`), /0\.91 mm/);

    // Raising ring angle to 40 degrees exceeds clearance.
    await evaluate(`(() => {
        const el = document.querySelector('[name="ring-angle"]');
        el.value = "40";
        el.dispatchEvent(new Event("input", { bubbles: true }));
    })()`);
    assert.equal(await evaluate(`document.querySelector("#floating").textContent`), "10.40");
    assert.match(await evaluate(`document.querySelector("#room").textContent`), /exceeds/);

    // Exceeding 145 mm total donor length disables print and shows validation message.
    await evaluate(`(() => {
        for (const [name, value] of [["donor-width", "86"], ["donor-front", "86"], ["donor-back", "60"]]) {
            const el = document.querySelector('[name="' + name + '"]');
            el.value = value;
            el.dispatchEvent(new Event("input", { bubbles: true }));
        }
    })()`);
    assert.match(await evaluate(`document.querySelector("#message").textContent`), /145 mm/);
    assert.equal(await evaluate(`document.querySelector("#print").disabled`), true);

    // 86 + 59 = 145 mm is valid.
    await evaluate(`(() => {
        const el = document.querySelector('[name="donor-back"]');
        el.value = "59";
        el.dispatchEvent(new Event("input", { bubbles: true }));
    })()`);
    assert.equal(await evaluate(`document.querySelector("#print").disabled`), false);
    assert.equal(await evaluate(`document.querySelector('[data-view="donor"]').getAttribute("height")`), "145");

    // Reset restores defaults.
    await evaluate(`document.querySelector("#resetFit").click()`);
    assert.equal(await evaluate(`document.querySelector('[data-view="donor"]').getAttribute("height")`), "70");
    assert.deepEqual(pageErrors, []);
});
