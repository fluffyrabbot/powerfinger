# PowerFinger integration status

The [active checklist](docs/ACTIVE-LANE-CHECKLIST.md) defines the order. The
access box and the forearm cuff lead. The ring, pen, puck, pair, hub, R30 and P1
are held. No physical gate is closed by a firmware build, a board check or a
document.

## Next, side by side

**Release test, no person.** Assemble the [bench unit](hardware/box/README.md#assemble-the-bench-unit)
from one Pico, a cut USB lead, two sockets and two switches. Load
[release-test.json](firmware/box/release-test.json). Record stock firmware in
every case it can run, then the [changed firmware](firmware/box/README.md#build-for-a-board).
Check the button is down before each fault. In a [simulated board](firmware/box/README.md#test)
stock leaves a button down after most faults and the changed firmware after none.
Neither has run on a real board.

**Offer the changes upstream.** The owner sends [this message](firmware/box/UPSTREAM-MESSAGE.md)
to HID Remapper, under their own name. It reports the worst fault first. Patches 0001 to
0008 follow as they want them. Keep here what upstream declines.

**First round, with people.** Not open yet. The owner starts with
[one conversation](docs/GUIDING-GROUP.md#first-step) with a therapist or loan service,
then invites the [guiding group](docs/GUIDING-GROUP.md). Agree the independent review
and consent.
Borrow an adapter that steadies clicks and a battery-free pen tablet. Make the
[cardboard cuff](hardware/cuff/README.md#cardboard-version). Then follow the
[first round](docs/FIRST-ROUND.md). Include people who can use no ordinary pointer.

## Do not

- Let anyone use the box before the release test passes on their type of computer
- Draw a board, case or lever before people have chosen a form
- Order or change C2, P1, R30 or hub boards, beyond corrections and safety notes
- Present a parts estimate as a price

## Held hardware

Keep each design's own wiring, firmware and records together.

- **R30.** Use the [current module pads](hardware/ring/R30-OLED-NONE-NONE/kicad/INTERFACE-CONTRACT.md)
  and [matching profile](docs/R30-OLED-FIRMWARE-CONFIG.md). Before applying power,
  confirm SW1.1 reaches U1.19 and U2.3 reaches U1.20. Older plots and firmware use
  different wiring. The battery divider reports half the input voltage at TP4. Leave
  cells and charging disconnected, because this board cannot disconnect the charger
  in software. Start with the [first-board checklist](hardware/ring/R30-OLED-NONE-NONE/FIRST-BOARD-CHECKLIST.md)
  and the [BLE and USB procedure](docs/ESP-IDF-6.1-QUALIFICATION.md).
- **P1.** [Board-specific gates](hardware/shared/P1/BRINGUP.md). No charger, USB
  power or cell belongs on its bench.
- **C2.** [Release checks](hardware/compact/BRINGUP.md). Its firmware leaves the
  sensor at about 100 counts per inch, which [must be fixed](docs/DESIGN-RED-TEAM.md#faults-all-three-share)
  before anyone judges it.
- **Hub.** Use the [local companion](companion/README.md) for diagnostics. After a
  timeout, reconnect and read the hub state before repeating a change.

Run `scripts/verify-firmware-local.sh --all` for the complete local build. The
[validation rubric](docs/GO-NO-GO-RUBRIC.md#held-ring-gates) holds the terms for
reopening the ring.
