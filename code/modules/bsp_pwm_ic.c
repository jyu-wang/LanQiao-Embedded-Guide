#include "bsp_pwm_ic.h"

volatile IC_Channel_t g_ic_tim2 = {0};
volatile IC_Channel_t g_ic_tim3 = {0};

void PWM_Set(TIM_HandleTypeDef *htim, uint32_t channel, uint32_t freq_hz, uint8_t duty)
{
    uint32_t arr;
    uint32_t ccr;

    if (freq_hz < 16U) freq_hz = 16U; /* 防止 16 位定时器 ARR 超出 65535 */
    if (duty > 100U) duty = 100U;

    arr = (1000000UL / freq_hz) - 1UL;
    ccr = ((arr + 1UL) * (uint32_t)duty) / 100UL;

    __HAL_TIM_SET_AUTORELOAD(htim, arr);
    __HAL_TIM_SET_COMPARE(htim, channel, ccr);
    if (htim->Instance->CNT > arr)
    {
        __HAL_TIM_SET_COUNTER(htim, 0U);
    }
}

static void IC_Step(volatile IC_Channel_t *ch, TIM_HandleTypeDef *htim,
                    uint32_t tim_channel, uint32_t max_cnt)
{
    uint32_t diff;

    if (ch->state == 0U)
    {
        ch->cap1 = HAL_TIM_ReadCapturedValue(htim, tim_channel);
        ch->state = 1U;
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
            diff = (max_cnt - ch->cap1) + ch->cap2 + 1UL;
        }

        if (diff > 0UL)
        {
            ch->freq_hz = 1000000UL / diff;
        }
        ch->last_tick = HAL_GetTick();
        ch->state = 0U;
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
    if ((ch->freq_hz > 0UL) && ((HAL_GetTick() - ch->last_tick) > timeout_ms))
    {
        ch->freq_hz = 0UL;
    }
    return ch->freq_hz;
}
