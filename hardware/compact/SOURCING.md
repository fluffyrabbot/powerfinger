<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# Can the compact devices meet the price targets?

**Plausible on paper, unquoted and on hold.** The $15 and $25
[limits](../contracts/prototype-bom.json) now apply only to held designs like this
one. New work follows the [cost rule](../../AGENTS.md). They cover materials fitted to
one complete working device. It includes its enclosure, wear components,
contacts, leads, retention, protection and removable power pack. The
electronics in the puck, pen and ring are independent. No value is assigned
to reusing a controller between products.

## Fitted and purchased costs

USD, public price observations dated 2026-12-20 and 2026-12-21 UTC.
The board column is calculated from a published area rate. Allowances
are unverified design budgets for all remaining line items. Figures are
for the local key. Quote any remote key, lead and retention changes separately.

| One device | Listed electronic parts | Board rate, fitted | Allowances | Fitted | Ceiling | Remaining |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ring | 5.9394 | 0.8967 | 7.48 | **14.3161** | 15 | 0.6839 |
| Pen | 5.9394 | 1.0934 | 8.68 | **15.7128** | 25 | 9.2872 |
| Puck | 5.9394 | 0.8167 | 7.10 | **13.8561** | 25 | 11.1439 |

| Device | Fitted each at ten | Modeled outlay for one | Modeled outlay for ten |
| --- | ---: | ---: | ---: |
| Ring | 14.2351 | 23.3465 | 146.1590 |
| Pen | 15.6318 | 25.1365 | 160.5190 |
| Puck | 13.7751 | 22.7265 | 141.3990 |

The outlay includes listed purchase multiples and three-board lots.
Unquoted materials are assumed obtainable at the stated price in exactly
the quantities needed. No stock, yield, minimum quantity or delivered
price is established. Track engineering, assembly, consumable process
loss, test fixtures, external charger, tools, freight, tax, support,
packaging, compliance and margins separately. No retail price follows.

- One set of listed electronics alone takes $13.1765 in minimum purchases.
  Buying identical J1, U3 and D1 parts as singles from secondary listings
  lowers the modeled ring outlay to $21.8010 but raises fitted cost to
  $14.9350. Additional shipping could erase the saving.
- A common purchase for **one of each** could use one three-piece lot of
  points and pool the identical electronic line items. Using the first
  price tier this models at **$53.7465** for the three devices. Each still
  has to meet its own ceiling. Avoid committing to three builds just to
  absorb extra pieces.
- At the other assumed prices, a ring leaves **$6.1339 combined** for
  imager and complete protected pack. At a $2.80 pack, the sensor must
  cost at most $3.3339. An extra $1 of mechanical expense alone puts the
  ring at $15.3161. The same imager and pack together could reach $14.7372
  in the pen and $16.5939 in the puck if all other assumptions hold.

## Evidence and alternatives

The [circuit population](parts.csv) controls quantity. [C2 listings](catalog.csv)
extend the [exact matching component listings](../shared/P1/catalog.csv)
for shared commodity items. This reuse is a price lookup. No P1 controller,
socket or cable is in a product. The high-power 47 Ω part is a separate line.
[Other materials](materials.csv) include the imager at a proposed $2.65
and a prewired protected pack at $2.80. Neither has an accepted quote.

