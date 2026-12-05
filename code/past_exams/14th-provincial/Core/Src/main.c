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
  * This software isulicensed under terms that can be found in the LICENSE file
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
#include "key.h"
#include "led.h"
#include "lcd.h"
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
uint8_t led_ctrl=0;

uint8_t pwm_mode=0;
float pwm_duty=0;
uint32_t pwm_freq=4000.0f;
uint8_t lcd_buf[30];

uint8_t Para_R=1;
uint8_t Para_K=1;
uint8_t pwm_count=0;

uint8_t Para_sel=0;
uint8_t is_locked=0;
uint8_t compare_locked=0;
uint32_t locked_time=0;
float Para_MH=0;
float Para_ML=0;

float R37_volt=0;
uint8_t change_flag=0;

float Para_V=0;

uint32_t key_tick=0;
uint32_t lcd_tick=0;
uint32_t sys_tick=0;


uint32_t freq=0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void LCD_Show()
{
	if(ui_state==0){
		
	LCD_DisplayStringLine(Line1,(uint8_t*)"        DATA        ");
	sprintf(lcd_buf,"     M=%c    ",pwm_mode?'H':'L');	
	LCD_DisplayStringLine(Line3,lcd_buf);
	sprintf(lcd_buf,"     P=%.0f%%    ",pwm_duty);	
	LCD_DisplayStringLine(Line4,lcd_buf);
	sprintf(lcd_buf,"     V=%.1f    ",Para_V);	
	LCD_DisplayStringLine(Line5,lcd_buf);
//	sprintf(lcd_buf,"     pwm_freq=%d    ",pwm_freq);	
//	LCD_DisplayStringLine(Line6,lcd_buf);
//	sprintf(lcd_buf,"     change_flag=%d    ",change_flag);	
//	LCD_DisplayStringLine(Line7,lcd_buf);	
		
	}
	else if(ui_state==1)
	{
		
	LCD_DisplayStringLine(Line1,(uint8_t*)"        PARA   ");
	sprintf(lcd_buf,"     R=%d    ",Para_R);	
	LCD_DisplayStringLine(Line3,lcd_buf);
	sprintf(lcd_buf,"     K=%d    ",Para_K);	
	LCD_DisplayStringLine(Line4,lcd_buf);
	
	
	}else if(ui_state==2)
	{
		
	LCD_DisplayStringLine(Line1,(uint8_t*)"        RECD   ");
	sprintf(lcd_buf,"     N=%d    ",pwm_count);	
	LCD_DisplayStringLine(Line3,lcd_buf);
	sprintf(lcd_buf,"     MH=%.1f    ",Para_MH);	
	LCD_DisplayStringLine(Line4,lcd_buf);
	sprintf(lcd_buf,"     ML=%.1f    ",Para_ML);	
	LCD_DisplayStringLine(Line5,lcd_buf);
	
	}
}

double Get_ADC2_Volt(void)
{
	HAL_ADC_Start(&hadc2);
	HAL_ADC_PollForConversion(&hadc2,10);
	return HAL_ADC_GetValue(&hadc2)*3.3f/4095.0f;

}

void PWM_Change(float fre,float duty)
{
	uint32_t arr=1000000/fre;
	uint32_t ccr=arr*duty/100.0f;
	
	__HAL_TIM_SET_AUTORELOAD(&htim2,arr-1);
	__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_2,ccr);
	__HAL_TIM_SET_COUNTER(&htim2,0);
	
}


