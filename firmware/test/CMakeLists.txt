# SPDX-License-Identifier: MIT
# PowerFinger — Host-side unit tests
#
# Builds on host machine (no ESP32 needed). Tests pure-logic components
# with a mock HAL.
#
# Usage:
#   cmake -B build firmware/test
#   cmake --build build
#   ./build/powerfinger_tests

cmake_minimum_required(VERSION 3.16)
project(powerfinger_tests C)

set(CMAKE_C_STANDARD 11)
enable_testing()

# Pure host tests should terminate promptly; catch deadlocks and accidental I/O.
set(POWERFINGER_HOST_TEST_TIMEOUT_SECONDS 30)

option(POWERFINGER_ENABLE_SANITIZERS
    "Enable AddressSanitizer and UndefinedBehaviorSanitizer for host code" OFF)

function(powerfinger_host_target target)
    if(POWERFINGER_ENABLE_SANITIZERS)
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()
    if(NOT "${target}" STREQUAL "unity")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# Unity test framework (single-file, vendored)
add_library(unity STATIC unity/unity.c)
target_include_directories(unity PUBLIC unity)
powerfinger_host_target(unity)

# Mock HAL
add_library(mock_hal STATIC mocks/mock_hal.c)
target_include_directories(mock_hal PUBLIC
    mocks
    ../hub/components/ble_central/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(mock_hal)

# Components under test (compiled for host, not ESP32)
add_library(state_machine STATIC
    ../ring/components/state_machine/ring_state.c
)
target_include_directories(state_machine PUBLIC
    ../ring/components/state_machine/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(state_machine)

add_library(dead_zone STATIC
    ../ring/components/click/dead_zone.c
)
target_include_directories(dead_zone PUBLIC
    ../ring/components/click/include
    ../ring/components/state_machine/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(dead_zone)

add_library(ring_diagnostics STATIC
    ../ring/components/diagnostics/ring_diagnostics.c
)
target_include_directories(ring_diagnostics PUBLIC
    ../ring/components/diagnostics/include
    ../ring/components/state_machine/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(ring_diagnostics)

add_library(app_controller STATIC
    ../ring/components/app_controller/app_controller.c
)
target_include_directories(app_controller PRIVATE ../ring/components/sensors/include)
target_include_directories(app_controller PUBLIC
    ../ring/components/app_controller/include
    ../ring/components/ble_hid/include
    ../ring/components/click/include
    ../ring/components/diagnostics/include
    ../ring/components/power/include
    ../ring/components/runtime_health/include
    ../ring/components/state_machine/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(app_controller)

add_library(calibration STATIC
    ../ring/components/click/calibration.c
)
target_include_directories(calibration PUBLIC
    ../ring/components/click/include
    ../ring/components/sensors/include
    ../ring/components/state_machine/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(calibration)

add_library(power_manager STATIC
    ../ring/components/power/power_manager.c
    ../ring/components/ble_hid/ble_gap_handler.c
)
target_compile_definitions(power_manager PUBLIC
    CONFIG_POWERFINGER_WAKE_GPIO_MASK=0x20
    CONFIG_POWERFINGER_SENSOR_POWER_PIN=9
    CONFIG_POWERFINGER_VBAT_ADC_CHANNEL=0
    CONFIG_POWERFINGER_VBAT_DIVIDER_EQUAL=1
    CONFIG_POWERFINGER_NTC_ADC_CHANNEL=1
    CONFIG_POWERFINGER_CHARGE_ENABLE_PIN=10
    CONFIG_POWERFINGER_VBUS_DETECT_PIN=3
)
powerfinger_host_target(power_manager)
target_include_directories(power_manager PUBLIC
    ../ring/components/power/include
    ../ring/components/ble_hid/include
    ../ring/components/state_machine/include
    ../ring/components/pf_hal/include
)

add_library(power_manager_pen STATIC
    ../ring/components/power/power_manager.c
    ../ring/components/ble_hid/ble_gap_handler.c
)
target_compile_definitions(power_manager_pen PUBLIC
    CONFIG_POWERFINGER_WAKE_GPIO_MASK=0x130
    CONFIG_POWERFINGER_WAKE_SENSOR_PIN=8
    CONFIG_POWERFINGER_SENSOR_POWER_PIN=10
    CONFIG_POWERFINGER_VBAT_ADC_CHANNEL=0
    CONFIG_POWERFINGER_VBAT_DIVIDER_EQUAL=1
)
powerfinger_host_target(power_manager_pen)
target_include_directories(power_manager_pen PUBLIC
    ../ring/components/power/include
    ../ring/components/ble_hid/include
    ../ring/components/state_machine/include
    ../ring/components/pf_hal/include
)

add_library(ring_runtime_health STATIC
    ../ring/components/runtime_health/ring_runtime_health.c
)
target_include_directories(ring_runtime_health PUBLIC
    ../ring/components/runtime_health/include
    ../ring/components/state_machine/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(ring_runtime_health)

add_library(ring_settings STATIC
    ../ring/components/pf_hal/ring_settings.c
)
target_include_directories(ring_settings PUBLIC
    ../ring/components/pf_hal/include
    ../ring/components/state_machine/include
)
powerfinger_host_target(ring_settings)

add_library(ring_identity STATIC
    ../ring/components/pf_hal/ring_identity.c
)
target_include_directories(ring_identity PUBLIC
    ../ring/components/pf_hal/include
)
powerfinger_host_target(ring_identity)

add_library(hub_identity STATIC
    ../hub/components/hub_identity/hub_identity.c
)
target_include_directories(hub_identity PUBLIC
    ../hub/components/hub_identity/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(hub_identity)

add_library(gesture_engine STATIC
    ../hub/components/gesture_engine/gesture_engine.c
)
target_include_directories(gesture_engine PUBLIC
    ../hub/components/gesture_engine/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(gesture_engine)

add_library(hub_settings STATIC
    ../hub/components/hub_settings/hub_settings.c
)
target_include_directories(hub_settings PUBLIC
    ../hub/components/hub_settings/include
    ../hub/components/ble_central/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(hub_settings)

add_library(role_engine STATIC
    ../hub/components/role_engine/role_engine.c
)
target_include_directories(role_engine PUBLIC
    ../hub/components/role_engine/include
    ../hub/components/ble_central/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(role_engine)

add_library(hub_control STATIC
    ../hub/components/hub_control/hub_control.c
)
target_include_directories(hub_control PUBLIC
    ../hub/components/hub_control/include
    ../hub/components/event_composer/include
    ../hub/components/gesture_engine/include
    ../hub/components/hub_settings/include
    ../hub/components/role_engine/include
    ../hub/components/ble_central/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(hub_control)

add_library(companion_protocol STATIC
    ../hub/components/companion_protocol/companion_protocol.c
)
target_include_directories(companion_protocol PUBLIC
    ../hub/components/companion_protocol/include
    ../hub/components/hub_control/include
    ../hub/components/gesture_engine/include
    ../hub/components/hub_settings/include
    ../hub/components/role_engine/include
    ../hub/components/ble_central/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(companion_protocol)

add_library(companion_session STATIC
    ../hub/components/companion_session/companion_session.c
)
target_include_directories(companion_session PUBLIC
    ../hub/components/companion_session/include
    ../hub/components/companion_protocol/include
    ../hub/components/hub_control/include
    ../hub/components/role_engine/include
    ../hub/components/ble_central/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(companion_session)

# Event composer — compiled for host with lock macros as no-ops (no ESP_PLATFORM)
add_library(event_composer STATIC
    ../hub/components/event_composer/event_composer.c
)
target_include_directories(event_composer PUBLIC
    ../hub/components/event_composer/include
    ../hub/components/gesture_engine/include
    ../hub/components/role_engine/include
    ../hub/components/ble_central/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(event_composer)

# USB HID mouse — compiled for host (mock path, no TinyUSB)
add_library(usb_hid STATIC
    ../hub/components/usb_hid/usb_hid_mouse.c
    ../hub/components/usb_hid/hid_report_descriptor.c
)
target_include_directories(usb_hid PUBLIC
    ../hub/components/usb_hid/include
    ../hub/components/event_composer/include
    ../hub/components/gesture_engine/include
    ../hub/components/role_engine/include
    ../hub/components/ble_central/include
    ../ring/components/pf_hal/include
)
powerfinger_host_target(usb_hid)

# Sensor driver tests: compiled as separate executables to avoid
# symbol conflicts (all drivers define sensor_init/read/power_down/wake).
# The main test suite uses a scripted sensor for calibration.

add_executable(test_click_pen
    test_click_pen.c
    ../ring/components/click/click_gpio.c
)
powerfinger_host_target(test_click_pen)
target_compile_definitions(test_click_pen PRIVATE
    CONFIG_POWERFINGER_FORM_FACTOR_PEN=1
    CONFIG_POWERFINGER_BARREL_PIN=5
    CONFIG_POWERFINGER_TIP_DOME_PIN=1
)
target_include_directories(test_click_pen PRIVATE
    ../ring/components/click/include
    ../ring/components/state_machine/include
    ../ring/components/pf_hal/include
    mocks
)
target_link_libraries(test_click_pen unity mock_hal)
add_test(NAME test_click_pen COMMAND test_click_pen)
set_tests_properties(test_click_pen PROPERTIES TIMEOUT ${POWERFINGER_HOST_TEST_TIMEOUT_SECONDS})

add_executable(test_pen_wake_debounce
    test_pen_wake_debounce.c
    ../pen/components/pen_wake/pen_wake_debounce.c
)
target_compile_definitions(test_pen_wake_debounce PRIVATE
    CONFIG_POWERFINGER_FORM_FACTOR_PEN
    CONFIG_POWERFINGER_BARREL_PIN=4
    CONFIG_POWERFINGER_TIP_DOME_PIN=5
    CONFIG_POWERFINGER_WAKE_SENSOR_PIN=8
    CONFIG_POWERFINGER_WAKE_GPIO_MASK=0x130
    CONFIG_POWERFINGER_WAKE_VALIDATION_MS=200
    CONFIG_POWERFINGER_SPURIOUS_WAKE_LIMIT=3
    CONFIG_POWERFINGER_SPURIOUS_WAKE_WINDOW_MS=30000
)
target_include_directories(test_pen_wake_debounce PRIVATE
    ../pen/components/pen_wake/include
    ../ring/components/power/include
    ../ring/components/ble_hid/include
    ../ring/components/state_machine/include
    ../ring/components/pf_hal/include
    mocks
)
target_link_libraries(test_pen_wake_debounce unity mock_hal power_manager_pen)
add_test(NAME test_pen_wake_debounce COMMAND test_pen_wake_debounce)
powerfinger_host_target(test_pen_wake_debounce)
set_tests_properties(test_pen_wake_debounce PROPERTIES TIMEOUT ${POWERFINGER_HOST_TEST_TIMEOUT_SECONDS})

function(power_p1_test target mask driver)
    add_executable(${target} test_power_p1.c ${driver}
        ../ring/components/power/power_manager.c
        ../ring/components/ble_hid/ble_gap_handler.c)
    target_compile_definitions(${target} PRIVATE
        CONFIG_POWERFINGER_P1=1 CONFIG_POWERFINGER_VBAT_SETTLE_MS=90
        CONFIG_POWERFINGER_VBAT_DIVIDER_EQUAL=1 CONFIG_POWERFINGER_VBAT_ADC_CHANNEL=0
        CONFIG_POWERFINGER_SENSOR_POWER_PIN=10 CONFIG_POWERFINGER_WAKE_GPIO_MASK=${mask}
        CONFIG_POWERFINGER_SENSOR_SCLK_PIN=4 CONFIG_POWERFINGER_SENSOR_SDIO_PIN=7)
    target_include_directories(${target} PRIVATE
        ../pen/components/pen_wake/include ../ring/components/power/include
        ../ring/components/ble_hid/include ../ring/components/state_machine/include
        ../ring/components/sensors/include ../ring/components/pf_hal/include mocks)
    target_link_libraries(${target} unity mock_hal)
    powerfinger_host_target(${target})
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES TIMEOUT ${POWERFINGER_HOST_TEST_TIMEOUT_SECONDS})
endfunction()
power_p1_test(test_power_p1_light 32 ../ring/components/sensors/paw3204.c)
target_sources(test_power_p1_light PRIVATE ../ring/components/sensors/p1_startup.c
    ../ring/components/click/click_gpio.c)
target_include_directories(test_power_p1_light PRIVATE ../ring/components/click/include)
target_compile_definitions(test_power_p1_light PRIVATE
    CONFIG_POWERFINGER_CAPTURE=1 CONFIG_POWERFINGER_DOME_PIN=5
    CONFIG_POWERFINGER_OPTICAL_SWAP_XY=1
    CONFIG_POWERFINGER_OPTICAL_INVERT_X=1 CONFIG_POWERFINGER_OPTICAL_INVERT_Y=1)
power_p1_test(test_power_p1_pen 34 ../pen/components/pen_wake/pen_wake_debounce.c)
target_compile_definitions(test_power_p1_pen PRIVATE
    CONFIG_POWERFINGER_FORM_FACTOR_PEN=1 CONFIG_POWERFINGER_BARREL_PIN=5
    CONFIG_POWERFINGER_TIP_DOME_PIN=1 CONFIG_POWERFINGER_WAKE_SENSOR_PIN=-1)

function(roller_test target axes)
    add_executable(${target} test_ball_hall.c ../ring/components/sensors/ball_hall.c
        ../ring/components/sensors/p1_startup.c)
    target_compile_definitions(${target} PRIVATE
        CONFIG_POWERFINGER_P1=1 CONFIG_SENSOR_BALL_HALL=1
        CONFIG_POWERFINGER_SENSOR_SCLK_PIN=4 CONFIG_POWERFINGER_SENSOR_SDIO_PIN=7
        CONFIG_POWERFINGER_HALL_AXES=${axes} CONFIG_POWERFINGER_HALL_COUNTS_PER_TURN=240)
    target_include_directories(${target} PRIVATE
        ../ring/components/sensors/include ../ring/components/pf_hal/include mocks)
    target_link_libraries(${target} unity mock_hal)
    powerfinger_host_target(${target})
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES TIMEOUT ${POWERFINGER_HOST_TEST_TIMEOUT_SECONDS})
endfunction()
roller_test(test_ball_hall 2)
roller_test(test_ball_hall_x 1)
roller_test(test_ball_hall_reversed 2)
target_compile_definitions(test_ball_hall_x PRIVATE CONFIG_POWERFINGER_CAPTURE=1)
target_compile_definitions(test_ball_hall PRIVATE CONFIG_POWERFINGER_CAPTURE=1)
target_compile_definitions(test_ball_hall_reversed PRIVATE
    CONFIG_POWERFINGER_HALL_INVERT_X=1 CONFIG_POWERFINGER_HALL_INVERT_Y=1)

add_executable(test_pmw3360
    test_pmw3360.c
    ../ring/components/sensors/pmw3360.c
)
target_include_directories(test_pmw3360 PRIVATE
    ../ring/components/sensors/include
    ../ring/components/state_machine/include
    ../ring/components/pf_hal/include
    mocks
)
target_link_libraries(test_pmw3360 unity mock_hal)
add_test(NAME test_pmw3360 COMMAND test_pmw3360)
powerfinger_host_target(test_pmw3360)
set_tests_properties(test_pmw3360 PROPERTIES TIMEOUT ${POWERFINGER_HOST_TEST_TIMEOUT_SECONDS})

add_executable(test_paw3204
    test_paw3204.c
    ../ring/components/sensors/paw3204.c
)
target_compile_definitions(test_paw3204 PRIVATE
    CONFIG_POWERFINGER_SENSOR_SCLK_PIN=4
    CONFIG_POWERFINGER_SENSOR_SDIO_PIN=6
)
target_include_directories(test_paw3204 PRIVATE
    ../ring/components/sensors/include
    ../ring/components/state_machine/include
    ../ring/components/pf_hal/include
    mocks
)
target_link_libraries(test_paw3204 unity mock_hal calibration)
add_test(NAME test_paw3204 COMMAND test_paw3204)
powerfinger_host_target(test_paw3204)
set_tests_properties(test_paw3204 PROPERTIES TIMEOUT ${POWERFINGER_HOST_TEST_TIMEOUT_SECONDS})

# Test executable (main suite — uses a scripted sensor for calibration)
add_executable(powerfinger_tests
    ../ring/components/click/click_gpio.c
    test_state_machine.c
    test_dead_zone.c
    test_ring_diagnostics.c
    test_calibration.c
    test_power_manager.c
    test_ring_runtime_health.c
    test_ring_settings.c
    test_ring_identity.c
    test_app_controller.c
    test_hub_identity.c
    test_gesture_engine.c
    test_hub_settings.c
    test_role_engine.c
    test_hub_control.c
    test_companion_protocol.c
    test_companion_session.c
    test_event_composer.c
    test_usb_hid.c
    test_main.c
)
powerfinger_host_target(powerfinger_tests)
target_compile_definitions(powerfinger_tests PRIVATE CONFIG_POWERFINGER_DOME_PIN=5)
target_link_libraries(powerfinger_tests
    unity
    mock_hal
    app_controller
    state_machine
    dead_zone
    ring_diagnostics
    calibration
    power_manager
    ring_runtime_health
    ring_settings
    ring_identity
    hub_identity
    gesture_engine
    hub_settings
    role_engine
    hub_control
    companion_session
    companion_protocol
    event_composer
    usb_hid
    m  # math library (logf in NTC temperature conversion)
)
target_include_directories(powerfinger_tests PRIVATE
    ../ring/components/state_machine/include
    ../ring/components/click/include
    ../ring/components/diagnostics/include
    ../ring/components/sensors/include
    ../ring/components/power/include
    ../ring/components/runtime_health/include
    ../ring/components/ble_hid/include
    ../ring/components/pf_hal/include
    ../ring/components/app_controller/include
    ../hub/components/hub_identity/include
    ../hub/components/gesture_engine/include
    ../hub/components/role_engine/include
    ../hub/components/hub_control/include
    ../hub/components/companion_protocol/include
    ../hub/components/companion_session/include
    ../hub/components/ble_central/include
    ../hub/components/event_composer/include
    ../hub/components/usb_hid/include
    mocks
)

add_test(NAME powerfinger_tests COMMAND powerfinger_tests)
set_tests_properties(powerfinger_tests PROPERTIES TIMEOUT ${POWERFINGER_HOST_TEST_TIMEOUT_SECONDS})

add_executable(compact_tests test_compact.c ../compact/src/input.c ../compact/src/pat.c)
target_include_directories(compact_tests PRIVATE ../compact/src)
target_link_libraries(compact_tests PRIVATE unity)
powerfinger_host_target(compact_tests)
add_test(NAME compact_tests COMMAND compact_tests)
set_tests_properties(compact_tests PROPERTIES TIMEOUT ${POWERFINGER_HOST_TEST_TIMEOUT_SECONDS})
