/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "main.h"
#include "gpio.h"
#include "adc.h"
#include "tim.h"
#include "usart.h"
#include "dma.h"
#include "lcd.h"
#include "key.h"

#include <stdio.h>
#include <string.h>
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

#define UI_DATA    0
#define UI_PARA    1
#define UI_RECD    2

#define ST_IDLE    0
#define ST_WAIT    1
#define ST_BUSY    2

#define MAX_POINT  105
#define RX_SIZE    128

typedef struct
{
    float x;
    float y;
} Point;

char lcd_buf[40];

/* ʱ��Ƭ */
uint32_t key_tick = 0;
uint32_t lcd_tick = 0;
uint32_t logic_tick = 0;

/* ״̬ */
uint8_t ui_state = UI_DATA;
uint8_t sys_state = ST_IDLE;
uint8_t para_sel = 0;
uint8_t scene = 1;

/* ���� */
float R_para = 1.0f;
int B_para = 10;

/* ���� */
char rx_buf[RX_SIZE];
char uart_cmd[RX_SIZE];
volatile uint8_t uart_ready = 0;
volatile uint16_t uart_len = 0;

/* ���� */
Point target[MAX_POINT];
uint8_t target_num = 0;

float cur_x = 0;
float cur_y = 0;

/* ͳ�� */
float total_distance = 0.0f;
uint32_t total_time = 0;
uint32_t total_time_ms = 0;
uint8_t sec_cnt = 0;

/* �ٶ� */
volatile uint32_t cap1 = 0;
volatile uint32_t cap2 = 0;
volatile uint8_t cap_flag = 0;
volatile uint32_t cap_freq = 0;
volatile uint32_t cap_last_tick = 0;
volatile uint32_t cap_edge_count = 0;
float speed = 0.0f;

/* ADC */
float adc_volt = 0.0f;

/* LED */
uint8_t wait_led_flag = 0;
uint32_t wait_led_tick = 0;
uint8_t self_test_mode = 0;
uint8_t self_pwm_case = 0;

/* ===================== printf �ض��� ===================== */

int fputc(int ch, FILE *f)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}

/* ===================== LCD ��ȫ��ʾ ===================== */

void LCD_ShowLine(uint8_t line, const char *str)
{
    LCD_DisplayStringLine(line, (uint8_t *)str);
}

/* ===================== LED ===================== */

void LED_Disp(uint8_t dsLED)
{
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_All, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOC, dsLED << 8, GPIO_PIN_RESET);

    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}

void LED_Task(void)
{
    uint8_t led = 0x00;

    /* LD1��Busy ����Wait 0.2s ����Idle �� */
    if(sys_state == ST_BUSY)
    {
        led |= 0x01;
    }
    else if(sys_state == ST_WAIT)
    {
        if(HAL_GetTick() - wait_led_tick >= 200)
        {
            wait_led_tick = HAL_GetTick();
            wait_led_flag = !wait_led_flag;
        }

        if(wait_led_flag)
            led |= 0x01;
    }

    /* LD5~LD8�������� */
    if(scene == 1) led |= (1 << 4);  // LD5
    if(scene == 2) led |= (1 << 5);  // LD6
    if(scene == 3) led |= (1 << 6);  // LD7
    if(scene == 4) led |= (1 << 7);  // LD8

    LED_Disp(led);
}

/* ===================== ADC ===================== */

float Get_ADC_Volt(void)
{
    uint32_t adc_val = 0;

    HAL_ADC_Start(&hadc2);
    HAL_ADC_PollForConversion(&hadc2, 10);
    adc_val = HAL_ADC_GetValue(&hadc2);
    HAL_ADC_Stop(&hadc2);

    return adc_val * 3.3f / 4095.0f;
}

/* ===================== PWM��PA6=TIM3_CH1��PA7=TIM17_CH1 ===================== */

