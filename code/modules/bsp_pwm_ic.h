/**
 * @file    bsp_pwm_ic.h
 * @brief   80MHz/80=1MHz 基准下的 PWM 动态调节与双路输入捕获测频模块
 */
#ifndef __BSP_PWM_IC_H
#define __BSP_PWM_IC_H

#include "main.h"

typedef struct {
    uint32_t cap1;
    uint32_t cap2;
    uint8_t  state;
    uint32_t freq_hz;
    uint32_t last_tick;
} IC_Channel_t;

extern volatile IC_Channel_t g_ic_tim2; /* 典型：PA15 / TIM2_CH1 (32位定时器) */
extern volatile IC_Channel_t g_ic_tim3; /* 典型：PB4  / TIM3_CH1 (16位定时器) */

/**
 * @brief  在 1MHz 计数基准下动态调整 PWM 频率与占空比
 * @param  freq_hz 目标频率（Hz），建议 >= 20Hz
 * @param  duty    目标占空比（0~100）
 */
void PWM_Set(TIM_HandleTypeDef *htim, uint32_t channel, uint32_t freq_hz, uint8_t duty);

/**
 * @brief  在 HAL_TIM_IC_CaptureCallback 中调用的通用捕获处理
 */
void IC_Capture_Handler(TIM_HandleTypeDef *htim);

/**
 * @brief  低频超时清零保护（例如超过 1000ms 未捕获到上升沿则频率归 0）
 */
uint32_t IC_Get_Freq(volatile IC_Channel_t *ch, uint32_t timeout_ms);

#endif
