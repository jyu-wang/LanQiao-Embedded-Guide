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
#include "dma.h"
#include "rtc.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lcd.h"
#include "i2c_hal.h"
#include "stdio.h"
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


#define B1 !(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_0))
#define B2 !(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_1))
#define B3 !(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_2))
#define B4 !(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_0))

#define RX_SIZE 100

uint8_t rx_buf[RX_SIZE];

uint8_t ui_state=0;

uint32_t key_tick=0;

uint32_t lcd_tick=0;

uint32_t led_tick=0;

uint32_t logic_tick=0;

uint32_t uart_tick=0;

uint16_t last_len=0;

uint32_t stable_tick=0;

char recstr[100];
uint8_t lcd_buf[100];

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


void LED_Disp(uint8_t led_ctrl)
{
	
	HAL_GPIO_WritePin(GPIOC,GPIO_PIN_All,GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOC,led_ctrl<<8,GPIO_PIN_RESET);
	
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,GPIO_PIN_RESET);
	
}

int fputc(int ch,FILE *f)
{
	HAL_UART_Transmit(&huart1,(uint8_t*)&ch,1,HAL_MAX_DELAY);

	return ch;

}

uint8_t Key_Scan(void)
{
	static uint8_t key_num=0;
	static uint8_t press=0;
	static uint32_t key_start=0;
	static uint8_t long_flag=0;
	static uint8_t key_state=0;
	
	press=(B1||B2||B3||B4);
	
	if(key_state==0&&press)
	{
		key_state=1;
	}else if(key_state==1&&press)
	{
		key_state=2;
		long_flag=0;
		key_start=HAL_GetTick();
		
		if(B1)key_num=1;
		if(B2)key_num=2;
		if(B3)key_num=3;
		if(B4)key_num=4;
	}else if(key_state==2&&press)
	{
		if(HAL_GetTick()-key_start>=1000)long_flag=1;
	
	}else if(key_state==2&&!press)
	{
		key_state=0;
		
		if(long_flag==1)key_num+=10;
		
		return key_num;
	}else if(key_state==1&&!press)
	{
		key_state=0;
	}

return 0;
}

void key_Task()
{
		uint8_t key_value=Key_Scan();
		if(key_value==1)
		{
		LED_Disp(0x01);
		}else if(key_value==2)
		{
		LED_Disp(0x02);
		}else if(key_value==3)
		{
		LED_Disp(0x04);
		}else if(key_value==4)
		{
		LED_Disp(0x08);
		}else if(key_value==11)
		{
		LED_Disp(0x10);
		}else if(key_value==12)
		{
		LED_Disp(0x20);
		}else if(key_value==13)
		{
		LED_Disp(0x40);
		}else if(key_value==14)
		{
		LED_Disp(0x80);
		}
	


}

void UART_Start()
{
		memset(rx_buf,0,sizeof(rx_buf));
	
		HAL_UART_Receive_DMA(&huart1,rx_buf,RX_SIZE);
	
}

void UART_Restart()
{
	
	HAL_UART_AbortReceive(&huart1);
	memset(rx_buf,0,sizeof(rx_buf));
	
	
	
	HAL_UART_Receive_DMA(&huart1,rx_buf,RX_SIZE);
	
	last_len=0;
}

void UART_Parse(char* cmd)
{
	int x,y,z;
	if(strstr(cmd,"Hello")!=NULL)
	{
		printf("hello!\n");
	
	}else if(strstr(cmd,"Hi")!=NULL)
	{
		printf("hi!\n");
	
	}else if(sscanf(cmd,"(%d,%d,%d)",&x,&y,&z)==3)
	{
		printf("x=%d,y=%d,z=%d",x,y,z);
	
	}else if(sscanf(cmd,"(%d,%d,%d)",&x,&y,&z)==3)
	{
		printf("x=%d,y=%d,z=%d",x,y,z);
	
	}else
	{
		printf("error command!");
	}
	
	strcpy(recstr,cmd);

}



void UART_Task()
{
	
	
  uint16_t len=RX_SIZE-__HAL_DMA_GET_COUNTER(huart1.hdmarx);
  
	if(len!=last_len)
	{
		last_len=len;
		
		stable_tick=HAL_GetTick();
		
		return;
	
	}
	
	if(HAL_GetTick()-stable_tick>=20&&len>0)
	{
		UART_Parse(rx_buf);
		UART_Restart();
	}

	
}


void LCD_Task()
{
		sprintf(lcd_buf,"RECE=%s",recstr);
		LCD_DisplayStringLine(Line1,lcd_buf);
		

}


void RTC_Set_Time(uint8_t year,uint8_t month,uint8_t day,uint8_t hour,uint8_t min,uint8_t sec)
{
	RTC_TimeTypeDef sTime={0};
	
	RTC_DateTypeDef sDate={0};
	
	sTime.Hours=hour;
	sTime.Minutes=min;
	sTime.Seconds=sec;
	sTime.DayLightSaving=RTC_DAYLIGHTSAVING_NONE;
	sTime.StoreOperation=RTC_STOREOPERATION_RESET;
	
	sDate.Year=year;
	sDate.Month=month;
	sDate.Date=day;
	
	HAL_RTC_SetTime(&hrtc,&sTime,RTC_FORMAT_BIN);
	
	HAL_RTC_SetDate(&hrtc,&sDate,RTC_FORMAT_BIN);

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
  MX_USART1_UART_Init();
  MX_RTC_Init();
  /* USER CODE BEGIN 2 */

	LCD_Init();
	LCD_Clear(Black);
	LCD_SetBackColor(Black);
	LCD_SetTextColor(White);

	LED_Disp(0x00);
	UART_Start();
	printf("UART Start!");	
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		if(HAL_GetTick()-key_tick>=10)
		{
			key_tick=HAL_GetTick();
			key_Task();
			
		}
		
		if(HAL_GetTick()-uart_tick>=10)
		{
			uart_tick=HAL_GetTick();
			UART_Task();
			
		}
		
		
		
		if(HAL_GetTick()-lcd_tick>=100)
		{
			lcd_tick=HAL_GetTick();
			LCD_Task();
			
		}
		
		
		
		if(HAL_GetTick()-led_tick>=10)
		{
			led_tick=HAL_GetTick();
			
			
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_LSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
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