void PWM_A_Set(uint16_t freq, uint8_t duty)
{
    uint32_t arr;
    uint32_t ccr;

    if(freq == 0 || duty == 0)
    {
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
        return;
    }

    arr = 1000000 / freq - 1;
    ccr = (arr + 1) * duty / 100;

    __HAL_TIM_SET_AUTORELOAD(&htim3, arr);
    __HAL_TIM_SET_PRESCALER(&htim3, 79);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, ccr);
    __HAL_TIM_SET_COUNTER(&htim3, 0);
    HAL_TIM_GenerateEvent(&htim3, TIM_EVENTSOURCE_UPDATE);
}

void PWM_B_Set(uint16_t freq, uint8_t duty)
{
    uint32_t arr;
    uint32_t ccr;

    if(freq == 0 || duty == 0)
    {
        __HAL_TIM_SET_COMPARE(&htim17, TIM_CHANNEL_1, 0);
        return;
    }

    arr = 1000000 / freq - 1;
    ccr = (arr + 1) * duty / 100;

    __HAL_TIM_SET_AUTORELOAD(&htim17, arr);
    __HAL_TIM_SET_PRESCALER(&htim17, 79);
    __HAL_TIM_SET_COMPARE(&htim17, TIM_CHANNEL_1, ccr);
    __HAL_TIM_SET_COUNTER(&htim17, 0);
    HAL_TIM_GenerateEvent(&htim17, TIM_EVENTSOURCE_UPDATE);
}

/* PA6/PA7 ����Ƶ�� */
uint16_t Get_Freq_A(void)
{
    if(scene == 1) return 1000;
    if(scene == 2) return 4000;
    if(scene == 3) return 1000;
    return 4000;
}

uint16_t Get_Freq_B(void)
{
    if(scene == 1) return 1000;
    if(scene == 2) return 1000;
    if(scene == 3) return 4000;
    return 4000;
}

/* ��ѹ���õ�����ռ�ձ� */
void Get_Duty_ByVolt(float v, uint8_t *duty_a, uint8_t *duty_b)
{
    if(v < 0.5f)
    {
        *duty_a = 10;
        *duty_b = 5;
    }
    else if(v < 1.0f)
    {
        *duty_a = 30;
        *duty_b = 25;
    }
    else if(v < 1.5f)
    {
        *duty_a = 50;
        *duty_b = 45;
    }
    else if(v < 2.0f)
    {
        *duty_a = 70;
        *duty_b = 65;
    }
    else if(v < 2.5f)
    {
        *duty_a = 90;
        *duty_b = 85;
    }
    else
    {
        *duty_a = 95;
        *duty_b = 90;
    }
}

void PWM_Task(void)
{
    uint8_t duty_a, duty_b;

    if(sys_state != ST_BUSY)
    {
        PWM_A_Set(1000, 0);
        PWM_B_Set(1000, 0);
        return;
    }

    adc_volt = Get_ADC_Volt();
    Get_Duty_ByVolt(adc_volt, &duty_a, &duty_b);

    PWM_A_Set(Get_Freq_A(), duty_a);   // PA6 TIM3_CH1
    PWM_B_Set(Get_Freq_B(), duty_b);   // PA7 TIM17_CH1
}

/* ===================== ���벶�� PA15 ===================== */

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if(htim->Instance == TIM2)
    {
        uint32_t now = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
        uint32_t diff = now - cap1;

        cap_edge_count++;

        if(cap_flag && diff > 0)
        {
            cap_freq = 1000000U / diff;

            if(cap_freq < 400U)
                cap_freq = 400U;
            else if(cap_freq > 20000U)
                cap_freq = 20000U;

            cap_last_tick = HAL_GetTick();
        }

        cap1 = now;
        cap_flag = 1;
    }
}

void TIM2_Capture_Poll(void)
{
    if(__HAL_TIM_GET_FLAG(&htim2, TIM_FLAG_CC1) != RESET)
    {
        if(__HAL_TIM_GET_IT_SOURCE(&htim2, TIM_IT_CC1) != RESET)
        {
            __HAL_TIM_CLEAR_IT(&htim2, TIM_IT_CC1);

            uint32_t now = HAL_TIM_ReadCapturedValue(&htim2, TIM_CHANNEL_1);
            uint32_t diff = now - cap1;

            cap_edge_count++;

            if(cap_flag && diff > 0)
            {
                cap_freq = 1000000U / diff;

                if(cap_freq < 400U)
                    cap_freq = 400U;
                else if(cap_freq > 20000U)
                    cap_freq = 20000U;

                cap_last_tick = HAL_GetTick();
            }

            cap1 = now;
            cap_flag = 1;
        }
    }
}

