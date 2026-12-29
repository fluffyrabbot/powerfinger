<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# Bills of Materials

> These tables cover held designs. The [access box](../box/README.md#cost) and
> [forearm cuff](../cuff/README.md#cost) carry their own. The $15 and $25 limits
> below apply only to held designs. [The cost rule](../../AGENTS.md) governs new work.

For P1 use its [numbered connections and component targets](../shared/P1/parts.csv),
[complete-device populations](../shared/P1/systems.csv) and the
[quote check](../shared/P1/README.md#can-we-afford-it). All three forms use
the shared P1 controller. The [prototype budget](../contracts/prototype-bom.json)
sets an inclusive $15 fitted limit on the lowest-cost complete ring and
$25 per other variant. Include the full device even when reusing test parts. The tables below are earlier variant estimates.
Their priority labels predate this board revision. Do not place orders from them.

Pre-schematic BOMs for P0 and P1 prototype variants. These are intent documents
— they specify target components and acceptable alternatives. When KiCad
schematics exist, the EE generates authoritative BOMs from the schematic and
these files become reference.

## Files

| File | Variant | BOM Target | Priority |
|------|---------|-----------|----------|
| `R30-OLED-NONE-NONE.csv` | Optical ring (30°, dome click) | $15 maximum | P0 |
| `R30-BALL-NONE-NONE.csv` | Ball+Hall ring (30°, dome click) | ~$11 | P1 |
| `WSTD-BALL-NONE-NONE.csv` | Ball+Hall wand (standard tip) | ~$14 | P1 |
| `USB-HUB.csv` | USB hub dongle (BLE central + USB HID) | ~$5–6 | P0 |

Matching publication packets live under:

- `hardware/ring/R30-OLED-NONE-NONE/`
- `hardware/ring/R30-BALL-NONE-NONE/`
- `hardware/wand/WSTD-BALL-NONE-NONE/`
- `hardware/shared/USB-HUB/`

## Format

Standard CSV. Columns follow OSHWA/KiCad convention:

`Ref, Qty, Description, Value, Package, Manufacturer, MPN, Supplier, Supplier PN, Unit Cost, Notes`

- **Unit Cost** is at prototype quantities (1–10 units), not volume pricing.
- **Notes** column lists acceptable alternatives and constraints.
- Supplier part numbers are provided where known; `—` means "search by MPN."
- Prefer multi-source components. Any single-source prototype part must be
  explicitly flagged with its accepted risk and evaluated fallback path; do not
  call the BOM multi-source until that is true.
- Battery line items must meet [BATTERY-SAFETY.md](../../docs/BATTERY-SAFETY.md):
  integrated PCM, UN 38.3 documentation, and no harvested cells.

## Suppliers Referenced

| Supplier | URL | Notes |
|----------|-----|-------|
| LCSC | https://lcsc.com | Best for SMD components, ships from China |
| DigiKey | https://digikey.com | US/EU stock, fast shipping, higher prices |
| Mouser | https://mouser.com | Similar to DigiKey |
| AliExpress | https://aliexpress.com | Cheapest for modules, sensors, batteries. Slow shipping. |
| McMaster-Carr | https://mcmaster.com | Raw materials (UHMWPE sheet, metal tube, steel balls) |
| JLCPCB | https://jlcpcb.com | PCB fabrication + assembly |
| PCBWay | https://pcbway.com | PCB fabrication, good for flex PCB |
