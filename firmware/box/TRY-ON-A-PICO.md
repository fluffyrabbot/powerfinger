<!-- SPDX-License-Identifier: MIT -->
# Try the stuck button on a real Pico

**Question: does a mouse button stay down on a real Pico when its mouse is unplugged?**
So far only a simulation says so. Do this before sending the
[message to HID Remapper](UPSTREAM-MESSAGE.md).

A button really will get stuck. Use a computer with nothing important open, and not one
that somebody depends on.

## You need

- A Raspberry Pi Pico. Not a Pico 2, which needs another file, or a Pico W, whose file
  is for Bluetooth mice only.
- A USB 2.0 extension lead to cut in half, a soldering iron, solder, tape and a
  multimeter.
- A micro-USB lead for the Pico that carries data, not only power.
- A USB hub **without its own power supply**. One with a supply can keep the Pico
  running after you unplug it, and then the button never clears.
- Two USB mice. Wireless ones are fine if each has its own receiver.
- The computer's own mouse or touchpad, plugged in as usual.

**Without soldering:** the Adafruit Feather RP2040 with USB Type A Host has the socket
built in, and takes a USB-C lead. In place of steps 1 and 2 below, hold its Boot button,
press Reset, and copy
[remapper_feather.uf2](https://github.com/jfedor2/hid-remapper/releases/download/r2026-11-26/remapper_feather.uf2)
to the drive that appears. In the message, write "Feather RP2040" for "single Pico" and
"real Pico". Skip "Try the fix too", because that file is for the Pico only.

## Set up

1. **If the Pico has been used before,** even with HID Remapper, erase it. Hold its
   BOOTSEL button while plugging it into the computer, and copy
   [flash_nuke.uf2](https://datasheets.raspberrypi.com/soft/flash_nuke.uf2) to the drive
   that appears. Old settings survive new firmware, and could spoil the test.
2. Do steps 1, 3 and 4 of [the bench unit](../../hardware/box/README.md#assemble-the-bench-unit):
   four wires, a check for shorts, and the stock firmware. The two switch sockets can
   wait. The drive is called RPI-RP2. It goes away by itself after the copy, which is
   right, even if the computer complains. If no drive appears, try another lead.
3. Plug the hub into the Pico's socket, and both mice into the hub. **Tape the hub to the
   table,** so that pulling a mouse's plug does not pull on the Pico.
4. Check that both mice move the pointer and click. If neither works, unplug the Pico and
   check whether green and white are swapped, which does no harm. If only one works, try
   another mouse. A single Pico does not work with all of them.

Leave the settings page alone, because the test is about the default settings.

## The test

1. Open a new, empty text document and type a few lines.
2. With mouse A, press the left button at the start of the text and **keep it down**.
   Move a little, so some text is highlighted.
3. Still holding it, pull mouse A's plug, or its receiver, out of the hub. Ask someone to
   pull it if that is easier. **Let go only when the plug is out.** If you let go sooner,
   that try does not count.
4. Move mouse B, keeping the pointer over the text. Click with it, and move it again.
5. Write down which one you saw.
   - **Stuck:** the highlight follows mouse B, even after the click.
   - **Stuck until the click:** the highlight follows mouse B, and the click ends it.
   - **Not stuck:** mouse B moves the pointer and nothing more is highlighted.
6. To clear it, unplug the Pico from the computer. Then click once in the text with the
   computer's own mouse or touchpad, so nothing stays highlighted.
7. Plug everything back in and do it again, five times in all.

**Then check the computer.** Plug the hub straight into the computer, without the Pico,
and do the test once more. The button should not stay stuck after the click with mouse B.
If it does, this computer holds buttons by itself, so do the whole test on another one.

## Try the fix too

This is worth doing while everything is on the table.

1. Get `general.uf2`, which holds all the patches for HID Remapper. Ask Claude Code to
   build it and send it, or [clone the source](README.md#test) and
   [build it](README.md#build-for-a-board).
2. Hold BOOTSEL while plugging the Pico in, and copy the file to the drive.
3. Do the test five times more. The button should go up by itself when the plug comes
   out.

To go back, load the stock firmware again.

## Then

Make every change that applies to the [message](UPSTREAM-MESSAGE.md), and then send it.

| Result | What to do |
| --- | --- |
| Stuck every time | Use the "After a real try" text |
| Stuck sometimes | The same, and add the number, such as "in 3 tries of 5" |
| Any "stuck until the click" | Take out "Clicking it doesn't help" |
| Never stuck | **Do not send it.** The simulation is wrong about something, and that comes first |
| The fix works all five times | Change "It passes there and builds for the Pico, but nobody has run it on a board" to "It passes there, and with all my patches loaded the button goes up on a real Pico too" |
| The button stays down even once with the fix | Take out the paragraph that starts "There is a patch" and the last one, "There are patches for these too". The report can still go. Find out why before offering any patch |
