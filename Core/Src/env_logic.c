#include "env_logic.h"

#define EXPIRE_MS 3000u
#define MID_PCT 60u
#define MANUAL_STEP 5

uint8_t env_crc8(const uint8_t *p, uint8_t n)
{
    uint8_t crc = 0xffu;
    for (uint8_t i = 0; i < n; ++i) {
        crc ^= p[i];
        for (unsigned bit = 0; bit < 8; ++bit) {
            unsigned next = (unsigned)crc << 1;
            if (crc & 0x80u) next ^= 0x31u;
            crc = (uint8_t)next;
        }
    }
    return crc;
}

bool env_decode_sht3x(const uint8_t frame[6], EnvReading *out)
{
    if (!frame || !out || env_crc8(frame, 2) != frame[2] ||
        env_crc8(frame + 3, 2) != frame[5]) return false;
    uint32_t t = (uint32_t)frame[0] * 256u + frame[1];
    uint32_t h = (uint32_t)frame[3] * 256u + frame[4];
    out->temp10 = (int16_t)((int32_t)((1750u * t + 32767u) / 65535u) - 450);
    out->rh10 = (uint16_t)((1000u * h + 32767u) / 65535u);
    return true;
}

bool env_bh1750_lux(const uint8_t data[2], uint16_t *lux)
{
    if (!data || !lux) return false;
    uint32_t raw = (uint32_t)data[0] * 256u + data[1];
    if (raw == 65535u) return false;
    *lux = (uint16_t)((raw * 5u + 3u) / 6u);
    return true;
}

bool env_init(EnvControl *c, uint8_t min_pct)
{
    EnvControl initial = {0};
    initial.threshold10 = 280;
    *c = initial;
    if (!min_pct || min_pct >= MID_PCT) return false;
    c->min_pct = min_pct;
    return true;
}

void env_mode(EnvControl *c, bool automatic)
{
    if (automatic != c->automatic) {
        c->automatic = automatic;
        c->level = 0;
        c->manual_pct = 0;
    }
}

static int32_t clamp(int32_t v, int32_t lo, int32_t hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

void env_turn(EnvControl *c, int32_t detents)
{
    /* Bound arithmetic even for a corrupt input. */
    int32_t d = clamp(detents, -100, 100);
    if (c->automatic) {
        c->threshold10 = (int16_t)clamp(c->threshold10 + d * 5, 150, 400);
    } else {
        /* Manual levels: off, minimum, minimum + 5, ... , 100. */
        int32_t last = 1 + (100 - c->min_pct + MANUAL_STEP - 1) / MANUAL_STEP;
        int32_t k = c->manual_pct == 100 ? last :
            (c->manual_pct == 0 ? 0 : 1 + (c->manual_pct - c->min_pct) / MANUAL_STEP);
        k = clamp(k + d, 0, last);
        c->manual_pct = (uint8_t)(k == 0 ? 0 :
            clamp(c->min_pct + (k - 1) * MANUAL_STEP, c->min_pct, 100));
    }
}

static void expire(EnvControl *c, uint32_t now)
{
    if (c->has_sample && (uint32_t)(now - c->valid_at_ms) >= EXPIRE_MS) {
        c->ready = false;
        c->has_sample = false;
        c->good_count = 0;
        c->level = 0;
    }
}

void env_observe(EnvControl *c, bool valid, int16_t temp10, uint32_t sample_ms)
{
    expire(c, sample_ms);
    if (!valid) {
        c->good_count = 0;
        return; /* A single bad frame does not erase a still-fresh reading. */
    }
    c->valid_at_ms = sample_ms;
    c->last_temp10 = temp10;
    c->has_sample = true;
    if (c->good_count < 2u) ++c->good_count;
    if (c->good_count >= 2u) c->ready = true;
}

uint8_t env_output(EnvControl *c, uint32_t now_ms)
{
    expire(c, now_ms);
    if (!c->min_pct) return 0;
    if (!c->automatic) return c->manual_pct;
    if (!c->ready) return 0u;
    /* Cross upward at T, T+2, T+4. Descend 1 degree below each edge. */
    int32_t delta = (int32_t)c->last_temp10 - c->threshold10;
    while (c->level < 3 && delta >= 20 * c->level) ++c->level;
    while (c->level > 0 && delta <= 20 * (c->level - 1) - 10) --c->level;
    switch (c->level) {
    case 1: return c->min_pct;
    case 2: return MID_PCT;
    case 3: return 100u;
    default: return 0u;
    }
}
