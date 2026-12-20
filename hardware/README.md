<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# Hardware Workspace

This tree is for hardware deliverables that become part of the defensive
publication record.

## Active designs

Start with [P1](shared/P1/README.md) for the shared three-form controller,
optical and magnetic heads, dry contact and accessibility comparison fixture.
Read the [power and wiring limits](shared/P1/ELECTRICAL.md) and [hold points](shared/P1/BRINGUP.md).
Use a known working pointer for practice. No board or pack is cleared for purchase.

The earlier [R30 optical ring](ring/R30-OLED-NONE-NONE/MANIFEST.md) and
[USB hub](shared/USB-HUB/MANIFEST.md) include routed KiCad boards and editable
OpenSCAD enclosures. Check the [R30 pin assignments](ring/R30-OLED-NONE-NONE/kicad/INTERFACE-CONTRACT.md)
before using firmware or plots. Only the GPIO5 dome layout matches the active
profile. The 1.0 mm board thickness is a design target.

Run `scripts/verify-firmware-local.sh --kicad-only` to compare each schematic
and PCB. The [R30 output review](ring/R30-OLED-NONE-NONE/kicad/FABRICATION-OUTPUTS.md)
includes assembly checks. Physical assembly, optics, charging, RF and fit
still require independent verification. Keep the R30 fixture off the body.

## Required Structure

- `ring/` — ring-specific CAD, PCB, assembly, and disassembly files
- `wand/` — wand-specific CAD, PCB, assembly, and disassembly files
- `shared/` — reusable modules, accessories, footprints, batteries, connectors,
  and notes
- `bom/` — pre-schematic BOM intent files and later generated BOM exports

## Publication Packets Present Today

- `ring/R30-OLED-NONE-NONE/` — active validation-lane ring packet
- `ring/R30-BALL-NONE-NONE/` — deferred research packet for ball+Hall sensing
- `wand/WSTD-BALL-NONE-NONE/` — wand hedge-lane packet
- `shared/USB-HUB/` — hub packet used by multi-device composition
- `shared/SOURCE-ALTERNATIVES.md` — cross-variant second-source baseline

These earlier packets include:

- `MANIFEST.md` — what is actually published now, what is still missing, and the
  repairability boundaries
- `ASSEMBLY.md` — non-destructive assembly expectations for the first hardware drop
- `DISASSEMBLY.md` — battery-safe teardown order and replacement expectations

Active-lane packets may also include:

- `kicad/` — schematic-capture and placement inputs for KiCad work
- `cad/` — editable OpenSCAD source for first-pass mechanical envelopes

## CAD Tooling Note

- On macOS, prefer `brew install --cask openscad@snapshot` for local CAD sanity
  checks and exports.
- The installed CLI remains `openscad`, so packet notes and local scripts should
  keep calling `openscad`.
- Do not rely on the legacy `openscad` Homebrew cask staying healthy; Homebrew
  currently treats that older cask as deprecated while the snapshot cask tracks
  current upstream builds.

## Non-Negotiables

- Every design drop must include assembly and disassembly instructions.
- Every battery selection must satisfy `docs/BATTERY-SAFETY.md`.
- Claims in hardware notes must match `docs/GO-NO-GO-RUBRIC.md`.
- Do not mark unvalidated variants as production-ready.
- Do not start secondary hardware variants before the active ring + hub packets
  have concrete first-board outputs and linked validation evidence.
