<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# R30-OLED-NONE-NONE Fabrication Output Review

This note records the local fabrication-output proof for the DRC-clean routed
R30 first-board KiCad source. The generated files are intentionally under
`build-kicad/` and are not checked in.

This is not physical hardware evidence. It does not prove stackup height,
focal distance, RF behavior, service access, click feel, battery replacement,
yield, realized COGS, or factory acceptance.

Use `BOARD-HOUSE-OUTPUT-CONSTRAINTS.md` to turn these local generated outputs
into explicit prototype-house / Seeed-style intake questions before asking for
a ring PCB fab or assembly quote.

## Current Local Output

This snapshot uses the GPIO5 dome routing and 1.0 mm board target. Discard
previous plots when reviewing this revision. KiCad warns about nonnumeric
reference suffixes during netlist export. The assembly script checks the
exported endpoints and matches the placement CSV to the maintained BOM.
All 36 placement references and 43 BOM rows were classified.

Output directory:
`build-kicad/R30-OLED-NONE-NONE/fabrication-review/`

Review archive:
`build-kicad/R30-OLED-NONE-NONE/r30-oled-none-none-fabrication-review.zip`

Archive SHA-256:
`e990cc55438a5682c4e258b853072306a489b43332120e685e2c32ba898dbafd`

Generated output classes:

| Class | Files | Notes |
|-------|-------|-------|
| Gerbers | 12 | `F.Cu`, `In1.Cu`, `In2.Cu`, `B.Cu`, paste, silkscreen, mask, `Edge.Cuts`, and Gerber job file |
| Drill | 5 | Split PTH/NPTH Excellon plus Gerber drill maps and drill report |
| Assembly review | 3 | Position CSV plus active-BOM/POS review CSV and markdown report; no warning-bearing KiCad schematic BOM is used |

The drill report records a four-layer copper stack (`F.Cu`, `In1.Cu`,
`In2.Cu`, `B.Cu`), 53 plated holes and zero unplated holes.

## Commands

Run the KiCad verifier first:

```bash
scripts/verify-firmware-local.sh --kicad-only
```

Generate the review outputs:

```bash
mkdir -p \
  build-kicad/R30-OLED-NONE-NONE/fabrication-review/gerbers \
  build-kicad/R30-OLED-NONE-NONE/fabrication-review/drill \
  build-kicad/R30-OLED-NONE-NONE/fabrication-review/assembly

kicad-cli pcb export gerbers \
  --output build-kicad/R30-OLED-NONE-NONE/fabrication-review/gerbers \
  --layers F.Cu,In1.Cu,In2.Cu,B.Cu,F.Paste,B.Paste,F.Silkscreen,B.Silkscreen,F.Mask,B.Mask,Edge.Cuts \
  hardware/ring/R30-OLED-NONE-NONE/kicad/r30_oled_none_none.kicad_pcb

kicad-cli pcb export drill \
  --output build-kicad/R30-OLED-NONE-NONE/fabrication-review/drill \
  --format excellon \
  --excellon-units mm \
  --excellon-zeros-format decimal \
  --excellon-separate-th \
  --generate-map \
  --map-format gerberx2 \
  --generate-report \
  --report-path build-kicad/R30-OLED-NONE-NONE/fabrication-review/drill/r30_oled_none_none-drill-report.txt \
  hardware/ring/R30-OLED-NONE-NONE/kicad/r30_oled_none_none.kicad_pcb

scripts/generate-r30-assembly-review.py

cd build-kicad/R30-OLED-NONE-NONE/fabrication-review
zip -r ../r30-oled-none-none-fabrication-review.zip gerbers drill assembly
```

## Review Caveats

- `scripts/generate-r30-assembly-review.py` intentionally avoids the KiCad
  schematic BOM export and merges `hardware/bom/R30-OLED-NONE-NONE.csv` with
  the KiCad POS export instead. This preserves board refs such as `C1A`, `R2A`,
  and `TP_VBAT` without `?` suffixes.