void Speed_Task(void)
{
    TIM2_Capture_Poll();

    if(cap_last_tick == 0 || HAL_GetTick() - cap_last_tick > 1000)
    {
        cap_freq = 0;
    }

    if(sys_state == ST_BUSY)
    {
        speed = 3.14f * R_para * cap_freq / 100.0f + B_para;
    }
    else
    {
        speed = 0.0f;
    }
}

/* ===================== ���ڹ��� ===================== */

void UART_ClearEnd(char *s)
{
    int len = strlen(s);

    while(len > 0)
    {
        if(s[len - 1] == '\r' || s[len - 1] == '\n')
        {
            s[len - 1] = '\0';
            len--;
        }
        else
        {
            break;
        }
    }
}

void UART_Restart_DMA(void)
{
    HAL_UART_DMAStop(&huart1);
    memset(rx_buf, 0, sizeof(rx_buf));
    HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, RX_SIZE);
}

uint32_t Get_Total_Time_Seconds(void)
{
    if(total_time_ms == 0)
        return 0;

    return (total_time_ms + 999) / 1000;
}

void Start_Run(void)
{
    if(target_num == 0)
        return;

    sys_state = ST_BUSY;
    sec_cnt = 0;
    wait_led_flag = 0;
    wait_led_tick = HAL_GetTick();
}

void Finish_Run(void)
{
    sys_state = ST_IDLE;
    speed = 0.0f;
    PWM_A_Set(1000, 0);
    PWM_B_Set(1000, 0);
}

/* ===================== ������� ===================== */

uint8_t Parse_Points_Manual(char *cmd)
{
    char *p = cmd;
    int value = 0;
    int x_tmp = 0;
    uint8_t pair_cnt = 0;
    uint8_t temp_num = 0;
    Point temp[MAX_POINT];

    if(*p != '(')
        return 0;

    p++;

    while(*p && *p != ')')
    {
        value = 0;

        if(*p < '0' || *p > '9')
            return 0;

        while(*p >= '0' && *p <= '9')
        {
            value = value * 10 + (*p - '0');
            p++;
        }

        if(value < 0 || value > 999)
            return 0;

        pair_cnt++;

        if(pair_cnt == 1)
        {
            x_tmp = value;
        }
        else if(pair_cnt == 2)
        {
            if(temp_num >= MAX_POINT)
                return 0;

            temp[temp_num].x = x_tmp;
            temp[temp_num].y = value;
            temp_num++;

            pair_cnt = 0;
        }

        if(*p == ',')
        {
            p++;
        }
        else if(*p == ')')
        {
            break;
        }
        else
        {
            return 0;
        }
    }

    if(*p != ')')
        return 0;

    if(pair_cnt != 0)
        return 0;

    if(temp_num == 0)
        return 0;

    target_num = temp_num;

    for(uint8_t i = 0; i < target_num; i++)
    {
        target[i] = temp[i];
    }

    return 1;
}

uint8_t Delete_Point(float x, float y)
{
    for(uint8_t i = 0; i < target_num; i++)
    {
        if((int)target[i].x == (int)x && (int)target[i].y == (int)y)
        {
            for(uint8_t j = i; j < target_num - 1; j++)
            {
                target[j] = target[j + 1];
            }

            target_num--;
            return 1;
        }
    }

    return 0;
}

void Parse_Delete_Command(char *cmd)
{
    int len = strlen(cmd);
    int x, y;

    if(len < 5)
    {
        printf("Error\r\n");
        return;
    }

    if(cmd[len - 1] == '-')
        cmd[len - 1] = '\0';

    if(sscanf(cmd, "(%d,%d)", &x, &y) == 2 || sscanf(cmd, "{%d,%d}", &x, &y) == 2)
    {
        if(x < 0 || x > 999 || y < 0 || y > 999)
        {
            printf("Error\r\n");
            return;
        }

        if(Delete_Point(x, y))
            printf("Got it\r\n");
        else
            printf("Nonexistent\r\n");
    }
    else
    {
        printf("Error\r\n");
    }
}

