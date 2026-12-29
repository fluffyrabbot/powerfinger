<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# PowerFinger P1 · Interchangeable comparison fixture

> **Held.** The [access box and forearm cuff](../../../docs/ACTIVE-LANE-CHECKLIST.md) lead.
> Everything below applies only if P1 is reopened.

**Engineering review only. Hold fabrication, assembly orders, battery connection and wear.**
P1 is a test fixture only. The compact C2 ring, pen and puck carry their own electronics. P1 shares the expensive electronics across comparison conditions. Swap a support, a passive switch or one sensor head without replacing the radio. The default comparison keeps the radio, power and cable anchor on the table. A person can choose the switch location independently of how they move the pointer.

Start with [the offline comparison](../../../companion/web/comparison/index.html) and a working pointer. The [trial protocol](../../../docs/BENCH-INPUT-COMPARISON.md) separates practice, donor evidence, assistive preferences and product qualification. No cloud, new PCB, hub, battery or sensor purchase is needed for practice.

## What to reuse

| Purpose | Controller and tracking | Switch | Mechanical arrangement |
|---|---|---|---|
| Finger, A | `core` + `light`, `ring-p1` | `contact` to primary | 30° open support, removable liner and easy-release tabs |
| Finger, B | Exactly A | Same input moved to a passive remote | Leave the local actuator in place and disconnect it |
| Puck, C | Same motion base, gain and image as B for comparisons | Same remote and site as B | Concave support, no band. Use `puck` for separate product tests |
| Pen posture, D | Same motion base, gain and image as B | Same remote and site as B | Adjustable 30–70° grip, 16–32 mm diameter. Park the optional wider radio tray |
| Low support, E | `light` only on its native lower carrier | Same remote | 30° rest behind the lens. Test height and steering separately |
| Low local and remote, F and G | Same short sole and electronics as E with the [low floating support](fixture/README.md#low-floating-support) | Move the A contact to the rear shoe. Connect it in F and use the B remote in G | Finger centre 9.09 mm above the surface before lining at default dimensions. Keep the 39 mm offset fixed |
| Pen sensing | `core` + `axis` X, then parallel X and Y, `pen` for two axes | Barrel switch primary, `contact` or remote auxiliary | Independent rotating magnets. Verify both shafts before trying the [closed ball carriage](fixture/README.md#coupled-ball-carriage) |

One controller and one optical board serve A through G. Keep one contact on the moving shoe. Use an existing compatible passive remote or a second stationary contact under the three-position [paddle](fixture/README.md#remote-switch-paddle). Plug in only one primary at a time. Alternatively use one intact donor tracking system for A through D. Add **one copy of the same magnetic board artwork per shaft** for the separate pen experiment. The pen posture test does not demonstrate rolling performance. These are comparison assemblies, including an oversized finger fixture. A finished wearable ring, pocket pen and self-contained puck still need packaging and physical qualification.

| Native KiCad project | Outline, mm | Function |
|---|---|---|
| [core](core/core.kicad_pro) | 28 × 20 + 5.4 antenna overhang | ESP32-C3-MINI-1-N4X, input polarity protection, 3.3 V regulator, switched head, voltage sense, two protected switch inputs, UART service |
| [light](light/light.kicad_pro) | 46 × 20 | PAW3204DB-TJ3L, separate VDDA bypass, matched IR assembly. **Provisional** lens and lead geometry |
| [axis](axis/axis.kicad_pro) | 10 × 12 | TMAG5273A2 for X, B2 for Y. XY field on each individual shaft |
| [contact](contact/contact.kicad_pro) | 10 × 13 | Replaceable vented snap dome. A passive normally open remote can replace this entire module |

All four use two copper layers and nominal 1.0 mm FR-4. Keep the shared symbol and footprint libraries adjacent to the projects. [Parts and numbered nets](parts.csv) and [complete-device populations](systems.csv) are the cost and wiring inputs. Files here, including drawings and mechanical instructions, are CERN-OHL-S-2.0. Software is MIT.

## Work in this order

1. Check access with an existing mouse and the [comparison fixture](fixture/README.md). Qualify each support off the hand. Let a participant skip any condition. Preserve misses, assistance and early stops.
2. Read the [electrical drawing notes and cable map](ELECTRICAL.md). Resolve the matching optics, mechanical stack, sourcing and finish with the [review and bring-up checklist](BRINGUP.md) before ordering anything. New input hardware has **no charger or USB power**. Only a current-limited simulator belongs on the bench. A future qualified pack would be removed for supervised external charging.
3. Review [one controller and one switch](BENCH-DFM.md) first. Measure the optical head and one roller independently. Proceed to a second roller only after the first yields reproducible signed turns. Defer duplicating the radio or buying a hub until one input earns it.

P1 superseded the R30 power architecture for these fixture experiments. The earlier R30 and the USB hub are separate checked projects. Their support for diagnostics and the historical gate records remain useful. Never interchange R30 wiring or firmware with P1. Mechanical interchangeability does not establish electrical compatibility.

## Reproduce locally

Run from the repository root. The default Python checks use the standard library. The full check uses the [pinned local SDK](../../../docs/FIRMWARE-VERIFY-LOCAL.md), KiCad CLI and host tools. OpenSCAD with binary STL and PNG export is needed for the review, with a graphics context for PNGs. Use a fresh output directory to preserve prior observations.

```sh
scripts/verify-firmware-local.sh --all
python3 scripts/p1_limits.py
python3 scripts/p1_fixture.py --images
python3 scripts/p1_review.py --output build-kicad/P1/review
```

Open `build-kicad/P1/review/index.html`. The script repeats strict CAD checks, produces plots, Excellon drills, schematics, drawings, placements, a continuity worksheet, A4 fit checks, assembly views and solids, and makes an offline review ZIP with `SHA256SUMS`. The ZIP includes the four editable projects, mechanical sources, blank quote sheets and comparison tool. The separate `CORE-CONTACT-DFM-HOLD.zip` includes only the [first two board designs](BENCH-DFM.md) and a price-free parts list for technical review. Use the repository for firmware, the full verifier and project-wide references. Nothing uploads, flashes or purchases. Copy worksheets outside generated directories before filling them in.

Add `--readable` to either review command with Pandoc 3 installed to include printable HTML guides with linked sections. Extract the entire ZIP before opening the index. Equipment references and other project documents marked ↗ open online. Packet generation checks local links and section anchors without making network requests.

For an independent check of the plotted files, use Python 3.12 with local Gerbonara 1.6.3 and Shapely 2.2.0. A separate environment keeps these optional libraries out of the firmware verifier. Prepare it once from a trusted package source or local wheels.

```sh
python3.12 -m venv build-kicad/P1/cam-env
build-kicad/P1/cam-env/bin/python -m pip install gerbonara==1.6.3 shapely==2.2.0
build-kicad/P1/cam-env/bin/python -m unittest scripts.test_p1_cam
build-kicad/P1/cam-env/bin/python scripts/p1_review.py --cam --output build-kicad/P1/review-cam
```

To estimate resistive loss from the actual plots, add NumPy and SciPy. The [electrical notes](ELECTRICAL.md#controller-copper) explain the contact and thickness assumptions. The DC option includes the copper checks. NumPy 2.5.5 and SciPy 1.18.1 were used for this review.

```sh
build-kicad/P1/cam-env/bin/python -m pip install numpy==2.5.5 scipy==1.18.1
build-kicad/P1/cam-env/bin/python -m unittest scripts.test_p1_cam
build-kicad/P1/cam-env/bin/python scripts/p1_review.py --dc --readable --output build-kicad/P1/review-dc
```

Open **Trace a net** in that review. The checker compares the four KiCad X2 plots with schematic pins, IPC-2581 coordinates and metric drill files. It subtracts bores and joins copper through plated annuli, ignoring Gerber net names. It checks isolation, edge clearance, mask openings, webs, silk, tenting over bores, paste and the switch contact gap after zone fill. The viewer simplifies the polygons for display. Numerical checks use 64 segments per quadrant for circles and allow 0.001 mm in spacing comparisons. These tests apply to this two-layer drawing subset. They cannot verify plating, mask registration, component drawings, process limits or actual function.

The default verifier checks R30, P1 optical and hub builds plus all six boards. `--all` also builds simulated generic ring, standalone puck, two-axis pen and the three UART measurement images. The [bring-up sequence](BRINGUP.md) names each profile. Legacy R30 or hub fabrication scripts do not export P1.

## Can we afford it?

**P1 is held under its original [limits](../../contracts/prototype-bom.json): $15 USD or less** in fitted parts for the base ring and up to $25 for other variants. New work follows the [cost rule](../../../AGENTS.md) instead. Keep the controller, protected pack, removable leads, replaceable switch and support in each complete device estimate. Apply the limit to the unrounded total. Report stock minimums and non-material costs separately.

The allowances column sums the original component budgets. The estimates replace those amounts with published prices where available, including both ends of the leads and example wire. Both switch options fit the ring budget on paper. Start with the fixed socket on a stationary support. Actual quotes and fit checks remain open.

| Complete unit | Parts allowances | Project ceiling | Estimate at one, fixed socket | Each at ten, fixed socket |
|---|---:|---:|---:|---:|
| Ring | $9.52 | up to $15 | **$11.34** | **$10.83** |
| Puck | $9.92 | up to $25 | $11.74 | $11.23 |
| Pen | $15.84 | up to $25 | $18.23 | $17.34 |
| Comparison fixture A–G | $18.17 | up to $25 | $19.06 | $18.55 |

The $0.40 head PCB allowance needs a fresh quote for the 46 × 20 optical board with three internal routes. The three device targets include an eventual protected pack, all populated boards, leads, mechanics and contacts. The comparison fixture uses an external simulator priced under reusable tools, without a pack, donor or magnetic experiment. Per-board fitted component targets before PCB and shared items are $3.28 core, $1.79 light, $1.48 per axis and $0.15 contact. Do not hide a shared controller or power supply by advertising only an incremental head price. Do not reduce the protection or remove an accessible switch to hit a target.

### Room for the optical kit and protected pack

Start from the quantity and switch option you intend to build. Replace the **combined** $3.20 optical kit and pack allowance with a real price. Each extra dollar spent on other fitted parts reduces the combined allowance by a dollar. The kit includes sensor, matching lens, emitter, clip and stops. Count every pack lead and termination once.

| Ring | Fitted estimate | Remaining to $15 | Maximum kit and pack together |
|---|---:|---:|---:|
| Fixed socket, one | $11.3408 | $3.6592 | $6.8592 |
| Fixed socket, each at ten | $10.8258 | $4.1742 | $7.3742 |
| Inline socket, one | $12.8908 | $2.1092 | $5.3092 |
| Inline socket, each at ten | $12.1058 | $2.8942 | $6.0942 |

For a single fixed-socket ring, a $4.00 **complete** kit would leave at most $2.8592 for the protected pack. That example is arithmetic only. A kit quote cannot resolve board tolerances, emitter limits or availability of a suitable pack. Keep unqualified hardware off the body. No cell connects to the current bench build.

### Spend less on one without changing a part

Open **Try a kit or pack price** in the local review, or open `prices.html`. Choose the quantity and socket, then enter the **complete** kit and protected pack prices for that quantity. Apply each minimum and order multiple to the batch only. Pen uses a pack with two magnetic heads. The external comparison fixture uses a kit without a pack. Blank prices retain the original allowances. The calculator keeps the two quantities separate and works offline. It does not save entries. Use the [quote sheets](#check-a-real-quote) to keep supplier evidence.

The normal price screen favors inexpensive installed parts. For a **single ring**, paying more for a few installed parts can reduce cash outlay. Compare DigiKey singles with the listed LCSC quantities. Keep the exact manufacturer, suffix and packaging for assembly. Only distributor and quantity may change in this calculation. Check reel and cut tape handling before switching.

| Same part numbers at one | Fitted per ring | Cash with known minimums | Maximum kit and pack together |
|---|---:|---:|---:|
| Standard fixed socket estimate | $11.3408 | $23.4885 | $6.8592 |
| Four housings and three active parts in singles | $12.1617 | $21.1930 | $6.0383 |

The four housing listings on 2026-12-20 were [SYP-02T-1](https://www.digikey.com/en/products/detail/jst-sales-america-inc/SYP-02T-1/2206861) at $0.14, [SYR-02T](https://www.digikey.com/en/products/detail/jst-sales-america-inc/SYR-02T/2409499) at $0.20, [SMP-04V-BC](https://www.digikey.com/en/products/detail/jst-sales-america-inc/SMP-04V-BC/7230521) at $0.16 and [SMR-04V-B](https://www.digikey.com/en/products/detail/jst-sales-america-inc/SMR-04V-B/2137107) at $0.18. These save $1.4570 on a single set compared with five of each. U2, U3 and D1 save another $0.8385. Keep Q1 at its five-piece break. Each required housing and crimp contact remains in the count. See [both price breaks](connectors.csv) and [active parts](catalog.csv). These are advertised prices. Check actual stock, fees and minimums.

The calculator tries the combinations of singles that reduce batch outlay without changing part numbers. For one build these seven choices give 128 combinations. With a hypothetical $5 kit and $1.50 pack only five of those seven parts move to singles in the best affordable combination. The fitted total is $14.9872, with $24.9205 needed for materials. At ten the original prices win without switching any lines. Delivery, spares, tools or a house minimum can change the choice. No lower-cost supplier mix earns automatic approval.

To test the page with a local Playwright installation and browsers, run `node scripts/test-p1-prices.cjs build-kicad/P1/review`. It checks the unrounded boundary, minimums, the form-specific fields, keyboard focus, narrow screens and local operation.

### The removable cable cost

Use the [mating list](connectors.csv) for both ends of every joint. The seven shared lines cover the source and sensor leads. Pick **one** pair of switch rows. The [fixed socket](fixture/README.md#stationary-switch-socket) uses a [Tayda A-865](https://www.taydaelectronics.com/hardware-tools/3-5mm-plugs-jacks/3-5mm-mono-enclosed-socket.html) at $0.22 and [A-2238 plug](https://www.taydaelectronics.com/3-5mm-mono-plug.html) at $0.12. The inline option uses a [My Cable Mart jack](https://www.mycablemart.com/store/cart.php?m=product_detail&p=7577) and [plug](https://www.mycablemart.com/store/cart.php?m=product_detail&p=7575). The pen needs two of each. The comparison needs one socket and two plugs.

Both estimates replace the **whole** $0.55 device harness allowance or $1.80 fixture allowance. Count [example wire cuts](leads.csv) at [$0.06 per 300 mm](https://www.taydaelectronics.com/awg-26-black-hook-up-wire-1ft-30cm-stranded.html). Measure actual cuts, allow for waste, and price the correct flex, terminations, splices, insulation, labels, strain relief and keepers before relying on any total. Replace the housing target with the cost of the actual case, socket housing and fasteners. See [wiring and fit](ELECTRICAL.md#removable-leads).

| Setup | Conductor length, m | Fixed connectors at one | Inline connectors at one | Complete inline estimate at one | Fixed setup cash for one | Fixed setup cash for ten total |
|---|---:|---:|---:|---:|---:|---:|
| Ring | 2.30 | $1.23 | $2.78 | $12.89 | $23.49 | $112.58 |
| Puck | 2.30 | $1.23 | $2.78 | $13.29 | $23.89 | $116.58 |
| Pen | 4.32 | $2.00 | $4.76 | $20.99 | $29.93 | $175.76 |
| Fixture | 3.30 | $1.35 | $3.65 | $21.36 | $31.19 | $189.76 |

Cash includes the displayed minimums on surveyed electronics, at least the advertised quantity in each connector price break, and whole wire lengths rounded once per batch. Order increments, extra cuts by colour, panel minimums, freight, fees, assembly and tooling can increase outlay. Paying for a hundred crimp contacts to use four is particularly costly at one unit. Check preterminated leads or pooled hardware before buying a crimp tool. The material price of a connector cannot establish joint reliability or compatibility at this low switch current.

### What the electronic listings cover

The [18 candidate lines](catalog.csv) record advertised USD prices seen on 2026-12-20 UTC. They combine DigiKey for the module and Hall devices with LCSC for the rest of the listed electronics. Stock, price breaks, minimums, rounded invoice totals and region can change. The sampled prices include five-piece minimums for [Q1](https://www.lcsc.com/product-detail/MOSFET_Alpha-Omega-Semicon-AO3401A_C15127.html), [U2](https://www.lcsc.com/product-image/C841192.html), [U3](https://www.lcsc.com/product-detail/power-distribution-switches_ti-tps22919dckr_C2149796.html) and [D1](https://www.lcsc.com/de/product-detail/C18441.html). Use the manufacturer and suffix. For a part with two displayed rates we used the higher price. A catalogue entry does not certify a substitute or an effective capacitance at operating bias.

| Population | Listed parts fitted at one | Cash for those parts at one | Assumed remaining items per unit | Mixed estimate fitted at one | Mixed estimate per unit at ten |
|---|---:|---:|---:|---:|---:|
| Ring | $4.05 | $9.59 | $6.15 | **$10.20** | **$9.76** |
| Puck | $4.05 | $9.59 | $6.55 | $10.60 | $10.16 |
| Pen | $6.32 | $11.82 | $9.60 | $15.92 | $15.11 |
| Fixture | $4.05 | $9.59 | $14.80 | $18.85 | $18.41 |

This table isolates the electronics and retains the original harness allowance. For one ring, 15 of 25 lines have electronic listings. Applying their minimums and all the other targets gives **$15.74** before fees. At ten, the same estimate is **$99.39 for the batch**, assuming no other minimums. This simpler model leaves $5.2424 per ring at ten. Use the cable-inclusive table above for sourcing. The quote must also cover the PCBs, switch and retainer, housing, harness, feet and band. No route has complete quote evidence.

Run `python3 scripts/p1_quote.py ring --catalog --units 10` or use one unit. The review includes `cost-screen.csv`, `cost-detail.csv` and `connector-detail.csv` for each population. Use lines marked `both` and just one socket style. Fitted means installed material per device. Batch includes minimum buys on listed lines only. Both mixed figures exclude shipping, tax, tools, assembly and yield losses. Blank price sheets stay blank until actual quotes arrive.

### One supplier or two?

The [catalogue](catalog.csv) has two leads for each listed part. Seven are the **same manufacturer's part** at a second supplier. They remain dependent on one manufacturer. For the radio and both Hall sensors the second listing is for identification only. The other eleven are **candidate replacements** from different passive component manufacturers. No substitution has approval. Use the links in the row to check the package drawing, maximum height, ratings, termination and assembly constraints before requesting a sample.

- The three ceramic alternatives are [10 µF 10 V X5R](https://www.digikey.com/en/products/detail/kemet/C0805C106K8PACTU/1090830), [100 nF 16 V X7R](https://www.digikey.com/en/products/detail/yageo/CC0603KRX7R7BB104/302998) and [1 µF 16 V X7R](https://www.digikey.com/en/products/detail/kemet/C0603C105K4RACTU/2199788), each ±10%. The 1 µF option differs from the 25 V Samsung. Check capacitance at DC bias, temperature and age, regulator response, head discharge, EN ramp and voltage monitor settling.
- Use both [220 kΩ thin films](https://www.digikey.com/en/products/detail/yageo/RT0603BRD07220KL/1072361) from one qualified series, ±0.1% each. Check temperature coefficient, divider ratio and cutoff error. The other seven candidates are 1%, 0.1 W, 0603. Verify pull-ups, edge timing, switch levels and emitter current after a change.

The same screen can estimate what it costs to avoid split sourcing. Use DigiKey for **all the listed electronics**, keeping the unresolved costs fixed. Compare that with the lower total cash per line using either the first listing with its minimums or DigiKey singles and cut tape. All prices are USD. At ten complete units the model uses the ten-piece rate per part even where combined demand might earn a larger discount. The two cases share exactly the same gaps in evidence.

| Form | DigiKey plus targets, one | DigiKey plus targets, each at ten | Lower materials outlay across suppliers, one | Lower materials outlay for **ten total** |
|---|---:|---:|---:|---:|
| Ring | $14.06 | $11.32 | $13.53 | $99.29 |
| Puck | $14.46 | $11.72 | $13.93 | $103.29 |
| Pen | $19.85 | $16.65 | $19.40 | $152.91 |
| Fixture | $22.71 | $19.97 | $22.18 | $185.79 |

For a single ring the second shipment would have to cost less than about **$0.53** extra to beat the one-distributor estimate. At ten the cheaper line choices save just $0.10 on the initial two-supplier batch. Check the actual delivery and minimums before splitting orders. The lower-cash column buys more expensive installed parts in several cases. Never use it as a fitted BOM. The review's `cost-detail.csv` lists the MPN chosen per line and the material cost in each case.

### How much does the source matter?

A US retail spot check on the same date isolates just the five active controller parts. All other costs in this comparison use their design targets.

| Part | At one | At ten, each | Target |
|---|---:|---:|---:|
| [C3 MINI N4X](https://www.digikey.com/en/products/detail/espressif-systems/ESP32-C3-MINI-1-N4X/27525554) · [second listing](https://www.mouser.com/en/ProductDetail/Espressif-Systems/ESP32-C3-MINI-1-N4X) | 3.26 | 2.819 | 2.20 |
| [AO3401A](https://www.digikey.com/en/products/detail/alpha-omega-semiconductor-inc/AO3401A/1855943) | 0.52 | 0.322 | 0.10 |
| [RT9080-33GJ5](https://www.digikey.com/en/products/detail/richtek-usa-inc/RT9080-33GJ5/6161634) | 0.28 | 0.193 | 0.20 |
| [TPS22919DCKR](https://www.digikey.com/en/products/detail/texas-instruments/TPS22919DCKR/10434801) | 0.22 | 0.149 | 0.29 |
| [PESD5V2S2UT,215](https://www.digikey.com/en/products/detail/nexperia-usa-inc/PESD5V2S2UT-215/1157475) | 0.42 | 0.255 | 0.12 |
| **Five parts** | **4.70** | **3.738** | **2.91** |

Holding every other target fixed gives **$11.31 at one or $10.35 at ten** for the ring. Under these assumptions the five parts together may cost **up to $8.39**. The optical kit and pack could also break the budget. One [sensor listing](https://www.win-source.net/products/detail/pixart-imaging-inc/paw3204db-tj3l.html) showed $4.3879 each at a 15-piece minimum without verified matching optics. An [example 100 mAh cell](https://www.adafruit.com/product/1570) was $5.95. Neither is qualified here. The five singles, that sensor and that example cell alone would be $15.04 fitted. For pen sourcing, keep [A2](https://www.digikey.com/en/products/detail/texas-instruments/TMAG5273A2QDBVR/15666965) and [B2](https://www.digikey.com/en/products/detail/texas-instruments/TMAG5273B2QDBVR/24753650) distinct. A complete wireless ring at or below $15 still needs verification.

[Espressif lists a $1.80 sample reference](https://www.espressif.com/en/products/modules/esp32/ordering-information) for the exact N4X. In the **fixed socket and wire** estimate, replacing the $3.26 radio at one or $2.819 at ten with this reference gives **$9.8808 or $9.8068** respectively. The same reference with the inline parts and wire gives $11.4308 or $11.0868. At one, this hypothetical fixed-socket route would leave $5.1192 for overruns and allow $8.3192 in total for the kit and pack if everything else held. The reference confirms neither stock nor access to the $1.70 matched kit or $1.50 protected pack. Never count it as an available build.

### Check a real quote

Use the [supplier questions and optical worksheets](SOURCING.md). Generate a sheet for the **actual** quantity. Enter part identifiers, quote references, ISO dates, independent alternative sources, USD unit prices at the applicable break, minimums, order multiples and stock. Use separate evidence for compound rows such as a lens kit, fasteners and leads. Treat supplier re-spins, labor, delivery, tax, test gear and the reusable external charger explicitly. Replace the example zero extras only with actual figures.

```sh
python3 scripts/p1_quote.py ring --units 1 --template ring-local.csv
python3 scripts/p1_quote.py fixture --units 1 --template fixture-local.csv
python3 scripts/p1_quote.py ring --units 1 --check ring-local.csv --extras-usd 0 --tools-usd 0
```

The checker rejects unpriced, altered or duplicate required rows, insufficient stock and a fitted BOM over the ceiling. It reports minimum-buy cash separately. A filled string cannot verify supplier independence, source authenticity, mechanical fit or price validity. Keep actual quotes and participant data private and outside the repository. Reuse a working donor for evidence while investigating independent supply, compatible kits, pooled panel quantities and alternative radios. Evaluate any substitute against the same power, repair and input tests.
