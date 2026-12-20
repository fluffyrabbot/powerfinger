// SPDX-License-Identifier: MIT
// Script the actual wire protocol. Do not reuse the driver's register map.
#include "unity.h"
#include "sensor_interface.h"
#include "hal_i2c.h"
#include "hal_timer.h"
#include "mock_hal.h"

#define LAST (CONFIG_POWERFINGER_HALL_AXES - 1)
#ifdef CONFIG_POWERFINGER_HALL_INVERT_X
#define X_SIGN (-1)
#else
#define X_SIGN 1
#endif
#ifdef CONFIG_POWERFINGER_HALL_INVERT_Y
#define Y_SIGN (-1)
#else
#define Y_SIGN 1
#endif

typedef struct {
    uint8_t id, status, device, sequence;
    int16_t x, y;
    uint16_t angle;
    bool freeze, corrupt, fail_read, fail_start;
    bool configured, acknowledged;
} fake_t;

static fake_t part[2];
static bool open;
static int pending;
static uint32_t triggered;

hal_status_t hal_i2c_open(hal_pin_t scl, hal_pin_t sda, const uint8_t *address, size_t count)
{
    TEST_ASSERT_FALSE(open);
    TEST_ASSERT_EQUAL(4, scl);
    TEST_ASSERT_EQUAL(7, sda);
    TEST_ASSERT_EQUAL(CONFIG_POWERFINGER_HALL_AXES, count);
    TEST_ASSERT_EQUAL(0x35, address[0]);
    if (count > 1) TEST_ASSERT_EQUAL(0x22, address[1]);
    TEST_ASSERT(hal_timer_get_ms() >= 5);
    pending = -1;
    open = true;
    return HAL_OK;
}

hal_status_t hal_i2c_close(void)
{
    pending = -1;
    open = false;
    return HAL_OK;
}

hal_status_t hal_i2c_write(size_t i, const uint8_t *data, size_t length)
{
    if (!open || i > LAST || pending != -1) return HAL_ERR_IO;
    fake_t *p = &part[i];
    const uint8_t init[] = {0, 0x0c, 0, 0x80, 4};
    if (length == sizeof(init) && !memcmp(data, init, length)) {
        p->configured = true;
    } else if (length == 2 && data[0] == 0x18 && data[1] == 0x10 && p->configured) {
        p->acknowledged = true;
    } else if (length == 2 && data[0] == 0x81 && data[1] == 0 && p->acknowledged) {
        if (p->fail_start) return HAL_ERR_IO;
        pending = (int)i;
        triggered = hal_timer_get_ms();
    } else return HAL_ERR_IO;
    return HAL_OK;
}

hal_status_t hal_i2c_read(size_t i, uint8_t reg, uint8_t *data, size_t length)
{
    if (!open || i > LAST) return HAL_ERR_IO;
    fake_t *p = &part[i];
    if (reg == 0x0d && length == 3) {
        memcpy(data, (uint8_t[]){p->id, 0x49, 0x54}, 3);
    } else if (reg == 0 && length == 4 && p->configured) {
        memcpy(data, (uint8_t[]){0x0c, 0, 0x80, p->corrupt ? 0 : 4}, 4);
    } else if (reg == 0x12 && length == 11 && pending == (int)i) {
        TEST_ASSERT(hal_timer_get_ms() - triggered >= 2);
        pending = -1;
        if (p->fail_read) return HAL_ERR_TIMEOUT;
        if (!p->freeze) p->sequence = (p->sequence + 1) % 8;
        memcpy(data, (uint8_t[]){(uint16_t)p->x >> 8, p->x, (uint16_t)p->y >> 8, p->y,
            0, 0, (p->sequence << 5) | p->status, p->angle >> 8, p->angle, 100, p->device}, 11);
    } else return HAL_ERR_IO;
    return HAL_OK;
}

