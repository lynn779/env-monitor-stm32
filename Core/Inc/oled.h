/**
 * oled.h  0.96 寸 128x64 OLED（SSD1306 控制芯片，4 脚 I2C 版）驱动
 *
 * 接线：VCC-3.3V  GND-GND  SCL-PB10  SDA-PB11（I2C2，CubeMX 已配好）
 * 坐标：x = 列 0~127（像素）；page = 页 0~7，每页 8 个像素高。
 *       8x8 字体时一行 16 个字符、共 8 行，第 n 行就是 page = n。
 * 用法：先调 OLED_ShowXxx 往内存缓冲区里画，最后调一次 OLED_Refresh 才真正显示到屏上。
 */
#ifndef OLED_H
#define OLED_H

#include "main.h"
#include <stdint.h>

HAL_StatusTypeDef OLED_Init(void);   /* 初始化屏幕；返回 HAL_OK 表示屏幕应答了 */
void OLED_Clear(void);               /* 清空缓冲区（要 Refresh 后屏幕才变黑） */
HAL_StatusTypeDef OLED_Refresh(void);
uint8_t OLED_Address(void);
uint16_t OLED_Payload(void);
void OLED_ShowChar(uint8_t x, uint8_t page, char c);
void OLED_ShowString(uint8_t x, uint8_t page, const char *s);
void OLED_ShowNum(uint8_t x, uint8_t page, int32_t num, uint8_t width);

#endif /* OLED_H */
