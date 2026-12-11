# PowerPen Firmware — WSTD-BALL-NONE-NONE

**Build only.** The preliminary pen map assigns VBAT to ADC1 channel 7.
The [ESP32-C3 ADC1 pin map](https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32c3/api-reference/peripherals/adc.html)
ends at channel 4. The four Hall inputs and the barrel switch already occupy
GPIO0–4. Battery monitor initialization will fail before BLE starts. Keep
the power check enabled. Before bench bring-up, review pin allocation and
divider scaling together, then verify the reported voltage and cutoff with
a battery simulator.

ESP-IDF build target for the core PowerPen prototype. Shares most components
with the ring firmware via `EXTRA_COMPONENT_DIRS`; the pen target adds
target-specific configuration plus a local `pen_wake/` component for DRV5032
spurious-wake debounce and runtime wake-mask filtering.

## Build and verification

From the repository root, run `scripts/verify-firmware-local.sh --all`.
The pen target shares the ring components and has a local wake policy.
Host tests exercise independent switch inputs and simulate a future motion
wake pin. The default profile only requests switch wake. An older mask
that includes GPIO8 still reports motion wake disabled on the ESP32-C3.

## What's Different from Ring

| Concern | Ring | PowerPen |
|---------|------|----------|
| Sensor | PAW3204 optical (two-wire) | Ball+Hall 4x DRV5053 (ADC) |
| Click | Single dome (one GPIO) | Barrel switch + tip dome (two GPIOs) |
| Dead zone | Configurable dome suppression | Per-click-source: barrel off, tip on |
| Pin map | See `ring/sdkconfig.defaults.r30_oled_none_none` | See `pen/sdkconfig.defaults` |
| BLE device name | "PowerFinger Ring" | "PowerPen" |
| Hall power gating | N/A for optical ring | MOSFET gate on Hall VCC rail |
| Wake sensor | Motion pad for bench tests | DRV5032 motion wake deferred |
| Wake GPIOs | GPIO5 dome | GPIO4 barrel and GPIO5 tip |
| VBAT divider | Equal resistors on GPIO0 | Pin assignment and scaling blocked |
| PCB | Rigid P0 | Rigid strip (~8mm wide) |
| State machine | `ring_state_t` / `ring_event_t` | Same — reused unchanged |

## Shared Components (from ring/)

Shared unchanged:
- `pf_hal/` — GPIO, SPI, ADC, timer, sleep, storage, OTA, BLE
- `ble_hid/` — HID report descriptor, GAP handler
- `sensors/` — `sensor_interface.h` (ball+Hall driver implements this)
- `click/calibration.c` — Sensor zero-offset calibration

Shared with implemented pen-specific extensions:
- `click/` — `click_gpio.c` records and debounces barrel and tip edges independently
- `click/dead_zone.c` — the pen suppresses motion only for the tip dome
- `power/` — wake GPIO bitmask, Hall gate-off on failed calibration, runtime wake-mask override
- `diagnostics/` — snapshot carries `drv5032_wake_enabled` and `spurious_wake_count`

Pen-local:
- `pen/components/pen_wake/` — target capability checks and optional DRV5032 debounce

## Firmware Tasks

See `docs/POWERPEN-SPEC.md` sections PP1–PP6 for the incremental task list.

## Spec

Full specification: [docs/POWERPEN-SPEC.md](../../docs/POWERPEN-SPEC.md)
