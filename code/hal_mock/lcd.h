/**
 * @file    lcd.h
 * @brief   仅用于本地离线静态检查的蓝桥杯官方 LCD 驱动最小接口桩。
 *          真实工程请使用官方资源包中的 lcd.h / lcd.c / fonts.h。
 */
#ifndef __HAL_MOCK_LCD_H
#define __HAL_MOCK_LCD_H

#include <stdint.h>

#define White 0xFFFFU
#define Black 0x0000U
#define Blue  0x001FU
#define Red   0xF800U
#define Green 0x07E0U

#define Line0 0U
#define Line1 24U
#define Line2 48U
#define Line3 72U
#define Line4 96U
#define Line5 120U
#define Line6 144U
#define Line7 168U
#define Line8 192U
#define Line9 216U

void LCD_Init(void);
void LCD_Clear(uint16_t Color);
void LCD_SetBackColor(uint16_t Color);
void LCD_SetTextColor(uint16_t Color);
void LCD_DisplayStringLine(uint8_t Line, uint8_t *ptr);

#endif