As a price sensitivity check, a [single-piece marketplace listing](https://www.ebay.com/itm/317338727597)
showed $6.41 for a part described as PAT9125EL-TKIT on 2026-12-21 UTC.
Changing that one assumption adds $3.76. It puts the ring at **$18.0761**,
the pen at $19.4728 and the puck at $17.6161. Neither that seller nor the
lower broker indication qualifies the part. Seek a traceable written offer
before allocating engineering effort to a batch. Hold the ring if the offer
and remaining costs exceed its ceiling. The other two can be decided separately.

| Item | Current basis | Evidence needed before committing |
| --- | --- | --- |
| Radio | [MinewSemi 1Y32AI](https://store.minewsemi.com/product/bluetooth-modules-nrf52832-ms50sfa1/) at $4.60 | Written contact map and land drawing for this exact PCB-antenna configuration, SWD access and independent availability |
| Cost alternative | [1Y10AI](https://store.minewsemi.com/product/bluetooth-modules-nrf52810-ms50sfa1/) at $3.50 | $1.10 possible saving. [Pin and module drawing](https://store.minewsemi.com/wp-content/uploads/2024/03/MS50SFA-nRF52810_Datasheet_K_EN.pdf), clock, RF, stack and pairing stress all open. Same manufacturer. Excluded from the fitted estimate |
| Tracking | [PAT9125EL-TKIT technical reference](https://www.epsglobal.com/Media-Library/EPSGlobal/Products/files/pixart/PAT9125EL-TKITPAT9125EL-TKMT.pdf?ext=.pdf) | Obtain current lifecycle, permitted supply, approved land and emitter information, startup requirements and traceable supply for 1 and 10. A [broker indication](https://www.ic-components.com/products/PAT9125EL-TKIT.jsp) is insufficient evidence for price or stock. Exclude the SPI TKMT, bare die and unidentified pulls |
| Power pack | 18.5 × 12.6 × 4.4 mm maximum protected gauge, preterminated ACH pair | Supplier drawing, tolerances, PCM trip and release curves, cell limits, independent fault protection, lead exit, approved external charger and qualified alternative. A [401215 example](https://www.fpbattery.com/wp-content/uploads/2024/06/fpbattery-401215-3.7V-70mAh-Lithium-Polymer-Battery-Specification.pdf) is for scale only. Its 70 mA continuous rating, 2.5 V PCM cutoff and ampere-scale trip do not settle these risks |
| Mechanics | Reopenable parts, dry primary, elastomers, liners, loom and insulators | Obtain actual process tolerances, material, price and repair yields. Separate minimum runs, screen setup, cutting, assembly and test. Show an independent alternative for each critical supply |

A second web address alone does not qualify a second source. For any
proposed alternate match the drawings, polarity, material, tolerances,
temperature, ratings, availability, license and service access. Recheck
board, firmware and qualification evidence after any substitution. Never
drop the pack protection, independent switch or closure to recover a price.

### Board process screen

[OSH Park's two-layer 0.8 mm service](https://docs.oshpark.com/services/two-layer-hhdc/)
lists ENIG and 2 oz copper, $5 per square inch for three copies. Use the
rectangular envelope of each outline including the round point. Multiply
area in mm² by 5 / 25.4² and round up to cents per lot. Allocate a third to
each fitted board, rounded up to four decimal places. Actual panel pricing,
handling edges and mask behavior must be confirmed.

| Circuit | Envelope, mm | Modeled three-piece lot, USD |
| --- | --- | ---: |
| Ring | 14.4 × 18.4 | 2.06 |
| Pen | 14.2 × 24 | 2.65 |
| Puck | 18 × 17.5 | 2.45 |
| Point | 9 × 9 | 0.63 |

The smallest board exceeds the listed 6.35 mm minimum. The C2 drawing
uses 0.16 mm minimum routes and clearance, 0.30 mm drills, 0.15 mm
nominal annulus and 0.40 mm edge setback. Compare to the listed 0.1524,
0.254, 0.127 and 0.381 mm limits respectively. The measured minimum
mask web of 0.13 mm exceeds 0.1016 mm. This screen does not establish
registration, solderability of the LGA, contact durability or usable fit.
Confirm finished thickness including copper, ENIG, mask and any legend,
via tenting, actual routed tolerance, round-edge tab cleanup, board
identification and handling for two-sided placement. No fiducial or
production panel is assumed. Request a second shop's matched quotation.

## Pressure on the harness allowance

The [wire scenario](MECHANICAL.md#wire-paths-and-strain-relief) uses up to
0.7028 m per ring and 0.8056 m per pen at the sampled fits. Even before
termination or strain relief, the $0.30 ring and $0.45 pen allowances
would require roughly $0.43/m and $0.56/m or less at those lengths.
An insulated micro-wire reel can also impose a large minimum purchase.
The small fitted prices are unverified. Quote the complete loom with
flex relief. Track reels, prepared leads, defects and assembly separately.
At a hypothetical $1/m and $0.20 in other harness materials the largest
ring uses $0.9028 for that line. Its fitted estimate rises to $14.9189.
The remaining $0.0811 is not a tolerance for an unsuitable pack or sensor.

## Replace assumptions with evidence

```sh
python3 scripts/compact_cost.py --output build-kicad/c2-pricing
python3 scripts/compact_cost.py --check path/to/completed.csv --form ring --units 1 --extras-usd 0 --tools-usd 0
```

The first command creates a **new** directory. Inspect `breakdown.csv`,
`screen.csv` and `one-of-each.csv`. Work from a copy of a blank device sheet.
Keep every identity, location, count and target field intact. Record the actual
supplier part, quote identifier, quote date, distinct alternative evidence,
unit price for the required lot, minimum, multiple and stock. Enter actual
batch extras and reusable-equipment amounts. The zeros show syntax only.

Incomplete or repeated entries, mismatched quantities, inadequate stock
and fitted overages block the calculation. The script checks arithmetic
and records. It cannot authenticate offers or qualify substitutes. Preserve
original evidence privately. Do not spend or upload designs on the strength
of a passing screen.
