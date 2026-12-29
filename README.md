# PowerFinger

Open tools that help people use the pointer they can manage. Some people can
move a mouse but slip off the target when they click, or cannot hold a button
while they drag. Others can move an arm but cannot grip anything.

**Nothing here is ready to use.** These are plans to test with stock parts,
cardboard and borrowed equipment. No box or cuff has been built, and no disabled
person has tried one.

| First products | What it does | Parts estimate, USD | Where it stands |
| --- | --- | ---: | --- |
| [Access box](hardware/box/README.md) | Plugs in between a USB mouse or trackball and the computer. Steadies clicks, holds a drag, scrolls and takes switches placed anywhere on the body | 18.20 | Bench safety test comes first |
| [Forearm cuff](hardware/cuff/README.md) | An open holder that slides on the table, carries the forearm, and holds a small mouse the person already has | 5.91 | Cardboard trial comes first |

Parts estimates are not prices. Assembly, delivery and support come on top.
Similar products exist. An adapter that already steadies clicks is
[offered to everyone who slips](docs/FIRST-ROUND.md#setups) in the trials.

The project began with a fingertip ring. A [design red team](docs/DESIGN-RED-TEAM.md)
found no group it served better than simpler options, so the ring, pen, puck and
two-ring pair are on hold. Their designs stay published.

## Start here

- **You can solder.** Do the [release test](hardware/box/README.md#release-test). It
  checks that every button lets go. It uses a small board, some mice and two switches.
  No person takes part.
- **You support someone who struggles with a pointer.** Try the
  [free settings](docs/FIRST-ROUND.md#setups) with them now. That needs nothing from
  us. Do not try the cuff or record results with anyone yet. The
  [first round](docs/FIRST-ROUND.md) has not opened. It needs the
  [guiding group](docs/GUIDING-GROUP.md), their consent and an independent review
  first.
- **You want to practise with the offline tasks.** Download this project (**Code**,
  then **Download ZIP**), unzip it, and open `companion/web/comparison/index.html` in
  a desktop browser. The link on the website shows only the code.
- **See the order of work** in the [checklist](docs/ACTIVE-LANE-CHECKLIST.md) and the
  [pass and stop rules](docs/GO-NO-GO-RUBRIC.md).

Everything works offline. There is no account, cloud or tracking.

## Held designs

**Hold fabrication, purchases, power and wear** for all of these. They report
relative movement and have not been observed on working hardware.

| What moves | Where it senses | Prototype fitted materials, USD | Old limit |
| --- | --- | ---: | ---: |
| [PowerFinger](hardware/compact/ring/ring.kicad_pro) · open band, 30° reference | 9 mm board beneath the fingertip. Radio and removable pack above the finger | 14.32 | 15 |
| [PowerPen](hardware/compact/pen/pen.kicad_pro) · 50° reference | The same small optical circuit in the pen point. Choose grip and nose angle independently | 15.71 | 25 |
| [PowerPuck](hardware/compact/puck/puck.kicad_pro) · flat | One board inside the sliding 28 mm disc | 13.86 | 25 |

These are single-unit **estimates**, including allowances. Minimum purchases
make a difference. For example, the ring's modeled material outlay is
$23.35 before labor, tools, delivery and tax. See [price evidence and limits](hardware/compact/SOURCING.md).
There is no onboard charger. A future qualified pack must be removed for
supervised charging in matched equipment. No cell has been qualified.

- [Inspect the compact designs](hardware/compact/README.md). The boards share a
  circuit, sensor and offline firmware. Each product carries its own hardware.
  Read the [power and signal definitions](hardware/compact/ELECTRICAL.md),
  [mechanical drawings and service sequence](hardware/compact/MECHANICAL.md)
  and [checks before any build](hardware/compact/BRINGUP.md).
- [Generate the offline design review](hardware/compact/README.md#offline-review)
  for rotatable models, paper outlines, cost comparisons, circuit tracing and blank test records.
- [Review the firmware](firmware/compact/README.md). Each C2 device has a direct
  BLE path. The default image keeps the optical rail and HID output disabled.
  Capture and calibrated pointer images are guarded bench experiments.
  There is no account, cloud, external base or hub requirement.

## Verify locally

```sh
scripts/verify-firmware-local.sh --fast
python3 scripts/compact_cost.py
python3 scripts/compact_limits.py
```

With [KiCad and the pinned ESP-IDF setup](docs/FIRMWARE-VERIFY-LOCAL.md),
`scripts/verify-firmware-local.sh --all` checks the ten KiCad projects,
host software, comparison tasks and ESP profiles. It also tests the portable
C2 motion code. Build the C2 radio images separately using
`python3 scripts/verify_compact.py --all` and the
[pinned Zephyr setup](firmware/compact/README.md#local-builds).
`python3 scripts/verify_box.py` tests the [access box firmware](firmware/box/README.md#test)
against a copy of HID Remapper. The verifiers do not flash hardware.

The ESP32-C3 [R30](hardware/ring/R30-OLED-NONE-NONE/MANIFEST.md), ESP P1
instruments and [USB hub](hardware/shared/USB-HUB/MANIFEST.md) remain separate
research hardware. Do not interchange their images, wiring, packs or serial
contracts with C2. The [Web Serial companion](companion/README.md) configures
that hub.

## Licenses

- Hardware designs, including schematics, boards, mechanical sources, BOMs
  and hardware assembly instructions, use [CERN-OHL-S 2.0](LICENSE-HARDWARE).
- Firmware and software use [MIT](LICENSE-SOFTWARE).
- General documentation uses [CC BY-SA 4.0](LICENSE-DOCS). See individual
  file headers for specific terms.

The maintainers use PowerFinger descriptively and assert no trademark.
See the [naming guide](docs/NAMING-AND-COMPATIBILITY.md) and
[publication strategy](docs/IP-STRATEGY.md).
