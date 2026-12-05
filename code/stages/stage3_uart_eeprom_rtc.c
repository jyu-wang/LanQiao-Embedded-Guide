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

#define EEPROM_MAGIC_ADDR 0x00U
#define EEPROM_MAGIC_VAL  0x5AU
#define EEPROM_PARAM_ADDR 0x01U

static uint8_t  s_limit = 50U;
static char     s_cmd[UART_RX_BUF_SIZE];
static uint32_t s_lcd_tick = 0U;
static char     s_lcd_buf[32];

static void Stage3_LoadParams(void)
{
    if (EEPROM_ReadByte(EEPROM_MAGIC_ADDR) != EEPROM_MAGIC_VAL)
    {
        /* 首次上电或芯片未初始化时写入安全默认值 */
        s_limit = 50U;
        EEPROM_WriteByte(EEPROM_MAGIC_ADDR, EEPROM_MAGIC_VAL);
        EEPROM_WriteByte(EEPROM_PARAM_ADDR, s_limit);
    }
    else
    {
        s_limit = EEPROM_ReadByte(EEPROM_PARAM_ADDR);
    }
}

static void Stage3_HandleCommand(const char *cmd)
{
    int val, h, m, s;

    if (strcmp(cmd, "?") == 0)
    {
        uint8_t yy, mo, dd, hh, mm, ss;
        RTC_Get_DateTime(&yy, &mo, &dd, &hh, &mm, &ss);
        printf("LIMIT=%u TIME=%02u:%02u:%02u\r\n",
               (unsigned int)s_limit, (unsigned int)hh, (unsigned int)mm, (unsigned int)ss);
    }
    else if (sscanf(cmd, "SET:%d", &val) == 1)
    {
        if (val >= 10 && val <= 90)
        {
            s_limit = (uint8_t)val;
            EEPROM_WriteByte(EEPROM_PARAM_ADDR, s_limit);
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

    LED_Disp(0x00U);
    LCD_Init();
    LCD_Clear(Black);
    LCD_SetBackColor(Black);
    LCD_SetTextColor(White);

    EEPROM_Init();
    Stage3_LoadParams();
    UART_DMA_Start();

    while (1)
    {
        if (UART_DMA_PollFrame(s_cmd, sizeof(s_cmd)))
        {
            Stage3_HandleCommand(s_cmd);
        }

        if (HAL_GetTick() - s_lcd_tick >= 200U)
        {
            uint8_t yy, mo, dd, hh, mm, ss;
            s_lcd_tick = HAL_GetTick();
            RTC_Get_DateTime(&yy, &mo, &dd, &hh, &mm, &ss);

            LCD_DisplayStringLine(Line1, (uint8_t *)"  UART-EEPROM-RTC   ");
            sprintf(s_lcd_buf, "  Limit: %u         ", (unsigned int)s_limit);
            LCD_DisplayStringLine(Line3, (uint8_t *)s_lcd_buf);
            sprintf(s_lcd_buf, "  %02u:%02u:%02u          ",
                    (unsigned int)hh, (unsigned int)mm, (unsigned int)ss);
            LCD_DisplayStringLine(Line4, (uint8_t *)s_lcd_buf);
        }
    }
}
