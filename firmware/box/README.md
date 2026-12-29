<!-- SPDX-License-Identifier: MIT -->
# Access box firmware

The [access box](../../hardware/box/README.md) runs
[HID Remapper](https://github.com/jfedor2/hid-remapper), MIT licensed, read at
release `r2026-11-26` (commit `ccc5e06`). There is no PowerFinger firmware here
yet. Offer each change upstream first. Keep a local copy only of what upstream
declines, plus the tested source and a ready image so a box can be repaired
offline.

## Bench configuration

[release-test.json](release-test.json) is for the
[release test](../../hardware/box/README.md#release-test) only. GP8 is the left
button. GP9 starts and drops a held drag. The pointer passes through unchanged.
Its fields were compared with the release's configuration page. It has not been
loaded on a board. **Do not give it to a person.** It has no cue and no safe
release.

## Changes to make, in order

Read from source and not run. The release test decides whether 1 is real. It
cannot show 2, because no case makes the computer refuse a report. Prove 2 with a
host test that refuses a report holding a release and checks that it is sent again.

| | Change | Why | Where upstream |
| --- | --- | --- | --- |
| 1 | Release everything, and stop movement and scrolling, when a pointer is unplugged | The disconnect path clears descriptors and leaves the button and movement state as it was. Behind a hub, a mouse that returns can get a different slot, so clicking it never clears the old press | `remapper.cc`, `device_disconnected_callback` |
| 2 | Keep a report until it is accepted | The queue drops a report even if sending failed, so a release can be lost | `remapper.cc`, the `even if not sent` comment. `main.cc`, `do_send_report` |
| 3 | Release on computer sleep or restart, and send all buttons up on waking | Nothing clears a held drag on sleep. On restart it clears only if the computer happens to set the box's keyboard mode, which change 7 removes. While it is on, any movement also asks a sleeping computer to wake | `tinyusb_stuff.cc`, `tud_suspend_cb`, `tud_resume_cb` and `tud_mount_cb`. `remapper.cc`, `sticky_state`. `main.cc`, `do_send_report` |
| 4 | Watchdog of 250 ms. Before a save, release every button, allow 1 s, then go back to 250 ms | A firmware stop has no recovery | new |
| 5 | Resume by itself if a save is abandoned | The settings tool pauses the engine before a save. If the page closes there, nothing more is sent, and a watchdog fed by the main loop does not notice | `config.cc`, `ConfigCommand::SUSPEND`. `remapper.cc`, the `suspended` checks |
| 6 | Two copies of the settings, with the socket jobs built in | A power cut during a save can leave every switch dead | `main.cc`, `do_persist_config` |
| 7 | Mouse-only identity | Both mouse identities also announce a keyboard, in the report layout and again as a boot keyboard | `our_descriptor.cc`, and `configuration_descriptor0` in `tinyusb_stuff.cc` |
| 8 | Steady click, held-drag cues, pause and lever as one module | Eight expressions are too few for the full behaviour | new |

Port the release cases from the hub's tests first.
[The composer tests](../test/test_event_composer.c) check that a disconnect
releases every button and late data is ignored. [The USB tests](../test/test_usb_hid.c)
check that a refused report is not lost. Keep one merge engine. Do not port the
hub's code.