void LED_Show()
{
	static uint32_t led_tick=0;
	led_ctrl=0x00;
	if(ui_state==0)
	{
		led_ctrl|=0x01;

	}
	if(compare_locked==1)
	{
		led_ctrl|=(1<<2);
	}
	
	if(change_flag==1)
	{
		if((HAL_GetTick()/100)%2==0)
		{
			led_ctrl|=(1<<1);
		}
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
  MX_ADC2_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
	LCD_Init();
    LCD_SetTextColor(White);
    LCD_SetBackColor(Black);
    LCD_Clear(Black);
	
	LED_Disp(0x00);
	
	
	
	
	
	HAL_TIM_IC_Start_IT(&htim3,TIM_CHANNEL_2);
	HAL_TIM_PWM_Start(&htim2,TIM_CHANNEL_2);
	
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
		}else if(key_value==2)
		{
		if(ui_state==0){	
		if(is_locked&&(HAL_GetTick()-locked_time>=5000))
		{
			is_locked=0;
		}			
		if(!is_locked){
			is_locked=1;
			locked_time=HAL_GetTick();
			pwm_mode=(pwm_mode+1)%2;
			pwm_count++;
			change_flag=1;
		}
	    }else if(ui_state==1)
		{
			Para_sel=(Para_sel+1)%2;
		
		}
		}else if(key_value==3)
		{
			if(ui_state==1)
			{
				if(Para_sel==0){Para_R++;if(Para_R>10){Para_R=1;}}
				else{Para_K++;if(Para_K>10){Para_K=1;} }
			}
		
		}else if(key_value==4)
		{
		if(ui_state==1)
			{
				if(Para_sel==0){Para_R--;if(Para_R<1){Para_R=10;}}
				else{Para_K--;if(Para_K<1){Para_K=10;} }
			}else if(ui_state==0){
				compare_locked=0;
			
			}
		
		}else if(key_value==14)
		{
			if(ui_state==0){
				compare_locked=1;
			}
		
		}
		  
		  
		  
		  
		  
		  
	  }
	  
	  
	  
	  
	  
	  
	  if(HAL_GetTick()-sys_tick>=100)
	  {
		sys_tick=HAL_GetTick();
		  
		static uint32_t change_count=0;  
		R37_volt=Get_ADC2_Volt();
		if(!compare_locked){  
		if(R37_volt<=1.0f){pwm_duty=10;}
		else if(R37_volt>=3.0f){pwm_duty=85;}
		else{
			pwm_duty=10.0f+(R37_volt-1)*75.0f/2.0f;
		}
		
		
		}
		
		Para_V=freq*2.0f*3.14f*Para_R/(100.0f*Para_K);
		
		if(change_flag==1){
			change_count++;
			if(pwm_mode==0)
			{
				pwm_freq=8000-change_count*80;//5s/100ms=50,4000/50=80hz
				
			}else{
				pwm_freq=4000+change_count*80;
			
			}
			
			if(pwm_freq>8000)
			{
				pwm_freq=8000;
				change_flag=0;
				change_count=0;
			}else if(pwm_freq<4000)
			{
				pwm_freq=4000;
				change_flag=0;
				change_count=0;
			
			}
		
		}
		PWM_Change(pwm_freq,pwm_duty);
		
		static float last_speed=-1;
		static uint32_t keep_time=0;
		static float diff=0.0f;
		
		if(change_flag==0)
		{
			if(last_speed<0)
			{
				last_speed=Para_V;
				keep_time=1;
			}else{
				diff=fabsf(last_speed-Para_V);
				if(diff<0.1f)
				{
					if(keep_time<=20)keep_time++;
					
					if(keep_time>20)
					{
						if(pwm_mode==0&&last_speed>Para_ML)Para_ML=last_speed;
						else if(pwm_mode==1&&last_speed>Para_MH)Para_MH=last_speed;
					}
				
				}else{
					last_speed=Para_V;
					keep_time=1;
				
				}
				
			
			}
				  
	  }else {
			last_speed=-1;
		  keep_time=0;
	  
	  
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

void HAL_TIM_IC_CaptureCallback (TIM_HandleTypeDef *htim)
{
	static uint8_t cap_state=0;
	static uint32_t val1=0,val2=0;

	if(htim->Instance==TIM3)
	{
		if(cap_state==0)
		{
			cap_state=1;
			val1=HAL_TIM_ReadCapturedValue(htim,TIM_CHANNEL_2);
		}else if(cap_state==1)
		{
			cap_state=0;
			val2=HAL_TIM_ReadCapturedValue(htim,TIM_CHANNEL_2);
			if(val2>=val1)
			{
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
