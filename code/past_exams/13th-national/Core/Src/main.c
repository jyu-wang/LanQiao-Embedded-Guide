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
#include "lcd.h"
#include "i2c_hal.h"
#include <stdio.h>
#include <string.h>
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
char lcd_buf[30];

#define B1 (!HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0))
#define B2 (!HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1))
#define B3 (!HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2))
#define B4 (!HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0))

#define UI_DATA 0
#define UI_PARA 1
#define UI_RECD 2

#define MODE_MUL 0
#define MODE_DIV 1

#define REC_PA4 0
#define REC_PA5 1

#define RX_SIZE 80

uint8_t ui_state = UI_DATA;
uint8_t out_mode = MODE_MUL;
uint8_t rec_ch = REC_PA4;
uint8_t lcd_reverse = 0;

uint8_t para_x = 1;
uint8_t para_y = 1;

float pa4_v = 0.0f;
float pa5_v = 0.0f;
uint32_t pa1_freq = 0;
uint32_t pa7_freq = 0;

uint32_t cap1 = 0;
uint32_t cap2 = 0;
uint8_t cap_sta = 0;
uint32_t cap_last_tick = 0;

typedef struct
{
    uint16_t n;
    float max;
    float min;
    float sum;
} VoltRec;

VoltRec rec_pa4 = {0};
VoltRec rec_pa5 = {0};

char rx_buf[RX_SIZE];
uint16_t last_len = 0;
uint32_t stable_tick = 0;

uint32_t key_tick = 0;
uint32_t lcd_tick = 0;
uint32_t uart_tick = 0;
uint32_t logic_tick = 0;
uint32_t led_task_tick = 0;
uint32_t led_tick = 0;
uint8_t led3_flag = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void LED_Disp(uint8_t led);
uint8_t Key_Scan(void);
void Key_Task(void);
void LCD_Task(void);
void Logic_Task(void);
void LED_Task(void);
void UART_Task(void);
void UART_Restart_DMA(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
int fputc(int ch, FILE *f)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}

void LED_Disp(uint8_t led)
{
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 |
                             GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15,
                      GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOC, (uint16_t)(led << 8), GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}

uint16_t ADC_Read_Channel(uint32_t channel)
{
    ADC_ChannelConfTypeDef sConfig = {0};
    uint16_t value = 0;

    sConfig.Channel = channel;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_47CYCLES_5;
    sConfig.SingleDiff = ADC_SINGLE_ENDED;
    sConfig.OffsetNumber = ADC_OFFSET_NONE;
    sConfig.Offset = 0;
    HAL_ADC_ConfigChannel(&hadc2, &sConfig);

    HAL_ADC_Start(&hadc2);
    if(HAL_ADC_PollForConversion(&hadc2, 10) == HAL_OK)
        value = HAL_ADC_GetValue(&hadc2);
    HAL_ADC_Stop(&hadc2);

    return value;
}

float ADC_To_Volt(uint32_t channel)
{
    return ADC_Read_Channel(channel) * 3.3f / 4095.0f;
}

void Measure_Voltage(void)
{
    pa4_v = ADC_To_Volt(ADC_CHANNEL_17);
    pa5_v = ADC_To_Volt(ADC_CHANNEL_13);
}

void Rec_Clear(VoltRec *r)
{
    r->n = 0;
    r->max = 0.0f;
    r->min = 0.0f;
    r->sum = 0.0f;
}

void Rec_Add(VoltRec *r, float v)
{
    if(r->n == 0)
    {
        r->max = v;
        r->min = v;
        r->sum = v;
        r->n = 1;
    }
    else
    {
        if(r->n < 100) r->n++;
        if(v > r->max) r->max = v;
        if(v < r->min) r->min = v;
        r->sum += v;
    }
}

float Rec_Avg(VoltRec *r)
{
    if(r->n == 0) return 0.0f;
    return r->sum / r->n;
}

void EEPROM_WriteByte(uint8_t addr, uint8_t dat)
{
    I2CStart();
    I2CSendByte(0xA0);
    I2CWaitAck();
    I2CSendByte(addr);
    I2CWaitAck();
    I2CSendByte(dat);
    I2CWaitAck();
    I2CStop();
    HAL_Delay(5);
}

uint8_t EEPROM_ReadByte(uint8_t addr)
{
    uint8_t dat;

    I2CStart();
    I2CSendByte(0xA0);
    I2CWaitAck();
    I2CSendByte(addr);
    I2CWaitAck();

    I2CStart();
    I2CSendByte(0xA1);
    I2CWaitAck();
    dat = I2CReceiveByte();
    I2CSendNotAck();
    I2CStop();

    return dat;
}

void Para_Load(void)
{
    para_y = EEPROM_ReadByte(0);
    para_x = EEPROM_ReadByte(1);

    if(para_x < 1 || para_x > 4) para_x = 1;
    if(para_y < 1 || para_y > 4) para_y = 1;
}