- The assembly review checks the key electrical endpoints from the schematic netlist before matching positions. The active BOM is `hardware/bom/R30-OLED-NONE-NONE.csv`. LED1 coordinates identify two wire terminations for an external emitter. The matched lens, holder and emitter positions require supplier drawings. Check kit quantities and component prices separately from placement matching.
- A Gerber command with `--subtract-soldermask --check-zones` crashed locally
  with KiCad CLI `10.0.2` / macOS Swift `Array index out of range`. The retained
  command omits those options and generated the listed outputs successfully.
- The generated outputs are suitable for local review of the DRC-clean source
  packet, not as proof that the ring should be quoted or built before physical
  fit and stackup evidence is recorded.

## File hashes

| SHA-256 | File |
|---|---|
| `cd0b2c30b0a0c2ecccf395e11536b1299cda43119af9c292007317b281fd4f73` | `assembly/r30_oled_none_none-active-bom-pos-review.csv` |
| `cc4a0c045cb100f4dd41128c864085aaa5de3f25913349097b7e188a3725ea6e` | `assembly/r30_oled_none_none-active-bom-pos-review.md` |
| `3a561dc5f5f7d7a2342724f51e2444e0c63dadbe1aac2d2e4bc1b32900d6df7f` | `assembly/r30_oled_none_none-pos.csv` |
| `0fa451fb71af64ba7576c04fe3eeab819b3bdbc7177f8c57c3be2e119c30e7a8` | `drill/r30_oled_none_none-NPTH-drl_map.gbr` |
| `f29dcd9d19cac50c130e4d076c3275a36ff6a234f197ffab4fa11c7dcb4f54f7` | `drill/r30_oled_none_none-NPTH.drl` |
| `0bd2f40a5e1215afb2cb6eebe66f758adbf5b21f6542174e92ea3eeacb08fc36` | `drill/r30_oled_none_none-PTH-drl_map.gbr` |
| `6fdc215b16b80e472cf04532f390154783381b5f4101845c39718ae4aba4e416` | `drill/r30_oled_none_none-PTH.drl` |
| `d13171c567500a8fc1734faa03a50564dcbc73a525baef02ab2e8775fad22c9e` | `drill/r30_oled_none_none-drill-report.txt` |
| `d35f97efaefa4ee165756d7f95f80e0c683cac24b28bf3a7be4b3751f856bbcf` | `gerbers/r30_oled_none_none-B_Cu.gbl` |
| `3d33f5ea05b472eb76b8a70f8fa5a87f2d9768313372bee8a5dcfebbd14a9cbb` | `gerbers/r30_oled_none_none-B_Mask.gbs` |
| `980cf4630302bc320928e5f3bb340e85e62e9014f6841a72d4e65ec107e28d99` | `gerbers/r30_oled_none_none-B_Paste.gbp` |
| `e25e6e993f692b4664de29a140ca89ee38247b2b8d26842872299bf112dbe24d` | `gerbers/r30_oled_none_none-B_Silkscreen.gbo` |
| `33e1a512aba9347a99bbe0057d8973483402f754568c3ab0ba2dab210ad7bb41` | `gerbers/r30_oled_none_none-Edge_Cuts.gm1` |
| `6a1b9adb776b629b0ca7e683e1d4b8d41f516517ecf3bf3ca6b5bf82b9b26d8d` | `gerbers/r30_oled_none_none-F_Cu.gtl` |
| `dcf9b7202e0cce0d0da9a3301c44dfcbef44285e3a2cb0c4d07b3ec5c9a3dad2` | `gerbers/r30_oled_none_none-F_Mask.gts` |
| `092329c27630cffe02eb0072a0a2b6b2400824fcf267bfa50b20da99525f8a56` | `gerbers/r30_oled_none_none-F_Paste.gtp` |
| `8ce141c06597a269659acc333352c8ec843598f23dc4ee2ce625149686286307` | `gerbers/r30_oled_none_none-F_Silkscreen.gto` |
| `f438aebd80162590ce634232b37ed4ee9852cb20f7bf9e2d4e310653fe58d301` | `gerbers/r30_oled_none_none-In1_Cu.g1` |
| `0db986d7556c79e57b14216041ba12297c49e01bd1d635d8b02e60aded0716f9` | `gerbers/r30_oled_none_none-In2_Cu.g2` |
| `4168c0334d3b3e6cf607883da9774d70cafa8cd231f05a80046c384d96d3460b` | `gerbers/r30_oled_none_none-job.gbrjob` |
