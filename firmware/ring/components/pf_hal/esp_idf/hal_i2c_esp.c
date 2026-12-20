// SPDX-License-Identifier: MIT

#include "hal_i2c.h"
#include "hal_gpio.h"

#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "esp_log.h"

// External pull-ups live on VHEAD. A 14-byte frame takes < 0.4 ms at 400 kHz.
#define HEAD_SCL_HZ        400000
#define STRETCH_BUDGET_US  1000
#define IO_TIMEOUT_MS      4
#define GLITCH_FILTER_APB  7

static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_devices[HAL_I2C_MAX_DEVICES];
static hal_pin_t s_scl = HAL_PIN_NONE;
static hal_pin_t s_sda = HAL_PIN_NONE;

static hal_status_t status(esp_err_t err)
{
    switch (err) {
    case ESP_OK: return HAL_OK;
    case ESP_ERR_TIMEOUT: return HAL_ERR_TIMEOUT;
    case ESP_ERR_NO_MEM: return HAL_ERR_NO_MEM;
    case ESP_ERR_INVALID_ARG: return HAL_ERR_INVALID_ARG;
    default: return HAL_ERR_IO;
    }
}

hal_status_t hal_i2c_close(void)
{
    bool failed = false;
    for (size_t i = 0; i < HAL_I2C_MAX_DEVICES; ++i) {
        if (!s_devices[i]) continue;
        if (i2c_master_bus_rm_device(s_devices[i]) != ESP_OK) failed = true;
        else s_devices[i] = NULL;
    }
    if (s_bus && !failed) {
        if (i2c_del_master_bus(s_bus) != ESP_OK) failed = true;
        else s_bus = NULL;
    }
    if (s_scl != HAL_PIN_NONE) {
        if (hal_gpio_init(s_scl, HAL_GPIO_INPUT) != HAL_OK) failed = true;
        if (hal_gpio_init(s_sda, HAL_GPIO_INPUT) != HAL_OK) failed = true;
        if (!failed) s_scl = s_sda = HAL_PIN_NONE;
    }
    return failed ? HAL_ERR_IO : HAL_OK;
}

hal_status_t hal_i2c_open(hal_pin_t scl, hal_pin_t sda,
                          const uint8_t *addresses, size_t count)
{
    if (!addresses || !count || count > HAL_I2C_MAX_DEVICES || scl == sda ||
        !GPIO_IS_VALID_OUTPUT_GPIO((gpio_num_t)scl) || !GPIO_IS_VALID_OUTPUT_GPIO((gpio_num_t)sda))
        return HAL_ERR_INVALID_ARG;
    for (size_t i = 0; i < count; ++i) {
        if (addresses[i] > 0x7f || (i && addresses[i] == addresses[0]))
            return HAL_ERR_INVALID_ARG;
    }
    if (s_scl != HAL_PIN_NONE) return HAL_ERR_BUSY;
    s_scl = scl;
    s_sda = sda;
    const i2c_master_bus_config_t config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = sda,
        .scl_io_num = scl,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = GLITCH_FILTER_APB,
        .flags.enable_internal_pullup = false,
    };
    esp_err_t err = i2c_new_master_bus(&config, &s_bus);
    for (size_t i = 0; err == ESP_OK && i < count; ++i) {
        const i2c_device_config_t device = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = addresses[i],
            .scl_speed_hz = HEAD_SCL_HZ,
            .scl_wait_us = STRETCH_BUDGET_US,
        };
        err = i2c_master_bus_add_device(s_bus, &device, &s_devices[i]);
    }
    if (err != ESP_OK && hal_i2c_close() != HAL_OK)
        ESP_LOGE("head_i2c", "failed to release bus after init error");
    return status(err);
}

hal_status_t hal_i2c_write(size_t device, const uint8_t *data, size_t length)
{
    if (device >= HAL_I2C_MAX_DEVICES || !s_devices[device] || !data || !length)
        return HAL_ERR_INVALID_ARG;
    return status(i2c_master_transmit(s_devices[device], data, length, IO_TIMEOUT_MS));
}

hal_status_t hal_i2c_read(size_t device, uint8_t reg, uint8_t *data, size_t length)
{
    if (device >= HAL_I2C_MAX_DEVICES || !s_devices[device] || !data || !length)
        return HAL_ERR_INVALID_ARG;
    return status(i2c_master_transmit_receive(s_devices[device], &reg, 1, data, length,
                                              IO_TIMEOUT_MS));
}
