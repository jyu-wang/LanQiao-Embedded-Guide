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
#include "rtc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lcd.h"
#include "stdio.h"
#include "string.h"
#include "stdlib.h"
#include "ctype.h"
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


uint32_t key_tick=0;
uint32_t lcd_tick=0;
uint32_t led_tick=0;
uint32_t logic_tick=0;
uint32_t uart_tick=0;

uint8_t ui_state=0;

uint8_t para_sel=0;

uint8_t led=0;

uint8_t retry_cnt=4;

uint8_t lock=0;

char lcd_buf[100];

char rx_buf[100];

char input[100];
uint8_t input_len=0;



char password[100]="A35#";


uint8_t hour=0;
uint8_t min=0;
uint8_t sec=0;

uint8_t year=0;
uint8_t month=0;
uint8_t day=0;

uint8_t pwm_duty=20;

uint32_t pb4_freq=0;

float pwm_freq=0;

uint16_t time=0;

float F=10;

uint16_t out_time=5000;

uint8_t ch_mode=0;


uint8_t ld1_flag=0,ld2_flag=0,ld3_flag=0;

uint32_t lock_time=10000;

int32_t Para_F=10000;
int8_t Para_D=20;
int8_t Para_T=5;
int8_t Para_CH=0;

int32_t Edit_F=10000;
int8_t Edit_D=20;
int8_t Edit_T=5;
int8_t Edit_CH=0;

int8_t out_T=0;
int32_t out_of=0;
int8_t out_od=0;


uint16_t wait_time=0;


uint8_t lock_flag=0;

uint32_t lock_start_time=0;

uint32_t remain_time=0;


uint32_t retry_start_time=0;

uint8_t retry_flag=0;

uint32_t retry_time=3000;

uint32_t out_start_time=0;

uint8_t out_flag=0;
uint32_t out_remain_time=0;

uint32_t SN=0;
uint32_t ST=0;
uint32_t FN=0;
uint32_t FT=0;

uint8_t remote_flag=0;

int32_t remote_freq=0;

int32_t remote_duty=0;

uint32_t remote_time=0;

RTC_TimeTypeDef recent_ST,recent_FT;

uint32_t recent_freq1=0,recent_freq2=0;

uint32_t remote_start_time=0;

uint32_t remote_remain_time=0;

uint8_t remote_ch=0;

void Out_AutoBack()
{
	if(out_flag)
	{
			uint32_t elapsed_time=HAL_GetTick()-out_start_time;
			
		if(elapsed_time>=out_time)
		{
			out_flag=0;
			LCD_Clear(Black);
			ui_state=0;
		}else{
			out_remain_time=(out_time-elapsed_time+999)/1000;          
		
		}
	
	}

}




void Retry_Auto()
{
	if(retry_flag)
	{
			uint32_t elapsed_time=HAL_GetTick()-retry_start_time;
			
		if(elapsed_time>=retry_time)
		{
			retry_flag=0;
			LCD_Clear(Black);
			ui_state=0;
		}
	
	}
}



void LOCK()
{
	if(lock_flag)
	{
			uint32_t elapsed_time=HAL_GetTick()-lock_start_time;
			
		if(elapsed_time>=lock_time)
		{
			lock_flag=0;
			retry_cnt=4;
			LCD_Clear(Black);
			ui_state=0;
			
		}else{
			remain_time=(lock_time-elapsed_time+999)/1000;
		
		}
	
	}
}

void LED_Disp(uint8_t led_ctrl)
{
	HAL_GPIO_WritePin(GPIOC,GPIO_PIN_All,GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOC,led_ctrl<<8,GPIO_PIN_RESET);
	
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,GPIO_PIN_RESET);
	
}


void PWM_Set(TIM_HandleTypeDef *htim,uint32_t freq,uint8_t duty)
{
	uint32_t arr=1000000/freq;
	uint32_t ccr=arr*duty/100;
	
	__HAL_TIM_SET_AUTORELOAD(htim,arr-1);
	__HAL_TIM_SET_COMPARE(htim,TIM_CHANNEL_1,ccr);
	
	__HAL_TIM_SET_COUNTER(htim,0);
	
	HAL_TIM_PWM_Start(htim,TIM_CHANNEL_1);

}

