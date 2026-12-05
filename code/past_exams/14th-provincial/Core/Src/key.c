#include "key.h"

#define B1 !(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_0))
#define B2 !(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_1))
#define B3 !(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_2))
#define B4 !(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_0))



uint8_t Key_Scan(void)
{
	static uint32_t key_time=0;
	static uint8_t state=0;
	uint8_t press=(B1||B2||B3||B4);
	
	if(state==0&&press)
	{
		state=1;
	}else if(state==1&&press)
	{
		if(B1){state=2;return 1;}
		if(B2){state=2;return 2;}
		if(B3){state=2;return 3;}
		if(B4){state=3;key_time=0;}
	
	}else if(state==2&&!press)
	{
		state=0;
	}else if(state==3&&B4)
	{
		if(key_time<=200)key_time++;
		
		if(key_time>200)state=4;
	}else if(state==3&&!B4)
	{
		state=0;
		return 4;
	
	}else if(state==4&&!B4)
	{
		state=0;
		return 14;
	
	}else if(state==1&&!press)
	{
		state=0;
	}
		

	return 0;

}