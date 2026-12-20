<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# USB-HUB Fabrication Output Review

This note records the local fabrication-output proof for the DRC-clean routed
USB-HUB first-board KiCad source. The generated files are intentionally under
`build-kicad/` and are not checked in.

This is not physical hardware evidence. It does not prove connector retention,
adjacent-port clearance, host insertion/removal behavior, enclosure fit,
service-hatch reach, RF behavior, yield, realized COGS, or factory acceptance.

Use `BOARD-HOUSE-OUTPUT-CONSTRAINTS.md` to turn these generated outputs into
explicit prototype-house / Seeed-style intake questions for the active hub
quote path.

## Current Local Output

Output directory:
`build-kicad/USB-HUB/fabrication-review/`

Review archive:
`build-kicad/USB-HUB/usb-hub-fabrication-review.zip`

Archive SHA-256:
`45b0cf2cfa12abb384e31d6490c5ac8d4b29b68ff433274b9d2228da0ed471f3`

Generated output classes:

| Class | Files | Notes |
|-------|-------|-------|
| Gerbers | 10 | `F.Cu`, `B.Cu`, paste, silkscreen, mask, `Edge.Cuts`, and Gerber job file |
| Drill | 5 | Split PTH/NPTH Excellon plus Gerber drill maps and drill report |
| Assembly review | 3 | Position CSV plus active-BOM/POS review CSV and markdown report; source BOM quantities include grouped and off-board parts |

The drill report records a two-layer copper stack (`F.Cu`, `B.Cu`), 38 plated
through holes, and 4 unplated through holes.

## Commands

Run the KiCad verifier first:

```bash
scripts/verify-firmware-local.sh --kicad-only
```

Generate the review outputs:

```bash
scripts/generate-usb-hub-fabrication-review.py
```

The generator runs KiCad Gerber, drill, and POS exports, merges the POS export
with `hardware/bom/USB-HUB.csv`, writes the assembly review, and creates the
review archive.

## Review Caveats

- `scripts/generate-usb-hub-fabrication-review.py` intentionally avoids the
  KiCad schematic BOM export and merges `hardware/bom/USB-HUB.csv` with the
  KiCad POS export instead. This preserves board refs such as `C8`, `C9`,
  `R4`, and `R5` while keeping the source-controlled active BOM as the quote
  contract.
- The generated active-BOM/POS review has no open rows. `C8`/`C9` map to the
  active BOM's two-count `C1` line, `R4`/`R5` map to the active BOM's
  two-count `R1` line, `C5`/`C6` are deliberate no-BOM DNI shunt-cap
  placeholders, and `TP1`-`TP9` are deliberate no-BOM service/test pads.
- `PCB1` and `ENCL1` remain active BOM rows without KiCad assembly placements
  because they are the board and enclosure deliverables, not sourced SMT/THT
  placements.
- The generated outputs are suitable for local review of the DRC-clean source
  packet and for checking layer alignment. Connector retention and host clearance
  remain unverified.
- Generated KiCad timestamp fields are normalized to fixed values, and the
  review archive uses deterministic ZIP metadata, so repeated runs of the same
  source packet can be compared by hash.

## File Hashes

| SHA-256 | File |
|---------|------|
| `fb8cfee3f679f4529d438a129eb8e82f298a985d93df364e5ca4c152639017b2` | `gerbers/usb_hub-F_Cu.gtl` |
| `36fdb1a988edba12f6370f1d549ada90e1ac963e98272f7de6829c55f523e982` | `gerbers/usb_hub-B_Cu.gbl` |
| `e5e4b9be55532dde32c1e1d5a90523fdd2c840a30e60d3bb29f84043da924f12` | `gerbers/usb_hub-F_Paste.gtp` |
| `c5e41e999288559c556c69d5383e0439d493b95abf0526deeff9064db1c4fc2d` | `gerbers/usb_hub-B_Paste.gbp` |
| `6a621ab55adf3fb0be89055b7035f4bebe3f77239fcde60e6433add99a613be1` | `gerbers/usb_hub-F_Silkscreen.gto` |
| `831784e0ef930c80087cf95e80917156615dffb90dbad14277374ab1870c78a3` | `gerbers/usb_hub-B_Silkscreen.gbo` |
| `bb9dc5ab75cf5bc633c35865ba586b46bc2c4c560b2aa5978ee420a06e5e51fe` | `gerbers/usb_hub-F_Mask.gts` |
| `921609da9ec1f121c1be270dd58a04b48e732ba9045337c9016186ee8160d4e8` | `gerbers/usb_hub-B_Mask.gbs` |
| `0ba0961f70ae0e4caafd6e602f150bd228433c892f87b0acf999c3f2d8ef6a20` | `gerbers/usb_hub-Edge_Cuts.gm1` |
| `1f709e83657635c08c5c44a410f73e8847c72b48561614a82bbb0a481e65dfbf` | `gerbers/usb_hub-job.gbrjob` |
| `4269f65ce57bb346380b3c63272978d28afa79c6bb54f05b3aba70dd647926fb` | `drill/usb_hub-PTH.drl` |
| `273bb2539a80cac5cdc09f92c832dd1408670b75c8675824d42038d2fda447c0` | `drill/usb_hub-NPTH.drl` |
| `803cbd62a5a7e777e3655aea5d77e95b690bf8889bc3faab76b900b5768edbad` | `drill/usb_hub-PTH-drl_map.gbr` |
| `89949d5258c5fdf4dc7d8975b791ab108d43a55e1113fa1decf6715598c39ac4` | `drill/usb_hub-NPTH-drl_map.gbr` |
| `36c9cd0df72de7409c6b34c4ed82c75db5757aa8033ed762c6d739094682a57c` | `drill/usb_hub-drill-report.txt` |
| `16b5fed6267ae80714f90232c9386542aa06e1fb64f6bd30730036afc53a44d5` | `assembly/usb_hub-pos.csv` |
| `393adc97dd744f447645df00630d0802561945a1a7f185f1c75c198c6961ee84` | `assembly/usb_hub-active-bom-pos-review.csv` |
| `b806f5e5e370a9b678925b6676128f60fc24b42decf9d6c06d4a86f47a9d438c` | `assembly/usb_hub-active-bom-pos-review.md` |
