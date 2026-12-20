/**
 * encoder.c  旋转编码器驱动，用法见 encoder.h
 */
#include "encoder.h"
#include "tim.h"

#define ENC_EDGES_PER_STEP  4      /* 转一格计数器变几：TI1 and TI2 模式一般是 4，实测不对再改 */
#define ENC_DIRECTION       1      /* Change to -1 if confirmed reversed on the bench. */
#define KEY_DEBOUNCE_MS     20     /* 按键电平稳定 20ms 才算数，滤掉触点抖动 */

static uint16_t s_last_cnt = 0;    /* 上次读到的计数器值 */
static int32_t s_remainder;  /* Fractional detent, signed. */

void Encoder_Init(void)
{
    if (HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL) != HAL_OK) Error_Handler();
    s_last_cnt = (uint16_t)__HAL_TIM_GET_COUNTER(&htim4);
}

int32_t Encoder_TakeDelta(void)
{
    uint16_t now = (uint16_t)__HAL_TIM_GET_COUNTER(&htim4);

    /* 计数器是 16 位，0 往下减会变成 65535。
     * 两次读数相减后转成 int16_t：从 0 退到 65535 时差值是 65535，
     * 当成有符号数就是 -1，正好是“往回转了 1 个边沿”。
     * 前提：两次读之间转动不超过 32767 个边沿，手转不可能这么快。 */
    int16_t diff = (int16_t)(now - s_last_cnt);
    s_last_cnt = now;
    s_remainder += diff;
    int32_t steps = s_remainder / ENC_EDGES_PER_STEP;
    s_remainder %= ENC_EDGES_PER_STEP;
    return steps * ENC_DIRECTION;
}

uint8_t Encoder_KeyPressed(void)
{
    static uint32_t pressed_at;
    static uint8_t  stable   = 1;  /* 确认过的电平：1 没按，0 按下（PB5 上拉） */
    static uint8_t  last_raw = 1;  /* 上一次读到的原始电平 */
    static uint32_t t_change = 0;  /* 原始电平最后一次变化的时刻（ms） */

    uint8_t raw = (HAL_GPIO_ReadPin(ENC_SW_GPIO_Port, ENC_SW_Pin) == GPIO_PIN_SET) ? 1 : 0;

    if (raw != last_raw) {         /* 电平变了：重新开始计时 */
        last_raw = raw;
        t_change = HAL_GetTick();
    }

    /* 新电平保持了 20ms 还没变，才承认它 */
    if ((HAL_GetTick() - t_change) >= KEY_DEBOUNCE_MS && raw != stable) {
        stable = raw;
        if (stable == 0) pressed_at = HAL_GetTick();
        else if (HAL_GetTick() - pressed_at < 800u) return 1;
    }
    return 0;
}
