/* Host-only hardware model. Never linked into the target. */
#include "env_report.h"
#include "env_sensors.h"
#include "oled.h"
#include "encoder.h"
#include "fan.h"
#include "tim.h"
#include "i2c.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

TIM_HandleTypeDef htim3, htim4;
I2C_HandleTypeDef hi2c2;
static uint32_t now;
static int locked, pages, power, starts, expected_width;
static uint8_t key = 1;
static bool screen, corrupt, partial, bh_lost, stuck, fail_page, fail_reset;
static uint16_t raw = 120;

uint32_t osKernelGetTickCount(void) { return now; }
uint32_t HAL_GetTick(void) { return now; }
void osDelay(uint32_t ms) { assert(!locked); now += ms; }
void Error_Handler(void) { abort(); }
uint8_t HAL_GPIO_ReadPin(int port, int pin) { assert(port && pin); return key; }
int xSemaphoreTake(int *p, unsigned timeout)
{
    assert(p && !locked && timeout <= 60);
    return locked = 1;
}
int xSemaphoreGive(int *p)
{
    assert(p && locked && !expected_width);
    locked = 0;
    return 1;
}
HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef *h)
{
    assert(locked);
    h->error = 0;
    return fail_reset ? HAL_ERROR : HAL_OK;
}
HAL_StatusTypeDef HAL_I2C_DeInit(I2C_HandleTypeDef *h)
{
    assert(locked && h == &hi2c2);
    return HAL_OK;
}
static HAL_StatusTypeDef nack(I2C_HandleTypeDef *h)
{
    h->error = HAL_I2C_ERROR_AF;
    return HAL_ERROR;
}
HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *h, uint16_t a,
                                         uint8_t *b, uint16_t n, uint32_t ms)
{
    assert(locked && ms <= 30);
    h->error = 0;
    if (stuck) return HAL_BUSY;
    if (a == 0x46 || a == 0x88) return nack(h);
    if (a == 0x8a) {
        assert(n == 2 && b[0] == 0x24 && !b[1]);
    } else {
        assert(a == 0xb8 && n == 1);
        if (bh_lost) return nack(h);
        if (b[0] == 1) ++power;
        else { assert(b[0] == 0x10 && power > starts); ++starts; }
    }
    return HAL_OK;
}
HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *h, uint16_t a,
                                        uint8_t *b, uint16_t n, uint32_t ms)
{
    assert(locked && ms <= 30);
    h->error = h->XferCount = 0;
    if (a == 0xb8) {
        assert(n == 2 && now >= 200);
        if (bh_lost) return nack(h);
        b[0] = (uint8_t)(raw >> 8);
        b[1] = (uint8_t)raw;
    } else {
        const uint8_t frame[] = {0x66,0x66,0x93,0x80,0,0xa2};
        assert(a == 0x8a && n == 6);
        memcpy(b, frame, 6);
        if (corrupt) b[5] ^= 1;
        if (partial) h->XferCount = 1;
    }
    return HAL_OK;
}
HAL_StatusTypeDef HAL_I2C_Mem_Write(I2C_HandleTypeDef *h, uint16_t a, uint16_t ctrl,
                                    uint16_t size, uint8_t *b, uint16_t n, uint32_t ms)
{
    assert(locked && size == 1 && ms <= 30);
    if (!screen || a != 0x78) return nack(h);
    h->error = 0;
    if (ctrl == 0x40) {
        assert(expected_width == n && n <= 128);
        ++pages;
        expected_width = 0;
        if (fail_page) return HAL_TIMEOUT;
    } else if (n == 6) {
        assert(!ctrl && b[0] == 0x21 && b[3] == 0x22 && b[4] == b[5] && b[5] < 8);
        expected_width = b[2] - b[1] + 1;
    } else assert(!ctrl && b[0] == 0xae);
    return HAL_OK;
}

