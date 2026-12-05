#include "bsp_pwm_ic.h"

volatile IC_Channel_t g_ic_tim2 = {0};
volatile IC_Channel_t g_ic_tim3 = {0};

void PWM_Set(TIM_HandleTypeDef *htim, uint32_t channel, uint32_t freq_hz, uint8_t duty)
{
    uint32_t arr;
    uint32_t ccr;

    if (freq_hz < 16) freq_hz = 16; /* 防止 16 位定时器 ARR 超出 65535 */
    if (duty > 100) duty = 100;

    arr = (1000000UL / freq_hz) - 1;
    ccr = ((arr + 1) * duty) / 100;

    __HAL_TIM_SET_AUTORELOAD(htim, arr);
    __HAL_TIM_SET_COMPARE(htim, channel, ccr);
    if (htim->Instance->CNT > arr)
    {
        __HAL_TIM_SET_COUNTER(htim, 0);
    }
}

static void IC_Step(volatile IC_Channel_t *ch, TIM_HandleTypeDef *htim,
                    uint32_t tim_channel, uint32_t max_cnt)
{
    uint32_t diff;

    if (ch->state == 0)
    {
        ch->cap1 = HAL_TIM_ReadCapturedValue(htim, tim_channel);
        ch->state = 1;
    }
    else
    {
        ch->cap2 = HAL_TIM_ReadCapturedValue(htim, tim_channel);
        if (ch->cap2 >= ch->cap1)
        {
            diff = ch->cap2 - ch->cap1;
        }
        else
        {
            diff = (max_cnt - ch->cap1) + ch->cap2 + 1;
        }

        if (diff > 0)
        {
            ch->freq_hz = 1000000UL / diff;
        }
        ch->last_tick = HAL_GetTick();
        ch->state = 0;
    }
}

void IC_Capture_Handler(TIM_HandleTypeDef *htim)
{
    if ((htim->Instance == TIM2) && (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1))
    {
        IC_Step(&g_ic_tim2, htim, TIM_CHANNEL_1, 0xFFFFFFFFUL);
    }
    else if ((htim->Instance == TIM3) && (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1))
    {
        IC_Step(&g_ic_tim3, htim, TIM_CHANNEL_1, 0xFFFFUL);
    }
}

uint32_t IC_Get_Freq(volatile IC_Channel_t *ch, uint32_t timeout_ms)
{
    if ((ch->freq_hz > 0) && ((HAL_GetTick() - ch->last_tick) > timeout_ms))
    {
        ch->freq_hz = 0;
    }
    return ch->freq_hz;
}
