#include "env_sensors.h"
#include "env_bus.h"
#include "cmsis_os.h"

static bool read_sht(EnvSample *s)
{
    static const uint8_t measure[] = {0x24, 0x00};
    uint8_t frame[6];
    if (!s->sht_addr) {
        if (Bus_Send(0x44, measure, 2)) s->sht_addr = 0x44;
        else if (Bus_Send(0x45, measure, 2)) s->sht_addr = 0x45;
        else return false;
    } else if (!Bus_Send(s->sht_addr, measure, 2)) {
        s->sht_addr = 0;
        return false;
    }

    osDelay(20); /* 15 ms max at 3.3 V. No bus mutex held. */
    if (!Bus_Read(s->sht_addr, frame, sizeof frame)) {
        s->sht_addr = 0;
        return false;
    }
    if (!env_decode_sht3x(frame, &s->reading)) {
        ++s->crc_errors;
        return false;
    }
    return true;
}

static bool start_light(uint8_t address)
{
    const uint8_t power = 0x01, continuous = 0x10;
    return Bus_Send(address, &power, 1) && Bus_Send(address, &continuous, 1);
}

static LightStatus read_light(EnvSample *s)
{
    uint8_t bytes[2];
    if (!s->light_addr) {
        if (start_light(0x23)) s->light_addr = 0x23;
        else if (start_light(0x5c)) s->light_addr = 0x5c;
        else return LIGHT_MISSING;
        osDelay(200); /* First conversion only, default MTreg = 69. */
    }
    if (!Bus_Read(s->light_addr, bytes, sizeof bytes)) {
        s->light_addr = 0;
        return LIGHT_MISSING;
    }
    return env_bh1750_lux(bytes, &s->lux) ? LIGHT_OK : LIGHT_SAT;
}

void Sensors_Poll(EnvSample *s)
{
    ++s->seq;
    s->light = read_light(s);
    if (s->light == LIGHT_MISSING) ++s->light_errors;
    s->sht_attempt = (s->seq & 1u) != 0;
    if (s->sht_attempt) {
        s->sht_ok = read_sht(s);
        if (!s->sht_ok) ++s->sht_errors;
    }
    s->at_ms = osKernelGetTickCount();
}
