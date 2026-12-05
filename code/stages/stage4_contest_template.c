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

static UiPage_t      ui_state = UI_DATA;
static SysState_t    sys_state = SYS_RUN;
static ContestPara_t para = {5000, 10};
static ContestPara_t edit = {5000, 10};
static uint8_t       para_sel = 0;

static float         volt_r37 = 0.0f;
static uint32_t      meas_freq = 0;
static uint32_t      warn_cnt = 0;
static uint8_t       was_over = 0; /* 边沿检测标志，防重复累加 */

static uint32_t      key_tick = 0;
static uint32_t      logic_tick = 0;
static uint32_t      lcd_tick = 0;
static uint32_t      led_tick = 0;
static uint8_t       led_blink = 0;
static char          uart_cmd[UART_RX_BUF_SIZE];
static char          lcd_buf[32];

static uint8_t Para_IsValid(const ContestPara_t *p)
{
    return (p->ph >= 1000 && p->ph <= 10000 && p->ds >= 1 && p->ds <= 50);
}

static void Key_Task(void)
{
    uint8_t key = Key_Scan();
    if (key == 0) return;

    if (key == 1)
    {
        if (ui_state == UI_PARA)
        {
            /* 退出 PARA 时统一校验：合法则生效，非法则自动回滚 */
            if (Para_IsValid(&edit)) para = edit;
            else edit = para;
        }
        ui_state = (UiPage_t)((ui_state + 1) % 3);
        if (ui_state == UI_PARA)
        {
            edit = para; /* 进入 PARA 前同步当前生效参数到编辑缓冲 */
            para_sel = 0;
        }
        LCD_Clear(Black);
    }
    else if (key == 2 && ui_state == UI_PARA)
    {
        para_sel = !para_sel;
    }
    else if (key == 3 && ui_state == UI_PARA)
    {
        if (para_sel == 0) edit.ph += 500;
        else               edit.ds += 1;
    }
    else if (key == 4 && ui_state == UI_PARA)
    {
        if (para_sel == 0) edit.ph -= 500;
        else               edit.ds -= 1;
    }
    else if (key == 14 && ui_state == UI_RECD) /* B4 长按清零 */
    {
        warn_cnt = 0;
    }
}

static void UART_Task(void)
{
    if (!UART_DMA_PollFrame(uart_cmd, sizeof(uart_cmd))) return;
    if (strcmp(uart_cmd, "?") == 0)
    {
        printf("F:%lu,V:%.2f,N:%lu\r\n",
               (unsigned long)meas_freq, (double)volt_r37, (unsigned long)warn_cnt);
    }
    else
    {
        printf("ERROR\r\n");
    }
}

static void Logic_Task(void)
{
    volt_r37 = ADC_Read_Avg(&hadc2, 4);
    meas_freq = IC_Get_Freq(&g_ic_tim2, 1000);

    if (meas_freq > (uint32_t)para.ph)
    {
        sys_state = SYS_WARN;
        if (!was_over)
        {
            was_over = 1;
            warn_cnt++;
        }
    }
    else
    {
        sys_state = SYS_RUN;
        was_over = 0;
    }
}

static void LCD_Task(void)
{
    if (ui_state == UI_DATA)
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        DATA        ");
        sprintf(lcd_buf, "     F=%lu Hz       ", (unsigned long)meas_freq);
        LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);
        sprintf(lcd_buf, "     V=%.2f V       ", (double)volt_r37);
        LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);
    }
    else if (ui_state == UI_PARA)
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        PARA        ");
        sprintf(lcd_buf, "   %c PH=%d          ", (para_sel == 0) ? '>' : ' ', edit.ph);
        LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);
        sprintf(lcd_buf, "   %c DS=%d          ", (para_sel == 1) ? '>' : ' ', edit.ds);
        LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);
    }
    else
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        RECD        ");
        sprintf(lcd_buf, "     WARN=%lu       ", (unsigned long)warn_cnt);
        LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);
    }
}

static void LED_Task(void)
{
    uint8_t led = 0x00;
    if (ui_state == UI_DATA) led |= 0x01; /* LD1 指示 DATA 页面 */
    if (sys_state == SYS_WARN)
    {
        led_blink = !led_blink;
        if (led_blink) led |= 0x80;       /* 超限期间 LD8 0.1s 闪烁 */
    }
    LED_Disp(led);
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

    LED_Disp(0x00);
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
        if (now - key_tick >= 10)    { key_tick = now;   Key_Task(); }
        if (now - logic_tick >= 100) { logic_tick = now; Logic_Task(); }
        if (now - lcd_tick >= 100)   { lcd_tick = now;   LCD_Task(); }
        if (now - led_tick >= 100)   { led_tick = now;   LED_Task(); }
    }
}
