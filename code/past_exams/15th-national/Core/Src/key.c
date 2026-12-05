#include "key.h"

#define B1 (!HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0))
#define B2 (!HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1))
#define B3 (!HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2))
#define B4 (!HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0))

static uint8_t Key_Read(void)
{
    if(B3 && B4) return 34;
    if(B1) return 1;
    if(B2) return 2;
    if(B3) return 3;
    if(B4) return 4;
    return 0;
}

uint8_t Key_Scan(void)
{
    static uint8_t state = 0;
    static uint8_t key_num = 0;
    static uint32_t tick_start = 0;
    static uint8_t long_flag = 0;

    uint8_t key_now = Key_Read();
    uint8_t press = (key_now != 0);

    if(state == 0 && press)
    {
        state = 1;
    }
    else if(state == 1 && press)
    {
        state = 2;
        key_num = key_now;
        tick_start = HAL_GetTick();
        long_flag = 0;
    }
    else if(state == 1 && !press)
    {
        state = 0;
    }
    else if(state == 2 && press)
    {
        if(key_num == 34 && key_now == 34 && HAL_GetTick() - tick_start >= 2000)
        {
            long_flag = 1;
        }
    }
    else if(state == 2 && !press)
    {
        state = 0;

        if(long_flag)
            return 34;

        if(key_num != 34)
            return key_num;
    }

    return 0;
}
