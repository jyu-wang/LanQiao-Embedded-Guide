/**
 * @file    stage2_adc_pwm_ic_loop.c
 * @brief   阶段二主程序骨架（对应第 9–11 章）：R37 采样控制 PWM 输出 + 输入捕获自测闭环
 */
#include "main.h"
#include "lcd.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bsp_adc.h"
#include "bsp_pwm_ic.h"
#include <stdio.h>

static float    s_r37_volt = 0.0f;
static uint32_t s_pwm_freq = 2000UL;
static uint8_t  s_pwm_duty = 50U;
static uint32_t s_meas_freq = 0UL;
static uint32_t s_adc_tick = 0U;
static uint32_t s_lcd_tick = 0U;
static char     s_lcd_buf[32];

/* 在实际工程 main.c 中取消注释即可作为 HAL 输入捕获中断回调 */
void stage2_ic_callback(TIM_HandleTypeDef *htim)
{
    IC_Capture_Handler(htim);
}

int stage2_main_demo(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_ADC2_Init();
    MX_TIM2_Init();
    MX_TIM3_Init();

    LED_Disp(0x00U);
    LCD_Init();
    LCD_Clear(Black);
    LCD_SetBackColor(Black);
    LCD_SetTextColor(White);

    /* TIM3_CH1(PA6/PB4) 输出 PWM，TIM2_CH1(PA15) 开启输入捕获中断 */
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);

    while (1)
    {
        uint32_t now = HAL_GetTick();
        if (now - s_adc_tick >= 100U)
        {
            s_adc_tick = now;
            s_r37_volt = ADC_Read_Avg(&hadc2, 4U);
            /* 线性映射：0~3.3V -> 10%~90% 占空比 */
            s_pwm_duty = (uint8_t)(10.0f + (s_r37_volt / 3.3f) * 80.0f);
            PWM_Set(&htim3, TIM_CHANNEL_1, s_pwm_freq, s_pwm_duty);
            s_meas_freq = IC_Get_Freq(&g_ic_tim2, 1000U);
        }

        if (now - s_lcd_tick >= 100U)
        {
            s_lcd_tick = now;
            LCD_DisplayStringLine(Line1, (uint8_t *)"   ADC-PWM-IC LOOP  ");
            sprintf(s_lcd_buf, "  V_R37: %.2f V     ", (double)s_r37_volt);
            LCD_DisplayStringLine(Line3, (uint8_t *)s_lcd_buf);
            sprintf(s_lcd_buf, "  Duty : %u %%       ", (unsigned int)s_pwm_duty);
            LCD_DisplayStringLine(Line4, (uint8_t *)s_lcd_buf);
            sprintf(s_lcd_buf, "  Freq : %lu Hz     ", (unsigned long)s_meas_freq);
            LCD_DisplayStringLine(Line5, (uint8_t *)s_lcd_buf);
        }
    }
}
