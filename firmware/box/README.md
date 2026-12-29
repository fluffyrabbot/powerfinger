<!-- SPDX-License-Identifier: MIT -->
# Access box firmware

The [access box](../../hardware/box/README.md) runs
[HID Remapper](https://github.com/jfedor2/hid-remapper), MIT licensed, at release
`r2026-11-26` (commit `ccc5e06`), with the [patches](patches/) in this folder.
They make every button let go after a fault.

**None of this has run on a board.** The [tests](#test) run the real firmware
against a simulated one. The [release test](../../hardware/box/README.md#release-test)
on a real board comes next. Nobody uses a box before it passes.

## What is written

| Patch | Change | What stock firmware does in the test |
| --- | --- | --- |
| 0001 | Unplugging a mouse, keyboard, gamepad or pedal lets go of its buttons and stops a mouse's movement | The button stays down. The pointer or the page can keep moving by itself |
| 0002 | The same when a device stops answering without being unplugged, as with a broken wire | The button stays down |
| 0003 | A report the computer refuses is kept and sent again | The release is lost, and so is some movement |
| 0004 | A held drag is let go of when the computer sleeps, wakes or restarts, and before a save | The next movement presses the button again. Moving the mouse also wakes the computer |
| 0005 | If the settings tool goes away during a save, the box restarts after five seconds | Every switch and mouse stops working, with the button still down |
| 0006 | Two copies of the settings, so one is good at every moment | A power cut during a save can leave every switch dead |
| 0007 | Optional watchdog. The box restarts if the firmware stops | The button stays down until the box is unplugged |
| 0008 | A device type that is only a mouse, also on the settings page | Both types with a mouse also announce a keyboard, twice |
| 0009 | The access box build. See below | |

0001 to 0008 are for everyone, so [offer them upstream](UPSTREAM-MESSAGE.md) first. Keep
here only what upstream declines. 0009 follows the
[box's own rules](../../hardware/box/README.md#letting-go), which are stricter than most
people want:

- A held drag starts only if no other switch, and no other button that clicks, was down
  at the same time. A switch that changes layers does not count. Any click drops the drag
  and does nothing else.
- Unplugging a pointer or a gamepad lets go of everything.
- After any fault, a switch or button counts only once it has been seen up. The
  same goes for a button that is already down in a mouse's first report.
- A press or release of a switch counts after about 5 ms, so brief interference on a
  long lead does nothing.
- MIDI devices are ignored, because the box can't tell when one has stopped answering.
- The watchdog is on, at 250 ms.
- The box is always a mouse and nothing else. It ignores the device type in the
  settings, so nobody can turn it into a keyboard by accident. The settings page still
  shows the type that was saved.

**The public settings page does not know the new type yet.** It cannot choose it, and it
shows an error for a device that has it saved. The box does not need it, so leave the
type alone there. To choose it on another device, use the page in the changed source.

## What is not written

In this order:

1. The lever, which must let go of everything at 0.
2. The socket jobs built in, so a box with no settings still clicks.
3. Steady click, held-drag lamp and tones, pause and scroll, as one module.

## Known limits

- **No keys.** A keyboard plugged into the box does nothing, and nor does a switch
  mapped to a key. That includes the keyboard of a wireless set that shares one
  receiver with the mouse. Plug keyboards straight into the computer.
- **Pen tablets and touch panels.** One that reports a position, and not a movement, sends
  the pointer into a corner of the screen, dragging if its tip is down. Stock firmware does
  the same with these settings. Plug it straight into the computer.
- **BIOS and start-up menus.** A mouse plugged into the box does nothing in most of them.
  Plug it straight into the computer there. Stock firmware is no better.
- **Waking the computer.** A press asks a sleeping computer to wake, but the computer
  decides. Linux lets keyboards do that and not mice, until somebody turns it on for the
  box. Stock firmware gets through because it says it is a keyboard. Other systems have
  not been tried.
- **On-screen keyboards.** Nobody has checked yet that a tablet keeps its on-screen
  keyboard with the box plugged in. The [release test](../../hardware/box/README.md#on-screen-keyboard)
  says how.
- **A short click on waking.** A computer stops asking for reports just before it
  sleeps. If a report with the button down is waiting then, the computer reads it
  when it wakes, followed at once by the release. Nothing stays down. Stock firmware
  does the same. A fix means writing to the USB hardware directly, so it waits for a
  board to try it on.
- **Joysticks.** One that is unplugged while pushed keeps its last position, so the
  pointer keeps moving. Do not offer the box with a joystick until that is settled.
- **Drags made with expressions or registers.** HID Remapper can hold a button that way
  too. A fault lets go of it, but another click doesn't, and it can start by accident.
  Make drags for the box with the Sticky setting only. An expression that clicks late,
  or more than once per press, can also still click after a press that dropped a drag.
- **A tilting wheel as a click.** On a mouse that repeats its tilt, the press that drops
  a drag also clicks.
- **A stop just after plugging something in.** The watchdog waits one second there, not
  a quarter, because a large device takes time to work out.
- **Mappings limited to one hub port.** With a mouse that has two interfaces, a
  button held through a fault can count again before it has gone up.

## Test

Clone HID Remapper once, outside this repository. The commands are at the top of
[verify_box.py](../../scripts/verify_box.py). After that the tests run offline.

```sh
python3 scripts/verify_box.py
```

It copies the source, applies the patches and runs the [checks](test/release_test.cc)
on three builds: stock, the general patches, and the access box. Each check runs the
firmware's own `main()` in a simulated board with a computer, mice, switches, flash
memory and a watchdog. A restart or a power cut ends the program and starts it again.
Only the simulated flash survives.

- The changed builds must pass every check. Stock must fail all but the ones listed
  in the script, or a check no longer shows its fault.
- One check cuts the power at every step of a save, and again at every step of the
  next one.
- One makes 24,000 random presses and faults for each build and compares what the
  computer sees with a plain model of the rules.
- Add `--sanitize` to look for memory errors as well.

The simulator knows nothing about electrical noise, real USB timing or how a real
computer sleeps. It cannot replace the release test. The changes for boards with two
chips, for Bluetooth and for Xbox controllers were compiled for a board, but the
simulator does not cover them. The separate nRF firmware was not built.

## Build for a board

This needs `cmake`, `make` and the `arm-none-eabi` compiler. The first build may
download `picotool`, a tool of the Pico SDK.

```sh
python3 scripts/verify_box.py --pico build/box
```

| File | Use |
| --- | --- |
| `access-box.uf2` | The changed firmware for the release test |
| `bench-only.uf2` | The same, plus the two faults for cases 11 and 13. **Never give it to a person** |
| `general.uf2` | The upstream patches alone, to show that they stand by themselves |

It does not load anything. The [assembly steps](../../hardware/box/README.md#assemble-the-bench-unit)
say how.

## Bench settings

[release-test.json](release-test.json) is for the release test only. GP8 is the left
button. GP9 starts and drops a held drag. The pointer passes through unchanged. After
a switch moves, it is ignored for 25 ms, so a worn contact does not press twice.
**Do not give it to a person.** It has no lamp or tone.
