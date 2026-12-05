#include "bsp_led.h"

void LED_Disp(uint8_t dsLED)
{
    /* PC8~PC15 为低电平点亮；先全部拉高确保 8 盏灯全部熄灭 */
    HAL_GPIO_WritePin(GPIOC, (uint16_t)0xFF00U, GPIO_PIN_SET);
    /* 再将需要点亮的对应位拉低 */
    HAL_GPIO_WritePin(GPIOC, (uint16_t)((uint16_t)dsLED << 8U), GPIO_PIN_RESET);

    /* PD2 给一个高脉冲：透明放行 PC8~PC15 状态到 74HC573，随后锁死 */
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}