void Para_Save(void)
{
    EEPROM_WriteByte(0, para_y);
    EEPROM_WriteByte(1, para_x);
}

void PWM_PA7_Set(uint32_t freq)
{
    uint32_t arr;
    uint32_t ccr;

    if(freq < 1)
    {
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0);
        return;
    }

    if(freq > 50000) freq = 50000;

    arr = 1000000UL / freq - 1;
    if(arr < 1) arr = 1;
    ccr = (arr + 1) / 2;

    __HAL_TIM_SET_AUTORELOAD(&htim3, arr);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, ccr);
    __HAL_TIM_SET_COUNTER(&htim3, 0);
}

void Update_PWM_Output(void)
{
    if(pa1_freq == 0)
    {
        pa7_freq = 0;
        PWM_PA7_Set(0);
        return;
    }

    if(out_mode == MODE_MUL)
        pa7_freq = pa1_freq * para_x;
    else
        pa7_freq = pa1_freq / para_x;

    PWM_PA7_Set(pa7_freq);
}

void LCD_Set_Dir(uint8_t rev)
{
    lcd_reverse = rev;

    if(rev)
    {
        LCD_WriteReg(R3, 0x1018);
        LCD_WriteReg(R96, 0xA700);
    }
    else
    {
        LCD_WriteReg(R3, 0x1030);
        LCD_WriteReg(R96, 0x2700);
    }

    LCD_Clear(Black);
}

uint8_t Key_Scan(void)
{
    static uint8_t state = 0;
    static uint8_t key_num = 0;
    static uint32_t tick_start = 0;
    static uint8_t long_flag = 0;
    uint8_t press = (B1 || B2 || B3 || B4);

    if(state == 0 && press)
    {
        state = 1;
    }
    else if(state == 1 && press)
    {
        state = 2;
        long_flag = 0;
        tick_start = HAL_GetTick();

        if(B1) key_num = 1;
        else if(B2) key_num = 2;
        else if(B3) key_num = 3;
        else if(B4) key_num = 4;
    }
    else if(state == 1 && !press)
    {
        state = 0;
    }
    else if(state == 2 && press)
    {
        if(HAL_GetTick() - tick_start >= 1000)
            long_flag = 1;
    }
    else if(state == 2 && !press)
    {
        state = 0;
        if(long_flag) return key_num + 10;
        return key_num;
    }

    return 0;
}

void Key_Task(void)
{
    uint8_t key = Key_Scan();

    if(key == 0) return;

    if(key == 1)
    {
        ui_state++;
        if(ui_state > UI_RECD) ui_state = UI_DATA;
        if(ui_state == UI_RECD) rec_ch = REC_PA4;
        LCD_Clear(Black);
    }
    else if(key == 2)
    {
        if(ui_state == UI_PARA)
        {
            para_x++;
            if(para_x > 4) para_x = 1;
            Para_Save();
            Update_PWM_Output();
        }
    }
    else if(key == 3)
    {
        if(ui_state == UI_PARA)
        {
            para_y++;
            if(para_y > 4) para_y = 1;
            Para_Save();
        }
    }
    else if(key == 4)
    {
        if(ui_state == UI_DATA)
        {
            Measure_Voltage();
            Rec_Add(&rec_pa4, pa4_v);
            Rec_Add(&rec_pa5, pa5_v);
        }
        else if(ui_state == UI_PARA)
        {
            out_mode ^= 1;
            Update_PWM_Output();
        }
        else if(ui_state == UI_RECD)
        {
            rec_ch ^= 1;
            LCD_Clear(Black);
        }
    }
    else if(key == 14)
    {
        if(ui_state == UI_RECD)
        {
            Rec_Clear(&rec_pa4);
            Rec_Clear(&rec_pa5);
        }
    }
}

void LCD_Show_DATA(void)
{
    LCD_DisplayStringLine(Line1, (uint8_t *)"        DATA        ");
    sprintf(lcd_buf, "     PA4=%.2f      ", pa4_v);
    LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);
    sprintf(lcd_buf, "     PA5=%.2f      ", pa5_v);
    LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);
    sprintf(lcd_buf, "     PA1=%u      ", (unsigned int)pa1_freq);
    LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);
}

void LCD_Show_PARA(void)
{
    LCD_DisplayStringLine(Line1, (uint8_t *)"        PARA        ");
    sprintf(lcd_buf, "     X=%d        ", para_x);
    LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);
    sprintf(lcd_buf, "     Y=%d        ", para_y);
    LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);
    LCD_DisplayStringLine(Line5, (uint8_t *)"                    ");
}

