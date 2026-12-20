<!-- SPDX-License-Identifier: MIT -->
# PowerPuck P1

The `puck` profile uses the P1 controller and LIGHT board with a normally
open primary on GPIO5. The optical data path uses GPIO4 clock and GPIO7
bidirectional data. GPIO10 switches the head. GPIO0 reads VIN/2. The
primary switch wakes the puck. There is no GPIO8 switch or onboard charger.

Run `scripts/verify-firmware-local.sh --all` from the repository root.
Review [the service profiles](../../hardware/shared/P1/BRINGUP.md) before
applying power. Use `light-bench` for wired sensor evidence, then `puck`
for standalone BLE checks. These builds share the optical register driver
and switch debounce with the ring.

For the [comparison](../../docs/BENCH-INPUT-COMPARISON.md), swap the
concave support onto the same optical base and leave its existing image
and remote switch unchanged. Measure acquisition from rest, independent
release and return to typing. A standalone product enclosure, power source,
click mechanism and measured runtime still require qualification.
