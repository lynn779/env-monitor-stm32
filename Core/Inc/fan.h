/**
 * fan.h  风扇驱动（TB6612FNG A 路，TIM3_CH1 PWM）
 *
 * 接线：PWMA→PA6(TIM3_CH1)  AIN1→PB0(FAN_IN1)  AIN2→PB1(FAN_IN2)
 *       STBY→3.3V  VCC→3.3V  VM→5V  GND→GND  AO1/AO2→风扇两根线
 */
#ifndef __FAN_H
#define __FAN_H

#include "main.h"      /* HAL 库 + CubeMX 生成的 FAN_IN1_Pin 等引脚名 */

void    Fan_Init(void);                 /* 定方向为正转、启动 PWM，此时转速 0 */
void    Fan_SetPercent(uint8_t percent);/* 设转速 0~100（%） */
uint8_t Fan_GetPercent(void);           /* 读当前设定的转速 */

#endif
