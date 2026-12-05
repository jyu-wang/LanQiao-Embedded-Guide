#include "bsp_led.h"

void LED_Disp(uint8_t dsLED)
{
    /* PC8~PC15 为低电平点亮；先灭全部 8 盏灯（只拉高高 8 位，不动 LCD 低 8 位） */
    HAL_GPIO_WritePin(GPIOC, 0xFF00, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOC, (uint16_t)(dsLED << 8), GPIO_PIN_RESET);
    /* 开锁存器放行 -> 关锁存器锁死，防止 LCD 刷屏连带闪烁 */
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}
