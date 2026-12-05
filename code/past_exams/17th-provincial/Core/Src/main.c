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
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lcd.h"
#include "led.h"
#include "key.h"
#include "stdio.h"
#include "math.h"
#include "string.h"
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
char lcd_buf[40];

/* 时间片 */
uint32_t key_tick = 0;
uint32_t logic_tick = 0;
uint32_t lcd_tick = 0;

/* 界面 */
uint8_t ui_state = 0;   // 0 MAIN, 1 OUTP, 2 PARA
uint8_t outp_sel = 0;   // 0 TarD, 1 TarP
uint8_t para_sel = 0;   // 0 FH, 1 FL, 2 PL, 3 DH

/* 模式 */
uint8_t work_mode = 0;  // 0 AUTO, 1 MAN

/* 正式参数 */
float TarD = 5.0f;     // %
float TarP = 5.0f;      // BAR
float FH   = 20.0f;     // L/min
float FL   = 10.0f;      // L/min
float PL   = 1.0f;      // BAR
float DH   = 65.0f;     // %

/* 页面里的预设参数（退出页面才生效） */
float set_TarD = 5.0f;
float set_TarP = 5.0f;
float set_FH   = 20.0f;
float set_FL   = 10.0f;
float set_PL   = 1.0f;
float set_DH   = 65.0f;

/* 进入页面前是否需要同步预设值 */
uint8_t outp_page_init = 0;
uint8_t para_page_init = 0;

/* 采样值 */
float r37_volt = 0.0f;
float Voffset  = 0.0f;   // 零点偏置，题面默认值请按你考试实际改
float P = 0.0f;          // 压力 BAR

uint32_t pulse_freq = 0; // 输入捕获频率 f(Hz)
float F = 0.0f;          // 流量 L/min
uint32_t Q = 0;          // 累计流量 L
float Q_acc = 0.0f;      // 小数累计

/* PWM */
float D = 5.0f;         // 当前占空比 %
float target_D = 5.0f;  // 目标占空比 %
uint8_t adjust_active = 0;

/* LED 标志 */
uint8_t sensor_error = 0;
uint8_t block_alarm  = 0;
uint8_t leak_alarm   = 0;

/* 2秒持续判定计数 */
uint8_t block_cnt = 0;   // 100ms一次，20次=2秒
uint8_t leak_cnt  = 0;

/* 输入捕获 */
uint8_t tim_state = 0;
uint32_t cap1 = 0;
uint32_t cap2 = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
float clamp_float(float x, float low, float high)
{
    if(x < low) return low;
    if(x > high) return high;
    return x;
}

float Get_ADC_R37_Volt(void)
{
    HAL_ADC_Start(&hadc2);   // 这里按你的工程实际改 hadc1 / hadc2
    HAL_ADC_PollForConversion(&hadc2, 10);
    return HAL_ADC_GetValue(&hadc2) * 3.3f / 4095.0f;
}

/* PWM: 10kHz 固定，只调占空比 */
void PWM_SetDuty(float duty)
{
    duty = clamp_float(duty, 5.0f, 95.0f);
    D = duty;

    uint32_t arr = __HAL_TIM_GET_AUTORELOAD(&htim2) + 1;   // 按你的 PWM 定时器改
    uint32_t ccr = (uint32_t)(arr * duty / 100.0f);

    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, ccr);     // 按你的 PWM 通道改
}

/* MAIN 页进入后切模式 */
void Toggle_Mode(void)
{
    work_mode = !work_mode;
}

/* 进入 OUTP 页面时，把正式参数拷给预设参数 */
void Enter_OUTP_Page(void)
{
    set_TarD = TarD;
    set_TarP = TarP;
    outp_sel = 0;
    outp_page_init = 1;
}

/* 进入 PARA 页面时，把正式参数拷给预设参数 */
void Enter_PARA_Page(void)
{
    set_FH = FH;
    set_FL = FL;
    set_PL = PL;
    set_DH = DH;
    para_sel = 0;
    para_page_init = 1;
}

/* OUTP 页面退出时生效 */
void Apply_OUTP_Page(void)
{
    TarD = set_TarD;
    TarP = set_TarP;
}

/* PARA 页面退出时生效 */
void Apply_PARA_Page(void)
{
    FH = set_FH;
    FL = set_FL;
    PL = set_PL;
    DH = set_DH;
}

/* 切页面 */
void Next_UI_Page(void)
{
    uint8_t old_state = ui_state;
    ui_state = (ui_state + 1) % 3;

    /* 离开页面时应用预设值 */
    if(old_state == 1) Apply_OUTP_Page();
    if(old_state == 2) Apply_PARA_Page();

    LCD_Clear(Black);

    if(ui_state == 1) Enter_OUTP_Page();
    if(ui_state == 2) Enter_PARA_Page();
}

/* ===================== LCD 显示 ===================== */

