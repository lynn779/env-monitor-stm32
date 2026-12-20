#ifndef ENV_STATE_H
#define ENV_STATE_H
#include "env_logic.h"

typedef enum { LIGHT_MISSING, LIGHT_OK, LIGHT_SAT } LightStatus;
typedef struct {
    uint32_t seq, at_ms;
    uint32_t sht_errors, crc_errors, light_errors;
    EnvReading reading;
    uint16_t lux;
    LightStatus light;
    bool sht_attempt, sht_ok;
    uint8_t sht_addr, light_addr;
} EnvSample;

typedef struct {
    EnvControl control;
    EnvSample latest;
    uint32_t now_ms, rejected;
    uint16_t rh10;
    uint8_t pwm;
    bool seen, sht_ok, attempted, ever_valid;
} EnvState;

/* Call only in the control task. Each event contains a new light attempt,
   every other event also contains a new SHT attempt. */
void env_accept(EnvState *s, const EnvSample *event, uint32_t now, bool backlog);
uint8_t env_step(EnvState *s, uint32_t now, bool toggle, int32_t detents);
#endif
