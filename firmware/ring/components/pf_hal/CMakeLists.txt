# SPDX-License-Identifier: MIT
# PowerFinger — Platform Hardware Abstraction Layer

set(HAL_SRCS
    "ring_identity.c"
    "ring_settings.c"
    "esp_idf/hal_gpio_esp.c"
    "esp_idf/hal_spi_esp.c"
    "esp_idf/hal_adc_esp.c"
    "esp_idf/hal_timer_esp.c"
    "esp_idf/hal_sleep_esp.c"
    "esp_idf/hal_storage_esp.c"
    "esp_idf/hal_ble_esp.c"
    "esp_idf/hal_ota_esp.c"
)

if(CONFIG_SENSOR_BALL_HALL)
    list(APPEND HAL_SRCS "esp_idf/hal_i2c_esp.c")
endif()

idf_component_register(
    SRCS ${HAL_SRCS}
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "../../../shared"
    REQUIRES esp_driver_gpio esp_driver_spi nvs_flash esp_timer esp_adc esp_pm bt esp_app_format esp_hw_support
    PRIV_REQUIRES app_update esp_driver_i2c
)