static void sensor_test(void)
{
    EnvSample e = {0};
    Sensors_Poll(&e);
    assert(now == 220 && e.sht_ok && e.sht_attempt && e.reading.temp10 == 250);
    assert(e.lux == 100 && e.light == LIGHT_OK && e.sht_addr == 0x45 && e.light_addr == 0x5c);
    raw = 65535;
    Sensors_Poll(&e);
    assert(!e.sht_attempt && e.light == LIGHT_SAT && now == 220);
    raw = 0;
    corrupt = true;
    Sensors_Poll(&e);
    assert(!e.sht_ok && e.crc_errors == 1 && e.light == LIGHT_OK && e.lux == 0);
    assert(starts == 1 && power == 1 && now == 240);
    corrupt = false;
    bh_lost = true;
    Sensors_Poll(&e);
    Sensors_Poll(&e);
    assert(e.light_errors == 2 && e.light == LIGHT_MISSING && e.sht_ok);
    bh_lost = false;
    Sensors_Poll(&e);
    assert(starts == 2 && e.light == LIGHT_OK);
    partial = true;
    Sensors_Poll(&e);
    assert(!e.sht_ok && e.sht_errors == 2 && e.crc_errors == 1);
    partial = false;
    fail_reset = stuck = true;
    assert(!Bus_Send(0x44, (const uint8_t *)"a", 1));
    assert(!locked && Bus_Stats().timeouts == 1 && Bus_Stats().resets == 2);
    assert(Bus_Stats().reset_errors == 1);
    fail_reset = stuck = false;
    puts("PASS sensors: alternate addresses, timing, CRC, SAT/0, missing BH, partial RX, busy");
}

static void output_test(void)
{
    Fan_Init();
    assert(!htim3.CCR1);
    Fan_SetPercent(1);
    assert(Fan_GetPercent() == 30 && htim3.CCR1 == 1080);
    Fan_SetPercent(101);
    assert(htim3.CCR1 == 3600);
    Fan_EmergencyOff();
    assert(!htim3.CCR1 && !Fan_GetPercent());
    htim4.CNT = 65534;
    Encoder_Init();
    htim4.CNT = 1;
    assert(Encoder_TakeDelta() == 0);
    htim4.CNT = 2;
    assert(Encoder_TakeDelta() == 1);
    htim4.CNT = 65530;
    assert(Encoder_TakeDelta() == -2);
    key = 0; assert(!Encoder_KeyPressed());
    now += 10; key = 1; assert(!Encoder_KeyPressed());
    now += 10; key = 0; assert(!Encoder_KeyPressed());
    now += 20; assert(!Encoder_KeyPressed());
    now += 50; key = 1; assert(!Encoder_KeyPressed());
    now += 20; assert(Encoder_KeyPressed() && !Encoder_KeyPressed());
    key = 0; assert(!Encoder_KeyPressed());
    now += 20; assert(!Encoder_KeyPressed());
    now += 900; key = 1; assert(!Encoder_KeyPressed());
    now += 20; assert(!Encoder_KeyPressed());
    puts("PASS TIM model: PWM, fault stop, detents, reversal, rollover, bounce, long press");
}

static unsigned commas(const char *s)
{
    unsigned n = 0;
    while (*s) if (*s++ == ',') ++n;
    return n;
}