void remote_pwm_out()
{
	if(remote_flag)
	{
			uint32_t elapsed_time=HAL_GetTick()-remote_start_time;
			
		if(elapsed_time>=remote_time*1000)
		{
			remote_flag=0;
			
			LCD_Clear(Black);
			ui_state=0;
			
		}else{
			if(remote_ch==0){
			PWM_Set(&htim16,remote_freq,remote_duty);
			}else{
			PWM_Set(&htim17,remote_freq,remote_duty);
			}
			
			remote_remain_time=(remote_time*1000-elapsed_time+999)/1000;
		
		}
	
	}
}









uint8_t Key_Scan()
{
	static uint32_t key_start=0;
	
	static uint8_t state=0;
	
	static uint8_t long_flag=0;
	
static uint8_t long_long_flag=0;

	static uint8_t key_num=0;
	
	uint8_t press=(B1||B2||B3||B4);
	
	if(press&&state==0)
	{
    state=1;
	}else if(state==1&&press)
  {
    state=2;
    key_start=HAL_GetTick();
    long_flag=0;
    long_long_flag=0;
	
    if(B1)key_num=1;
    else if(B2)key_num=2;
    else if(B3)key_num=3;
		
    else if(B4){key_num=4;if(ui_state==0)ld3_flag=1;}
  }else if(state==2&&press)
  {
    if(HAL_GetTick()-key_start>=2000)long_flag=1;

    if(HAL_GetTick()-key_start>=3000)long_long_flag=1;
  }else if(state==1&&!press)
  {
    state=0;
  }else if(state==2&&!press)
  {
    state=0;
			ld3_flag=0;
    if(long_long_flag==1)
    {
      key_num+=20;
    }else if(long_flag==1)
    {
      key_num+=10;
    }

    return key_num;

  }
	
	
	return 0;
}

uint8_t Convert_R37_toByte()
{
	HAL_ADC_Start(&hadc2);
	HAL_ADC_PollForConversion(&hadc2,10);
	
	return HAL_ADC_GetValue(&hadc2)/16; 

}

float Get_R38_Volt()
{
	HAL_ADC_Start(&hadc1);
	HAL_ADC_PollForConversion(&hadc1,10);
	
	return HAL_ADC_GetValue(&hadc1)*3.3f/4095.0f; 

}


void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	static uint8_t cap_sta=0;
	static uint32_t val1=0,val2=0;
	uint32_t diff;
	if(htim->Instance==TIM3)
	{
		if(cap_sta==0)
		{
			val1=HAL_TIM_ReadCapturedValue(htim,TIM_CHANNEL_1);
			cap_sta=1;
		}else if(cap_sta==1)
		{
			cap_sta=0;
			val2=HAL_TIM_ReadCapturedValue(htim,TIM_CHANNEL_1);
			
			if(val2>val1)
			{
				diff=val2-val1;
			}else{
				diff=0xffff-val1+val2+1;
			}
			
			pb4_freq=1000000UL/diff;
		}
	}
}
char BytetoChar(uint8_t byte)
{
	if(byte<100)
	{
		return '0'+byte/10;
	
	}else{
		if(byte>=100&&byte<110)return 'A';
		if(byte>=110&&byte<120)return 'B';
		if(byte>=120&&byte<130)return 'C';
		if(byte>=130&&byte<140)return 'D';
		if(byte>=140&&byte<150)return 'E';
		if(byte>=150&&byte<160)return 'F';
		if(byte>=160&&byte<170)return 'X';
		if(byte>=170&&byte<180)return 'Y';
		if(byte>=180&&byte<190)return 'Z';
		if(byte>=190&&byte<200)return '@';
		if(byte>=200&&byte<210)return '#';
		if(byte>=210&&byte<220)return '$';
		if(byte>=220&&byte<230)return '%';
		if(byte>=230&&byte<240)return '&';
		if(byte>=240&&byte<250)return '=';
		if(byte>=250&&byte<=255)return '+';
		
	}

return 0;
}

