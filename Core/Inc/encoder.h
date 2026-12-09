/**
 * encoder.h  旋转编码器（EC11 模块）驱动
 *
 * 接线：CLK-PB6(TIM4_CH1)  DT-PB7(TIM4_CH2)  SW-PB5(ENC_SW)  +-3.3V  GND-G
 * 原理：TIM4 设成编码器模式，硬件自己数 A/B 两路的边沿，
 *       顺时针转计数器加、逆时针减。转一格 = 4 个边沿 = 计数器变 4。
 */
#ifndef ENCODER_H
#define ENCODER_H

#include "main.h"
#include <stdint.h>

void Encoder_Init(void);           /* 启动 TIM4 编码器计数 */
int32_t Encoder_GetPos(void);      /* 从上电到现在一共转了多少格（顺时针为正） */
uint8_t Encoder_KeyPressed(void);  /* 按键刚被按下的那一次返回 1，其余返回 0；要经常调用 */

#endif /* ENCODER_H */
