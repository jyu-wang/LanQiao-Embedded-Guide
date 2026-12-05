/**
 * @file    stage3_uart_eeprom_rtc.c
 * @brief   阶段三主程序骨架（对应第 12–14 章）：DMA 不定长串口 + EEPROM 掉电参数 + RTC 时间戳
 */
#include "main.h"
#include "lcd.h"
#include "bsp_led.h"
#include "bsp_uart_dma.h"
#include "bsp_eeprom.h"
#include "bsp_rtc.h"
#include <stdio.h>
#include <string.h>

#define EEPROM_MAGIC_ADDR 0x00
#define EEPROM_MAGIC_VAL  0x5A
#define EEPROM_PARAM_ADDR 0x01

static uint8_t  param_limit = 50;
static char     rx_cmd[UART_RX_BUF_SIZE];
static uint32_t lcd_tick = 0;
static char     lcd_buf[32];

static void Stage3_LoadParams(void)
{
    if (EEPROM_ReadByte(EEPROM_MAGIC_ADDR) != EEPROM_MAGIC_VAL)
    {
        /* 首次上电或芯片未初始化时写入安全默认值 */
        param_limit = 50;
        EEPROM_WriteByte(EEPROM_MAGIC_ADDR, EEPROM_MAGIC_VAL);
        EEPROM_WriteByte(EEPROM_PARAM_ADDR, param_limit);
    }
    else
    {
        param_limit = EEPROM_ReadByte(EEPROM_PARAM_ADDR);
    }
}

static void Stage3_HandleCommand(const char *cmd)
{
    int val, h, m, s;

    if (strcmp(cmd, "?") == 0)
    {
        uint8_t yy, mo, dd, hh, mm, ss;
        RTC_Get_DateTime(&yy, &mo, &dd, &hh, &mm, &ss);
        printf("LIMIT=%u TIME=%02u:%02u:%02u\r\n", param_limit, hh, mm, ss);
    }
    else if (sscanf(cmd, "SET:%d", &val) == 1)
    {
        if (val >= 10 && val <= 90)
        {
            param_limit = (uint8_t)val;
            EEPROM_WriteByte(EEPROM_PARAM_ADDR, param_limit);
            printf("OK\r\n");
        }
        else
        {
            printf("ERROR\r\n");
        }
    }
    else if (sscanf(cmd, "TIME:%2d%2d%2d", &h, &m, &s) == 3)
    {
        if (RTC_Time_IsValid(h, m, s))
        {
            RTC_Set_Time((uint8_t)h, (uint8_t)m, (uint8_t)s);
            printf("OK\r\n");
        }
        else
        {
            printf("ERROR\r\n");
        }
    }
    else
    {
        printf("ERROR\r\n");
    }
}

int stage3_main_demo(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_DMA_Init();
    MX_USART1_UART_Init();
    MX_RTC_Init();

    LED_Disp(0x00);
    LCD_Init();
    LCD_Clear(Black);
    LCD_SetBackColor(Black);
    LCD_SetTextColor(White);

    EEPROM_Init();
    Stage3_LoadParams();
    UART_DMA_Start();

    while (1)
    {
        if (UART_DMA_PollFrame(rx_cmd, sizeof(rx_cmd)))
        {
            Stage3_HandleCommand(rx_cmd);
        }

        if (HAL_GetTick() - lcd_tick >= 200)
        {
            uint8_t yy, mo, dd, hh, mm, ss;
            lcd_tick = HAL_GetTick();
            RTC_Get_DateTime(&yy, &mo, &dd, &hh, &mm, &ss);

            LCD_DisplayStringLine(Line1, (uint8_t *)"  UART-EEPROM-RTC   ");
            sprintf(lcd_buf, "  Limit: %u         ", param_limit);
            LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);
            sprintf(lcd_buf, "  %02u:%02u:%02u          ", hh, mm, ss);
            LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);
        }
    }
}