/* ===================== �������� ===================== */

void UART_SendState(void)
{
    if(sys_state == ST_IDLE)
        printf("Idle");
    else if(sys_state == ST_WAIT)
        printf("Wait");
    else
        printf("Busy");
}

void Parse_Scene(char *cmd)
{
    int s;

    if(sscanf(cmd, "[%d]", &s) == 1)
    {
        if(s >= 1 && s <= 4)
        {
            if(sys_state == ST_BUSY)
            {
                scene = s;
                printf("Got it\r\n");
            }
            else
            {
                printf("Device offline\r\n");
            }
        }
        else
        {
            printf("Error\r\n");
        }
    }
    else
    {
        printf("Error\r\n");
    }
}

void UART_Parse(char *cmd)
{
    int x, y;
    int s;

    UART_ClearEnd(cmd);

    if(strlen(cmd) == 0)
        return;

    if(strstr(cmd, "?") != NULL)
    {
        UART_SendState();
    }
    else if(strstr(cmd, "#") != NULL)
    {
        printf("(%d,%d)", (int)(cur_x + 0.5f), (int)(cur_y + 0.5f));
    }
    else if(sscanf(cmd, "[%d]", &s) == 1)
    {
        if(s < 1 || s > 4)
        {
            printf("Error\r\n");
        }
        else if(sys_state == ST_IDLE)
        {
            printf("Device offline\r\n");
        }
        else
        {
            scene = s;
            printf("Got it\r\n");
        }
    }
    else if(sscanf(cmd, "{%d,%d}", &x, &y) == 2)
    {
        if(x < 0 || x > 999 || y < 0 || y > 999)
        {
            printf("Error\r\n");
        }
        else if(Delete_Point(x, y))
        {
            printf("Got it\r\n");
        }
        else
        {
            printf("Nonexistent\r\n");
        }
    }
    else if(cmd[0] == '(')
    {
        if(sys_state == ST_IDLE)
        {
            if(Parse_Points_Manual(cmd))
                printf("Got it\r\n");
            else
                printf("Error\r\n");
        }
        else
        {
            printf("Busy\r\n");
        }
    }
    else
    {
        printf("Error\r\n");
    }
}

/* UART DMA: stable length -> parse -> restart */
void UART_Task(void)
{
    static uint16_t last_len = 0;
    static uint32_t stable_tick = 0;

    uint16_t len = RX_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx);

    if(len != last_len)
    {
        last_len = len;
        stable_tick = HAL_GetTick();
        return;
    }

    if(len > 0 && HAL_GetTick() - stable_tick >= 20)
    {
        if(len >= RX_SIZE)
            len = RX_SIZE - 1;

        rx_buf[len] = '\0';
        UART_Parse(rx_buf);

        UART_Restart_DMA();

        last_len = 0;
        stable_tick = HAL_GetTick();
    }
}

/* ===================== ·���н� ===================== */

void Remove_First_Target(void)
{
    if(target_num == 0)
        return;

    for(uint8_t i = 0; i < target_num - 1; i++)
    {
        target[i] = target[i + 1];
    }

    target_num--;
}

void Move_Task_100ms(void)
{
    if(sys_state != ST_BUSY)
        return;

    if(target_num == 0)
    {
        Finish_Run();
        return;
    }

    float tx = target[0].x;
    float ty = target[0].y;

    float dx = tx - cur_x;
    float dy = ty - cur_y;

    float dist = sqrtf(dx * dx + dy * dy);

    if(dist < 0.01f)
    {
        cur_x = tx;
        cur_y = ty;

        Remove_First_Target();

        if(target_num == 0)
            Finish_Run();

        return;
    }

    if(speed <= 0.0f)
        return;

    float step = speed * 0.1f;

    if(step >= dist)
    {
        cur_x = tx;
        cur_y = ty;
        total_distance += dist;
        total_time_ms += (uint32_t)(dist * 1000.0f / speed + 0.5f);
        total_time = Get_Total_Time_Seconds();

        Remove_First_Target();

        if(target_num == 0)
            Finish_Run();
    }
    else
    {
        cur_x += dx / dist * step;
        cur_y += dy / dist * step;
        total_distance += step;
        total_time_ms += 100;
        total_time = Get_Total_Time_Seconds();
    }
}

