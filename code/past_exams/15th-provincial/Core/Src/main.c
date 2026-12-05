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
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "key.h"
#include "led.h"
#include "lcd.h"
#include "stdio.h"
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

uint32_t key_tick=0;
uint32_t lcd_tick=0;
uint32_t sys_tick=0;

uint8_t key_value=0;
uint8_t ui_state=0;

static uint32_t TIM2_val1=0;
static uint32_t TIM2_val2=0;

static uint32_t TIM3_val1=0;
static uint32_t TIM3_val2=0;

static uint8_t TIM2_state=0;
static uint8_t TIM3_state=0;

uint32_t TIM2_freq=0;
uint32_t TIM3_freq=0;

uint32_t TIM2_Freq=0;
uint32_t TIM3_Freq=0;

uint32_t TIM2_period=0;
uint32_t TIM3_period=0;

uint8_t show_mode=0;

uint8_t para_sel=0;

uint32_t PD=0;
uint32_t PH=0;
int PX=0;

uint32_t NDA=0;
uint32_t NDB=0;
uint32_t NHA=0;
uint32_t NHB=0;

uint8_t lcd_buf[30];
uint8_t led_ctrl=0;

uint8_t beyondA_flag=0;
uint8_t beyondB_flag=0;


uint32_t F_MAX=0;
uint32_t F_MIN=0xffffffff;

uint32_t diff=0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void Key_Process()
{
 
  if(key_value==1)
  { 
  if(ui_state==1){
    if(para_sel==0)
    {
      PD+=100;
      if(PD>1000)PD=1000;
    }else if(para_sel==1)
    {
      PH+=100;
      if(PH>10000)PD=10000;
    }else if(para_sel==2)
    {
      PX+=100;
      if(PX>1000)PX=1000;
    }
  }

  }else if(key_value==2)
  {
    if(ui_state==1){
    if(para_sel==0)
    {
      PD-=100;
      if(PD<100)PD=100;
    }else if(para_sel==1)
    {
      PH-=100;
       if(PH<1000)PH=1000;
    }else if(para_sel==2)
    {
      PX-=100;
       if(PX<-1000)PX=-1000;
    }
  }
  }else if(key_value==3)
  {
    if(ui_state==1)
    {
      para_sel=(para_sel+1)%3;

    }else if(ui_state==0)
    {
      show_mode=!show_mode;
    }
  }else if(key_value==4)
  {
    LCD_Clear(Black);
	para_sel=0;
	show_mode=0;
    ui_state=(ui_state+1)%3;

  }else if(key_value==13)
  {
    if(ui_state==2)
    {
      NDA=NDB=NHA=NHB=0;
    }
  }


}

void LCD_Show()
{
  if(ui_state==0)
  {
    LCD_DisplayStringLine(Line1,(uint8_t*)"        DATA        ");

    if(show_mode==0)
    {
      if(TIM2_Freq>0){
      if(TIM2_Freq<=1000){
         sprintf(lcd_buf,"     A=%dHz      ",TIM2_Freq);
      }else{
        sprintf(lcd_buf,"     A=%.2fKHz       ",(TIM2_Freq*1.0f)/1000.0f);
      }
      LCD_DisplayStringLine(Line3,lcd_buf);
    }else{
      LCD_DisplayStringLine(Line3,(uint8_t*)"     A=NULL        ");
    }
      if(TIM3_Freq>0){
      if(TIM3_Freq<=1000){
         sprintf(lcd_buf,"     B=%dHz        ",TIM3_Freq);
      }else{
        sprintf(lcd_buf,"     B=%.2fKHz      ",(TIM3_Freq*1.0f)/1000.0f);
      }
      LCD_DisplayStringLine(Line4,lcd_buf);
    }else{
      LCD_DisplayStringLine(Line4,(uint8_t*)"     B=NULL        ");
    }

    }else if(show_mode==1)
    {
      if(TIM2_period>0){
      if(TIM2_period<=1000){
         sprintf(lcd_buf,"     A=%duS         ",TIM2_period);
      }else{
        sprintf(lcd_buf,"     A=%.2fmS       ",(TIM2_period*1.0f)/1000.0f);
      }
      LCD_DisplayStringLine(Line3,lcd_buf);
    }else{
      LCD_DisplayStringLine(Line3,(uint8_t*)"     A=NULL        ");
    }

    if(TIM3_period>0){
      if(TIM3_period<=1000){
         sprintf(lcd_buf,"     B=%duS       ",TIM3_period);
      }else{
        sprintf(lcd_buf,"     B=%.2fmS        ",(TIM3_period*1.0f)/1000.0f);
      }
      LCD_DisplayStringLine(Line4,lcd_buf);

    }else{
      LCD_DisplayStringLine(Line4,(uint8_t*)"     B=NULL        ");
    }
  }
  }else if(ui_state==1)
  {
    LCD_DisplayStringLine(Line1,(uint8_t*)"        PARA        ");
    sprintf(lcd_buf,"     PD=%dHz      ",PD);
    LCD_DisplayStringLine(Line3,lcd_buf);
    sprintf(lcd_buf,"     PH=%dHz      ",PH);
    LCD_DisplayStringLine(Line4,lcd_buf);
    sprintf(lcd_buf,"     PX=%dHz        ",PX);
    LCD_DisplayStringLine(Line5,lcd_buf);

  }else if(ui_state==2)
  {
    LCD_DisplayStringLine(Line1,(uint8_t*)"        RECD        ");
    sprintf(lcd_buf,"     NDA=%d     ",NDA);
    LCD_DisplayStringLine(Line3,lcd_buf);
    sprintf(lcd_buf,"     NDB=%d     ",NDB);
    LCD_DisplayStringLine(Line4,lcd_buf);
    sprintf(lcd_buf,"     NHA=%d       ",NHA);
    LCD_DisplayStringLine(Line5,lcd_buf);
    sprintf(lcd_buf,"     NHB=%d       ",NHB);
    LCD_DisplayStringLine(Line6,lcd_buf);

  }


}


