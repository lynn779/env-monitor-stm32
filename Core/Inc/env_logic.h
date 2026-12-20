#ifndef ENV_LOGIC_H
#define ENV_LOGIC_H
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    int16_t temp10;       /* tenths of deg C */
    uint16_t rh10;        /* tenths of %RH */
} EnvReading;

typedef struct {
    uint32_t valid_at_ms;
    int16_t last_temp10;
    int16_t threshold10;
    uint8_t min_pct;
    uint8_t manual_pct;
    uint8_t level;
    uint8_t good_count;
    bool automatic;
    bool has_sample;
    bool ready;
} EnvControl;

/* Single owner (control task). Call observe once per completed sample attempt.
   All timestamps are monotonic uint32_t milliseconds, including across wrap. */
uint8_t env_crc8(const uint8_t *p, uint8_t n);
bool env_decode_sht3x(const uint8_t frame[6], EnvReading *out);
/* BH1750 continuous H resolution (0x10), default MTreg=69, big endian.
   Only pass complete successful reads. Full scale is treated as saturated. */
bool env_bh1750_lux(const uint8_t data[2], uint16_t *lux);
bool env_init(EnvControl *c, uint8_t min_pct);
void env_mode(EnvControl *c, bool automatic);
void env_turn(EnvControl *c, int32_t detents);
void env_observe(EnvControl *c, bool valid, int16_t temp10, uint32_t sample_ms);
uint8_t env_output(EnvControl *c, uint32_t now_ms);
#endif
