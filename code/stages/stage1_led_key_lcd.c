/**
 * @file    stage1_led_key_lcd.c
 * @brief   阶段一主程序骨架（对应第 4–8 章）：LED 锁存 + 按键短长按 + LCD 多页切换 + 时间片轮询
 */
#include "main.h"
#include "lcd.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include <stdio.h>

static uint8_t  s_ui_page = 0U;      /* 0=DATA, 1=PARA */
static uint8_t  s_para_val = 10U;
static uint8_t  s_led_blink_on = 0U;
static uint32_t s_key_tick = 0U;
static uint32_t s_lcd_tick = 0U;
static uint32_t s_led_tick = 0U;
static char     s_lcd_buf[32];

static void Stage1_Key_Task(void)
{
    Key_Event_t evt = Key_Scan_Task(80U); /* 80 * 10ms = 0.8s 长按 */
    if (evt == KEY_B1_SHORT)
    {
        s_ui_page ^= 1U;
        LCD_Clear(Black); /* 切换大界面时清屏一次，防止残留字符 */
    }
    else if (evt == KEY_B2_SHORT && s_ui_page == 1U)
    {
        if (s_para_val < 90U) s_para_val += 5U;
    }
    else if (evt == KEY_B3_SHORT && s_ui_page == 1U)
    {
        if (s_para_val > 5U) s_para_val -= 5U;
    }
    else if (evt == KEY_B4_LONG)
    {
        s_para_val = 10U;
    }
}

static void Stage1_LCD_Task(void)
{
    if (s_ui_page == 0U)
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        DATA        ");
        sprintf(s_lcd_buf, "     PARA:%u        ", (unsigned int)s_para_val);
        LCD_DisplayStringLine(Line3, (uint8_t *)s_lcd_buf);
    }
    else
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        PARA        ");
        sprintf(s_lcd_buf, "     SET :%u        ", (unsigned int)s_para_val);
        LCD_DisplayStringLine(Line3, (uint8_t *)s_lcd_buf);
    }
}

static void Stage1_LED_Task(void)
{
    uint8_t led_mask = 0x00U;

    /* 业务层每轮重算最终状态：LD1 指示 DATA 页，LD2 在 PARA 页 0.1s 闪烁 */
    if (s_ui_page == 0U)
    {
        led_mask |= 0x01U;
    }
    else
    {
        s_led_blink_on ^= 1U;
        if (s_led_blink_on) led_mask |= 0x02U;
    }
    LED_Disp(led_mask);
}

int stage1_main_demo(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();

    LED_Disp(0x00U);
    LCD_Init();
    LCD_Clear(Black);
    LCD_SetBackColor(Black);
    LCD_SetTextColor(White);

    while (1)
    {
        uint32_t now = HAL_GetTick();
        if (now - s_key_tick >= 10U)  { s_key_tick = now; Stage1_Key_Task(); }
        if (now - s_lcd_tick >= 100U) { s_lcd_tick = now; Stage1_LCD_Task(); }
        if (now - s_led_tick >= 100U) { s_led_tick = now; Stage1_LED_Task(); }
    }
}
