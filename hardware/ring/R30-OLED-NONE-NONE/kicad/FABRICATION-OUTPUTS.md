<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# R30-OLED-NONE-NONE Fabrication Output Review

> **P0 archive.** [P1](../../../shared/P1/README.md) is held too, so start no new electronics from either. Keep the earlier R30 off the body with charging and cells disconnected.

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
previous plots when reviewing this revision. The updated references export without
annotation warnings in KiCad 10.0.8. The assembly script checks the
exported endpoints and matches the placement CSV to the maintained BOM.
All 36 placement references and 43 BOM rows were classified.

Output directory:
`build-kicad/R30-OLED-NONE-NONE/fabrication-review/`

Review archive:
`build-kicad/R30-OLED-NONE-NONE/r30-oled-none-none-fabrication-review.zip`

Archive SHA-256:
`c72b71c9d178c967e46b12131d3cbe2ad3c8090f615b1fd826a2900b3be28381`

Generated output classes:

| Class | Files | Notes |
|-------|-------|-------|
| Gerbers | 12 | `F.Cu`, `In1.Cu`, `In2.Cu`, `B.Cu`, paste, silkscreen, mask, `Edge.Cuts`, and Gerber job file |
| Drill | 5 | Split PTH/NPTH Excellon plus Gerber drill maps and drill report |
| Assembly review | 3 | Position CSV plus active-BOM/POS review CSV and markdown report; source BOM quantities include grouped and off-board parts |

The drill report records a four-layer copper stack (`F.Cu`, `In1.Cu`,
`In2.Cu`, `B.Cu`), 55 plated holes and zero unplated holes.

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
  the KiCad POS export instead. The review keeps grouped quantities and off-board parts visible.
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
| `b12a3dfe53d1408fbf758f08ed202a01c69bd145c8f666ef7c259120688f52b2` | `assembly/r30_oled_none_none-active-bom-pos-review.csv` |
| `cc4a0c045cb100f4dd41128c864085aaa5de3f25913349097b7e188a3725ea6e` | `assembly/r30_oled_none_none-active-bom-pos-review.md` |
| `1138e12519bf626f06e0fbbb90a73cbfdd567545d3dd348a8bb05f60ba5f8cf8` | `assembly/r30_oled_none_none-pos.csv` |
| `0cfa26edc010cac961c24081b4fae7c8bcec910e566b3168d4ae5d7381da37a7` | `drill/r30_oled_none_none-NPTH-drl_map.gbr` |
| `a0b1d0cd3958ba9db00ac45ab0cbe1cd5f7cbbee951ce0752db1867900d6b355` | `drill/r30_oled_none_none-NPTH.drl` |
| `01393646a025797fed07d65d4ecdbcc430b37b21be1eb06138cba3a521f9d2df` | `drill/r30_oled_none_none-PTH-drl_map.gbr` |
| `f953965cf72c20e48c85f93af1a765cf4b29c8c5e919010d5e4c755fbb24f92a` | `drill/r30_oled_none_none-PTH.drl` |
| `dea332d056780e46bbb0b0195d9f9548b01bd809902185c12aab4f6e29c2da08` | `drill/r30_oled_none_none-drill-report.txt` |
| `46af47d760a4b9fa1ebe385346afe30e98c8d60eacd74d99b1a42ccba197a0ca` | `gerbers/r30_oled_none_none-B_Cu.gbl` |
| `a36bffd099797a9a50b7089868b261cd224b72083552a1f4ce904fac150da708` | `gerbers/r30_oled_none_none-B_Mask.gbs` |
| `849a415f3ce29779318fc07f9a3f3c8db103e9fa73a75b934d737ffdd65ea6f3` | `gerbers/r30_oled_none_none-B_Paste.gbp` |
| `b0d9c261caa6f9fb5a2bc50cf9ae95e59c735a2363f98357f989ea90ae8b7202` | `gerbers/r30_oled_none_none-B_Silkscreen.gbo` |
| `68542784548d781e953ec21146a217c34482f36de40b5236d59576c16be45335` | `gerbers/r30_oled_none_none-Edge_Cuts.gm1` |
| `de918439b649908a314fa74e315e76c11fcc317ba424e7052709c1ad180c32c6` | `gerbers/r30_oled_none_none-F_Cu.gtl` |
| `595344d47e80187fa6e6e5ddf45742840b74beb78a10a4f9272d429ad6475cfa` | `gerbers/r30_oled_none_none-F_Mask.gts` |
| `7e67f052ea17fd63512e17f8744d8cc5f56c0e2fbd95b54d0a1cec03131e7772` | `gerbers/r30_oled_none_none-F_Paste.gtp` |
| `823a97531ac95bef96433d4beb60d955894982fb38032db5ca11fd329ee57c02` | `gerbers/r30_oled_none_none-F_Silkscreen.gto` |
| `918a423033a18d1e21f10332f390515703b83aa0a38454363864722272590192` | `gerbers/r30_oled_none_none-In1_Cu.g1` |
| `cc3731ae12d90211c458d3f417dbd674399f1ed64d5f7c574f68324c3b810692` | `gerbers/r30_oled_none_none-In2_Cu.g2` |
| `b14fb757bd4df7db8b1543196e11a36402f79681646c3574032b11f084f5ea81` | `gerbers/r30_oled_none_none-job.gbrjob` |
