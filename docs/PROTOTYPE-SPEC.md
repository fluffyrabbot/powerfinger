# Prototype Spec — Active Validation Lane

PowerFinger proposes three compact Bluetooth pointers for people who find a
conventional mouse hard to use. The current revision is ready for design
review. Fabrication and purchases remain on hold.

- Design matrix: [COMBINATORICS.md](COMBINATORICS.md)
- Click mechanisms: [CLICK-MECHANISMS.md](CLICK-MECHANISMS.md)
- Glide system: [GLIDE-SYSTEM.md](GLIDE-SYSTEM.md)
- IP landscape: [IP-STRATEGY.md](IP-STRATEGY.md)
- First-test parts and purchasing status: [FIRST-TEST-SHOPPING-LIST.md](FIRST-TEST-SHOPPING-LIST.md)

## Current engineering revision

[C2](../hardware/compact/README.md) puts the sensor beneath the fingertip,
at the pen's point or under the sliding disc. Each device has a radio, a
separate primary contact and a mechanism to stop motion on lift. A companion
tablet or shared moving platform is unnecessary. Inspect the
[mechanics](../hardware/compact/MECHANICAL.md), [firmware](../firmware/compact/README.md)
and [sourcing screen](../hardware/compact/SOURCING.md).
Hold fabrication, orders, cells and wear under the
[release checks](../hardware/compact/BRINGUP.md). Reserve P1 for the
[comparison](BENCH-INPUT-COMPARISON.md). Validate one ring before a pair.

## Earlier build concepts

All remaining sections record design history, including their own legacy
priorities. Their power circuits, sensors, prices and firmware do not apply to C2.

## Prototype 1 — Optical Ring Pair (x2 identical units)

| Component | Spec |
|-----------|------|
| MCU | ESP32-C3-MINI-1 module on custom R30 PCB; bench dev boards listed in the shopping list |
| Sensor | PAW3204DB-TJ3L optical sensor/lens/emitter kit; ADNS-2080 class only as evaluated fallback |
| Click | Metal snap dome (Snaptron SQ-series or equivalent, 5-10M cycles) |
| Battery | LiPo 80-100mAh |
| Charging | Off-board USB service fixture; routed P0 has service pads, no onboard USB-C receptacle |
| Protocol | BLE HID mouse — reports X/Y deltas + click press/release |
| Shell | 3D-printed ring, 30 degree sensor angle, parametric for finger circumference |
| Glide | Raised structural rim (POM or nylon) with replaceable UHMWPE glide pads |
| Focal distance | 2.4-3.2mm, maintained by rim height |
| Sensor cavity | Matte black interior (prevent LED wash-out) |
| Current base-ring target | Up to $15 each for fitted parts |

Two identical units. The hub assigns the default roles (cursor + left click on
one, scroll + right click on the other); a companion app may reassign later.
This pair is the first concept-validation lane, not a proven product claim yet.

This is the P0 build. Everything else depends on this working.

---

## Deferred Reference Build — Ball+Hall Ring Pair (x2 identical units)

| Component | Spec |
|-----------|------|
| MCU | ESP32-C3 SuperMini |
| Sensor | 5mm steel ball in socket, 4 roller spindles with magnets, 4 SMD Hall sensors (DRV5053, power-gated) |
| Click | Metal snap dome |
| Battery | LiPo 80-100mAh |
| Charging | USB-C |
| Protocol | BLE HID mouse |
| Shell | 3D-printed ring, 30 degree sensor angle, parametric for finger circumference |
| Glide | No raised rim needed — ball protrudes below shell, contacts surface directly |
| BOM target | ~$11 each |

Surface-agnostic target: glass, fabric, skin, mirror, and other hard cases.
This prototype exists to validate whether the Hall sensor array can actually
resolve usable cursor deltas from a 5mm ball at finger-pressure force levels.
It is not active implementation scope while the optical ring + hub lane is red.

---

## Deferred Reference Build — Optical Puck Pair (x2 identical units)

| Component | Spec |
|-----------|------|
| MCU | ESP32-C3 SuperMini |
| Sensor | PAW3204DB-TJ3L optical kit; ADNS-2080 class only after evaluated board-profile changes |
| Click | Metal snap dome (whole-puck press-down, 100–170gf) |
| Battery | LiPo 150–200mAh |
| Charging | USB-C |
| Protocol | BLE HID mouse — reports X/Y deltas + click press/release |
| Shell | 3D-printed disc, 22–28mm diameter, 10–15mm height, concave top |
| Glide | UHMWPE pads on flat bottom (4 discrete pads around sensor aperture) |
| Focal distance | 2.4–3.2mm, maintained by shell floor + pad standoff |
| BOM target | ~$7 each |

Two identical units. Same two-device composition model as the ring pair — the
hub assigns roles (cursor + left click on one, scroll + right click on the
other). The puck validates the keyboard-coexistent form factor: can users
productively alternate between typing and fingertip pointing on desktop pucks?
This is deferred until the active ring + hub lane clears Gate 4.