void Sub_password()
{
	if(strcmp(input,password)==0)
	{
		LCD_Clear(Black);
		ui_state=3;
		out_flag=1;
		out_start_time=HAL_GetTick();
		RTC_TimeTypeDef t;
		HAL_RTC_GetTime(&hrtc,&t,RTC_FORMAT_BIN);
		
		RTC_DateTypeDef d;
		HAL_RTC_GetDate(&hrtc,&d,RTC_FORMAT_BIN);
		SN++;
		recent_ST=t;
		recent_freq1=pb4_freq;
		printf("S:%02d%02d%02d%02d%02d%02d",d.Year,d.Month,d.Date,t.Hours,t.Minutes,t.Seconds);
		
	}else{
		
		
		RTC_TimeTypeDef t;
		HAL_RTC_GetTime(&hrtc,&t,RTC_FORMAT_BIN);
		
		RTC_DateTypeDef d;
		HAL_RTC_GetDate(&hrtc,&d,RTC_FORMAT_BIN);
		FN++;
		recent_FT=t;
		recent_freq2=pb4_freq;
		printf("F:%02d%02d%02d%02d%02d%02d",d.Year,d.Month,d.Date,t.Hours,t.Minutes,t.Seconds);
		retry_cnt--;
		if(retry_cnt>0){
			LCD_Clear(Black);
		ui_state=4;
			retry_start_time=HAL_GetTick();
		retry_flag=1;
		
		}else{
			LCD_Clear(Black);
		ui_state=5;
			lock_start_time=HAL_GetTick();
			lock_flag=1;
		}
	}
	memset(input,0,100);
		input_len=0;

}

int32_t PWM_Adjust()
{
	int32_t ad_freq=Get_R38_Volt()/3.3f*1000-500;
	
	
	return ad_freq;
	

}

void PWM_Output()
{
	
	out_of=Para_F+PWM_Adjust();
	
	if(out_of<0)out_of=0;
	
	if(ch_mode==0)
	{
		PWM_Set(&htim16,out_of,Para_D);
	}else{
		PWM_Set(&htim17,out_of,Para_D);
	}
	

}





void Key_Task()
{
  uint8_t key=Key_Scan();
	
			
	
	if(key==1)
  {
		if(ui_state>2)return;
		LCD_Clear(Black);
    
		
		uint8_t old_state=0;
		
		old_state=ui_state;
		
		if(old_state==1)
		{
			Para_T=Edit_T;
			Para_D=Edit_D;
			Para_F=Edit_F;
			Para_CH=Edit_CH;
			
		}
		ui_state=(ui_state+1)%3;
		para_sel=0;
		
		if(ui_state==1){
			Edit_T=Para_T;
			Edit_D=Para_D;
			Edit_F=Para_F;
			Edit_CH=Para_CH;
			
			
		}
		if(ui_state==2)
		{
			out_time=Para_T*1000;
			
			ch_mode=Para_CH;
		}
		

  }else if(key==2)
  {
    if(ui_state==0)
		{
			input[input_len]=BytetoChar(Convert_R37_toByte());
			input_len++;
		}else if(ui_state==1)
		{
			para_sel=(para_sel+1)%4;
			
		}else if(ui_state==3)
		{
			ui_state=0;
			LCD_Clear(Black);
			para_sel=0;
		}
  }else if(key==3)
  {
    if(ui_state==0)
		{
			Sub_password();
		}else if(ui_state==1)
		{
			
			
			if(para_sel==0)
			{
				Edit_F+=1000;
		
			}else if(para_sel==1)
			{
				Edit_D+=5;
				if(Edit_D>=100)Edit_D=100;
			}else if(para_sel==2)
			{
				Edit_T+=1;
			}else if(para_sel==3)
			{
				Edit_CH=!Edit_CH;
			}
		}
  }else if(key==4)
  {
     if(ui_state==1)
		{
			
			
			if(para_sel==0)
			{
				Edit_F-=1000;
				if(Edit_F<=0)Edit_F=0;
		
			}else if(para_sel==1)
			{
				
				Edit_D-=5;
				if(Edit_D<=0)Edit_D=0;
			}else if(para_sel==2)
			{
				Edit_T-=1;
				if(Edit_T<=0)Edit_T=0;
			}else if(para_sel==3)
			{
				Edit_CH=!Edit_CH;
			}
		}
  }else if(key==12||key==22)
  {
		if(ui_state==0)
		{
    memset(input,0,100);
		input_len=0;
	}
  }



}



