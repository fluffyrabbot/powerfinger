<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# Ring Hardware

This directory is reserved for ring-specific hardware deliverables.

## Current Repo Status

- The current ring-side publication packets are:
  - `R30-OLED-NONE-NONE/`
  - `R30-BALL-NONE-NONE/`
- `R30-OLED-NONE-NONE/` now includes first-pass `kicad/` and `cad/` skeletons
  plus first-board checklists for the held optical ring.
- `R30-BALL-NONE-NONE/` remains BOM + service-baseline only and is deferred
  with the rest of the ring work.
- Those packets are grounded in the BOM intent files in `hardware/bom/` and define
  the minimum serviceability baseline for the first real hardware drop.
- **Held.** The [access box and forearm cuff](../../docs/ACTIVE-LANE-CHECKLIST.md)
  lead. These packets stay as published designs with
  [terms for reopening](../../docs/GO-NO-GO-RUBRIC.md#held-ring-gates).

## Expected Contents Per Variant

- `kicad/` or equivalent PCB source
- `cad/` or equivalent shell/mechanical source
- `ASSEMBLY.md`
- `DISASSEMBLY.md`
- `TEST-NOTES.md`

## Minimum Metadata

- Variant ID, sensing mechanism, angle, and intended use case
- BOM estimate at prototype quantity
- Finger-size parameters or sizing assumptions
- Surface limitations stated honestly
