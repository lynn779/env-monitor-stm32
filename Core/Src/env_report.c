#include "env_report.h"
#include <stdio.h>
#include <string.h>

const char csv_header[] =
    "ms,seq,sht_ok,age_ms,temp_C,rh_pct,lx,mode,T_C,pwm_pct,status,"
    "sht_err,crc_err,bh_err,oled_err,drop,reject,bus_timeout,bus_reset,bus_reset_err,uart_err,"
    "bus_max_ms,page_max_ms,pixels_B,refresh_ms,refresh_max_ms,heap_min_B,"
    "ctrl_B,sensor_B,display_B,uart_B,sht_hex,bh_hex,oled_hex\r\n";

typedef struct {
    char temp[8], rh[8], threshold[8], light[8], age[12];
    const char *mode, *status;
} Values;

static void decimal(char buf[8], int value)
{
    unsigned magnitude = (unsigned)(value < 0 ? -value : value);
    snprintf(buf, 8, "%s%u.%u", value < 0 ? "-" : "", magnitude / 10, magnitude % 10);
}

static void format(const EnvState *s, Values *v)
{
    const EnvControl *c = &s->control;
    v->mode = c->automatic ? "AUTO" : "MAN";
    if (!s->attempted) v->status = "WAIT SHT";
    else if (!c->has_sample) v->status = s->ever_valid ? "SHT EXPIRED" : "SHT ERROR";
    else if (!s->sht_ok) v->status = "SHT BAD HOLD";
    else if (!c->ready) v->status = "SHT 1/2";
    else if (s->latest.light == LIGHT_MISSING) v->status = "BH ERROR";
    else v->status = "OK";

    decimal(v->threshold, c->threshold10);
    if (c->has_sample) {
        decimal(v->temp, c->last_temp10);
        decimal(v->rh, s->rh10);
    } else {
        strcpy(v->temp, "--");
        strcpy(v->rh, "--");
    }
    if (s->ever_valid)
        snprintf(v->age, sizeof v->age, "%lu", (unsigned long)(s->now_ms - c->valid_at_ms));
    else strcpy(v->age, "--");
    if (s->latest.light == LIGHT_OK)
        snprintf(v->light, sizeof v->light, "%u", (unsigned)s->latest.lux);
    else strcpy(v->light, s->latest.light == LIGHT_SAT ? "SAT" : "--");
}

void env_screen(const EnvState *s, char rows[8][17])
{
    Values v;
    format(s, &v);
    snprintf(rows[0], 17, "%s", v.status);
    snprintf(rows[1], 17, "%s PWM %u%%", v.mode, (unsigned)s->pwm);
    snprintf(rows[2], 17, "Temp  %s C", v.temp);
    snprintf(rows[3], 17, "RH    %s %%", v.rh);
    snprintf(rows[4], 17, "Light %s lx", v.light);
    snprintf(rows[5], 17, "Set   %s C", v.threshold);
    snprintf(rows[6], 17, "Age %sms", v.age);
    snprintf(rows[7], 17, "S:%02X L:%02X", (unsigned)s->latest.sht_addr,
             (unsigned)s->latest.light_addr);
    for (unsigned p = 0; p < 8; ++p) {
        size_t len = strlen(rows[p]);
        memset(rows[p] + len, ' ', 16 - len);
        rows[p][16] = 0;
    }
}

#define UL(x) ((unsigned long)(x))
int env_csv(const EnvState *s, const Diagnostics *d, char line[CSV_SIZE])
{
    Values v;
    const EnvSample *e = &s->latest;
    format(s, &v);
    return snprintf(line, CSV_SIZE,
        "%lu,%lu,%u,%s,%s,%s,%s,%s,%s,%u,%s,"
        "%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,"
        "%lu,%lu,%u,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%02X,%02X,%02X\r\n",
        UL(s->now_ms), UL(e->seq), (unsigned)s->sht_ok, v.age, v.temp, v.rh,
        v.light, v.mode, v.threshold, (unsigned)s->pwm, v.status,
        UL(e->sht_errors), UL(e->crc_errors), UL(e->light_errors), UL(d->display.errors),
        UL(d->dropped), UL(s->rejected), UL(d->bus.timeouts), UL(d->bus.resets),
        UL(d->bus.reset_errors), UL(d->uart_errors), UL(d->bus.max_ms), UL(d->bus.page_max_ms),
        (unsigned)d->display.bytes, UL(d->display.refresh_ms), UL(d->display.max_refresh_ms),
        UL(d->heap_min), UL(d->stack_free[0]), UL(d->stack_free[1]),
        UL(d->stack_free[2]), UL(d->stack_free[3]), (unsigned)e->sht_addr,
        (unsigned)e->light_addr, (unsigned)d->display.addr);
}
