# Companion App

For trials with free and borrowed equipment, use the separate [offline task page](web/comparison/index.html)
and the [first round](../docs/FIRST-ROUND.md). The held P1 fixture has its own
[operator guide](../docs/BENCH-INPUT-COMPARISON.md). Open the file directly
with its neighbouring files in place. No hub or device permission is needed.
Use [Review two runs](web/comparison/index.html#compare) to open saved JSON files,
recalculate click results and check the conditions side by side on the same device.
Run `node --test companion/test/comparison.test.mjs` for scoring checks. With
Playwright and browser binaries already installed, the optional
`node companion/test/comparison-browser.cjs` exercises the page offline in
Chromium, Firefox and WebKit.

The companion app is optional configuration software, not a runtime dependency.

## Current Repo Status

- A minimal dependency-free Web Serial client now lives in `companion/web/`.
- It talks to the hub's existing USB CDC transport from Chrome or Edge on
  `localhost`.
- Implemented hub commands today: `GET_HUB_INFO`, `GET_ROLES`, `GET_RINGS`,
  `GET_RING_INFO`, `GET_RING_SETTINGS`, `GET_RING_DIAGNOSTICS`, `SET_RING_DPI`,
  `SET_RING_DEAD_ZONE_TIME`, `SET_RING_DEAD_ZONE_DISTANCE`, `SET_HUB`,
  `GET_GESTURES`, `SET_GESTURE`, `SET_ROLE`, `SWAP_ROLES`, and `FORGET_RING`.
- `ROLE_SWAP` remains accepted by the hub parser as a compatibility alias for
  `SWAP_ROLES`.
- The current gesture UI covers the shipped hub subset only: simultaneous-click
  triggers (`0x01`-`0x04`) mapped to disabled, middle-click, back, or forward
  (`0x00`-`0x03`).
- No Flutter, mobile, or packaged desktop app scaffold is checked in yet.

## Current Scope

- No host-side input interception
- No cloud dependency
- No workflow automation dependency
- No role in the [access box or cuff](../docs/ACTIVE-LANE-CHECKLIST.md) beyond the offline tasks
- Hub configuration and richer app work are held with the ring and hub

## Run It Locally

```bash
scripts/serve-companion-local.sh
```

Then open `http://127.0.0.1:4173` in Chrome or Edge and connect to the hub over
Web Serial. Only one command can be outstanding. A timeout, incomplete reply,
or serial error closes the session. Reconnect and inspect the current state
before repeating a write. The transcript keeps the latest 150 lines locally.

The dependency-free protocol test is part of the repository verifier:

```bash
scripts/verify-firmware-local.sh --fast
```

This keeps companion verification offline and does not require a browser,
account, cloud service, or connected device.

## What The Scaffold Covers

- Hub snapshot via `GET_HUB_INFO`
- Known-ring list with live connected/disconnected state via `GET_RINGS`
- Per-ring snapshot plus live RSSI readback via `GET_RING_INFO`
- Per-ring live tuning readback via `GET_RING_SETTINGS`
- Per-ring battery and diagnostics readback via `GET_RING_DIAGNOSTICS`
- Hub-owned settings writes via `SET_HUB` (`usb_poll_ms`, `scan_policy`,
  `expected_rings`)
- Per-ring live tuning writes via the `SET_RING_*` relay commands
- Hub-owned simultaneous-click gesture mapping via `GET_GESTURES` /
  `SET_GESTURE`
- Per-ring reassignment via `SET_ROLE`
- Two-ring swap via `SWAP_ROLES`
- Ring removal via `FORGET_RING`
- Raw command console plus transcript for protocol debugging, with the modeled
  panels staying in sync for the current shipped command subset

## Current Gaps

- No direct BLE mode for single-ring tuning
- No OTA UX
- No packaged installable app

Those gaps stay open while the ring and hub are held.

## What To Read First

- `docs/COMPANION-APP-ARCH.md` - architecture, transport, and UX sketch
- `docs/MULTI-RING-PROTOCOL.md` - hub command contract
- `companion/web/` - static local app scaffold
- `firmware/hub/components/companion_cdc/` - USB CDC transport
- `firmware/hub/components/companion_session/` - line-oriented session layer
- `firmware/hub/components/companion_protocol/` - command parser and responses

## Expected Future Responsibilities

- OTA update UX
- Packaged desktop and mobile variants
- Broader hub policy/configuration beyond the current shipped settings subset

See `docs/COMPANION-APP-ARCH.md` for the deferred architecture sketch.