static void reset(void)
{
    mock_hal_reset();
    part[0] = part[1] = (fake_t){.id=2, .status=1, .device=0x10, .x=-12000};
    TEST_ASSERT_EQUAL(HAL_OK, sensor_init());
    TEST_ASSERT_FALSE(sensor_needs_bias_calibration());
    TEST_ASSERT_EQUAL(LAST == 1, part[1].acknowledged);
}

static void expect(hal_status_t status, int x, int y)
{
    sensor_reading_t r = {.dx=999, .dy=-999, .motion_detected=true, .surface_confidence=55};
    TEST_ASSERT_EQUAL(status, sensor_read(&r));
    TEST_ASSERT_EQUAL(x * X_SIGN, r.dx);
    TEST_ASSERT_EQUAL(LAST ? y * Y_SIGN : 0, r.dy);
    TEST_ASSERT_EQUAL(status == HAL_OK ? 255 : 0, r.surface_confidence);
    TEST_ASSERT_EQUAL(x != 0 || (LAST && y != 0), r.motion_detected);
#ifdef CONFIG_POWERFINGER_CAPTURE
    if (status == HAL_OK) {
        for (size_t i = 0; i <= LAST; ++i) {
            TEST_ASSERT_EQUAL(part[i].x, r.probe[i].x);
            TEST_ASSERT_EQUAL(part[i].y, r.probe[i].y);
            TEST_ASSERT_EQUAL(part[i].angle, r.probe[i].angle_q4);
            TEST_ASSERT_EQUAL(part[i].sequence, r.probe[i].status >> 5);
        }
        if (!LAST) TEST_ASSERT_EQUAL(0, r.probe[1].status);
    }
#endif
}

static void identities_and_gate(void)
{
    reset();
    TEST_ASSERT_EQUAL(HAL_ERR_INVALID_ARG, sensor_read(NULL));
    part[LAST].id = 1;
    TEST_ASSERT_EQUAL(HAL_ERR_NOT_FOUND, sensor_init());
    TEST_ASSERT_FALSE(open);
    expect(HAL_ERR_IO, 0, 0);
    part[LAST].id = 2;
    part[LAST].corrupt = true;
    TEST_ASSERT_EQUAL(HAL_ERR_IO, sensor_init());
    TEST_ASSERT_FALSE(open);
    part[LAST].corrupt = false;
    TEST_ASSERT_EQUAL(HAL_OK, sensor_wake());
    expect(HAL_OK, 0, 0);
    TEST_ASSERT_EQUAL(HAL_OK, sensor_power_down());
    TEST_ASSERT_FALSE(open);
    part[0].angle = 960;
    expect(HAL_ERR_IO, 0, 0);
    TEST_ASSERT_EQUAL(HAL_OK, sensor_wake());
    expect(HAL_OK, 0, 0);
}

static void recover_without_waiting_in_input_loop(void)
{
    reset();
    TEST_ASSERT_EQUAL(HAL_OK, sensor_power_down());
    sensor_start_t start = {0};
    hal_status_t rc = HAL_ERR_BUSY;
    for (unsigned retry = 0; retry < 2; ++retry) {
        part[LAST].corrupt = retry == 0;
        uint32_t begin = hal_timer_get_ms();
        TEST_ASSERT_FALSE(sensor_start_poll(&start, &rc));
        mock_hal_advance_time_ms(6);
        TEST_ASSERT_FALSE(sensor_start_poll(&start, &rc));
        TEST_ASSERT_FALSE(open);
        mock_hal_advance_time_ms(1);
        TEST_ASSERT_TRUE(sensor_start_poll(&start, &rc));
        TEST_ASSERT_EQUAL(retry == 0 ? HAL_ERR_IO : HAL_OK, rc);
        TEST_ASSERT_EQUAL(retry != 0, open);
        TEST_ASSERT_EQUAL(begin + 7, hal_timer_get_ms());
    }
    expect(HAL_OK, 0, 0);
}

