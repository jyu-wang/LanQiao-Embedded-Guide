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
#include "key.h"
#include "led.h"
#include "stdio.h"
#include "math.h"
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

uint8_t key_value=0;

uint8_t ui_state=0;

uint8_t tim_state=0;
uint32_t val1=0;
uint32_t val2=0;

uint32_t key_tick=0;
uint32_t lcd_tick=0;
uint32_t sys_tick=0;
uint32_t time_minisec=0;
uint32_t time_sec=0;
uint32_t time_min=0;
uint32_t time_hour=0;
uint8_t pwm_lock=0;
uint32_t freq=0;
uint32_t para_ds=0;
uint32_t para_dr=0;
uint32_t para_fs=0;
uint32_t para_fr=0;

float r37_volt=0.0f;
float r38_volt=0.0f;

uint8_t para_sel=0;
uint8_t error_flag=0;
uint8_t lcd_buf[30];
uint8_t error_buf[30];

uint32_t error_cf=0;
uint32_t error_cd=0;
uint32_t error_df=0;
uint32_t error_xf=0;

uint32_t error_hour=0;
uint32_t error_min=0;
uint32_t error_sec=0;

uint8_t keep_flag=0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
uint32_t PWM_GetFreq()
{
  uint32_t arr=__HAL_TIM_GET_AUTORELOAD(&htim3);
  return 1000000/arr;

}

uint32_t PWM_GetDuty()
{
  uint32_t arr=__HAL_TIM_GET_AUTORELOAD(&htim3);
  uint32_t ccr=__HAL_TIM_GetCompare(&htim3,TIM_CHANNEL_2);
  return (double)ccr*100/arr;
}
float Get_ADC1_volt()
{
    HAL_ADC_Start(&hadc1);
	HAL_ADC_PollForConversion(&hadc1,10);
	return HAL_ADC_GetValue(&hadc1)*3.3f/4095.0f;

}
float Get_ADC2_volt()
{
    HAL_ADC_Start(&hadc2);
	HAL_ADC_PollForConversion(&hadc2,10);
	return HAL_ADC_GetValue(&hadc2)*3.3f/4095.0f;

}

void PWM_Change(uint32_t freq,uint32_t duty)
{
	uint32_t arr=1000000/freq;
	uint32_t ccr=arr*duty/100;
	
	__HAL_TIM_SET_AUTORELOAD(&htim3,arr-1);
	__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_2,ccr);
	__HAL_TIM_SET_COUNTER(&htim3,0);
}

void PWM_Change_Freq(uint32_t freq)
{
  uint32_t arr=1000000/freq;
	__HAL_TIM_SET_AUTORELOAD(&htim3,arr-1);
	__HAL_TIM_SET_COUNTER(&htim3,0);
}

void PWM_Change_Duty(uint32_t duty)
{

  uint32_t arr=__HAL_TIM_GET_AUTORELOAD(&htim3);
	uint32_t ccr=arr*duty/100;	
	__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_2,ccr);
	__HAL_TIM_SET_COUNTER(&htim3,0);
}




void Time()
{
  time_minisec++;
  if(time_minisec>=10)
  {
    time_minisec=0;
    time_sec++;
    if(time_sec>=60)
    {
      time_sec=0;
      time_min++;
      if(time_min>=60)
      {
        time_min=0;
        time_hour++;
      }
    }
  }

}
void LCD_Show()
{
  if(ui_state==0)
  {
    LCD_DisplayStringLine(Line1,(uint8_t*)"       PWM     ");
    sprintf(lcd_buf,"   CF=%dHz     ",PWM_GetFreq());
    LCD_DisplayStringLine(Line3,lcd_buf);

    sprintf(lcd_buf,"   CD=%d%%      ",PWM_GetDuty());
    LCD_DisplayStringLine(Line4,lcd_buf);

    sprintf(lcd_buf,"   DF=%dHz     ",freq);
    LCD_DisplayStringLine(Line5,lcd_buf);


    sprintf(lcd_buf,"   ST=%s      ",pwm_lock?"LOCK":"UNLOCK");
    LCD_DisplayStringLine(Line6,lcd_buf);

    sprintf(lcd_buf,"   %02dH%02dM%02dS      ",time_hour,time_min,time_sec);
    LCD_DisplayStringLine(Line7,lcd_buf);

  }else if(ui_state==1)
  {
    LCD_DisplayStringLine(Line1,(uint8_t*)"       RECD     ");
    sprintf(lcd_buf,"   CF=%dHz           ",error_cf);
    LCD_DisplayStringLine(Line3,lcd_buf);

    sprintf(lcd_buf,"   CD=%d%%         ",error_cd);
    LCD_DisplayStringLine(Line4,lcd_buf);

    sprintf(lcd_buf,"   DF=%dHz         ",error_df);
    LCD_DisplayStringLine(Line5,lcd_buf);


    sprintf(lcd_buf,"   XF=%dHz        ",error_xf);
    LCD_DisplayStringLine(Line6,lcd_buf);

    sprintf(lcd_buf,"   %02dH%02dM%02dS       ",error_hour,error_min,error_sec);
    LCD_DisplayStringLine(Line7,lcd_buf);

  }else if(ui_state==2)
  {
    LCD_DisplayStringLine(Line1,(uint8_t*)"       PARA     ");
    sprintf(lcd_buf,"   DS=%d%%         ",para_ds);
    LCD_DisplayStringLine(Line3,lcd_buf);

    sprintf(lcd_buf,"   DR=%d%%          ",para_dr);
    LCD_DisplayStringLine(Line4,lcd_buf);

    sprintf(lcd_buf,"   FS=%dHz            ",para_fs);
    LCD_DisplayStringLine(Line5,lcd_buf);


    sprintf(lcd_buf,"   FR=%dHz          ",para_fr);
    LCD_DisplayStringLine(Line6,lcd_buf);

  }
}





