# AGENTS.md — PowerFinger

## Project Overview

PowerFinger is an open-source assistive input project. The first products are an
access box, which steadies clicks and takes switches for any USB pointer, and a
forearm cuff for people who cannot grip. The fingertip ring, pen, puck and USB
hub designs are held. `docs/ACTIVE-LANE-CHECKLIST.md` sets current scope.
Hardware designs under CERN-OHL-S 2.0, firmware/software under MIT.

Repository: https://github.com/fluffyrabbot/powerfinger

Treat the project as greenfield with no deployed users. Prefer coherent
architectural refactors and resolve breakages within the change. End each round
with a concrete recommended follow-up and its acceptance criteria.

## Hard Rules

- **BDFL-led.** When uncertain about design choices, ask. Always provide a
  recommendation with reasoning.
- **Accessibility-first.** Every design decision must work for users with limited
  mobility, not just able-bodied desk users. If a feature helps gamers but hurts
  accessibility, cut it.
- **Cost serves access.** There is no fixed ceiling on parts cost. Spend more
  only when it gives a named access profile a clearly better form: an ability,
  comfort or independence the cheaper form did not give. Better finish, extra
  features and nicer materials do not count. Every form states what the money
  buys and for whom, the cheapest version that keeps the main benefit, the best
  product that does the same job today at any price, and what a person would pay
  to have it assembled, delivered, set up and supported. Never present parts
  cost as a price. Never remove a safety part, a cue or skin protection to save
  money. Reference estimates are in
  [hardware/contracts/prototype-bom.json](hardware/contracts/prototype-bom.json).
  A quote more than 25% above its reference means the value case is written
  again. It does not stop the work. The old $15 and $25 limits in that file
  apply only to the held P1, R30 and C2 designs.
- **License compliance.** All hardware files: CERN-OHL-S 2.0. All firmware/software:
  MIT. Never introduce proprietary dependencies. Never use a permissive hardware
  license — the reciprocal requirement and patent retaliation clause are load-
  bearing for the project's IP defense strategy.
- **No cloud dependency.** Every device must function fully offline. Cloud/API
  features (LLM for OCR, etc.) are optional enhancements, never requirements.
- **Ordinary devices are allowed, with a test.** A finished mouse, trackball,
  tablet or switch counts as the person's own replaceable device, and not as a
  proprietary dependency, if unmodified products from at least two makers work
  with no vendor software or account. A pen tablet stays conditional until two
  makers' models are shown to work.
