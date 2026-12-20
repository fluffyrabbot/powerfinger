<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->
# R30-OLED-NONE-NONE Interface Contract

## Board identification

Use the [ESP32-C3-MINI-1 pin table](https://documentation.espressif.com/esp32-c3-mini-1_datasheet_en.pdf)
to check continuity before applying power. On the current board, SW1 pin 1
connects to U1 pad 19 (GPIO5), U2 pin 3 connects to U1 pad 20 (GPIO6), and U1
pad 22 (GPIO8) is unconnected. **Do not mix this image with the previous GPIO8
dome / GPIO5 data wiring.** An old board needs its matching design and firmware.

The [ESP32-C3 deep-sleep GPIOs](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/sleep_modes.html)
are GPIO0 through GPIO5. Moving sensor data frees GPIO5 for the active-low dome
without using a boot strap. GPIO4 remains the clock. GPIO10 and GPIO7 are
unconnected reserves for a separate PMW3360 design.

## R30 pin assignments

| Function | ESP32-C3 resource | Firmware symbol | Status | Notes |
|----------|-------------------|-----------------|--------|-------|
| VBAT sense | `ADC1_CH0` / `GPIO0` | `CONFIG_POWERFINGER_VBAT_ADC_CHANNEL` | Active default | Existing battery monitor path |
| Board NTC sense | `ADC1_CH1` / `GPIO1` | `CONFIG_POWERFINGER_NTC_ADC_CHANNEL` | Recommended first board | Measures pod temperature only. The fixture needs a separate cell probe. |
| USB VBUS detect | `GPIO3` | `CONFIG_POWERFINGER_VBUS_DETECT_PIN` | Recommended first board | U5 rail-referenced output, GPIO internal pulls disabled |
| Charger status | none allocated | none | Fixture hardware test only | `CHRG_STAT` is exposed on a local pad without an onboard pull-up; a test fixture must provide a pull-up if status is measured |
| Sensor clock | `GPIO4` | `CONFIG_POWERFINGER_SENSOR_SCLK_PIN` | Active default | Shared PAW3204 / PMW3360 clock path |
| Sensor data | `GPIO6` | `CONFIG_POWERFINGER_SENSOR_SDIO_PIN` | Active default | PAW3204 bidirectional SDIO, PMW3360 MOSI |
| Sensor chip select | `GPIO10` | `CONFIG_POWERFINGER_SENSOR_NCS_PIN` | Active default | PMW3360-only; leave unconnected on PAW3204 capture |
| Sensor data in | `GPIO7` | `CONFIG_POWERFINGER_SENSOR_MISO_PIN` | Active default | PMW3360-only; leave unconnected on PAW3204 capture |
| PAW3204 reset / power-down | none allocated | none | Local hardware test only | `SENSOR_NRESET` stays on a pad for bring-up; the first optical board does not spend an MCU GPIO on reset |
| PAW3204 motion wake | none allocated | none | Local hardware test only | `SENSOR_MOTION_N` stays on a pad for scope/logic-analyzer checks; the first optical board wakes from the dome only |
| Primary click | `GPIO5` | `CONFIG_POWERFINGER_DOME_PIN` | Active default | Low-level deep-sleep wake, mask 32 |
| Ball-variant Hall gate | Disabled | `CONFIG_POWERFINGER_SENSOR_POWER_PIN` | Absent | Keep disabled on this optical board |
| Charge service enable | none | none | Fixture hardware only | Fixture VBUS presence feeds TP4054 `VCC` through the non-BOM `Q1` service jumper; ESP32-C3 `GPIO10` is no-connect in this P0 |
| Native USB D- | `GPIO18` | Reserved | Recommended first board | Service/debug path if the ring keeps onboard USB data |
| Native USB D+ | `GPIO19` | Reserved | Recommended first board | Pair with `GPIO18` for native USB service/debug |

## Notes For Capture And Firmware

- The active optical ring should not route VBUS detect to `GPIO4`; that
  collides with the current PAW3204/PMW3360 shared clock path.
- `GPIO10` is intentionally no-connect on this P0 after cutting the active
  charge-gate island. Reintroduce charge-enable firmware only with a matching
  schematic, PCB, BOM, and firmware contract update.
- The first optical board intentionally does not allocate MCU GPIOs for PAW3204
  `RST/QB/PD` or `MOTSWK`. Reset control is not needed for the polling-based
  PAW3204 bring-up path, and motion wake would add firmware sleep semantics
  before the optical stack, click stability, and charge-safety path are proven.
  Keep both nets as local pads so bring-up can still force reset/power-down and
  observe motion without making either signal part of the production contract.
- The first real board should either keep the native USB pair (`GPIO18`/`GPIO19`)
  reachable or explicitly document the replacement service path in the variant
  manifest and assembly/disassembly docs.

## Current Firmware Alignment

- Host-side power-manager tests keep generic charge-enable coverage, but this
  R30 P0 board contract uses only `NTC = ADC1_CH1` and `VBUS detect = GPIO3`
  as populated MCU safety/sense paths.
- The [R30 profile](../../../../docs/R30-OLED-FIRMWARE-CONFIG.md) enables
  NTC and VBUS sensing. The generic profile leaves them disabled. Keep
  `CONFIG_POWERFINGER_CHARGE_ENABLE_PIN` disabled for this P0.
- R7 and R8 are both 100 kΩ. Firmware doubles the
  [calibrated ADC voltage](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/adc/adc_calibration.html)
  on GPIO0 before applying battery thresholds. GPIO1 uses its own NTC curve.
- No production firmware symbol consumes `CHRG_STAT` for this board pass. Keep
  it as a fixture-observed local status/test point; adding a production status
  consumer requires a later board-contract change with a real MCU allocation,
  firmware config, implementation, and focused tests.

## Current PCB Alignment

- `GPIO10` is no-connect. `Q1` is a non-BOM VBUS service jumper and TP4054
  `VCC` is fed directly from fixture `VBUS_5V`; there is no routed
  `CHARGE_EN`, `CHARGE_GATE`, or `VBUS_CHG_SW` net in this P0.
- `NTC_SENSE` is routed as the active NTC divider sense net near the battery
  connector.
- `VBAT_SENSE` now routes through `R7`/`R8` to ESP32-C3 `GPIO0`.
- `VBUS_DETECT` now comes from the U5 output. R9/R10 feed its 5 V tolerant input from fixture VBUS.
- `CHRG_STAT` now has a local fixture status pad but no onboard pull-up; it
  does not route to the MCU in this packet.
- PAW3204 `RST/QB/PD` and `MOTSWK` are exposed on local pads in the PCB pass
  instead of consuming new MCU GPIOs. This is the explicit first-board decision:
  local bench access only, no firmware consumer, no wake-mask bit, and no reset
  GPIO until hardware evidence shows the active optical board needs one.
