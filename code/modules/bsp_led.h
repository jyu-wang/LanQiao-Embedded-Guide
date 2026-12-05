/**
 * @file    bsp_led.h
 * @brief   CT117E-M4 板载 8 位 LED 驱动（PC8–PC15 + PD2 锁存器）
 */
#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "main.h"

/**
 * @brief  一次性刷新 LD1–LD8 亮灭状态
 * @param  dsLED 8位掩码，bit0=LD1 ... bit7=LD8（1亮0灭）
 */
void LED_Disp(uint8_t dsLED);

#endif
