#include "key.h"

/* 
按键按下为1，松开为0
如果你的板子是低电平按下，这种写法最稳
*/
#define B1 (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET)
#define B2 (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_RESET)
#define B3 (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2) == GPIO_PIN_RESET)
#define B4 (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET)

/*
返回值说明：
1  -> B1短按
2  -> B2短按
3  -> B3短按
4  -> B4短按
13 -> B3长按
14 -> B4长按
*/
uint8_t Key_Scan(void)
{
    static uint8_t key_state = 0;
    static uint8_t key_value = 0;
    static uint16_t key_time = 0;
    static uint8_t key_long_flag = 0;

    uint8_t key_press = (B1 || B2 || B3 || B4);

    /* 状态0：等待按下 */
    if(key_state == 0)
    {
        if(key_press)
        {
            key_state = 1;

            if(B1) key_value = 1;
            else if(B2) key_value = 2;
            else if(B3) key_value = 3;
            else if(B4) key_value = 4;
        }
    }

    /* 状态1：消抖确认 */
    else if(key_state == 1)
    {
        if(key_press)
        {
            key_state = 2;
            key_time = 0;
            key_long_flag = 0;

            /* B1、B2 直接返回短按 */
            if(key_value == 1) return 1;
            if(key_value == 2) return 2;
            /* B3、B4 先不返回，等待区分长短按 */
        }
        else
        {
            key_state = 0;
        }
    }

    /* 状态2：按住保持 */
    else if(key_state == 2)
    {
        if(key_press)
        {
            /* 只有 B3 / B4 需要长按计时 */
            if(key_value == 3 || key_value == 4)
            {
                if(key_time < 3000) key_time++;

                /* 10ms扫描一次，100次=1秒，200次=2秒 */
                if(key_time >= 100)
                {
                    key_long_flag = 1;
                }
            }
        }
        else
        {
            key_state = 3;
        }
    }

    /* 状态3：松手后返回 */
    else if(key_state == 3)
    {
        if(!key_press)
        {
            key_state = 0;

            if(key_value == 3)
            {
                if(key_long_flag) return 13;
                else return 3;
            }
            else if(key_value == 4)
            {
                if(key_long_flag) return 14;
                else return 4;
            }
        }
        else
        {
            key_state = 2;
        }
    }

    return 0;
}
