/**
 * fan.c  风扇驱动（TB6612FNG A 路）
 *
 * 思路：
 *   1. 方向：AIN1=1、AIN2=0 → 正转；两个都 0 → 停。风扇只需一个方向，Init 里定死。
 *   2. 转速：PWMA 接 TIM3_CH1。TIM3 的计数器 CNT 从 0 数到 ARR(3599) 再回 0，
 *      一圈 3600 个数。CNT < CCR1 时 PA6 输出高，否则输出低。
 *      所以 占空比 = CCR1 / 3600，改 CCR1 就是改转速。
 *   3. 最低启动值：直流电机占空比太小时力气不够，只“嗡嗡”不转。
 *      所以非 0 的请求低于 FAN_MIN_PERCENT 时，抬到这个值。具体数要上板实测。
 */
#include "fan.h"
#include "tim.h"          /* 里面声明了 CubeMX 生成的 htim3 */

#define FAN_PWM_STEPS     3600   /* = ARR + 1，必须和 CubeMX 里 Counter Period 3599 对应 */
#define FAN_MIN_PERCENT   30     /* 最低能转起来的占空比，先猜 30，实测后改 */

static uint8_t s_percent = 0;    /* 记住当前设定值，给 Fan_GetPercent 用 */

void Fan_Init(void)
{
    /* 先把占空比设 0，再开 PWM，保证启动瞬间不会猛转 */
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);

    /* 方向：AIN1 高、AIN2 低 = 正转 */
    HAL_GPIO_WritePin(FAN_IN1_GPIO_Port, FAN_IN1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(FAN_IN2_GPIO_Port, FAN_IN2_Pin, GPIO_PIN_RESET);

    /* CubeMX 只配好了 TIM3，没让它开始输出；这一句才让 PA6 真正出 PWM 波 */
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);

    s_percent = 0;
}

void Fan_SetPercent(uint8_t percent)
{
    uint32_t ccr;

    if (percent > 100) percent = 100;                 /* 防止传错数 */
    if (percent > 0 && percent < FAN_MIN_PERCENT)     /* 太小转不动，抬到最低值 */
        percent = FAN_MIN_PERCENT;

    /* 百分比换算成 CCR1：100% → 3600（比 ARR 大，整个周期都是高电平，全速）
     * 先乘后除，避免整数除法把小数丢掉：30*3600/100 = 1080 */
    ccr = (uint32_t)percent * FAN_PWM_STEPS / 100;
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, ccr);

    s_percent = percent;
}

uint8_t Fan_GetPercent(void)
{
    return s_percent;
}