void LCD_Show_MAIN(void)
{
    LCD_DisplayStringLine(Line1, (uint8_t *)"       MAIN         ");

    sprintf(lcd_buf, "   P=%4.1fBAR       ", P);
    LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);

    sprintf(lcd_buf, "   F=%4.1fL/MIN     ", F);
    LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);

    sprintf(lcd_buf, "   Q=%4luL          ", Q);
    LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);

    sprintf(lcd_buf, "   D=%4.1f%%         ", D);
    LCD_DisplayStringLine(Line6, (uint8_t *)lcd_buf);

    sprintf(lcd_buf, "   M=%s            ", work_mode ? "MAN " : "AUTO");
    LCD_DisplayStringLine(Line7, (uint8_t *)lcd_buf);
}

void LCD_Show_OUTP(void)
{
    LCD_DisplayStringLine(Line1, (uint8_t *)"       OUTP         ");

    if(outp_sel == 0) LCD_SetBackColor(Green);
    else LCD_SetBackColor(Black);
    sprintf(lcd_buf, "   TarD=%4.1f%%      ", set_TarD);
    LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);

    if(outp_sel == 1) LCD_SetBackColor(Green);
    else LCD_SetBackColor(Black);
    sprintf(lcd_buf, "   TarP=%4.1fBAR    ", set_TarP);
    LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);

    LCD_SetBackColor(Black);
}

void LCD_Show_PARA(void)
{
    LCD_DisplayStringLine(Line1, (uint8_t *)"       PARA         ");

    if(para_sel == 0) LCD_SetBackColor(Green);
    else LCD_SetBackColor(Black);
    sprintf(lcd_buf, "   FH=%4.1fL/MIN    ", set_FH);
    LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);

    if(para_sel == 1) LCD_SetBackColor(Green);
    else LCD_SetBackColor(Black);
    sprintf(lcd_buf, "   FL=%4.1fL/MIN    ", set_FL);
    LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);

    if(para_sel == 2) LCD_SetBackColor(Green);
    else LCD_SetBackColor(Black);
    sprintf(lcd_buf, "   PL=%4.1fBAR      ", set_PL);
    LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);

    if(para_sel == 3) LCD_SetBackColor(Green);
    else LCD_SetBackColor(Black);
    sprintf(lcd_buf, "   DH=%4.1f%%        ", set_DH);
    LCD_DisplayStringLine(Line6, (uint8_t *)lcd_buf);

    LCD_SetBackColor(Black);
}

void LCD_Show_All(void)
{
    if(ui_state == 0) LCD_Show_MAIN();
    else if(ui_state == 1) LCD_Show_OUTP();
    else LCD_Show_PARA();
}

/* ===================== LED ===================== */

void LED_Show(void)
{
    uint8_t led_ctrl = 0x00;   // 按你工程底层改：这里假定 1 亮 0 灭

    if(sensor_error) led_ctrl |= 0x01;   // LD1
    if(block_alarm)  led_ctrl |= 0x02;   // LD2
    if(leak_alarm)   led_ctrl |= 0x04;   // LD3
    if(adjust_active)led_ctrl |= 0x08;   // LD4

    LED_Disp(led_ctrl);
}

/* ===================== 主逻辑 ===================== */

void Logic_100ms(void)
{
    /* 1. 压力采样 */
    r37_volt = Get_ADC_R37_Volt();

    if(r37_volt <= Voffset)
        P = 0.0f;
    else
        P = (r37_volt - Voffset) / (3.3f - Voffset) * 10.0f;

    if(P < 0.0f) P = 0.0f;
    if(P > 10.0f) P = 10.0f;

    /* 2. 流量换算 */
    if(pulse_freq < 800)
    {
        F = 0.0f;
        sensor_error = 0;
    }
    else if(pulse_freq > 8000)
    {
        F = 40.0f;
        sensor_error = 1;
    }
    else
    {
        F = pulse_freq / 200.0f;
        sensor_error = 0;
    }

    /* 3. 累计流量 Q */
    Q_acc += F / 600.0f;   // 100ms = 1/600 min
    if(Q_acc >= 1.0f)
    {
        Q += (uint32_t)Q_acc;
        Q_acc -= (uint32_t)Q_acc;
    }

    /* 4. 模式控制 */
    if(work_mode == 1)   // MAN
    {
        target_D = TarD;
    }
    else                 // AUTO
    {
        target_D = D;

        if(P < (TarP - 0.5f))
            target_D = D + 0.1f;     // 每100ms改0.1%，即1%/s
        else if(P > (TarP + 0.5f))
            target_D = D - 0.1f;

        target_D = clamp_float(target_D, 5.0f, 95.0f);
    }

    /* 5. 占空比平滑逼近 */
    if(fabsf(D - target_D) < 0.05f)
    {
        D = target_D;
        adjust_active = 0;
    }
    else
    {
        adjust_active = 1;

        if(D < target_D)
            D += 0.1f;
        else if(D > target_D)
            D -= 0.1f;

        D = clamp_float(D, 5.0f, 95.0f);
    }

    PWM_SetDuty(D);

    /* 6. 2秒持续异常判定 */
    if((F < FL) && (D > DH))
    {
        if(block_cnt < 20) block_cnt++;
        if(block_cnt >= 20) block_alarm = 1;
    }
    else
    {
        block_cnt = 0;
        block_alarm = 0;
    }

    if((F > FH) && (P < PL))
    {
        if(leak_cnt < 20) leak_cnt++;
        if(leak_cnt >= 20) leak_alarm = 1;
    }
    else
    {
        leak_cnt = 0;
        leak_alarm = 0;
    }
}

