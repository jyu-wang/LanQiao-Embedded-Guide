/**
 * @file    bsp_adc.h
 * @brief   板载电位器 R37(PB15/ADC2_IN15)、R38(PB12/ADC1_IN11) 与多通道 ADC 读取
 */
#ifndef __BSP_ADC_H
#define __BSP_ADC_H

#include "main.h"

/**
 * @brief  单次触发读取已配置好单通道的 ADC 电压值（单位：V）
 */
float ADC_Read_Voltage(ADC_HandleTypeDef *hadc);

/**
 * @brief  连续采样 times 次取平均电压（抑制电位器抖动）
 */
float ADC_Read_Avg(ADC_HandleTypeDef *hadc, uint8_t times);

/**
 * @brief  在同一 ADC 外设上动态切换通道并读取电压（如第 13 届国赛 PA4/PA5）
 */
float ADC_Read_Channel(ADC_HandleTypeDef *hadc, uint32_t channel);

#endif