- **Held boards are frozen.** Change the C2, P1, R30 and USB hub boards only to
  correct facts, add safety notes or keep the checks passing. Do not move or
  delete them. They are published prior art. Only the ring and pair have
  [terms for reopening](docs/GO-NO-GO-RUBRIC.md#held-ring-gates).
- **Disabled people guide this.** The [guiding group](docs/GUIDING-GROUP.md) can
  veto anything tried on them or published about them. On design they advise and
  the BDFL decides, writing down the reason when overruling them.
- **No planned obsolescence.** Every component must be replaceable. Design files
  must include assembly/disassembly instructions. Use commodity parts with
  multiple source vendors.
- **Surface agnosticism is a spectrum.** Direct optical doesn't work on glass —
  that's fine, document it honestly. Don't overclaim. The combinatorics matrix
  tracks surface compatibility per variant.
- **No time estimates.** Never add timelines or duration projections to docs or
  design documents.
- **No GitHub Actions by default.** Never add `.github/workflows/*`, GitHub
  Actions, workflow badges, or workflow-driven automation unless the BDFL
  explicitly requests it. Prefer local scripts, `ctest`, and documentation.
- **Explore agents use Opus.** Always set `model: "opus"` when spawning Explore
  subagents. Smaller models are prone to inference and imprecision.

## Repository Structure

```
powerfinger/
  README.md              — Mission, philosophy, quick start
  AGENTS.md              — This file (agent instructions)
  LICENSE-HARDWARE       — CERN-OHL-S 2.0 (hardware)
  LICENSE-SOFTWARE       — MIT (firmware, companion app)
  docs/
    COMBINATORICS.md     — Full form factor x sensing x options matrix
    IP-STRATEGY.md       — Patent landscape, defense strategy, prior art
  hardware/
    box/                 — Access box packet and release test (active)
    cuff/                — Forearm cuff (active)
    compact/             — C2 ring, pen and puck (held)
    ring/                — Fingertip ring designs (held)
    wand/                — Pen/wand designs (held)
    shared/              — Common components (BLE module, battery, etc.)
  firmware/
    box/                 — Access box patches to HID Remapper, their tests, bench settings
    ring/                — ESP-IDF ring target and shared components
    pen/                 — ESP-IDF PowerPen target
    puck/                — ESP-IDF PowerPuck target
    hub/                 — ESP-IDF USB hub target
    test/                — Host CMake/CTest unit tests
  companion/             — Dependency-free local Web Serial app
```

## Build & Dev Commands

Preferred local verification path:
- `scripts/verify-firmware-local.sh`
  Default: verifier regression tests, host tests, contracts, companion tests,
  sanitizers, held R30 ring profile, hub, and strict KiCad ERC/DRC.
- `scripts/verify-firmware-local.sh --all`
  Adds `ring-generic`, `pen`, and `puck` to the held builds.
- `scripts/verify-firmware-local.sh --fast`
  Host/contracts/operator/companion checks only; it never uses the SDK or CAD.
- `python3 scripts/verify_box.py`
  Access box patches against the real HID Remapper source, which must be cloned
  outside this repository first. Not part of the runs above.
- `scripts/verify-firmware-local.sh --doctor`
  Reports prerequisite and pinned-SDK health without running builds.

Use the repo verifier for builds so each profile gets an owned SDKCONFIG and
the report records the pinned toolchain. Direct flashing is intentionally not
part of verification.

## Key Technical Constraints

- **BLE HID latency < 20ms.** Default 15ms connection interval (adaptive to
  7.5ms during active tracking). Fixed 7.5ms prevents inter-event light sleep
  on ESP32-C3 and roughly halves battery life.
- **Ring height budget: ~10mm** finger-to-surface. Sensor + PCB + battery must
  fit in ~7–8mm above surface with 2.5–3mm air gap below.
- **Optical sensor focal distance: 2.4–3.2mm.** Ring needs standoff feet or
  raised rim to maintain this.
- **Power target (prototype, ESP32-C3):** Standard ring (optical): 3–6 days on
  80–100mAh. Pro ring (PMW3360): 1–3 days on 80–100mAh. Wand (ball+Hall):
  2–5 days on 100–150mAh. See `docs/POWER-BUDGET.md` for component-level
  breakdown. Consumer product generation should evaluate nRF52840 migration
  for 3–5x improvement.

## Code Smell Checklist (LLM Failure Modes)

**Read source files before writing call sites.** Wrong method names are the #1
first-pass failure.

### General (All Code)

| Smell | Wrong | Right |
|-------|-------|-------|
| Silent error discard | Ignoring return value | Log or propagate every error |
| Magic numbers | `delay_ms(30)` | Named `const` with rationale |
| No timeout on I/O | Raw blocking call | Explicit timeout with named constant |
| Unbounded collect | Collecting user/sensor input without limit | Bounded buffer or `.take(LIMIT)` |
| Flat retry delay | Fixed sleep between retries | Exponential backoff |

### Embedded / Firmware Specific

| Smell | Wrong | Right |
|-------|-------|-------|
| Blocking in ISR | Long computation in interrupt handler | Set flag, process in main loop |
| Heap allocation in hot path | `malloc` in sensor polling loop | Pre-allocated static buffers |
| Polling when interrupts available | Busy-wait on sensor ready | GPIO interrupt + wake from sleep |
| Uncalibrated sensor reads | Raw ADC/Hall values to HID | Calibration offset + dead zone |
| Hard-coded pin assignments | `gpio_set_level(5, 1)` | Named constants or Kconfig |
| No watchdog | Firmware hangs silently | WDT with reset or error state |

### PowerFinger Specific

- Never hard-code DPI/sensitivity — always configurable via BLE characteristic
- Never assume a specific hand size — parameterize ring geometry
- Never assume a specific surface — test on at least: wood desk, glass, fabric,
  paper, glossy magazine, matte plastic
- Never assume single-ring operation — firmware must be stateless enough for
  multi-ring composition via companion app

## Git Workflow

One integration owner stages, commits, and pushes explicit files in one shell
call after review and verification:
```bash
git add file1 file2 && git commit -m "type(scope): description" && git push
```
- Never `git add -A` or `git commit -a`. Stage only your files.
- Never `git stash`, `git checkout --`, `git restore` without asking first.
- If push fails: stop and report. Don't pull/merge/rebase/force-push.
- Conventional commits: `type(scope): message`
- Local integration: work on `main`. Isolate parallel implementation in separate
  worktrees; only the integration owner updates `main`. Cloud sessions push a
  `claude/*` branch; land it by fast-forward onto `main` locally, no PRs. A
  chained shell command does not isolate a shared Git index.

## When Delegating

Delegate implementation only when the BDFL asks; invocation follows the global
Codex delegation rules. Do not recursively spawn agents. The prompt must:

- Scope precisely: name exact files to read/modify, tests to run, boundaries
  not to cross, and the working directory
- Include hard rules inline: repeat the cost rule, license constraints, no cloud
  dependency
- End with: "Run `scripts/verify-firmware-local.sh` to verify. Stop when complete."

**After a delegate returns:** Always review output (`git diff`), verify no code
smell checklist violations, then integrate per Git Workflow above.

## Defensive Publication

Every hardware design committed to this repo constitutes a defensive publication
establishing prior art. Commit messages for new designs MUST include:
- The specific sensing mechanism
- The form factor and angle
- The intended use case (pointing, OCR, accessibility)
- The BOM estimate

This creates timestamped, enabling disclosure searchable by patent examiners.

## Design Philosophy References

- RFC-1318 (MeSH repo): OSS OCR thimble/wand scanner — sibling concept, OCR
  pipeline architecture
- RFC-1319 (MeSH repo): Fingertip ring mouse — full sensing analysis, IP
  landscape, multi-ring paradigm

## Pointers

- Current scope and order of work: `docs/ACTIVE-LANE-CHECKLIST.md`
- Pass and stop rules: `docs/GO-NO-GO-RUBRIC.md`
- Why the box and cuff lead: `docs/DESIGN-RED-TEAM.md`
- First trials with people: `docs/FIRST-ROUND.md`
- Who guides the work: `docs/GUIDING-GROUP.md`
- Patent landscape: `docs/IP-STRATEGY.md`
- Design matrix: `docs/COMBINATORICS.md`
- Click mechanism analysis: `docs/CLICK-MECHANISMS.md`
- Glide system (raised rim + UHMWPE pads): `docs/GLIDE-SYSTEM.md`
- Held ring and wand build spec: `docs/PROTOTYPE-SPEC.md`
- Access box firmware, what is written and what is not: `firmware/box/README.md`
- Held ring firmware build order: `docs/FIRMWARE-ROADMAP.md`
- Consumer tiers (Standard/Pro): `docs/CONSUMER-TIERS.md`
- Power budget (pre-hardware estimates): `docs/POWER-BUDGET.md`
- Wand competitive landscape + patent analysis: `docs/WAND-COMPETITIVE.md`
- Outreach / collaborators: `docs/OUTREACH.md`
- CERN-OHL-S 2.0: https://opensource.org/license/cern-ohl-s
- ESP-IDF BLE HID: https://github.com/espressif/esp-idf/tree/master/examples/bluetooth
