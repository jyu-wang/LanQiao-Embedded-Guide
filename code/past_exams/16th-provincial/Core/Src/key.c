#include "key.h"

#define B1 !(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_0))
#define B2 !(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_1))
#define B3 !(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_2))
#define B4 !(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_0))

uint8_t Key_Scan(void)
{
    static uint8_t state=0;
    static uint8_t press=0;
    static uint32_t time=0;


    press=(B1||B2||B3||B4);

    if(state==0&&press)
    {
        state=1;
    }else if(state==1&&press)
    {

        state=2;
        if(B1)return 1;
        if(B3)return 3;
        if(B4)return 4;
        if(B2)state=3;

    }else if(state==1&&!press)
    {
        state=0;
    }else if(state==2&&!press)
    {
        state=0;
    }else if(state==3&&B2)
    {
        if(time<=200)time++;

        if(time>=200){state=4;time=0;}
    }else if(state==3&&!B2)
    {
        state=0;
        return 2;
    }else if(state==4&&!B2)
    {
        state=0;
        return 12;

    }
    return 0;


}
