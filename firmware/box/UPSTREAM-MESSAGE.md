<!-- SPDX-License-Identifier: MIT -->
# Message to HID Remapper

**Status: draft. Not sent.** The owner sends it under their own name, and changes it
freely.

**Where:** a [new issue](https://github.com/jfedor2/hid-remapper/issues/new). The
[manual](https://www.remapper.org/manual/) asks for bugs there. It reports the worst
fault, which anyone can try, and only lists the others.

**Better after one real try.** [Try it on a Pico](TRY-ON-A-PICO.md) first. That page
says what to change here for each result.

## Title

> Mouse button stays down after the mouse is unplugged

## Text

> Hi, and thank you for HID Remapper. I'd like to build a small open-source box on it,
> for people who find a mouse hard to use. Some of them can't easily clear a stuck
> button, so I had Claude Code look for ways to get one.
>
> **Steps** (r2026-11-26, single Pico, default configuration). So far these have only
> been run in a simulation of the real `main()` with the USB libraries replaced, not on
> a board.
>
> 1. Connect two mice through a hub.
> 2. Hold the left button of one, and unplug that mouse while the button is down.
> 3. Move the other mouse, then click it.
>
> **What happens:** the computer still sees the left button down, so the other mouse
> drags. Clicking it doesn't help. With only one mouse, the button stays down until you
> plug that mouse back in and move it.
>
> **What I'd expect:** the button goes up when its mouse is unplugged.
>
> I think it's what you describe in #95, that HID Remapper remembers the last input
> state after a disconnect.
>
> There is [a patch](https://github.com/fluffyrabbot/powerfinger/blob/7f9adaa/firmware/box/patches/0001-Release-a-device-s-inputs-when-it-is-unplugged.patch)
> for it, 127 lines in three files. Claude Code wrote it, and the simulation. It passes
> there and builds for the Pico, but nobody has run it on a board. Would you like it as
> a pull request, or would you rather fix it your own way? Either is fine with me.
>
> The simulation showed a few more things. I can open an issue for any that interest
> you:
>
> - If a device stops answering without being unplugged, for example because a wire
>   breaks, its button also stays down.
> - A sticky button that is on when the computer goes to sleep is pressed again by the
>   next movement after it wakes. With it on, moving the mouse also wakes the computer,
>   even with the fix in #288.
> - If the configuration page is closed in the middle of a save, nothing works until you
>   save again or replug the remapper.
> - If the power goes during a save, the configuration can be lost.
>
> There are patches for these too, though most build on earlier ones, and
> [instructions for the simulation](https://github.com/fluffyrabbot/powerfinger/tree/7f9adaa/firmware/box).

**After a real try,** replace everything from "**Steps**" to "not on a board." with this:

> **Steps** (r2026-11-26, single Pico, default configuration). It came up in a
> simulation of the real `main()`, and I see it on a real Pico too.

## Later, about the mouse-only type

A comment on [the request for it](https://github.com/jfedor2/hid-remapper/issues/328),
once patch 0008 has worked on a real Pico. Somebody there offered a version first.

> I have a mouse-only type working on a Pico: the same mouse as "Mouse and keyboard",
> without the keyboard. jvm986 got there first, so I'm happy to help with that version
> instead. Mine is patch 0008 in
> [this folder](https://github.com/fluffyrabbot/powerfinger/tree/7f9adaa/firmware/box/patches),
> and Claude Code wrote it.

## If they say yes

- One pull request at a time, starting with 0001. It applies to their main branch by
  itself, and so do 0003 and 0006. The others need earlier ones first.
- The sender must be the author, because the patch files carry a placeholder name.
- 0003 is the weakest. It keeps a report that the USB library refuses, and nobody has
  seen that happen in normal use.
- The watchdog, 0007, is left out of the message. Offer it only if they ask.
- The links point at one commit on the working branch. Keep that branch, or merge it
  without squashing, until this is settled.