void LCD_Task()
{
	RTC_TimeTypeDef t;
	
	RTC_DateTypeDef d;
	
	HAL_RTC_GetTime(&hrtc,&t,RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc,&d,RTC_FORMAT_BIN);
	
	
	uint8_t byte=Convert_R37_toByte();
	
  if(ui_state==0)
	{
		LCD_DisplayStringLine(Line1,(uint8_t*)"       IDLE        ");
		
		sprintf(lcd_buf,"     UN:%s    ",input);
		LCD_DisplayStringLine(Line3,(uint8_t*)lcd_buf);
		
		sprintf(lcd_buf,"     %02d-%02d-%02d     ",d.Year,d.Month,d.Date);
		LCD_DisplayStringLine(Line5,(uint8_t*)lcd_buf);
		
		sprintf(lcd_buf,"     %02d:%02d:%02d     ",t.Hours,t.Minutes,t.Seconds);
		LCD_DisplayStringLine(Line6,(uint8_t*)lcd_buf);
		
		//sprintf(lcd_buf,"     %d--%c--%d     ",byte,BytetoChar(byte),pb4_freq);
		//LCD_DisplayStringLine(Line7,(uint8_t*)lcd_buf);
	
	}else if(ui_state==1)
	{
		
		
		LCD_DisplayStringLine(Line1,(uint8_t*)"       PARA        ");
		
		sprintf(lcd_buf,"     F:%dKHz    ",Edit_F/1000);
		LCD_DisplayStringLine(Line3,(uint8_t*)lcd_buf);
		
		sprintf(lcd_buf,"     D:%d%%     ",Edit_D);
		LCD_DisplayStringLine(Line4,(uint8_t*)lcd_buf);
		
		sprintf(lcd_buf,"     T:%d     ",Edit_T);
		LCD_DisplayStringLine(Line5,(uint8_t*)lcd_buf);
		
		sprintf(lcd_buf,"     CH:%s     ",(Edit_CH)?"PA7":"PA6");
		LCD_DisplayStringLine(Line6,(uint8_t*)lcd_buf);
		
		
		
	}else if(ui_state==2)
	{
		LCD_DisplayStringLine(Line1,(uint8_t*)"       RECD        ");
		if(SN>0){
			sprintf(lcd_buf,"  SN=%d    ",SN);
		LCD_DisplayStringLine(Line3,(uint8_t*)lcd_buf);
			sprintf(lcd_buf,"  ST=%.1f@%02d:%02d:%02d     ",recent_freq1/1000.0f,recent_ST.Hours,recent_ST.Minutes,recent_ST.Seconds);
		LCD_DisplayStringLine(Line4,(uint8_t*)lcd_buf);
			
		}else{
			LCD_DisplayStringLine(Line3,(uint8_t*)"  SN=NA        ");
			LCD_DisplayStringLine(Line4,(uint8_t*)"  ST=NA        ");
			
			
		}
		
		if(FN>0){
		
		sprintf(lcd_buf,"  FN=%d     ",FN);
		LCD_DisplayStringLine(Line5,(uint8_t*)lcd_buf);
		
		sprintf(lcd_buf,"  FT=%.1f@%02d:%02d:%02d     ",recent_freq2/1000.0f,recent_FT.Hours,recent_FT.Minutes,recent_FT.Seconds);
		LCD_DisplayStringLine(Line6,(uint8_t*)lcd_buf);
		}else{
		LCD_DisplayStringLine(Line5,(uint8_t*)"  FN=NA        ");
			LCD_DisplayStringLine(Line6,(uint8_t*)"  FT=NA        ");
			
		}
		
		
	
	}else if(ui_state==3)
	{
		LCD_DisplayStringLine(Line1,(uint8_t*)"       OUTP        ");
		
		sprintf(lcd_buf,"     T:%02d    ",out_remain_time);
		LCD_DisplayStringLine(Line3,(uint8_t*)lcd_buf);
		
		sprintf(lcd_buf,"     OF:%.1fKHz     ",out_of/1000.0f);
		LCD_DisplayStringLine(Line4,(uint8_t*)lcd_buf);
		
		sprintf(lcd_buf,"     OD:%d%%     ",Para_D);
		LCD_DisplayStringLine(Line5,(uint8_t*)lcd_buf);
		
		sprintf(lcd_buf,"     CF:%.1fKHz     ",pb4_freq/1000.0f);
		LCD_DisplayStringLine(Line6,(uint8_t*)lcd_buf);
	
	}else if(ui_state==4)
	{
		LCD_DisplayStringLine(Line1,(uint8_t*)"       OUTP        ");
		LCD_DisplayStringLine(Line3,(uint8_t*)"       FAIL        ");
		sprintf(lcd_buf,"     RETRY:%d     ",retry_cnt);
		LCD_DisplayStringLine(Line4,(uint8_t*)lcd_buf);
	}else if(ui_state==5)
	{
		LCD_DisplayStringLine(Line1,(uint8_t*)"       OUTP        ");
		LCD_DisplayStringLine(Line3,(uint8_t*)"       LOCK        ");
		sprintf(lcd_buf,"     RETRY:%d     ",retry_cnt);
		LCD_DisplayStringLine(Line4,(uint8_t*)lcd_buf);
		sprintf(lcd_buf,"     WAIT:%d     ",remain_time);
		LCD_DisplayStringLine(Line5,(uint8_t*)lcd_buf);
	}


}