static void state_test(void)
{
    EnvState s = {0};
    EnvSample e = {0};
    char rows[8][17], line[CSV_SIZE];
    Diagnostics d = {0};
    assert(!env_init(&s.control, 60) && !env_init(&s.control, 0));
    env_turn(&s.control, 1);
    assert(!env_output(&s.control, 0));
    assert(env_init(&s.control, 30));
    assert(!env_step(&s, 0, true, 0));
    e.seq = UINT32_MAX;
    e.sht_attempt = e.sht_ok = true;
    e.reading.temp10 = 320;
    e.reading.rh10 = 500;
    env_accept(&s, &e, 0, false);
    ++e.seq; e.sht_attempt = false;
    env_accept(&s, &e, 0, false);
    assert(s.control.good_count == 1 && !env_step(&s, 0, false, 0));
    e.seq = 2; e.sht_attempt = true;
    env_accept(&s, &e, 0, false);
    assert(s.control.good_count == 1 && !s.control.ready);
    env_accept(&s, &e, 0, false);
    --e.seq; env_accept(&s, &e, 0, false);
    e.seq = 3; env_accept(&s, &e, 0, true);
    e.seq = 4; env_accept(&s, &e, 251, false);
    assert(!s.control.good_count && s.rejected == 5);
    e.seq = 5; e.at_ms = 1000;
    env_accept(&s, &e, 1000, false);
    assert(!env_step(&s, 1000, false, 0));
    ++e.seq; e.at_ms = 2000; env_accept(&s, &e, 2000, false);
    assert(env_step(&s, 2000, false, 0) == 100);
    ++e.seq; e.at_ms = 3000; e.sht_ok = false;
    e.reading.temp10 = -1; e.reading.rh10 = 1000;
    env_accept(&s, &e, 3000, false);
    assert(env_step(&s, 4999, false, 0) == 100);
    assert(env_csv(&s, &d, line) > 0 && commas(line) == commas(csv_header));
    assert(strstr(line, "0,2999,32.0,50.0,--,AUTO,28.0,100,SHT BAD HOLD"));
    printf("sim %s", csv_header);
    printf("sim %s", line);
    assert(!env_step(&s, 5000, false, 0));
    env_screen(&s, rows);
    assert(strstr(rows[0], "EXPIRED") && strstr(rows[2], "--"));
    env_csv(&s, &d, line); printf("sim %s", line);
    e.sht_ok = true;
    for (unsigned i = 1; i <= 2; ++i) {
        ++e.seq; e.at_ms = 5000 + i * 1000;
        e.reading.temp10 = 320;
        env_accept(&s, &e, e.at_ms, false);
        assert(env_step(&s, e.at_ms, false, 0) == (i == 1 ? 0 : 100));
        env_csv(&s, &d, line); printf("sim %s", line);
    }
    assert(!env_step(&s, 7010, true, 1));
    assert(env_step(&s, 7020, false, 1) == 30 && env_step(&s, 11000, false, 0) == 30);
    ++e.seq; e.at_ms = 12000; e.reading.temp10 = -1;
    env_accept(&s, &e, e.at_ms, false);
    env_step(&s, 12000, false, 0);
    env_screen(&s, rows);
    assert(strstr(rows[2], "-0.1 C") && strstr(rows[3], "100.0 %"));
    for (int p = 0; p < 8; ++p) assert(strlen(rows[p]) == 16);
    puts("PASS sequence, gaps, stale/backlog, age, expiry, recovery, negative temperature, CSV");
}

static void display_test(void)
{
    EnvState s = {0};
    char rows[8][17];
    assert(OLED_Init() == HAL_ERROR && !locked);
    screen = true;
    assert(OLED_Init() == HAL_OK);
    assert(env_init(&s.control, 30));
    env_screen(&s, rows);
    for (int p = 0; p < 8; ++p) OLED_ShowString(0, p, rows[p]);
    assert(OLED_Refresh() == HAL_OK && OLED_Payload() == 1024 && pages == 8);
    assert(OLED_Refresh() == HAL_OK && OLED_Payload() == 0);
    for (int i = 0; i < 2; ++i) {
        env_step(&s, 0, false, 1);
        env_screen(&s, rows);
        for (int p = 0; p < 8; ++p) OLED_ShowString(0, p, rows[p]);
        assert(OLED_Refresh() == HAL_OK && OLED_Payload() == (i ? 8 : 24));
    }
    fail_page = true;
    OLED_ShowString(0, 2, "test");
    assert(OLED_Refresh() == HAL_ERROR && !locked);
    fail_page = false;
    assert(OLED_Init() == HAL_OK && OLED_Refresh() == HAL_OK && OLED_Payload() == 1024);
    puts("PASS OLED model: missing, full 1024 B, unchanged 0 B, PWM 0->30 24 B, 30->35 8 B, recovery");
}
int main(void)
{
    Bus_Init();
    sensor_test();
    output_test();
    state_test();
    display_test();
    return 0;
}