void LED_Show()
{
  led_ctrl=0x00;
  if(ui_state==0)
  {
    led_ctrl|=0x01;
  }

  if(TIM2_Freq>PH)
  {
    led_ctrl|=0x02;
  }

 if(TIM3_Freq>PH)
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

  PD=1000;
  PH=5000;
  PX=0;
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
  MX_TIM2_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
   LCD_Init();
   LCD_SetTextColor(White);
   LCD_SetBackColor(Black);
   LCD_Clear(Black);
   LED_Disp(0x00);

   HAL_TIM_IC_Start_IT(&htim2,TIM_CHANNEL_1);
    HAL_TIM_IC_Start_IT(&htim3,TIM_CHANNEL_1);

    
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    if(HAL_GetTick()-key_tick>=10)
    {
      key_tick=HAL_GetTick();
	    key_value=Key_Scan();
		
      if(key_value)
      {
        Key_Process();
      }
    }

    if(HAL_GetTick()-sys_tick>=100)
    {
      sys_tick=HAL_GetTick();
      TIM2_Freq=TIM2_freq+PX;
      TIM3_Freq=TIM3_freq+PX;
      if(beyondA_flag==1&&TIM2_Freq<PH)
      {
          beyondA_flag=0;
      }
      if(beyondB_flag==1&&TIM3_Freq<PH)
      {
          beyondB_flag=0;
      }


      if(TIM2_Freq>PH)
      {
        if(beyondA_flag==0)
        {
          NHA++;
          beyondA_flag=1;
        }
      }
      if(TIM3_Freq>PH)
      {
		  if(beyondB_flag==0)
        {
        NHB++;
        beyondB_flag=1;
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
	if(TIM2_state==0)
	{
		TIM2_state=1;
		TIM2_val1=HAL_TIM_ReadCapturedValue(htim,TIM_CHANNEL_1);
	}else if(TIM2_state==1)
	{
		TIM2_state=0;
		TIM2_val2=HAL_TIM_ReadCapturedValue(htim,TIM_CHANNEL_1);
		
		if(TIM2_val2>TIM2_val1)
		{
        
				TIM2_freq=1000000/(TIM2_val2-TIM2_val1);
        TIM2_period=TIM2_val2-TIM2_val1;
		}else{
				TIM2_freq=1000000/(0xffffffff-TIM2_val1+TIM2_val2+1);
		    TIM2_period=0xffffffff-TIM2_val1+TIM2_val2+1;
		}

    
	}
    
  }
  
if(htim->Instance==TIM3)
  {
	if(TIM3_state==0)
	{
		TIM3_state=1;
		TIM3_val1=HAL_TIM_ReadCapturedValue(htim,TIM_CHANNEL_1);
	}else if(TIM3_state==1)
	{
		TIM3_state=0;
		TIM3_val2=HAL_TIM_ReadCapturedValue(htim,TIM_CHANNEL_1);
		
		if(TIM3_val2>TIM3_val1)
		{
				TIM3_freq=1000000/(TIM3_val2-TIM3_val1);
        TIM3_period=TIM3_val2-TIM3_val1;
		}else{
				TIM3_freq=1000000/(0xffff-TIM3_val1+TIM3_val2+1);
        TIM3_period=0xffff-TIM3_val1+TIM3_val2+1;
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