/* ===================== 输入捕获回调 ===================== */

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if(htim->Instance == TIM3)   // 按你实际测 R39 的定时器改
    {
        if(tim_state == 0)
        {
            cap1 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1); // 按实际通道改
            tim_state = 1;
        }
        else
        {
            cap2 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);

            if(cap2 >= cap1)
                pulse_freq = 1000000 / (cap2 - cap1);
            else
                pulse_freq = 1000000 / (0xFFFF - cap1 + cap2 + 1); // 如果是16位定时器

            tim_state = 0;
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
  MX_ADC2_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
 LCD_Init();
    LCD_SetTextColor(White);
    LCD_SetBackColor(Black);
    LCD_Clear(Black);
	
	
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);      // 按实际通道改
    HAL_TIM_IC_Start_IT(&htim3, TIM_CHANNEL_1);    // 按实际通道改
	PWM_SetDuty(D);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  
	  if(HAL_GetTick() - key_tick >= 10)
        {
            key_tick = HAL_GetTick();

            uint8_t key = Key_Scan();

            if(key == 1)
            {
                Next_UI_Page();
            }
            else if(key == 2)
            {
                if(ui_state == 0)
                {
                    Toggle_Mode();
                }
                else if(ui_state == 1)
                {
                    outp_sel = (outp_sel + 1) % 2;
                }
                else if(ui_state == 2)
                {
                    para_sel = (para_sel + 1) % 4;
                }
            }
            else if(key == 3)
            {
                if(ui_state == 1)
                {
                    if(outp_sel == 0) set_TarD += 1.0f;
                    else set_TarP += 0.5f;

                    set_TarD = clamp_float(set_TarD, 5.0f, 95.0f);
                    set_TarP = clamp_float(set_TarP, 1.0f, 9.5f);
                }
                else if(ui_state == 2)
                {
                    if(para_sel == 0) set_FH += 1.0f;
                    else if(para_sel == 1) set_FL += 1.0f;
                    else if(para_sel == 2) set_PL += 0.5f;
                    else if(para_sel == 3) set_DH += 1.0f;

                    set_FH = clamp_float(set_FH, 4.0f, 40.0f);
                    set_FL = clamp_float(set_FL, 4.0f, 40.0f);
                    set_PL = clamp_float(set_PL, 1.0f, 9.5f);
                    set_DH = clamp_float(set_DH, 5.0f, 95.0f);
                }
            }
            else if(key == 4)
            {
                if(ui_state == 1)
                {
                    if(outp_sel == 0) set_TarD -= 1.0f;
                    else set_TarP -= 0.5f;

                    set_TarD = clamp_float(set_TarD, 5.0f, 95.0f);
                    set_TarP = clamp_float(set_TarP, 1.0f, 9.5f);
                }
                else if(ui_state == 2)
                {
                    if(para_sel == 0) set_FH -= 1.0f;
                    else if(para_sel == 1) set_FL -= 1.0f;
                    else if(para_sel == 2) set_PL -= 0.5f;
                    else if(para_sel == 3) set_DH -= 1.0f;

                    set_FH = clamp_float(set_FH, 4.0f, 40.0f);
                    set_FL = clamp_float(set_FL, 4.0f, 40.0f);
                    set_PL = clamp_float(set_PL, 1.0f, 9.5f);
                    set_DH = clamp_float(set_DH, 5.0f, 95.0f);
                }
            }
            else if(key == 13)   // 假设 B3 长按
            {
                if(ui_state == 0)
                {
                    Voffset = r37_volt;   // 零点校准
                }
            }
            else if(key == 14)   // 假设 B4 长按
            {
                if(ui_state == 0)
                {
                    Q = 0;
                    Q_acc = 0.0f;
                }
            }
        }

        /* 100ms 业务 */
        if(HAL_GetTick() - logic_tick >= 100)
        {
            logic_tick = HAL_GetTick();
            Logic_100ms();
        }

        /* 100ms 刷新显示 */
        if(HAL_GetTick() - lcd_tick >= 100)
        {
            lcd_tick = HAL_GetTick();
            LCD_Show_All();
            LED_Show();
        }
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
