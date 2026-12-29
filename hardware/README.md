<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# Hardware Workspace

This tree is for hardware deliverables that become part of the defensive
publication record.

## Active designs

Start with the [access box](box/README.md) and the [forearm cuff](cuff/README.md).
Both use stock parts, cardboard and equipment the person already owns. Neither has
a board or a case yet.

## Held designs

[C2](compact/README.md) holds the compact ring, pen and puck. The
[P1 comparison fixture](shared/P1/README.md) is a separate bench instrument. Do not
order either.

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

- `box/` — access box packet, behaviour and release test
- `cuff/` — forearm cuff, cardboard version and limits
- `compact/` — held C2 boards, shared tip, enclosures and service instructions
- `ring/` — ring-specific CAD, PCB, assembly, and disassembly files
- `wand/` — wand-specific CAD, PCB, assembly, and disassembly files
- `shared/` — reusable modules, accessories, footprints, batteries, connectors,
  and notes
- `bom/` — pre-schematic BOM intent files and later generated BOM exports

## Publication Packets Present Today

- `ring/R30-OLED-NONE-NONE/` — earlier optical validation packet
- `ring/R30-BALL-NONE-NONE/` — deferred research packet for ball+Hall sensing
- `wand/WSTD-BALL-NONE-NONE/` — held wand packet
- `shared/USB-HUB/` — hub packet used by multi-device composition
- `shared/SOURCE-ALTERNATIVES.md` — cross-variant second-source baseline

These earlier packets include:

- `MANIFEST.md` — what is actually published now, what is still missing, and the
  repairability boundaries
- `ASSEMBLY.md` — non-destructive assembly expectations for the first hardware drop
- `DISASSEMBLY.md` — battery-safe teardown order and replacement expectations

Some held packets also include:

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
- Require [device-specific evidence](compact/BRINGUP.md) before any release.
  Sharing a circuit or a comparison trial does not qualify another form.