/* ===================== ���� ===================== */

void Key_Task(void)
{
    uint8_t key = Key_Scan();

    if(key == 0)
        return;

    if(key == 1)
    {
        if(sys_state == ST_IDLE)
        {
            if(target_num > 0)
                Start_Run();
        }
        else if(sys_state == ST_BUSY)
        {
            sys_state = ST_WAIT;
        }
        else if(sys_state == ST_WAIT)
        {
            sys_state = ST_BUSY;
            sec_cnt = 0;
        }
    }
    else if(key == 2)
    {
        ui_state++;

        if(ui_state > UI_RECD)
            ui_state = UI_DATA;

        if(ui_state == UI_PARA)
            para_sel = 0;

        LCD_Clear(Black);
    }
    else if(key == 3)
    {
        if(ui_state == UI_PARA)
        {
            para_sel = !para_sel;
        }
    }
    else if(key == 4)
    {
        if(ui_state == UI_PARA)
        {
            if(para_sel == 0)
            {
                R_para += 0.1f;
                if(R_para > 2.0f)
                    R_para = 1.0f;
            }
            else
            {
                B_para += 10;
                if(B_para > 100)
                    B_para = 10;
            }
        }
    }
    else if(key == 34)
    {
        if(sys_state == ST_IDLE)
        {
            total_distance = 0.0f;
            total_time = 0;
            total_time_ms = 0;
        }
    }
}

/* ===================== LCD ===================== */

void LCD_Show_DATA(void)
{
    LCD_ShowLine(Line1, "        DATA                  ");

    if(sys_state == ST_IDLE)
        LCD_ShowLine(Line3, "     ST=Idle               ");
    else if(sys_state == ST_WAIT)
        LCD_ShowLine(Line3, "     ST=Wait                ");
    else
        LCD_ShowLine(Line3, "     ST=Busy                    ");

    sprintf(lcd_buf, "     CP=%d,%d                     ", (int)(cur_x + 0.5f), (int)(cur_y + 0.5f));
    LCD_ShowLine(Line4, lcd_buf);

    if(target_num > 0)
        sprintf(lcd_buf, "     TP=%d,%d                ", (int)(target[0].x + 0.5f), (int)(target[0].y + 0.5f));
    else
        sprintf(lcd_buf, "     TP=NF              ");
    LCD_ShowLine(Line5, lcd_buf);

    sprintf(lcd_buf, "     SE=%.1f                   ", speed);
    LCD_ShowLine(Line6, lcd_buf);

    if(sys_state == ST_IDLE && target_num == 0)
        sprintf(lcd_buf, "     RN=NF                     ");
    else
        sprintf(lcd_buf, "     RN=%d                  ", target_num);
    LCD_ShowLine(Line7, lcd_buf);
}

void LCD_Show_PARA(void)
{
    LCD_ShowLine(Line1, "        PARA               ");

    if(para_sel == 0) LCD_SetBackColor(Green);
    else LCD_SetBackColor(Black);
    sprintf(lcd_buf, "     R=%.1f            ", R_para);
    LCD_ShowLine(Line3, lcd_buf);

    if(para_sel == 1) LCD_SetBackColor(Green);
    else LCD_SetBackColor(Black);
    sprintf(lcd_buf, "     B=%d              ", B_para);
    LCD_ShowLine(Line4, lcd_buf);

    LCD_SetBackColor(Black);
}