void LCD_Show_RECD(void)
{
    VoltRec *r = (rec_ch == REC_PA4) ? &rec_pa4 : &rec_pa5;

    LCD_DisplayStringLine(Line1, (uint8_t *)(rec_ch == REC_PA4 ? "        REC-PA4      " : "        REC-PA5      "));
    sprintf(lcd_buf, "     N=%d        ", r->n);
    LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);
    sprintf(lcd_buf, "     A=%.2f      ", r->max);
    LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);
    sprintf(lcd_buf, "     T=%.2f      ", r->min);
    LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);
    sprintf(lcd_buf, "     H=%.2f      ", Rec_Avg(r));
    LCD_DisplayStringLine(Line6, (uint8_t *)lcd_buf);
}

void LCD_Task(void)
{
    if(ui_state == UI_DATA) LCD_Show_DATA();
    else if(ui_state == UI_PARA) LCD_Show_PARA();
    else LCD_Show_RECD();
}

void LED_Task(void)
{
    uint8_t led = 0;

    if(out_mode == MODE_MUL) led |= 0x01;
    if(out_mode == MODE_DIV) led |= 0x02;

    if(pa4_v > pa5_v)
    {
        if(HAL_GetTick() - led_tick >= 100)
        {
            led_tick = HAL_GetTick();
            led3_flag = !led3_flag;
        }
        if(led3_flag) led |= 0x04;
    }
    else
    {
        led3_flag = 0;
    }

    if(lcd_reverse == 0) led |= 0x08;

    LED_Disp(led);
}

void Logic_Task(void)
{
    Update_PWM_Output();

    if(HAL_GetTick() - cap_last_tick > 1000)
    {
        pa1_freq = 0;
    }
}

void UART_ClearEnd(char *s)
{
    int len = strlen(s);
    while(len > 0 && (s[len - 1] == '\r' || s[len - 1] == '\n' || s[len - 1] == ' '))
    {
        s[len - 1] = '\0';
        len--;
    }
}

void UART_Parse(char *cmd)
{
    uint16_t val;

    UART_ClearEnd(cmd);

    if(strstr(cmd, "X") != NULL)
    {
        printf("X:%d", para_x);
    }
    else if(strstr(cmd, "Y") != NULL)
    {
        printf("Y:%d", para_y);
    }
    else if(strstr(cmd, "PA1") != NULL)
    {
        printf("PA1:%u", (unsigned int)pa1_freq);
    }
    else if(strstr(cmd, "PA4") != NULL)
    {
        val = (uint16_t)(pa4_v * 100 + 0.5f);
        printf("PA4:%d.%02d", val / 100, val % 100);
    }
    else if(strstr(cmd, "PA5") != NULL)
    {
        val = (uint16_t)(pa5_v * 100 + 0.5f);
        printf("PA5:%d.%02d", val / 100, val % 100);
    }
    else if(strstr(cmd, "#") != NULL)
    {
        LCD_Set_Dir(!lcd_reverse);
    }
}

void UART_Restart_DMA(void)
{
    HAL_UART_DMAStop(&huart1);
    memset(rx_buf, 0, sizeof(rx_buf));
    HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, RX_SIZE);
}

void UART_Task(void)
{
    uint16_t len = RX_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx);

    if(len != last_len)
    {
        last_len = len;
        stable_tick = HAL_GetTick();
        return;
    }

    if(len > 0 && HAL_GetTick() - stable_tick >= 20)
    {
        if(len >= RX_SIZE) len = RX_SIZE - 1;
        rx_buf[len] = '\0';
        UART_Parse(rx_buf);
        UART_Restart_DMA();
        last_len = 0;
        stable_tick = HAL_GetTick();
    }
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    uint32_t diff;

    if(htim->Instance == TIM2 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2)
    {
        if(cap_sta == 0)
        {
            cap1 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
            cap_sta = 1;
        }
        else
        {
            cap2 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);

            if(cap2 >= cap1) diff = cap2 - cap1;
            else diff = 0xFFFFFFFF - cap1 + cap2 + 1;

            if(diff != 0) pa1_freq = 1000000UL / diff;
            cap_last_tick = HAL_GetTick();
            cap_sta = 0;
        }
    }
}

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
  MX_ADC2_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  LCD_Init();
  LCD_Clear(Black);
  LCD_SetBackColor(Black);
  LCD_SetTextColor(White);

  I2CInit();
  Para_Load();
  Measure_Voltage();
  LED_Disp(0x00);

  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_2);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
  PWM_PA7_Set(0);
  UART_Restart_DMA();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    if(HAL_GetTick() - key_tick >= 10)
    {
        key_tick = HAL_GetTick();
        Key_Task();
    }

    if(HAL_GetTick() - uart_tick >= 10)
    {
        uart_tick = HAL_GetTick();
        UART_Task();
    }

    if(HAL_GetTick() - logic_tick >= 200)
    {
        logic_tick = HAL_GetTick();
        Logic_Task();
    }

    if(HAL_GetTick() - led_task_tick >= 10)
    {
        led_task_tick = HAL_GetTick();
        LED_Task();
    }

    if(HAL_GetTick() - lcd_tick >= 200)
    {
        lcd_tick = HAL_GetTick();
        LCD_Task();
    }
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
