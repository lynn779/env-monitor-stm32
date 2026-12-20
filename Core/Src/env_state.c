#include "env_state.h"

void env_accept(EnvState *s, const EnvSample *e, uint32_t now, bool backlog)
{
    uint32_t gap = e->seq - s->latest.seq;
    /* Unsigned differences handle both sequence and millisecond rollover.
       Never replay history as a burst of fresh successful observations. */
    if (backlog || now - e->at_ms > 250u ||
        (s->seen && (!gap || gap > INT32_MAX ||
                    e->at_ms - s->latest.at_ms > INT32_MAX))) {
        ++s->rejected;
        s->control.good_count = 0;
        s->sht_ok = false;
        return;
    }
    if (s->seen && gap != 1u) {
        ++s->rejected;
        s->control.good_count = 0;
        s->sht_ok = false;
    }
    s->seen = true;
    s->latest = *e;
    if (e->sht_attempt) {
        s->attempted = true;
        s->sht_ok = e->sht_ok;
        env_observe(&s->control, e->sht_ok, e->reading.temp10, e->at_ms);
        if (e->sht_ok) {
            s->ever_valid = true;
            s->rh10 = e->reading.rh10;
        }
    }
}

uint8_t env_step(EnvState *s, uint32_t now, bool toggle, int32_t detents)
{
    s->now_ms = now;
    if (toggle) env_mode(&s->control, !s->control.automatic);
    else if (detents) env_turn(&s->control, detents);
    if (now - s->latest.at_ms >= 1500u) s->latest.light = LIGHT_MISSING;
    s->pwm = env_output(&s->control, now);
    if (!s->control.has_sample) s->sht_ok = false;
    return s->pwm;
}