void LED_Show()
{
  uint8_t led_ctrl=0x00;
  if(ui_state==0)
  {
    led_ctrl|=0x01;
  }

  if(pwm_lock==1)
  {
    led_ctrl|=0x02;
  }

  if(error_flag==1)
  {
    led_ctrl|=0x04;
  }

LED_Disp(led_ctrl);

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
  MX_ADC1_Init();
  MX_ADC2_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
 LCD_Init();
 LCD_SetTextColor(White);
 LCD_SetBackColor(Black);
 LCD_Clear(Black);
HAL_TIM_IC_Start_IT(&htim2,TIM_CHANNEL_1);
HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_2);

para_ds=1;
para_dr=80;
para_fs=100;
para_fr=2000;



  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    if(HAL_GetTick()-key_tick>=10)
    {
      key_tick=HAL_GetTick();
      key_value=Key_Scan();
      if(key_value==1)
      {
        
        LCD_Clear(Black);
        ui_state=(ui_state+1)%3;
        para_sel=0;
        
      }else if(key_value==2)
      {
        if(ui_state==2)
        {
          para_sel=(para_sel+1)%4;

        }else if(ui_state==0)
        {
          pwm_lock=!pwm_lock;

        }

      }else if(key_value==3)
      {
        if(ui_state==2)
        {
          if(para_sel==0)
          {
            para_ds+=1;
            if(para_ds>=para_dr)
            para_ds=para_dr;
          }else if(para_sel==1)
          {
            para_dr+=10;
            if(para_dr>=80)
            para_dr=80;
          }else if(para_sel==2)
          {
            para_fs+=100;
            if(para_fs>=para_fr)
            para_fs=para_fr;
          }else if(para_sel==3)
          {
            para_fr+=1000;
            if(para_fr>=2000)
            para_fr=2000;
          }
        }
      }else if(key_value==4)
      {
        if(ui_state==2)
        {
          if(para_sel==0)
          {
            para_ds-=1;
            if(para_ds<=0)
            para_ds=0;
          }else if(para_sel==1)
          {
            para_dr-=10;
            if(para_dr<=10)
            para_dr=10;
          }else if(para_sel==2)
          {
            para_fs-=100;
            if(para_fs<=0)
            para_fs=0;
          }else if(para_sel==3)
          {
            para_fr-=1000;
            if(para_fr<=1000)
            para_fr=1000;
          }
        }
      }else if(key_value==12)
      {
        if(ui_state==0)
        {
          time_minisec=time_sec=time_min=time_hour=0;
        }
      }


    }
    if(HAL_GetTick()-sys_tick>=100)
    {
      sys_tick=HAL_GetTick();
      Time();
      r37_volt=Get_ADC2_volt();
      r38_volt=Get_ADC1_volt();

      static uint8_t duty_num=0;
      static uint8_t freq_num=0;
      duty_num=(para_dr-10)/para_ds;
      if(duty_num<=0)duty_num=1;
      freq_num=(para_fr-1000)/para_fs;
      if(freq_num<=0)freq_num=1;

      if(!pwm_lock)
    {
      uint8_t num1=0;
      while(r37_volt>(3.3/duty_num)*num1)
      {
        num1++;
        if(num1>=duty_num)num1=duty_num;
      }
      uint32_t duty_change=10+num1*para_ds;
      PWM_Change_Duty(duty_change);

       uint8_t num2=0;
      while(r38_volt>(3.3/freq_num)*num2)
      {
        num2++;
        if(num2>=freq_num)num2=freq_num;
      }
      uint32_t freq_change=1000+num2*para_fs;
      PWM_Change_Freq(freq_change);

    }


   if(abs(freq-PWM_GetFreq())<1000)
   {
    keep_flag=0;
    error_flag=0;
   }

    if(abs(freq-PWM_GetFreq())>1000)
    {
      error_flag=1;

 if(!keep_flag){
      keep_flag=1;
      error_cf=PWM_GetFreq();
      error_cd=PWM_GetDuty();
      error_df=freq;
      error_xf=abs(freq-PWM_GetFreq());

      error_sec=time_sec;
      error_min=time_min;
      error_hour=time_hour;
    }
  }

    }
    
    if(HAL_GetTick()-lcd_tick>=100)
    {
      lcd_tick=HAL_GetTick();
      LCD_Show();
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
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	if(htim->Instance==TIM2)
	{
		if(tim_state==0)
		{
			val1=HAL_TIM_ReadCapturedValue(htim,TIM_CHANNEL_1);
			tim_state=1;
		}else if(tim_state==1)
		{
			val2=HAL_TIM_ReadCapturedValue(htim,TIM_CHANNEL_1);
			tim_state=0;
			if(val2>=val1){
			freq=1000000/(val2-val1);
			}else{
			freq=1000000/(0xffff-val1+val2+1);
			}
		}
	
	}

}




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
