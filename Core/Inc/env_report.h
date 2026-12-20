#ifndef ENV_REPORT_H
#define ENV_REPORT_H
#include "env_state.h"
#include "env_bus.h"

typedef struct {
    uint32_t errors, refresh_ms, max_refresh_ms;
    uint16_t bytes;
    uint8_t addr;
} DisplayStats;

typedef struct {
    DisplayStats display;
    BusStats bus;
    uint32_t dropped, uart_errors, heap_min, stack_free[4];
} Diagnostics;

#define CSV_SIZE 448
extern const char csv_header[];
void env_screen(const EnvState *s, char rows[8][17]);
int env_csv(const EnvState *s, const Diagnostics *d, char line[CSV_SIZE]);
#endif