Key design differences from the ring:
- **Rigid PCB** (not flex/rigid-flex) — cheaper, more reliable, simpler layout
- **Non-parametric shell** — one size fits all hands, no finger circumference
- **Larger battery** — weight budget relaxed since the puck is not worn
- **Press-down click** — entire top surface is the actuator

See [POWERPUCK-SPEC.md](POWERPUCK-SPEC.md) for the full design specification.

---

## Hedge Lane — Ball+Hall Wand (x1)

| Component | Spec |
|-----------|------|
| MCU | ESP32-C3 SuperMini |
| Sensor | Ball+Hall at tip (same mechanism as Prototype 2) |
| Click | Kailh GM8.0 micro switch on barrel, thumb-operated |
| Body | Aluminum or stainless steel tube, ~8mm diameter x 120mm length |
| Battery | LiPo 100-150mAh |
| Charging | USB-C |
| Protocol | BLE HID mouse |
| BOM target | ~$14 |

Pen-grip hedge lane. The ball at the tip must accommodate 30–70 degree pen
angles from horizontal. The ball+Hall sensor is intended to be angle-independent
and surface-flexible, unlike optical pen mice that fail past ~20 degrees, but
those claims remain hypotheses until bench testing is complete. See
[WAND-COMPETITIVE.md](WAND-COMPETITIVE.md) for the full competitive analysis.

---

## Active Accessory — USB Hub Dongle (x1)

| Component | Spec |
|-----------|------|
| MCU | ESP32-S3 (BLE 5.0 + native USB OTG) |
| Role | BLE central for the active ring pair first, with future-safe room for other PowerFinger devices later |
| Output | USB HID mouse — single unified mouse to the host OS |
| Connector | USB-A or USB-C |
| Enclosure | 3D-printed, small USB-stick form factor |
| BOM target | ~$5-6 |

The hub is the intended P0 composition path: it pairs with the active optical
ring pair first, assigns roles (first ring = cursor + left click, second =
scroll + right click), composes their events into a single USB HID mouse
report, and presents to the OS as one mouse. No host-side remapping software is
required if this path validates cleanly.

A single ring also works without the hub — pairs directly with the host as a
standard BLE HID mouse for basic cursor + click.

---

## Fixed Across All Devices

- **Ring/wand MCU:** ESP32-C3 (BLE 5.0, supports 7.5ms connection intervals,
  ESP-IDF framework)
- **Hub MCU:** ESP32-S3 (BLE 5.0 central + USB OTG device)
- **Protocol:** Each ring is a BLE HID mouse peripheral. The hub is a BLE
  central + USB HID device. Single ring works standalone (BLE HID to host).
  Multi-ring works through the hub (BLE to hub, USB to host).
- **License:** MIT firmware, CERN-OHL-S 2.0 hardware (open source, your name on
  it if you want it)
- **No cloud dependency.** No app required for single-ring or multi-ring
  function. Companion app is optional configuration UI.
- **No planned obsolescence.** Every component must be replaceable. Commodity
  parts with multiple source vendors

---

## What We Need From You

- **Schematic + PCB layout** — flex or rigid-flex for ring, rigid for hub, and
  rigid for wand only if the hedge lane is deliberately activated
- **Ring shell CAD** — parametric for finger circumference and sensor angle.
  OpenSCAD, FreeCAD, or Fusion 360. Should accept at minimum: `finger_circumference`
  (mm) and `angle` (degrees)
- **Hub enclosure CAD** — reopenable small USB-stick form factor with connector
  reinforcement and service access
- **Wand body CAD** — tube with internal component mounting
- **Assembled prototypes** — build the optical ring pair + hub first; touch the
  wand only as hedge work once that priority is explicit
- **Firmware is handled separately.** Hardware work should preserve bring-up,
  flashing, battery-safety, and native-USB access for the repo firmware rather
  than assuming a stock example is the final validation path

### Scope

Immediate scope is the optical ring pair + hub. The wand remains available as a
hedge path, but it is not a second primary program. Puck, secondary ring, Pro,
and OCR-adjacent work remain deferred until the active lane clears Gate 4.

---

## Constraints That Matter

These are non-negotiable — see CLAUDE.md and the design docs for full rationale.

- **LDO: RT9080-33GJ5** (not AP2112K). 0.5µA quiescent vs 55µA — the LDO
  dominates deep sleep power. See [POWER-BUDGET.md](POWER-BUDGET.md).
- **Charge resistor: 20kΩ** (not 2kΩ or 10kΩ). Sets 50mA charge rate (0.625C on
  80mAh). 10kΩ (100mA) produces unsafe temperatures in the sealed ring enclosure
  — see [BATTERY-SAFETY.md](BATTERY-SAFETY.md) §5 thermal analysis.
- **Hall sensor: DRV5053** (not SS49E). ~3mA vs 6mA per sensor. Must be
  power-gated via MOSFET in sleep.
- **Prototype BOM.** Allow up to $15 in fitted parts for the lowest-cost
  complete ring and up to $25 for each other variant.
