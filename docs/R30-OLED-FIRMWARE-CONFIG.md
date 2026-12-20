<!-- SPDX-License-Identifier: MIT -->
# R30-OLED Firmware Config Contract

This page applies only to the earlier R30 off-body reference. New P1
controllers use a [different supply and head enable](../hardware/shared/P1/ELECTRICAL.md).
Keep cells and charger disconnected. Never interchange the two images.

This is the board-specific firmware binding for the active
`R30-OLED-NONE-NONE` optical ring. It bridges the packet-level KiCad interface
contract and the ring firmware Kconfig settings.

The generic `firmware/ring/sdkconfig.defaults` remains the dev-board baseline.
Do not put first-board-only hardware assumptions there. Use the R30 fragment
through the local verifier when building firmware for the active optical board:

```bash
scripts/verify-firmware-local.sh --ring-profile r30-oled-none-none
```

The verifier configures `build-idf/<sdk-commit>/verify/r30-oled-none-none/sdkconfig`, checks the
resolved values below, and only then builds the ring profile.

## Board compatibility

Check the [updated PCB and module pad numbers](../hardware/ring/R30-OLED-NONE-NONE/kicad/INTERFACE-CONTRACT.md)
before flashing. Older boards connected the dome to GPIO8 and sensor data to
GPIO5. They are incompatible with this profile. Normal idle sleep uses GPIO5
low-level wake. A low-battery lockout uses VBUS detection instead.

## Config Binding

| Board contract | Firmware setting | Value | Notes |
| --- | --- | --- | --- |
| Active sensor | `CONFIG_SENSOR_PAW3204` | `y` | Selects the PAW3204 bit-banged optical driver. |
| Deferred sensors | `CONFIG_SENSOR_NONE`, `CONFIG_SENSOR_PMW3360`, `CONFIG_SENSOR_BALL_HALL` | not set | Keeps the active board out of fake-motion, Pro, and Hall modes. |
| Primary click | `CONFIG_CLICK_SNAP_DOME` | `y` | Uses the active-low dome GPIO driver. |
| Deferred click | `CONFIG_CLICK_NONE`, `CONFIG_CLICK_PIEZO_LRA` | not set | Keeps P0 on dome click, not no-click or haptic click. |
| Sensor clock | `CONFIG_POWERFINGER_SENSOR_SCLK_PIN` | `4` | Matches `SENSOR_SCLK` in the R30 interface contract. |
| Sensor data | `CONFIG_POWERFINGER_SENSOR_SDIO_PIN` | `6` | Matches PAW3204 bidirectional `SENSOR_SDIO`. |
| Sensor chip select reserve | `CONFIG_POWERFINGER_SENSOR_NCS_PIN` | `10` | PMW3360-only reserve; harmless for PAW3204 but kept aligned with the packet. |
| Primary dome | `CONFIG_POWERFINGER_DOME_PIN` | `5` | Active-low dome with internal pull-up. |
| Wake mask | `CONFIG_POWERFINGER_WAKE_GPIO_MASK` | `32` | `1 << 5`, matching the dome GPIO. |
| Battery ADC | `CONFIG_POWERFINGER_VBAT_ADC_CHANNEL` | `0` | Binds `VBAT_SENSE` to `ADC1_CH0` / GPIO0. |
| Battery divider | `CONFIG_POWERFINGER_VBAT_DIVIDER_EQUAL` | `y` | Multiply the ADC pin voltage by two for R7 and R8. |
| Idle sleep | `CONFIG_POWERFINGER_SLEEP_TIMEOUT_MS` | `45000` | Connected idle timeout with fixture VBUS absent. |
| Board NTC ADC | `CONFIG_POWERFINGER_NTC_ADC_CHANNEL` | `1` | Binds `NTC_SENSE` to `ADC1_CH1` / GPIO1. |
| VBUS detect | `CONFIG_POWERFINGER_VBUS_DETECT_PIN` | `3` | Reads the U5 push-pull output on GPIO3 with internal pulls disabled. |
| Charge gate | `CONFIG_POWERFINGER_CHARGE_ENABLE_PIN` | `-1` | This board pass has no firmware-controlled charge gate; fixture VBUS feeds TP4054 `VCC` through the non-BOM service jumper. |
| Hall rail | `CONFIG_POWERFINGER_SENSOR_POWER_PIN` | `-1` | R30-OLED has no Hall rail; firmware must not drive GPIO9. |
| Charger status | none | none | `CHRG_STAT` is a fixture-only local status/test pad with no onboard pull-up and no firmware-consumed behavior. |
| PAW3204 reset / power-down | none | none | `SENSOR_NRESET` is a local bring-up pad only; firmware does not drive sensor reset on the first optical board. |
| PAW3204 motion wake | none | none | `SENSOR_MOTION_N` is a local bring-up pad only; the board profile intentionally keeps the wake mask at dome-only `1 << 5`. |
| BLE name | `CONFIG_POWERFINGER_DEVICE_NAME` | `PowerFinger R30` | Identifies the active board profile during pairing. |

## Rules

1. A firmware build using this fragment proves Kconfig selection only. It does
   not prove optical focal distance, click displacement, thermal behavior, RF
   margin, or charge safety.
2. Any change to GPIOs, ADC channels, sensor family, click family, or charge
   safety nets must update this file, the fragment, and the R30 KiCad interface
   contract together.
3. Do not claim `CHRG_STAT`, `SENSOR_NRESET`, or `SENSOR_MOTION_N` firmware
   behavior for this board pass. Any production consumer needs a later
   board-contract change with a real MCU allocation, Kconfig symbol, firmware
   implementation, and focused tests.
4. If an ADNS-2080-class fallback replaces PAW3204, treat it as a new board
   profile unless it preserves the exact protocol, voltage, pin, and lens
   assumptions.
