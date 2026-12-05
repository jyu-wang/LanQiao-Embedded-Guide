#include "bsp_adc.h"

float ADC_Read_Voltage(ADC_HandleTypeDef *hadc)
{
    uint32_t raw = 0U;

    HAL_ADC_Start(hadc);
    if (HAL_ADC_PollForConversion(hadc, 10U) == HAL_OK)
    {
        raw = HAL_ADC_GetValue(hadc);
    }
    HAL_ADC_Stop(hadc);

    return ((float)raw * 3.3f) / 4095.0f;
}

float ADC_Read_Avg(ADC_HandleTypeDef *hadc, uint8_t times)
{
    float sum = 0.0f;
    uint8_t i;

    if (times == 0U) return 0.0f;
    for (i = 0U; i < times; i++)
    {
        sum += ADC_Read_Voltage(hadc);
    }
    return sum / (float)times;
}

float ADC_Read_Channel(ADC_HandleTypeDef *hadc, uint32_t channel)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    sConfig.Channel      = channel;
    sConfig.Rank         = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_24CYCLES_5;
    sConfig.SingleDiff   = ADC_SINGLE_ENDED;
    sConfig.OffsetNumber = ADC_OFFSET_NONE;
    sConfig.Offset       = 0U;

    HAL_ADC_ConfigChannel(hadc, &sConfig);
    return ADC_Read_Voltage(hadc);
}