- **BLE HID latency < 20ms.** Default 15ms connection interval with adaptive
  switch to 7.5ms during active tracking.
- **Ring height budget: ~10mm** finger-to-surface. Sensor + PCB + battery must
  fit in ~7-8mm above surface with 2.5-3mm air gap below.
- **DPI/sensitivity must be configurable** via BLE characteristic, never
  hard-coded.
- **Ring geometry must be parametric** for finger size — never assume a specific
  hand.
- **Sourcing honesty:** Prefer multi-source components. Any single-source
  prototype part must be called out with its accepted risk and evaluated
  fallback path before outreach or fabrication quoting.

---

## Battery Safety

Full analysis: [BATTERY-SAFETY.md](BATTERY-SAFETY.md)

### Cell specification

All LiPo cells **must have an integrated protection circuit module (PCM)**
providing overcharge (4.25-4.30V), over-discharge (2.4-2.5V), and short-circuit
protection. Bare/unprotected cells are rejected regardless of cost savings. Cells
must have UN 38.3 test documentation from the manufacturer.

### Charge rate constraint

**RPROG must be 20 kohm (not 10 kohm).** This sets 50 mA charge current (0.5C
on 100mAh, 0.625C on 80mAh). The ring is a sealed enclosure worn on skin with
no ventilation. At 100 mA (RPROG = 10 kohm), the TP4054 dissipates up to 200 mW,
which in the ring's thermal environment produces an estimated 50 deg C
temperature rise above body temperature — reaching ~87 deg C internally.
This exceeds both the cell's 45 deg C charge limit and IEC 62368-1's 48 deg C
skin contact limit (Clause 9.1.2, Table 42, non-metal continuous contact).

At 50 mA the worst-case temperature rise drops to ~25 deg C. Charge time
increases from ~1 hour to ~2 hours — acceptable for a device charged overnight.

### Thermal limits

| Limit | Value | Source |
|-------|-------|--------|
| Max skin-contact surface temperature | 48 deg C | IEC 62368-1 Table 42 (non-metal, continuous) |
| Max cell charging temperature | 45 deg C | Cell manufacturer spec (typical LiPo) |
| Min cell charging temperature | 0 deg C | Below this, lithium plating occurs |

### Hardware additions for safety

| Component | Purpose | BOM impact |
|-----------|---------|-----------|
| NTC 10k B3950 (0402) + divider resistor | Cell temperature monitoring via ADC | +$0.03 |
| SI2301 P-ch MOSFET (SOT-23) + 2N7002-class gate driver/bias passives | Firmware charge enable/disable on VBUS without exposing the MCU to the 5 V gate pull-up | +$0.07 |
| RPROG change: 10 kohm to 20 kohm | Reduce charge current from 100 mA to 50 mA | $0.00 |

The TP4054 has **no NTC input and no temperature monitoring**. The firmware must
fill this gap using the NTC thermistor and a logic-safe VBUS MOSFET gate path.

### Firmware requirements

- **Temperature monitoring during charging:** Read NTC via ADC. Disable charging
  (cut VBUS via MOSFET) at T >= 45 deg C. Re-enable at T < 40 deg C (5 deg C
  hysteresis). Disable charging at T < 0 deg C.
- **Overvoltage detection:** If VBAT > 4.25V, disable charging. This indicates
  a TP4054 fault or cell PCM failure.
- **Critical low voltage:** If VBAT < 3.0V, enter deep sleep immediately
  (existing 3.2V cutoff handles the normal case).
- **Charge state tracking:** Detect USB via VBUS GPIO; monitor TP4054 CHRG pin.
  Stay awake during charging to maintain temperature monitoring.
- **Cell health logging:** Track charge cycles, max temperature, and fault
  events in NVS. Expose via BLE diagnostic characteristic.

### Shell requirements

- **Non-hermetic closure.** Friction-fit or snap-fit that separates under
  internal pressure. A sealed shell could build pressure during a cell vent
  event.
- **Minimum 1.0mm wall thickness** over the cell for mechanical puncture
  protection.
- **Swelling detection.** Cell swelling must be tactilely or visually detectable
  through the shell.

---

## Build Order

| Priority | What | Quantity | Why |
|----------|------|----------|-----|
| **P0** | Optical ring pair (Prototype 1) | x2 | Validates core concept: two identical rings = mouse |
| **P0** | USB hub dongle | x1 | Validates multi-device composition — two devices = one USB mouse |
| **P1** | Optical puck pair (Prototype 3) | x2 | Validates keyboard-coexistent desktop form factor |
| **P1** | Ball+Hall ring pair (Prototype 2) | x2 | Validates surface-agnostic sensing in ring form factor |
| **P1** | Ball+Hall wand (Prototype 4) | x1 | Validates pen-on-any-surface concept |

P0 is the gate. If the optical ring pair works as a mouse through the hub,
everything else follows. The hub is P0 because multi-device composition is the
core product concept — without it, you just have two independent mice. The puck
pair at P1 is the cheapest prototype (~$7 each) and validates whether the
typing↔pointing workflow works without wearing a ring.
