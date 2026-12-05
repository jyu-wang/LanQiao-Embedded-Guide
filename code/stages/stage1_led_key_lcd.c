/**
 * @file    stage1_led_key_lcd.c
 * @brief   阶段一主程序骨架（对应第 4–8 章）：LED 锁存 + 按键短长按 + LCD 多页切换 + 时间片轮询
 */
#include "main.h"
#include "lcd.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include <stdio.h>

static uint8_t  ui_state = 0;      /* 0=DATA, 1=PARA */
static uint8_t  para_val = 10;
static uint8_t  led_blink = 0;
static uint32_t key_tick = 0;
static uint32_t lcd_tick = 0;
static uint32_t led_tick = 0;
static char     lcd_buf[32];

static void Stage1_Key_Task(void)
{
    uint8_t key = Key_Scan();
    if (key == 1)
    {
        ui_state = !ui_state;
        LCD_Clear(Black); /* 切换大界面时清屏一次，防止残留字符 */
    }
    else if (key == 2 && ui_state == 1)
    {
        if (para_val < 90) para_val += 5;
    }
    else if (key == 3 && ui_state == 1)
    {
        if (para_val > 5) para_val -= 5;
    }
    else if (key == 14)   /* B4 长按复原参数 */
    {
        para_val = 10;
    }
}

static void Stage1_LCD_Task(void)
{
    if (ui_state == 0)
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        DATA        ");
        sprintf(lcd_buf, "     PARA:%u        ", para_val);
        LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);
    }
    else
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        PARA        ");
        sprintf(lcd_buf, "     SET :%u        ", para_val);
        LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);
    }
}

static void Stage1_LED_Task(void)
{
    uint8_t led = 0x00;

    /* 每轮从 0x00 重新拼装当前亮灯状态：LD1 指示 DATA 页，LD2 在 PARA 页 0.1s 闪烁 */
    if (ui_state == 0)
    {
        led |= 0x01;
    }
    else
    {
        led_blink = !led_blink;
        if (led_blink) led |= 0x02;
    }
    LED_Disp(led);
}

int stage1_main_demo(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();

    LED_Disp(0x00);
    LCD_Init();
    LCD_Clear(Black);
    LCD_SetBackColor(Black);
    LCD_SetTextColor(White);

    while (1)
    {
        uint32_t now = HAL_GetTick();
        if (now - key_tick >= 10)  { key_tick = now; Stage1_Key_Task(); }
        if (now - lcd_tick >= 100) { lcd_tick = now; Stage1_LCD_Task(); }
        if (now - led_tick >= 100) { led_tick = now; Stage1_LED_Task(); }
    }
}