int fputc(int ch,FILE *f)
{
  HAL_UART_Transmit(&huart1,(uint8_t*)&ch,1,HAL_MAX_DELAY);
  return ch;
}

void UART_Start()
{
  memset(rx_buf,0,100);
  HAL_UART_Receive_DMA(&huart1,(uint8_t*)rx_buf,100);
	
}


uint8_t checkTime(int hh,int mm,int ss)
{
	if((hh>24||hh<0)||(mm>60||mm<0)||(ss>60||ss<0))
		return 0;
	
	return 1;
}

uint8_t checkDate(int yy,int mo,int da)
{
	if((yy<0||yy>=100)||(mo>12||mo<0)||(da>31||da<0))
		return 0;
	
	return 1;
}

uint8_t checkPassword(char* cmd)
{
	uint8_t have_digit=0,have_alpha=0,have_symble=0;
	uint8_t is_continue=0,is_pass=0;
	uint16_t string_len=strlen(cmd);
	
	for(int i=0;i<string_len;i++)
	{
		
		if(isalpha(cmd[i]))have_alpha=1;
		else if(isdigit(cmd[i]))have_digit=1;
		else{
			have_symble=1;
		}
		
		if(i>=2)
		{
			if((cmd[i-2]==cmd[i-1]-1&&cmd[i-1]-1==cmd[i]-2)||(cmd[i-2]-2==cmd[i-1]-1&&cmd[i-1]-1==cmd[i])||(cmd[i-2]==cmd[i-1]&&cmd[i-1]==cmd[i]))
				is_continue=1;
			
		}
		
			
	}

	if((have_alpha&&have_digit&&have_symble)&&(is_continue==0))
		return 1;
	
	return 0;
	
	
}

