#ifndef FAN_H
#define FAN_H
#include "main.h"

/* LED demo only. Both direction outputs remain low. */
#define PWM_MIN_PERCENT 30u
#if PWM_MIN_PERCENT < 1 || PWM_MIN_PERCENT >= 60
#error Invalid low PWM level
#endif

void Fan_Init(void);
void Fan_SetPercent(uint8_t percent);
uint8_t Fan_GetPercent(void);
void Fan_EmergencyOff(void);
#endif
