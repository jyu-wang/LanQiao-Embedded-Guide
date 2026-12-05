#include "bsp_key.h"

#define B1 (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET)
#define B2 (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_RESET)
#define B3 (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2) == GPIO_PIN_RESET)
#define B4 (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET)

static uint8_t Key_Read(void)
{
    if (B3 && B4) return 34; /* 组合键优先判断 */
    if (B1) return 1;
    if (B2) return 2;
    if (B3) return 3;
    if (B4) return 4;
    return 0;
}

uint8_t Key_Scan(void)
{
    static uint8_t  state = 0;
    static uint8_t  key_num = 0;
    static uint32_t tick_start = 0;
    static uint8_t  long_flag = 0;

    uint8_t key_now = Key_Read();
    uint8_t press = (key_now != 0);

    if (state == 0 && press)
    {
        state = 1;                  /* 第 1 次检测到按下，等 10ms 消抖 */
    }
    else if (state == 1 && press)
    {
        state = 2;                  /* 10ms 后仍按下，确认按键有效 */
        key_num = key_now;
        tick_start = HAL_GetTick();
        long_flag = 0;
    }
    else if (state == 1 && !press)
    {
        state = 0;                  /* 抖动，退回空闲 */
    }
    else if (state == 2 && press)
    {
        if (HAL_GetTick() - tick_start >= 1000)
        {
            long_flag = 1;          /* 按住超过 1 秒记为长按 */
        }
    }
    else if (state == 2 && !press)
    {
        state = 0;                  /* 松手后再返回键值，一次按键只返回一次 */
        if (long_flag)
        {
            return (key_num == 34) ? 34 : (uint8_t)(key_num + 10);
        }
        return (key_num == 34) ? 0 : key_num;
    }

    return 0;
}
