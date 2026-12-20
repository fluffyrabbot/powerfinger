<!-- SPDX-License-Identifier: MIT -->
# PowerPen P1

Use the [shared controller and shaft fixtures](../../hardware/shared/P1/README.md).
Keep the cell disconnected. The adjustable pen posture comparison uses an
optical base and remote switch, with the controller parked. It does not
require the roller firmware.

From the repository root run `scripts/verify-firmware-local.sh --all`. For
bench work select the exact population before loading anything.

| Profile | Head | Output |
|---|---|---|
| `pen-axis` | X only, TMAG5273A2 at 0x35 | UART0 trace, no HID |
| `pen-bench` | X plus TMAG5273B2 at 0x22 for Y | UART0 trace, no HID |
| `pen` | Both sensors | BLE HID, barrel or remote primary and tip or remote secondary |

The [bring-up guide](../../hardware/shared/P1/BRINGUP.md) describes UART
captures, default axis signs and rejection criteria. Each roller carries one
diametric magnet rotating about the normal to its sensor. Both chips sense XY.
The firmware differences consecutive valid angles and accumulates signed
fractions before runtime pointer scaling. A bad frame invalidates both axes.
A stationary angle must report zero displacement. Ball coupling and slip are
unproven.

Power comes from the common P1 simulator input. GPIO0 senses VIN/2. GPIO4
and GPIO7 are SCL and SDA. GPIO10 controls the sensor supply. GPIO5 and
GPIO1 are the only wake and click inputs. No separate motion-wake detector
is populated. The optional detector path is disabled. The older four-channel
analog concept has no pin-compatible build here.

Verify local clicks with a failed head, each switch held across a reconnection,
motion on both axes and recovery from a lost sample. Tray placement, RF,
rolling friction, accessible grip and power are separate physical checks.