void LCD_Show_RECD(void)
{
    LCD_ShowLine(Line1, "        RECD            ");

    sprintf(lcd_buf, "     TS=%.1f           ", total_distance);
    LCD_ShowLine(Line3, lcd_buf);

    total_time = Get_Total_Time_Seconds();
    sprintf(lcd_buf, "     TT=%u               ", (unsigned int)total_time);
    LCD_ShowLine(Line4, lcd_buf);
}

void SelfTest_Task(void)
{
    uint8_t duty_a = 0;
    uint8_t duty_b = 0;
    uint16_t freq_a = 1000;
    uint16_t freq_b = 1000;
    uint8_t key = Key_Scan();

    if(key == 1)
    {
        self_pwm_case++;
        if(self_pwm_case > 3)
            self_pwm_case = 0;
    }

    TIM2_Capture_Poll();

    if(cap_last_tick == 0 || HAL_GetTick() - cap_last_tick > 1000)
        cap_freq = 0;

    adc_volt = Get_ADC_Volt();
    Get_Duty_ByVolt(adc_volt, &duty_a, &duty_b);

    scene = self_pwm_case + 1;
    freq_a = Get_Freq_A();
    freq_b = Get_Freq_B();

    PWM_A_Set(freq_a, duty_a);
    PWM_B_Set(freq_b, duty_b);

    LCD_ShowLine(Line1, "        TEST        ");
    LCD_ShowLine(Line2, " PA15:555 INPUT   ");
    sprintf(lcd_buf, " FIN=%luHz       ", (unsigned long)cap_freq);
    LCD_ShowLine(Line3, lcd_buf);
    sprintf(lcd_buf, " EDGE=%lu        ", (unsigned long)cap_edge_count);
    LCD_ShowLine(Line4, lcd_buf);
    sprintf(lcd_buf, " ADC=%.2fV       ", adc_volt);
    LCD_ShowLine(Line5, lcd_buf);
    sprintf(lcd_buf, " PA6=%uHz %u%%   ", freq_a, duty_a);
    LCD_ShowLine(Line6, lcd_buf);
    sprintf(lcd_buf, " PA7=%uHz %u%%   ", freq_b, duty_b);
    LCD_ShowLine(Line7, lcd_buf);
    sprintf(lcd_buf, " CASE=%u B1 NEXT ", self_pwm_case + 1);
    LCD_ShowLine(Line8, lcd_buf);
    LCD_ShowLine(Line9, " TURN R37/555     ");

    LED_Task();
}

void LCD_Task(void)
{
    if(ui_state == UI_DATA)
        LCD_Show_DATA();
    else if(ui_state == UI_PARA)
        LCD_Show_PARA();
    else
        LCD_Show_RECD();

    LED_Task();
}

/* ===================== 100ms ҵ�� ===================== */

void Logic_100ms(void)
{
    Speed_Task();
    PWM_Task();

    if(sys_state == ST_BUSY)
    {
        Move_Task_100ms();
    }
    else
    {
        sec_cnt = 0;
    }
}

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
MX_ADC2_Init();
MX_TIM2_Init();
MX_TIM3_Init();
MX_TIM17_Init();
  /* USER CODE BEGIN 2 */

HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);

if(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET)
{
    self_test_mode = 1;
}

LCD_Init();
LCD_Clear(Black);
LCD_SetBackColor(Black);
LCD_SetTextColor(White);

LED_Disp(0x00);

HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);     // PA6
HAL_TIM_PWM_Start(&htim17, TIM_CHANNEL_1);    // PA7
HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);   // PA15

UART_Restart_DMA();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
while (1)
{
    if(self_test_mode)
    {
        if(HAL_GetTick() - lcd_tick >= 200)
        {
            lcd_tick = HAL_GetTick();
            SelfTest_Task();
        }

        continue;
    }

    if(HAL_GetTick() - key_tick >= 10)
    {
        key_tick = HAL_GetTick();
        Key_Task();
    }

    if(HAL_GetTick() - logic_tick >= 100)
    {
        logic_tick = HAL_GetTick();
        Logic_100ms();
    }

    if(HAL_GetTick() - lcd_tick >= 200)
    {
        lcd_tick = HAL_GetTick();
        LCD_Task();
    }

    UART_Task();

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
}
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
