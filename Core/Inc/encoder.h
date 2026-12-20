/* TIM4 quadrature input. Confirm direction and counts per detent on hardware. */
#ifndef ENCODER_H
#define ENCODER_H

#include "main.h"
#include <stdint.h>

void Encoder_Init(void);           /* 启动 TIM4 编码器计数 */
int32_t Encoder_TakeDelta(void);   /* Signed detents since the previous poll. */
uint8_t Encoder_KeyPressed(void);  /* One event on debounced short release. */

#endif
