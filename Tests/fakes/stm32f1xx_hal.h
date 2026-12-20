#ifndef FAKE_HAL_H
#define FAKE_HAL_H
#include <stdint.h>

typedef enum { HAL_OK, HAL_ERROR, HAL_BUSY, HAL_TIMEOUT } HAL_StatusTypeDef;
typedef struct { uint16_t XferCount; uint32_t error; } I2C_HandleTypeDef;
typedef struct { uint32_t CCR1, EGR, CNT; } TIM_HandleTypeDef;
#define HAL_I2C_ERROR_TIMEOUT 32
#define HAL_I2C_ERROR_AF 4
#define I2C_MEMADD_SIZE_8BIT 1
#define TIM3 (&htim3)
#define TIM_CHANNEL_1 0
#define TIM_CHANNEL_ALL 1
#define TIM_EGR_UG 1
#define GPIO_PIN_SET 1
#define GPIOB 1
#define GPIO_PIN_5 32
#define __HAL_RCC_TIM3_IS_CLK_ENABLED() 1
#define __HAL_TIM_GET_COUNTER(h) ((h)->CNT)
#define __HAL_TIM_GET_AUTORELOAD(h) 3599
#define __HAL_TIM_SET_COMPARE(h,c,x) ((h)->CCR1 = (x))
#define HAL_TIM_PWM_Start(h,c) HAL_OK
#define HAL_TIM_Encoder_Start(h,c) HAL_OK
uint8_t HAL_GPIO_ReadPin(int port, int pin);
uint32_t HAL_GetTick(void);
#define HAL_I2C_GetError(h) ((h)->error)
HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef *h);
HAL_StatusTypeDef HAL_I2C_DeInit(I2C_HandleTypeDef *h);
HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *,uint16_t,uint8_t *,uint16_t,uint32_t);
HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *,uint16_t,uint8_t *,uint16_t,uint32_t);
HAL_StatusTypeDef HAL_I2C_Mem_Write(I2C_HandleTypeDef *,uint16_t,uint16_t,uint16_t,
                                    uint8_t *,uint16_t,uint32_t);
#endif
