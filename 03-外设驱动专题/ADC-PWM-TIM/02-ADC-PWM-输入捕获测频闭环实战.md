# ADC + PWM + 输入捕获测频闭环实战

> [!NOTE]
> **模块定位**
> **省赛分值最重、最容易拉开差距的核心模块**
> 高频出现：
> - 停车计费（PWM + 测频）
> - 频率测量
> - 模拟采集与输出控制
>
> 本笔记通过一个 **完整自测闭环项目**，把 ADC / PWM / 测频一次性打通。

---

## 自测闭环实验设计（强烈建议实操）

> [!TIP]
> **实验目标**
> - ADC 采集电位器电压
> - 电压 → 控制 PWM 占空比
> - PWM 输出 → 输入捕获测频
> - 电压 / 占空比 / 频率 **实时显示到 LCD**

### 必要硬件操作

- 用 **杜邦线** 将：
  - `PA1（PWM 输出）`
  - `PA7（输入捕获）`
- **物理短接**

---

## 第一阶段｜CubeMX 起手式（防死机命脉）

### 1. SYS 与时钟树

- `System Core → SYS → Debug`
  - `Serial Wire`
- `System Core → RCC → High Speed Clock`
  - `Crystal / Ceramic Resonator`
- `Clock Configuration`
  - `HCLK = 80 MHz`

---

### 2. LCD / LED 引脚占位（防乱闪）

- **PC0 ~ PC15**
  - `GPIO_Output`
  - 默认电平：`High`
- **PD2（锁存器）**
  - `GPIO_Output`
  - 默认电平：`Low`
- **LCD 控制线**
  - `PA8 / PB5 / PB8 / PB9`
  - `GPIO_Output`

---

### 3. Keil 烧录关键配置

- CubeMX：
  - 勾选 `Generate peripheral initialization as a pair of '.c/.h' files`
- Keil → Options for Target：
  - Target：`Use MicroLIB`
  - Debug：`CMSIS-DAP Debugger`
  - Flash：`Reset and Run`

> [!CAUTION]
> **不勾 MicroLIB = sprintf 浮点数直接黑屏**

---

## 第二阶段｜ADC + TIM 专项配置

---

### 1. ADC 配置（R37 电位器）

- 引脚：`PB15`
- `Analog → ADC2`
- 选择：
  `IN15 Single-ended`
- 参数：
  - 12-bit
  - Right alignment（默认）

---

### 2. PWM 输出（PA1）

- 引脚：`PA1 → TIM2_CH2`
- `Timers → TIM2`
- Channel2：
  - `PWM Generation CH2`

#### 关键参数（必须会算）

- `Prescaler`：`80-1`
  - 80MHz → 1MHz（1µs）
- `Counter Period (ARR)`：`1000-1`
  - PWM 频率 = **1kHz**
- `Pulse (CCR)`：`500`
  - 初始占空比 50%

---

### 3. 输入捕获测频（PA7）

- 引脚：`PA7 → TIM3_CH2`
- `Timers → TIM3`
- Channel2：
  - `Input Capture direct mode`
- 参数：
  - Prescaler：`80-1`
  - ARR：`65535`
  - Polarity：`Rising Edge`
- NVIC：
  - 勾选 `TIM3 global interrupt`

---

## 第三阶段｜核心代码（main.c）

> [!NOTE]
> LCD 驱动需提前移植：`lcd.c / lcd.h / fonts.h`

---

### 1. 全局变量

```c
#include "lcd.h"
#include <stdio.h>

char lcd_buf[30];          // LCD 缓冲区 >20
float r37_volt = 0.0f;     // 电位器电压
uint32_t capture_freq = 0;

// 输入捕获状态
uint32_t val1 = 0, val2 = 0;
uint8_t capture_flag = 0;
```

---

### 2. ADC 读取函数（最稳）

```c
double Get_ADC_Volt(void)
{
    uint32_t adc_val;
    HAL_ADC_Start(&hadc2);
    HAL_ADC_PollForConversion(&hadc2, 10);
    adc_val = HAL_ADC_GetValue(&hadc2);
    return adc_val * 3.3 / 4095.0;
}
```

---

### 3. 输入捕获中断回调（测频核心）

```c
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM3)
    {
        if (capture_flag == 0)
        {
            val1 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
            capture_flag = 1;
        }
        else
        {
            val2 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);

            if (val2 >= val1)
                capture_freq = 1000000 / (val2 - val1);
            else
                capture_freq = 1000000 / (0xFFFF - val1 + val2 + 1);

            capture_flag = 0;
        }
    }
}
```

---

### 4. main 初始化顺序（不能乱）

```c
LCD_Init();
LCD_Clear(Black);
LCD_SetBackColor(Black);
LCD_SetTextColor(White);

HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
HAL_TIM_IC_Start_IT(&htim3, TIM_CHANNEL_2);
```

---

### 5. 主循环逻辑（闭环）

```c
r37_volt = Get_ADC_Volt();

uint32_t pwm_duty = (uint32_t)((r37_volt / 3.3f) * 1000);
__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, pwm_duty);

LCD_DisplayStringLine(Line1, (uint8_t *)"    Sys Status      ");

sprintf(lcd_buf, "  Volt : %.2f V     ", r37_volt);
LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);

sprintf(lcd_buf, "  Duty : %d /1000  ", pwm_duty);
LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);

sprintf(lcd_buf, "  Freq : %d Hz      ", capture_freq);
LCD_DisplayStringLine(Line7, (uint8_t *)lcd_buf);

HAL_Delay(150);
```

---

## 满分测试与避坑清单

### 必须满足的现象

- `Volt`：0.00V ~ 3.30V 平滑变化

- `Duty`：0 ~ 1000 同步变化

- `Freq`：稳定 ≈ **1000 Hz（±5%）**

---

### 常见大坑

> [!CAUTION]
> **频率**
> = 0

- 忘记 PA1 ↔ PA7 杜邦线

- 忘记 `HAL_TIM_IC_Start_IT`

> [!CAUTION]
> 频率乱跳

- 预分频错误

- 待测频率过低导致定时器多次溢出

---

## 考前速记卡片

> [!IMPORTANT]

- ADC：PB15

- PWM：PA1 → TIM2_CH2

- 测频：PA7 → TIM3_CH2

- 1MHz 基准 = `80-1`

- 频率公式：`1e6 / Δt`

- **必须接线！**

**这一模块写稳，省赛直接领先一个档位。**

---

## 相关笔记

- [输入捕获测频实战与三套模板](./01-输入捕获测频实战与三套模板.md)
- [双定时器 PWM 与 ADC 查表映射模板](./03-双定时器PWM与ADC查表映射模板.md)
