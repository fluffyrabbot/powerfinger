<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# Access box

A small box between the mouse or trackball a person already uses and their
computer. It steadies clicks, holds a drag, scrolls, and takes switches placed
anywhere the person can press.

**Bench work only.** No box has been built. No person uses one until the
[release test](#release-test) passes on their type of computer. This is one of
the two [active products](../../docs/ACTIVE-LANE-CHECKLIST.md). The other is the
[forearm cuff](../cuff/README.md), which can plug into it.

## Two things that sound alike

- **Steady click** keeps the *cursor* still while the person clicks. It never
  keeps a button down.
- **Held drag** keeps the *button* down after the person lets go, until they press
  again. This is the dangerous one, because a fault could leave it down.

## Start with stock parts

Use [HID Remapper](https://github.com/jfedor2/hid-remapper) on one Raspberry Pi
Pico. Draw no board yet. The software is MIT licensed. This packet uses release
`r2026-11-26` and [our changes to it](../../firmware/box/README.md), which are
offered upstream first.

| Part | Quantity | Note |
| --- | ---: | --- |
| Raspberry Pi Pico with headers | 1 | |
| USB extension lead, cut in half | 1 | Use the socket half |
| 3.5 mm mono sockets | 2 | So a switch can be plugged in and pulled out. Never cut a person's own switch lead |
| Normally open switches with 3.5 mm plugs | 2 | Unpowered. Any spare ability switch |
| Wired USB mice | 3 | One to test, a second for the hub case, and one that stays plugged into the computer |
| USB hub | 1 | For the two-mouse cases. A second one to test a phone or tablet |
| Mouse with a USB receiver and removable battery | 1 | For the wireless cases |
| USB data lead for the Pico | 1 | |
| Small slide switches | 2 | For case 15 |
| Thin insulated wire, solder, soldering iron, multimeter | | |
| Five-position rotary switch | 1 | Later. It stands in for the lever once the firmware can read it |

### Assemble the bench unit

Work with everything unplugged.

1. Solder the socket half of the lead to the Pico.

   | USB socket | Usual colour | Pico |
   | --- | --- | --- |
   | D+ | Green | GP0, pin 1 |
   | D− | White | GP1, pin 2 |
   | 5 V | Red | VBUS, pin 40 |
   | Ground | Black | GND, pin 38 |

   Pins 1 and 40 are the two next to the Pico's own USB socket. The names are printed
   on the underside.

   Colours vary, so set the meter to beep and trace each wire to its contact.
   The two outer contacts in the socket are power. If you cannot tell 5 V from
   ground, stop and ask someone. Swapping them can damage a mouse.
2. Wire one 3.5 mm socket between GP8 (pin 11) and GND (pin 13). This is the
   **click socket**. Wire the other between GP9 (pin 12) and the same GND. This is
   the **drag socket**. The firmware supplies the pull-ups.
3. Confirm there is no short between 5 V and ground. Touch the meter's probes to pins
   40 and 38. If it beeps, do not plug it in. Cover the bare joints and fix the leads so
   nothing pulls on the board.
4. Hold BOOTSEL while plugging the Pico into the computer. Copy
   [remapper.uf2 from release r2026-11-26](https://github.com/jfedor2/hid-remapper/releases/download/r2026-11-26/remapper.uf2)
   to the drive that appears. Do not use "latest", because only this release was
   read. This is the stock firmware, for the first column of the release test.
5. In Chrome or Chromium open the [configuration page](https://www.remapper.org/config/).
   Choose **Open device**, then **Actions**, then **Import JSON**, and pick
   [release-test.json](../../firmware/box/release-test.json). Then choose **Save to
   device**, or nothing changes. To stay offline, or if the page cannot open
   the box on Linux, use `set_config.py` in the release's `config-tool` folder.
6. Check it. The mouse moves the pointer. The click switch clicks. The drag switch
   holds the button until pressed again.
7. When the stock column is full, [build the changed firmware](../../firmware/box/README.md#build-for-a-board).
   Load `access-box.uf2` as in step 4 and repeat steps 5 and 6. Move the mouse before
   you press its button. This firmware ignores a button that is already down when it
   first hears from a mouse.

**To take it apart,** unplug the computer lead first, then the mouse, then the
switches. The Pico, sockets and leads can be reused. There is no battery.

## Release test

**Question: can any button stay down after something goes wrong?** A stuck
button can move, delete or send things, and the person may not be able to clear
it. In a [simulated board](../../firmware/box/README.md#test) the stock firmware
leaves a button down after most of these faults, and the changed firmware after none.
Nobody has run either on a real board. This test settles it.

Use a spare Linux computer or a throwaway account with nothing important open.
Keep the third mouse plugged straight into the computer.

### Before you start

1. Install `evtest`, which shows what a mouse sends. On Debian or Ubuntu that is
   `sudo apt install evtest`.
2. Find the box's mouse entry. The box makes more than one, and only the mouse
   one can answer.

   ```bash
   ls /dev/input/by-id | grep HID_Remapper
   ```

   Use the name that ends in `event-mouse`. Use this name and not an event number,
   because the number changes when the box is replugged. Stock firmware also makes one
   that ends in `event-kbd`. If the changed firmware does, you have loaded the wrong
   file.
3. Open two terminal windows. Keep the log running in the first.

   ```bash
   sudo evtest /dev/input/by-id/NAME-event-mouse
   ```

   In the second, have this ready to run from the keyboard.

   ```bash
   sudo evtest --query /dev/input/by-id/NAME-event-mouse EV_KEY BTN_LEFT; echo $?
   ```

   `10` means the button is down. `0` means released. `1` is an error, not a pass.

### Each try

1. Unplug the box and plug it back in, so nothing is left over. Restart the log.
2. Rest the pointer on the second window, so a press cannot move your typing
   elsewhere. Set up the case. Ask the computer. **It must answer `10` before you
   cause the fault.** If it does not, the button was never down. Fix the set-up and
   do not count that try.
3. Cause the fault. Wait two seconds. Ask again.

Do each case 20 times, and cases 4, 5 and 13 at least 50, because they depend on
timing. Even 20 clean tries can hide a fault that happens one time in seven.
Write the number stuck, such as 3/20, and start a new table for each type of
computer.

### Cases

| Case | Set up | Cause | Stock | Changed |
| --- | --- | --- | --- | --- |
| 1 | Hold the mouse's left button | Unplug the mouse while moving it | | |
| 2 | Held drag | Unplug the mouse while moving it | | |
| 3 | Hold the click switch down | Pull its plug out | | |
| 4 | Held drag, mouse still | Put the computer to sleep by typing `systemctl suspend`. Wake it with its own keyboard. **Move the mouse,** then ask | | |
| 5 | Held drag | Restart the computer without cutting its power. Sign in and open a terminal with its keyboard. **Move the mouse,** then ask | | |
| 6 | Two mice. After replugging the box, take both off the hub and plug them back in one at a time. Hold the button on the second | Pull the hub. Plug back only that mouse, click it once, then ask | | |
| 7 | Hold the wireless mouse's button | Take out its battery | | |
| 8 | Hold the wireless mouse's button | Carry it out of range | | |
| 9 | Held drag | Pull the box out of the computer | | |

Case 10 waits for the lever. Cases 11 and 13 need `bench-only.uf2`, which can stage
a fault. Load it for those two cases only, then go back to `access-box.uf2`.

| Case | Set up | Cause | Stock | Changed |
| --- | --- | --- | --- | --- |
| 10 | Held drag | Turn the lever to 0 | No lever | |
| 11 | Held drag, mouse moving | Stop the firmware by touching a wire from GP10 (pin 14) to GND (pin 13). Take it away again | Not possible | |
| 12 | Held drag | Send the pause that begins a save, and nothing after it. **Then both switches must still click** | | |
| 13 | Join GP11 (pin 15) to GND. Held drag. Ask before the save starts | Save. The board's light stays on for ten seconds between erasing and writing, once for each of the two copies. Unplug the box while it is on, in the first ten seconds on odd tries and the second on even ones. Plug back in. **Both switches must still click** | Not possible | |
| 14 | Nothing held | Use the box as usual for a while. Plug and unplug every mouse, hub and receiver 20 times. **The log must keep running** | | |
| 15 | Hold the mouse's left button | Open one of the two data wires, green on odd tries and white on even ones. Fit a small slide switch in each first | | |

Notes on reading the result:

- **Power in cases 4 and 5.** Some computers cut USB power as they sleep or restart.
  That restarts the box and proves nothing. Watch the light under the tested mouse, or
  put the meter on VBUS and GND. If power dropped, write "power cut", not "pass". Use
  another socket, or a hub with its own supply.
- **Cases 4 and 5.** Linux releases every button itself when it sleeps, so a still
  mouse answers `0` while the box is still holding the drag. Moving it shows the
  truth. Once, move the mouse as the computer goes to sleep and record whether the
  box wakes it.
- **Cases 7 and 8, changed firmware.** If the button is still down, turn the lever
  to 0 and ask again. Write both answers. It must answer `0` every time. If not,
  nobody uses the box.
- **Case 9.** The entry disappears, so `evtest` cannot answer. Use the check for
  other computers below.
- **Case 12.** Copy `set_config.py`. Delete everything after its first
  `send_feature_report` line and run the copy as usual.
- **Timing, case 11.** Start the log as `sudo evtest THE-ENTRY; date +%s.%N`. The log
  ends when the box leaves. Measure from the last movement to the printed time. If a
  query answers `1`, wait for the box to come back and ask again.
- **Case 4, waking.** The computer may see one short click as it wakes. That is a
  [known limit](../../firmware/box/README.md#known-limits). Write it down. It is not a
  fail, because nothing stays down.
- **Case 15.** This stands in for a worn cable. The mouse may look unplugged or just go
  quiet. Either way the button must come up. It can take 200 ms, because some mice are
  asked for news only every 32 ms and are given six chances.
- **Case 14.** The changed firmware restarts itself if it stops for a quarter of a
  second. If it does that in ordinary use, the log ends. Write down what was plugged in.
- **Timing, cases 1 and 2.** In the log, measure from the last movement to the line
  where `BTN_LEFT` becomes 0. If a case cannot be timed, write "not timed", never
  "pass".

### Other computers

Repeat cases 1 to 10 on Windows, macOS, ChromeOS, Android and iPadOS. They have no
`evtest`, so prove a check first. Put the pointer over some text, start a held drag,
then move the third mouse. It must select text.

Start every try with the pointer over text. **Before the fault, move the third mouse
and see it select.** If it does not, do not count that try. After the fault, wait two
seconds and move it again. Selecting or dragging means the button is still down.

If the third mouse never selects on that computer, move a mouse that is plugged into
the box instead:

- **Cases 1, 7 and 8:** put a second mouse on the hub before the try, and move that
  one. **Do not bring the tested mouse back.** Its first movement clears the button and
  hides the fault.
- **Case 2:** plug the tested mouse back in and move it.
- **Cases 3, 4, 5, 6 and 10:** move the mouse already in the box.
- **Case 9:** write "cannot tell", never "pass".

**After a sign-in screen, in cases 4 and 5,** selecting text proves nothing, because
that screen may have taken the press. Open a browser with the keyboard, enter this as
the address, and move the tested mouse over the page. `0` means up and `1` means the
left button is down. Try it first with the button held. It has been tried in Chromium
only.

```text
data:text/html,<body style="font-size:99px" onpointermove="document.body.textContent=event.buttons">
```

Time cases on Linux only. A phone or tablet needs a second hub, so the box and the
third mouse can both be plugged in.

### On-screen keyboard

Use the changed firmware on a phone, tablet or touchscreen. Unplug every keyboard, and
keep the box and the third mouse unplugged at first.

1. Plug in the third mouse. Tap a text field by hand, then close the on-screen keyboard.
   Click the field with the mouse. Write down whether the keyboard appeared each time.
2. Swap the third mouse for the box and do the same.

The box passes if it does as well as the ordinary mouse. Some systems do not show the
keyboard for any mouse, such as Chrome and Edge on Windows, and Linux with GNOME. There,
turn on the system's own on-screen keyboard setting and repeat both steps:

- **Windows:** On-Screen Keyboard, under Accessibility.
- **GNOME:** Screen Keyboard, under Accessibility.
- **iPad:** Show Onscreen Keyboard, under Accessibility, Touch, AssistiveTouch.

If the keyboard still does not appear with the box, do not offer the box on that system
to anyone who types that way.

### Pass and fail

**Pass:** no button left down in any try. On Linux, release within 100 ms of an unplug,
200 ms of an open data wire and 500 ms of a firmware stop. Working switches after
cases 12 and 13. No restart in case 14.

Cases 7 and 8 may be impossible for a box to detect, because a lost wireless
mouse and a held button can look the same. The lever must then clear it every
time, and the limit must be published.

**If a case fails on the changed firmware,** act on what was holding the button.

- **Case 1, 3, 6, 13, 14 or 15:** nobody uses the box on any computer. Taking away the
  held drag would not help.
- **Any other case, apart from 7 and 8:** repeat it with the click switch held down instead. If that
  passes, the box may be offered on that type of computer with no held drag. If it
  fails too, nobody uses the box there.

If stock firmware already passes cases 1, 2 and 6, our reading was wrong. Say so. Read
the source again before dropping that change, because it also stops movement and
scrolling, which this test does not check.

## What the box promises

This is the one definition. The cuff and any later head use it and add nothing
of their own. **Only part of it is written,** and none of it has run on a board. The
changed firmware covers [letting go](#letting-go), when a held drag starts and drops,
and the [computer connection](#computer-connection), without the lever, the lamp or the
tones. The rest is still to do.

### Sockets

| Socket | Action |
| --- | --- |
| 1 Click | Down when pressed, up when released |
| 2 Right or scroll | Released before 2 mm of movement is a right click. Movement beyond that scrolls. Time held never matters |
| 3 Drag | Starts a held drag. Press again to drop it |
| 4 Pause | Stops movement. Press again to resume. It never clicks and never drops a drag. The lamp blinks slowly while paused |
| 5, 6 Scroll | Up, down |

A switch counts about 5 ms after it moves, so brief interference on a long lead does
nothing.

To give an action to another part of the body, move the plug. Sockets take
unpowered switches only. **Never use the switch a person relies on to call for
help, to speak, or to control a chair, door or bed.** Never connect a socket to a
wheelchair's controls.

### Steady click

- It starts at the first contact of any click, from a socket or the pointer.
- For a mouse, trackball or cuff it ends once the pointer has travelled
  the set distance. A lever offers 0, 1, 2, 4 and 8 mm. Start at 2 mm.
- After release it lasts 500 ms, so a slow double-click lands in one place.
  Passing the distance ends it early. Allow 200 to 900 ms.
- Distance is measured on raw movement, before any speed change.
- **Joysticks and sticks** send speed and not position. Movement stays at zero for
  the whole press and until the stick has been back near its centre once. A press
  never becomes a drag, so drag with socket 3. Socket 2 is a right click unless
  the stick returns to centre and is pushed again, which scrolls.

### Held drag

- It starts only if no other button or switch was down at the same time, so hitting two
  switches together never starts one.
- A lamp stays lit and two rising tones play. A soft tick repeats while it lasts.
  Two falling tones play when it drops.
- It drops on socket 3, on any click, when the lever moves to 0, when the pointer
  is unplugged, when settings are saved, when the box restarts, and when the computer
  sleeps or restarts.
  The press that drops it does not also click.
- It never drops for any other reason, because a surprise drop could put a file in
  the wrong place.
- It is not offered to anyone who can neither see the lamp nor hear the tone.
- In trials it is used with a wired pointer only.

### Letting go

- Every fault releases every button and stops all movement first, and reports
  second.
- A release that could not be sent is kept and sent again. It is never discarded.
- After any fault, a switch or button counts again only once it has been seen up. A
  button that is already down when the box first hears from a mouse is treated the
  same way, so the first press of a device that only has buttons may do nothing.
- A pointer that stops answering, for example because its cable is worn, counts as
  unplugged.
- If the firmware stops, the box restarts itself.
- Lever position 0 passes the pointer through unchanged and releases everything.
  A broken lever wire reads as 0.
- Pause ends when the lever moves to 0 or the box restarts. A box never starts
  paused unless the person asked for that.
- Taking the box away must always give the person their normal pointer back.

### Computer connection

- The box appears as a mouse only. A keyboard identity can hide the on-screen
  keyboard on an iPad. So a keyboard plugged into the box does nothing. Plug it
  straight into the computer.
- A press asks a sleeping computer to wake. The computer may ignore a mouse, so try it
  with the person's own computer, and turn it on there if they need it.
- It adds no smoothing by default. Any added delay must be stated.

### Before a person uses it

The person shows they can call for help by a route that does not use the box or
the computer, and shows it again with the box in place. If their call switch uses
the same movement, leave the call switch alone and do not fit the box there.

## Later, only if a head needs it

An analogue socket for a [stick](../../docs/red-team/micro-stick.md): tip X,
first ring Y, second ring ground, sleeve 3.3 V through 22 Ω. Pull both signals
down with 100 kΩ. A signal outside 0.7 to 2.6 V means nothing is connected, so
send no movement.

## Cost

| | |
| --- | --- |
| What the money buys | Clicks that stay on target, a drag held without pressing, and a click placed at another part of the body, for people who can already move a pointer |
| Cheapest useful version | Free: the system's own click lock and a second mouse as the button. Next, about USD 10.50 in parts: one Pico, two sockets and two switches. It has no lever, tone, discharge protection or safe release, so it is for the bench only |
| Full version | About USD 18.20 in parts, before the louder sounder and protected sockets the review asked for. [The draft and its corrections](../../docs/red-team/box.md) hold the detail |
| Best product today | AMAneo MX at GBP 249 before VAT. It has eight switch sockets, a tremor filter and a mouse stop |
| Cost to a person | **Not known.** Assembly, delivery, set-up and support come on top. For scale, one small seller asks GBP 95 plus postage for an assembled adapter from the same open project |

These are estimates and allowances, not prices or quotes. Never drop the cue, the
socket protection or the release rules to save money.

## Not new

Freezing the cursor on a click, drag lock, scroll by moving and switch sockets
all exist. The AMAneo adapters already stop the pointer during a click. The box
is worth making only if it lets go safely, allows ordinary drags, gives a cue
people notice, and can be repaired and afforded. [The evidence](../../docs/DESIGN-RED-TEAM.md#access-box).
