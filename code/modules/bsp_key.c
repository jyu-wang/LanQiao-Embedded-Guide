#include "bsp_key.h"

static uint8_t Key_ReadRaw(void)
{
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET) return 1U;
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_RESET) return 2U;
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2) == GPIO_PIN_RESET) return 3U;
    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET) return 4U;
    return 0U;
}

Key_Event_t Key_Scan_Task(uint16_t long_ticks)
{
    static uint8_t  key_state = 0U;
    static uint8_t  key_id = 0U;
    static uint16_t hold_cnt = 0U;
    static uint8_t  long_fired = 0U;

    uint8_t raw = Key_ReadRaw();
    Key_Event_t evt = KEY_NONE;

    switch (key_state)
    {
        case 0U: /* 空闲等待按下 */
            if (raw != 0U)
            {
                key_id = raw;
                hold_cnt = 0U;
                long_fired = 0U;
                key_state = 1U;
            }
            break;

        case 1U: /* 消抖确认：连续两拍（10ms后）仍按下才算真实按下 */
            if (raw == key_id)
            {
                key_state = 2U;
            }
            else
            {
                key_state = 0U;
            }
            break;

        case 2U: /* 持续按下计时与松手判定 */
            if (raw == key_id)
            {
                if (hold_cnt < 0xFFFFU)
                {
                    hold_cnt++;
                }
                if ((long_ticks > 0U) && (!long_fired) && (hold_cnt >= long_ticks))
                {
                    long_fired = 1U;
                    evt = (Key_Event_t)(KEY_B1_LONG + (key_id - 1U));
                }
            }
            else
            {
                /* 松手时若尚未触发过长按，则判定为一次短按 */
                if (!long_fired)
                {
                    evt = (Key_Event_t)(KEY_B1_SHORT + (key_id - 1U));
                }
                key_state = 0U;
                key_id = 0U;
                hold_cnt = 0U;
                long_fired = 0U;
            }
            break;

        default:
            key_state = 0U;
            break;
    }

    return evt;
}
