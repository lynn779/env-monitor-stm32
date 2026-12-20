#ifndef ENV_BUS_H
#define ENV_BUS_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t timeouts, resets, reset_errors, max_ms, page_max_ms;
} BusStats;

void Bus_Init(void);
BusStats Bus_Stats(void);
/* All callers use unshifted 7-bit addresses. */
bool Bus_Send(uint8_t addr, const uint8_t *bytes, uint16_t n);
bool Bus_Read(uint8_t addr, uint8_t *bytes, uint16_t n);
bool Bus_Oled(uint8_t addr, const uint8_t *cmd, uint16_t n,
              const uint8_t *pixels, uint16_t width);
#endif
