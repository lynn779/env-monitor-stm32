#include "fan.h"
#include "tim.h"

static uint8_t applied;

void Fan_EmergencyOff(void)
{
    /* Also callable before HAL init, from a fault handler or with IRQs masked. */
    if (__HAL_RCC_TIM3_IS_CLK_ENABLED()) {
        TIM3->CCR1 = 0;
        TIM3->EGR = TIM_EGR_UG;
    }
    applied = 0;
}

void Fan_Init(void)
{
    Fan_EmergencyOff();
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK) Error_Handler();
}

void Fan_SetPercent(uint8_t percent)
{
    uint32_t period = __HAL_TIM_GET_AUTORELOAD(&htim3) + 1u;
    if (percent > 100u) percent = 100u;
    if (percent && percent < PWM_MIN_PERCENT) percent = PWM_MIN_PERCENT;
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, percent * period / 100u);
    applied = percent;
}

uint8_t Fan_GetPercent(void)
{
    return applied;
}
