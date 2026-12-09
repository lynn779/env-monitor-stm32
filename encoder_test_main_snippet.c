/* ===== 1. 把 USER CODE BEGIN Includes 到 END Includes 整段换成： ===== */
/* USER CODE BEGIN Includes */
#include "oled.h"
#include "fan.h"
#include "encoder.h"
/* USER CODE END Includes */

/* ===== 2. 把 USER CODE BEGIN 2 到 END 2 整段换成： ===== */
  /* USER CODE BEGIN 2 */
  if (OLED_Init() != HAL_OK) {
    /* 屏幕没应答：PC13 快闪，提示去查接线 */
    while (1) {
      HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
      HAL_Delay(100);
    }
  }

  Fan_Init();                     /* 定方向、启动 PWM，转速从 0 开始 */
  Encoder_Init();                 /* 启动 TIM4 编码器计数 */

  OLED_Clear();
  OLED_ShowString(0, 0, "ENCODER TEST");
  OLED_ShowString(0, 2, "pos:");
  OLED_ShowString(0, 4, "key:");
  /* USER CODE END 2 */

/* ===== 3. 从 while (1) 到 USER CODE END 3 整段换成： ===== */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    static int32_t key_cnt  = 0;
    static int32_t last_pos = -1;   /* 上次显示的值，初值故意和真实值不同，保证第一次会刷新 */
    static int32_t last_key = -1;
    int32_t pos;

    if (Encoder_KeyPressed())
      key_cnt++;

    pos = Encoder_GetPos();

    /* 只在数字变了才刷屏：整屏刷新要发 1024 字节，I2C 上要花几十毫秒，
       每圈都刷会让循环变慢，快速按一下按键可能就漏掉了 */
    if (pos != last_pos || key_cnt != last_key) {
      last_pos = pos;
      last_key = key_cnt;
      OLED_ShowNum(40, 2, pos, 6);
      OLED_ShowNum(40, 4, key_cnt, 6);
      OLED_Refresh();
    }

    HAL_Delay(10);
  }
  /* USER CODE END 3 */
