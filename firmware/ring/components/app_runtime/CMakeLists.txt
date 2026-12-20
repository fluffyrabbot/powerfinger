# SPDX-License-Identifier: MIT

set(APP_RUNTIME_REQUIRES
    app_controller
    pf_hal
    ble_hid
    state_machine
    sensors
    click
    power
    runtime_health
    diagnostics
)

set(APP_RUNTIME_SOURCE app_runtime.c)
if(CONFIG_POWERFINGER_CAPTURE)
    set(APP_RUNTIME_SOURCE bench_capture.c)
endif()

idf_component_register(
    SRCS ${APP_RUNTIME_SOURCE}
    INCLUDE_DIRS "include"
    REQUIRES ${APP_RUNTIME_REQUIRES}
    PRIV_REQUIRES app_update nvs_flash
)

# IDF expands REQUIRES before CONFIG_* exists. The pen application explicitly
# includes pen_wake; bind its private headers/library after component discovery.
idf_component_optional_requires(PRIVATE pen_wake)
