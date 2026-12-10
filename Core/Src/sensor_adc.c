/**
 * sensor_adc.c  ADC 采集驱动，用法见 sensor_adc.h
 */
#include "sensor_adc.h"
#include "adc.h"

#define ADC_CH_NUM   2       /* 一轮转几个通道，要和 CubeMX 里 Number Of Conversion 一致 */
#define VREF_MV      3300    /* ADC 参考电压按 3.3V 算（C8T6 的 VREF+ 接在 VDDA 上） */
#define ADC_FULL     4095    /* 12 位 ADC 的最大读数 */

/* 温度换算参数，取 DS5319 第 78 页 Table 50 的典型值：
 * 25°C 时传感器输出 V25 = 1.43V，温度每升 1°C 电压降 4.3mV（Avg_Slope）。
 * 典型值每颗芯片有偏差（V25 范围 1.34~1.52V），所以读数可能和室温差几度，正常。 */
#define TS_V25_MV        1430
#define TS_SLOPE_UV      4300   /* 4.3mV = 4300µV，用整数算避免浮点 */

/* DMA 往这里写，CPU 从这里读。加 volatile：告诉编译器这块内存会被 CPU 以外的东西改，
 * 每次都要真的去内存读，不能拿寄存器里的旧值糊弄 */
static volatile uint16_t s_adc_buf[ADC_CH_NUM];

HAL_StatusTypeDef SensorADC_Init(void)
{
    /* F1 的 ADC 上电后要先自校准一次，消除芯片内部的偏差，不做读数会偏 */
    if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK)
        return HAL_ERROR;

    /* 启动“转换 + DMA 搬运”，之后硬件自己一直循环，不用再管 */
    return HAL_ADC_Start_DMA(&hadc1, (uint32_t *)s_adc_buf, ADC_CH_NUM);
}

uint16_t SensorADC_GetLightRaw(void)
{
    return s_adc_buf[0];             /* Rank1 = 通道1 = PA1 */
}

uint16_t SensorADC_GetLightMv(void)
{
    return (uint16_t)((uint32_t)s_adc_buf[0] * VREF_MV / ADC_FULL);
}

uint8_t SensorADC_GetLightPercent(void)
{
    /* 这个模块越暗 AO 电压越高（实测：遮光约 4089，手电照约 70），
     * 所以反过来算：亮度% = (4095 - 读数) × 100 / 4095 */
    return (uint8_t)((uint32_t)(ADC_FULL - s_adc_buf[0]) * 100 / ADC_FULL);
}

int16_t SensorADC_GetChipTemp10(void)
{
    /* 1. 读数换成电压：mV = 读数 × 3300 / 4095 */
    int32_t mv = (int32_t)s_adc_buf[1] * VREF_MV / ADC_FULL;   /* Rank2 = 温度传感器 */

    /* 2. 手册公式：温度 = (V25 - Vsense) / Avg_Slope + 25
     *    换成 0.1°C、整数：(1430 - mv) × 10000 / 4300 + 250
     *    例：mv = 1400 → (30 × 10000) / 4300 = 69 → 69 + 250 = 319 → 31.9°C */
    return (int16_t)((TS_V25_MV - mv) * 10000 / TS_SLOPE_UV + 250);
}