static void hold_wrap_and_reverse(void)
{
    reset();
    part[0].angle = 5700;
    part[1].angle = 60;
    expect(HAL_OK, 0, 0);
    part[0].angle = 60;
    part[1].angle = 5700;
    expect(HAL_OK, 5, -5);
    for (int i = 0; i < 64; ++i) expect(HAL_OK, 0, 0);
    part[0].angle = 5700;
    part[1].angle = 60;
    expect(HAL_OK, -5, 5);
    part[0].angle = 5760;
    part[1].angle = 0;
    expect(HAL_OK, 2, -2);
    part[0].angle = 0;
    expect(HAL_OK, 0, 0);
}

static void slow_travel_and_reversal(void)
{
    reset();
    expect(HAL_OK, 0, 0);
    for (int i = 1; i <= 23; ++i) {
        part[0].angle = i;
        expect(HAL_OK, 0, 0);
    }
    part[0].angle = 0;
    expect(HAL_OK, 0, 0);
    for (int i = 1; i <= 2 * 5760; ++i) {
        part[0].angle = i % 5760;
        part[1].angle = 5760 - (i % 5760);
        sensor_reading_t reading;
        TEST_ASSERT_EQUAL(HAL_OK, sensor_read(&reading));
        TEST_ASSERT_EQUAL(i % 24 ? 0 : X_SIGN, reading.dx);
        TEST_ASSERT_EQUAL(i % 24 || !LAST ? 0 : -Y_SIGN, reading.dy);
    }
}

static void corrupt_and_discontinuous_frames(void)
{
    reset();
    expect(HAL_OK, 0, 0);
    fake_t *p = &part[LAST];
    p->freeze = true;
    part[0].angle = 240;
    expect(HAL_ERR_TIMEOUT, 0, 0);
    p->freeze = false;
    expect(HAL_OK, 0, 0);
    p->sequence = (p->sequence + 1) % 8;
    part[0].angle = 360;
    expect(HAL_ERR_TIMEOUT, 0, 0);
    expect(HAL_OK, 0, 0);
    part[0].angle = 480;
    p->fail_read = true;
    expect(HAL_ERR_TIMEOUT, 0, 0);
    p->fail_read = false;
    expect(HAL_OK, 0, 0);
    part[0].angle = 720;
    p->fail_start = true;
    expect(HAL_ERR_IO, 0, 0);
    p->fail_start = false;
    expect(HAL_OK, 0, 0);
    p->angle += 1930;
    expect(HAL_ERR_REJECTED, 0, 0);
    expect(HAL_OK, 0, 0);
    part[0].angle += 240;
    mock_hal_advance_time_ms(13);
    expect(HAL_OK, 0, 0);
    mock_hal_set_time_ms(UINT32_MAX - 5);
    expect(HAL_OK, 0, 0);
    part[0].angle += 240;
    mock_hal_advance_time_ms(4);
    expect(HAL_OK, 10, 0);
}

static void untrustworthy_fields(void)
{
    reset();
    fake_t *p = &part[LAST];
    p->x = 4095;
    expect(HAL_ERR_REJECTED, 0, 0);
    p->x = p->y = INT16_MIN;
    expect(HAL_ERR_REJECTED, 0, 0);
    p->x = 0;
    p->y = 4096;
    expect(HAL_OK, 0, 0);
    p->angle = 5761;
    expect(HAL_ERR_IO, 0, 0);
    p->angle = 720;
    p->status = 0;
    expect(HAL_ERR_IO, 0, 0);
    p->status = 0x11;
    expect(HAL_ERR_IO, 0, 0);
    p->status = 3;
    expect(HAL_ERR_IO, 0, 0);
    p->status = 1;
    for (int bit = 1; bit <= 8; bit *= 2) {
        p->device = bit;
        expect(HAL_ERR_IO, 0, 0);
    }
    p->device = 0;
    expect(HAL_OK, 0, 0);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(identities_and_gate);
    RUN_TEST(recover_without_waiting_in_input_loop);
    RUN_TEST(hold_wrap_and_reverse);
    RUN_TEST(slow_travel_and_reversal);
    RUN_TEST(corrupt_and_discontinuous_frames);
    RUN_TEST(untrustworthy_fields);
    return UNITY_END();
}
