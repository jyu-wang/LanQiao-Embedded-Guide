/**
 * @file    stage4_contest_template.c
 * @brief   阶段四竞赛总框架（对应第 16–22 章）：五任务时间片调度 + Edit/Para 分离 + 状态机
 */
#include "main.h"
#include "lcd.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bsp_adc.h"
#include "bsp_pwm_ic.h"
#include "bsp_uart_dma.h"
#include "bsp_eeprom.h"
#include "bsp_rtc.h"
#include <stdio.h>
#include <string.h>

typedef enum {
    UI_DATA = 0,
    UI_PARA = 1,
    UI_RECD = 2
} UiPage_t;

typedef enum {
    SYS_RUN  = 0,
    SYS_WARN = 1
} SysState_t;

typedef struct {
    int ph; /* 频率阈值 */
    int ds; /* 步长或分频参数 */
} ContestPara_t;

static UiPage_t      s_ui = UI_DATA;
static SysState_t    s_state = SYS_RUN;
static ContestPara_t s_para = {5000, 10};
static ContestPara_t s_edit = {5000, 10};
static uint8_t       s_edit_idx = 0U;

static float         s_volt_r37 = 0.0f;
static uint32_t      s_freq = 0UL;
static uint32_t      s_warn_cnt = 0UL;
static uint8_t       s_was_over = 0U; /* 边沿检测标志，防重复累加 */

static uint32_t      s_key_tick = 0U;
static uint32_t      s_logic_tick = 0U;
static uint32_t      s_lcd_tick = 0U;
static uint32_t      s_led_tick = 0U;
static uint8_t       s_blink = 0U;
static char          s_cmd[UART_RX_BUF_SIZE];
static char          s_lcd_buf[32];

static uint8_t Para_IsValid(const ContestPara_t *p)
{
    return (p->ph >= 1000 && p->ph <= 10000 && p->ds >= 1 && p->ds <= 50) ? 1U : 0U;
}

static void Key_Task(void)
{
    Key_Event_t evt = Key_Scan_Task(200U); /* 2s 长按阈值 */
    if (evt == KEY_NONE) return;

    if (evt == KEY_B1_SHORT)
    {
        if (s_ui == UI_PARA)
        {
            /* 退出 PARA 时统一校验：合法则生效，非法则自动回滚 */
            if (Para_IsValid(&s_edit)) s_para = s_edit;
            else s_edit = s_para;
        }
        s_ui = (UiPage_t)((s_ui + 1U) % 3U);
        if (s_ui == UI_PARA)
        {
            s_edit = s_para; /* 进入 PARA 前同步当前生效参数到编辑缓冲 */
            s_edit_idx = 0U;
        }
        LCD_Clear(Black);
    }
    else if (evt == KEY_B2_SHORT && s_ui == UI_PARA)
    {
        s_edit_idx ^= 1U;
    }
    else if (evt == KEY_B3_SHORT && s_ui == UI_PARA)
    {
        if (s_edit_idx == 0U) s_edit.ph += 500;
        else                  s_edit.ds += 1;
    }
    else if (evt == KEY_B4_SHORT && s_ui == UI_PARA)
    {
        if (s_edit_idx == 0U) s_edit.ph -= 500;
        else                  s_edit.ds -= 1;
    }
    else if (evt == KEY_B4_LONG && s_ui == UI_RECD)
    {
        s_warn_cnt = 0UL;
    }
}

static void UART_Task(void)
{
    if (!UART_DMA_PollFrame(s_cmd, sizeof(s_cmd))) return;
    if (strcmp(s_cmd, "?") == 0)
    {
        printf("F:%lu,V:%.2f,N:%lu\r\n",
               (unsigned long)s_freq, (double)s_volt_r37, (unsigned long)s_warn_cnt);
    }
    else
    {
        printf("ERROR\r\n");
    }
}

static void Logic_Task(void)
{
    s_volt_r37 = ADC_Read_Avg(&hadc2, 4U);
    s_freq = IC_Get_Freq(&g_ic_tim2, 1000U);

    if (s_freq > (uint32_t)s_para.ph)
    {
        s_state = SYS_WARN;
        if (!s_was_over)
        {
            s_was_over = 1U;
            s_warn_cnt++;
        }
    }
    else
    {
        s_state = SYS_RUN;
        s_was_over = 0U;
    }
}

static void LCD_Task(void)
{
    if (s_ui == UI_DATA)
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        DATA        ");
        sprintf(s_lcd_buf, "     F=%lu Hz       ", (unsigned long)s_freq);
        LCD_DisplayStringLine(Line3, (uint8_t *)s_lcd_buf);
        sprintf(s_lcd_buf, "     V=%.2f V       ", (double)s_volt_r37);
        LCD_DisplayStringLine(Line4, (uint8_t *)s_lcd_buf);
    }
    else if (s_ui == UI_PARA)
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        PARA        ");
        sprintf(s_lcd_buf, "   %c PH=%d          ", (s_edit_idx == 0U) ? '>' : ' ', s_edit.ph);
        LCD_DisplayStringLine(Line3, (uint8_t *)s_lcd_buf);
        sprintf(s_lcd_buf, "   %c DS=%d          ", (s_edit_idx == 1U) ? '>' : ' ', s_edit.ds);
        LCD_DisplayStringLine(Line4, (uint8_t *)s_lcd_buf);
    }
    else
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        RECD        ");
        sprintf(s_lcd_buf, "     WARN=%lu       ", (unsigned long)s_warn_cnt);
        LCD_DisplayStringLine(Line3, (uint8_t *)s_lcd_buf);
    }
}

static void LED_Task(void)
{
    uint8_t mask = 0x00U;
    if (s_ui == UI_DATA) mask |= 0x01U;
    if (s_state == SYS_WARN)
    {
        s_blink ^= 1U;
        if (s_blink) mask |= 0x80U; /* 超限期间 LD8 0.1s 闪烁 */
    }
    LED_Disp(mask);
}

int stage4_main_demo(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_DMA_Init();
    MX_ADC2_Init();
    MX_TIM2_Init();
    MX_USART1_UART_Init();

    LED_Disp(0x00U);
    LCD_Init();
    LCD_Clear(Black);
    LCD_SetBackColor(Black);
    LCD_SetTextColor(White);
    EEPROM_Init();
    UART_DMA_Start();
    HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);

    while (1)
    {
        uint32_t now = HAL_GetTick();
        UART_Task();
        if (now - s_key_tick >= 10U)    { s_key_tick = now;   Key_Task(); }
        if (now - s_logic_tick >= 100U) { s_logic_tick = now; Logic_Task(); }
        if (now - s_lcd_tick >= 100U)   { s_lcd_tick = now;   LCD_Task(); }
        if (now - s_led_tick >= 100U)   { s_led_tick = now;   LED_Task(); }
    }
}
