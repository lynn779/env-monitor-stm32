/**
 * sensor_adc.h  ADC 采集驱动：光敏 + 芯片内部温度
 *
 * 接线：光敏模块 AO-PA1(ADC1_IN1)  VCC-3.3V  GND-G   DO 不接
 * 原理：ADC1 扫描+连续模式，一轮按顺序转 2 个通道：
 *       Rank1 = 通道1（PA1 光敏电压），Rank2 = 通道16（片内温度传感器）。
 *       DMA 循环模式把结果依次搬进 s_adc_buf[0]、s_adc_buf[1]，搬完从头再来。
 *       CPU 不用等转换，随时读数组就是最新值。
 */
#ifndef SENSOR_ADC_H
#define SENSOR_ADC_H

#include "main.h"
#include <stdint.h>

HAL_StatusTypeDef SensorADC_Init(void); /* 校准 ADC 并启动 DMA 循环采集；返回 HAL_OK 表示启动成功 */
uint16_t SensorADC_GetLightRaw(void);   /* 光敏原始值 0~4095（0 对应 0V，4095 对应 3.3V） */
uint16_t SensorADC_GetLightMv(void);    /* 光敏 AO 脚电压，单位 mV */
uint8_t  SensorADC_GetLightPercent(void);/* 亮度 0~100%：越亮越大 */
int16_t  SensorADC_GetChipTemp10(void); /* 芯片温度，单位 0.1°C（312 表示 31.2°C） */

#endif /* SENSOR_ADC_H */
