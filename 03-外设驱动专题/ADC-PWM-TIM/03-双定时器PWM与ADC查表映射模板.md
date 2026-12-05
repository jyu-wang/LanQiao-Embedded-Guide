# 双定时器 PWM 与 ADC 查表映射模板

> [!NOTE]
> **核心结论**
> 你的 ADC 单次读取、输入捕获两次差值法都可以继续用。真正必须改观念的是 PWM：同一个定时器的不同通道不能不同频率。

## 1. PWM：同一个定时器不同通道不能不同频率

同一个 TIM 的 CH1/CH2/CH3/CH4 共用同一个 `ARR`，所以频率相同，只能 CCR 不同，也就是占空比不同。

如果题目要求：

```text
PA6 = 1000Hz
PA7 = 4000Hz
```

不能用：

```text
TIM3_CH1 -> PA6
TIM3_CH2 -> PA7
```

因为 TIM3 只有一个 ARR。

应该用两个定时器，例如：

```text
PA6 -> TIM3_CH1
PA7 -> TIM17_CH1   // 具体引脚复用以 CubeMX 可选项为准
```

## 2. 双定时器 PWM 模板

```c
void PWM_Set(TIM_HandleTypeDef *htim, uint32_t channel, uint32_t freq, uint8_t duty)
{
    uint32_t timer_clk = 1000000;  // 假设 PSC 后计数频率 1MHz
    uint32_t arr;

    if(freq == 0) freq = 1;
    if(duty > 100) duty = 100;

    arr = timer_clk / freq - 1;

    __HAL_TIM_SET_AUTORELOAD(htim, arr);
    __HAL_TIM_SET_COMPARE(htim, channel, (arr + 1) * duty / 100);
    __HAL_TIM_SET_COUNTER(htim, 0);
    HAL_TIM_GenerateEvent(htim, TIM_EVENTSOURCE_UPDATE);
    HAL_TIM_PWM_Start(htim, channel);
}

void PWM_A_Set(uint32_t freq, uint8_t duty)
{
    PWM_Set(&htim3, TIM_CHANNEL_1, freq, duty);   // 例：PA6
}

void PWM_B_Set(uint32_t freq, uint8_t duty)
{
    PWM_Set(&htim17, TIM_CHANNEL_1, freq, duty);  // 例：PA7
}
```

## 3. ADC 单次读取模板

你想保留单次读取完全可以。国赛多数评测看的是显示格式/区间映射，不会因为偶尔抖 0.01V 就大扣。

```c
float ADC_Read_Volt(void)
{
    uint16_t adc;

    HAL_ADC_Start(&hadc2);
    HAL_ADC_PollForConversion(&hadc2, 10);
    adc = HAL_ADC_GetValue(&hadc2);
    HAL_ADC_Stop(&hadc2);

    return adc * 3.3f / 4095.0f;
}
```

## 4. 什么时候需要平均？

> [!TIP]
> **真正得分点**
> 如果 ADC 只用于显示，单次够用；如果 ADC 用来决定 PWM 占空比边界，比如 0.5V/1.0V/1.5V 分段，电位器刚好卡边界时可以 4~8 次平均。

```c
float ADC_Read_Volt_Avg(void)
{
    uint32_t sum = 0;
    for(uint8_t i = 0; i < 8; i++) {
        HAL_ADC_Start(&hadc2);
        HAL_ADC_PollForConversion(&hadc2, 10);
        sum += HAL_ADC_GetValue(&hadc2);
        HAL_ADC_Stop(&hadc2);
    }
    return (sum / 8.0f) * 3.3f / 4095.0f;
}
```

## 5. ADC 查表映射模板

适合第15届电压映射占空比。

```c
uint8_t Duty_A_ByVolt(float v)
{
    if(v < 0.5f) return 10;
    if(v < 1.0f) return 30;
    if(v < 1.5f) return 50;
    if(v < 2.0f) return 70;
    if(v < 2.5f) return 90;
    return 95;
}

uint8_t Duty_B_ByVolt(float v)
{
    if(v < 0.5f) return 5;
    if(v < 1.0f) return 25;
    if(v < 1.5f) return 45;
    if(v < 2.0f) return 65;
    if(v < 2.5f) return 85;
    return 90;
}
```

## 6. 输入捕获：两次差值法

你的原模板可以继续用，TIM2 是 32 位时更不容易溢出。

```c
uint32_t cap_last = 0;
uint32_t cap_freq = 0;
uint8_t cap_first = 1;

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if(htim->Instance == TIM2 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {
        uint32_t now = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);

        if(cap_first) {
            cap_last = now;
            cap_first = 0;
        } else {
            uint32_t diff = now - cap_last;  // 32位定时器自然溢出也能算
            cap_last = now;
            if(diff > 0) cap_freq = 1000000UL / diff;
        }
    }
}
```

## 7. 输入捕获：清零法

更短、更好背，但要求你确认只用这个定时器做测频，不和别的计时任务共用。

```c
uint32_t cap_freq = 0;

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if(htim->Instance == TIM2 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {
        uint32_t period = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
        __HAL_TIM_SET_COUNTER(htim, 0);

        if(period > 0)
            cap_freq = 1000000UL / period;
    }
}
```

## 8. 两种输入捕获该怎么选？

| 方法 | 优点 | 缺点 | 建议 |
|---|---|---|---|
| 两次差值法 | 通用，不会重置计数器 | 代码略多，要处理第一次捕获 | 你原模板可保留 |
| 清零法 | 短，好背，周期直接等于捕获值 | 会重置定时器，不适合共用计时 | 比赛专项测频很好用 |

> [!CAUTION]
> **致命避坑**
> 输入捕获评测不对时，不要第一反应重写算法。先查 CubeMX：引脚复用、输入捕获极性、PSC 后计数频率、是否 `HAL_TIM_IC_Start_IT`、NVIC 是否打开。很多时候是配置问题，不是两次差值法错。

---

## 相关笔记

- [ADC + PWM + 输入捕获测频闭环实战](./02-ADC-PWM-输入捕获测频闭环实战.md)
- [第 16 届省赛双路 ADC 与 PWM 解析](../../06-历年赛题解析/省赛/第16届省赛-双路ADC与PWM闭环综合解析.md)