void UART_Parse(char *cmd)
{
	char newword[100];
	
	int hh,mm,ss,yy,mo,da;
	
	char ch_str[5];
	
	if(strstr(cmd,"?")!=NULL)
	{
		printf("%s",password);
		
		}else if(sscanf(cmd,"SET:%10s",newword)==1)
	{
		if(checkPassword(newword)){
			strcpy(password,newword);
		printf("OK");
		}else{
			printf("ERROR");
		}
		
		}else if(sscanf(cmd,"TIME:%02d%02d%02d",&hh,&mm,&ss)==3)
	{
		if(checkTime(hh,mm,ss)){
			RTC_TimeTypeDef t={0};
		t.Hours=hh;
		t.Minutes=mm;
		t.Seconds=ss;
		HAL_RTC_SetTime(&hrtc,&t,RTC_FORMAT_BIN);
		printf("OK");
		}else{
			printf("ERROR");
		}
		
		
	}else if(sscanf(cmd,"DATE:%02d%02d%02d",&yy,&mo,&da)==3)
	{
		
		if(checkDate(yy,mo,da)){
			RTC_DateTypeDef d={0};
		d.Year=yy;
		d.Month=mo;
		d.Date=da;
		HAL_RTC_SetDate(&hrtc,&d,RTC_FORMAT_BIN);
		printf("OK");
		}else{
			printf("ERROR");
		}
		}else if(sscanf(cmd,"PA6:%d:%d%%:%d",&remote_freq,&remote_duty,&remote_time)==3)
	{
		remote_flag=1;
		remote_ch=0;
		
		remote_start_time=HAL_GetTick();
	
	}else if(sscanf(cmd,"PA7:%d:%d%%:%d",&remote_freq,&remote_duty,&remote_time)==3)
	{
		remote_flag=1;
		remote_ch=1;
		remote_start_time=HAL_GetTick();
	
	}else{
		printf("ERROR");
	
	}
	
	
}
void UART_Task()
{
	static uint32_t stable_tick;
	
	
	static uint16_t last_len=0;
	
	uint16_t len=100-__HAL_DMA_GET_COUNTER(huart1.hdmarx);
	
	if(len!=last_len)
	{
		last_len=len;
		
		stable_tick=HAL_GetTick();
		return;
	
	}
	
	if(len>0&&HAL_GetTick()-stable_tick>=20)
	{
		UART_Parse(rx_buf);
		
		HAL_UART_AbortReceive(&huart1);
		memset(rx_buf,0,100);
		HAL_UART_Receive_DMA(&huart1,(uint8_t*)rx_buf,100);
		stable_tick=HAL_GetTick();
	
	}

}



void LED_Task()
{
	led=0x00;
	
	if(ld1_flag)led|=0x01;
	if(ld2_flag)led|=0x02;
	if(ld3_flag)
	{
		if((HAL_GetTick()/200)%2==0)
		{
			led|=0x04;
		}
	}

LED_Disp(led);
}

void Logic_Task()
{
	
	PWM_Adjust();
	
	if(lock_flag){
	LOCK();
		ld2_flag=1;
		return;
	}else{
		ld2_flag=0;
	}
	if(retry_flag)
	Retry_Auto();
	if(out_flag){
		PWM_Output();
	Out_AutoBack();
	}
	if(out_flag||remote_flag)
	{
		ld1_flag=1;
	}else{
		ld1_flag=0;
		HAL_TIM_PWM_Stop(&htim16,TIM_CHANNEL_1);
		HAL_TIM_PWM_Stop(&htim17,TIM_CHANNEL_1);
	}
	
	if(remote_flag==1)
	{
		remote_pwm_out();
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
  MX_ADC1_Init();
  MX_ADC2_Init();
  MX_RTC_Init();
  MX_TIM3_Init();
  MX_TIM16_Init();
  MX_USART1_UART_Init();
  MX_TIM17_Init();
  /* USER CODE BEGIN 2 */


  LCD_Init();
	LCD_Clear(Black);
	LCD_SetBackColor(Black);
	LCD_SetTextColor(White);
  
	HAL_TIM_IC_Start_IT(&htim3,TIM_CHANNEL_1);
	
	
	UART_Start();
	//printf("UART Start!\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		uint32_t now=HAL_GetTick();
		if(now-key_tick>=10)
		{
			key_tick=now;
			Key_Task();
			
		}
		if(now-uart_tick>=10)
		{
			uart_tick=now;
			UART_Task();
			
		}
		if(now-logic_tick>=100)
		{
			logic_tick=now;
			Logic_Task();
			
		}
		if(now-lcd_tick>=100)
		{
			lcd_tick=now;
			LCD_Task();
			
		}
		
		LED_Task();
		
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
