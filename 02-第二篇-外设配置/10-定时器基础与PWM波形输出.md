# 第 10 章：定时器基础与 PWM 波形输出

## 本章学习目标

1. 吃透 **80MHz 主频 -> `PSC = 80 - 1` -> 1MHz 计数基准** 的统一公式。
2. 打通**唯一入门配置**：用 **`PA6 -> TIM3_CH1`** 输出初始 `2000Hz`、`50%` 占空比方波，并用 `PWM_Set()` 动态改频率和占空比。
3. 掌握多路 PWM 的其他拓展方案，牢记硬伤铁律：**同一个定时器共享唯一一个 `ARR`，绝不能同时输出两路不同频率的 PWM**。

## 前置知识

- [第 4 章：第一个工程——点亮 LED 与理解锁存器 PD2](../01-第一篇-零基础入门/04-第一个工程-点亮LED与理解锁存器PD2.md)
- [第 9 章：ADC 模拟电压采集——R37 与 R38](./09-ADC模拟电压采集-R37与R38.md)

## 为什么比赛需要这个知识

“根据电位器电压或按键参数，从 `PA1`、`PA6` 或 `PA7` 输出指定频率与占空比的方波”，是蓝桥杯省赛、国赛最高频的核心考点之一（第 13–17 届几乎届届考）。记住 `80-1` 公式、避开同定时器多频冲突，这类题就能稳稳拿下。

## 核心概念讲解

### 80MHz 下的 1MHz 黄金公式（全书统一）

只要系统主频是 **80MHz**，所有 PWM 与输入捕获定时器**全部固定填 `Prescaler = 80 - 1`（即 `79`）**，定时器就会变成每秒跳 100 万次的精确时钟（每 1 微秒记 1 个数）：

| 参数 | CubeMX 名称 | 固定公式 | 举例（输出 2000Hz，50% 占空比） |
|---|---|---|---|
| **预分频** | `Prescaler` | 永远填 **`80 - 1`** | `79` -> 得到 1MHz 计数基准 |
| **重装值** | `Counter Period (ARR)` | **`1000000 / freq - 1`** | `1000000 / 2000 - 1 = 499`（周期共 500 拍） |
| **脉宽值** | `Pulse (CCR)` | **`(ARR + 1) * duty / 100`** | `500 * 50 / 100 = 250` |

## CubeMX 配置步骤（唯一入门示例：`PA6 -> TIM3_CH1`）

为了配合下一章 `PA6 -> PA15` 一根杜邦线自产自测闭环，这里统一用 **`PA6` (`TIM3_CH1`)** 作为唯一入门配置：

1. 在芯片图点击 **`PA6`** -> 选择 **`TIM3_CH1`**。
2. 左侧进入 `Timers -> TIM3`：`Channel1` 选择 **`PWM Generation CH1`**。
3. 在 `Parameter Settings -> Counter Settings` 中填写：
   - `Prescaler (PSC)`：`79`（即 `80 - 1`）
   - `Counter Period (ARR)`：`499`（初始 `2000Hz`）
   - `auto-reload preload`：`Enable`
4. 在 `PWM Generation Channel 1` 中填写 `Pulse`：`250`（初始 `50%` 占空比）。无需开启中断。

![CubeMX TIM3 CH1 PA6 PWM 输出配置](../assets/ch10-pwm/cubemx-tim3-pwm-config.png)

> 核对点：确认底部 `PA6` 显示 `TIM3_CH1`、`Prescaler = 79`、`Counter Period = 499`、`auto-reload preload = Enable`、`Pulse = 250`，生成代码后进入 `main.c` 调用 `HAL_TIM_PWM_Start` 启动输出。

## 最小可运行代码与示例（唯一入门示例：`PWM_Set`）

在 `main.c` 初始化阶段（`USER CODE BEGIN 2`）**必须手动启动 PWM 输出**：

```c
/* 启动 TIM3_CH1 (PA6) 输出 PWM */
HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
```

运行时随时调用下面函数动态修改频率和占空比（与 [`code/modules/bsp_pwm_ic.c`](../code/modules/bsp_pwm_ic.c) 完全一致）：

```c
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
```

## 其他配置方案（按题面拓展）

### 方案 A：题目指定其他常用 PWM 引脚
公式和 `PWM_Set()` 一模一样，只是换定时器与通道号：
- **`PA1`**：常用 **`TIM2_CH2`**（第 14、17 届省赛用此脚输出 PWM）。
- **`PA7`**：常用 **`TIM3_CH2`** 或 **`TIM17_CH1`**（第 16 届省赛、第 13/15/16 届国赛）。注意在 CubeMX 里配好通道时，务必选 **`PWM Generation CHx`**，切忌误选成 `Output Compare`。

### 方案 B：两路输出要求“各自独立频率”（如第 15、16 届国赛）
一个定时器内部共用同一个 `ARR` 寄存器！如果题目要求 `PA6` 和 `PA7` 输出**不同频率**的 PWM，**绝不能把它们都挂在 `TIM3` 的 CH1 和 CH2 上**，必须拆到两个独立定时器：
- **第 15 届国赛实际配法**（`final-15`）：`PA6 -> TIM3_CH1`，`PA7 -> TIM17_CH1`；
- **第 16 届国赛实际配法**（`Final16`）：`PA6 -> TIM16_CH1`，`PA7 -> TIM17_CH1`（直接把 `TIM3` 让给 `PB4` 测频，互不打架）。

### 方案 C：尽量避开 `TIM1` 互补通道（如 `PA7 -> TIM1_CH1N`）
带 `N` 的互补输出通道启动函数是 `HAL_TIMEx_PWMN_Start()` 而不是 `HAL_TIM_PWM_Start()`，且受主输出使能 MOE 控制。**能用 `TIM2`/`TIM3`/`TIM16`/`TIM17` 时，永远优先选通用定时器**。

## 关键代码逐步拆解

1. **为什么改频率时加了 `if (htim->Instance->CNT > arr) __HAL_TIM_SET_COUNTER(htim, 0);`？**
   试想当前在 1000Hz（`ARR = 999`），计数器正好数到 `800`，此刻改为 5000Hz（`ARR = 199`）。如果不清 `CNT`，计数器要继续数到 `65535` 溢出回 0 才会触发新周期，波形会卡顿几十毫秒；加这句只在越界时归零，平时不干扰完整周期。
2. **需要暂停/关闭输出时**：调用 `HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);`（或按真题需要将占空比设为 `0`）。

## 竞赛应用场景

- **第 14 届省赛**：`PA1 (TIM2_CH2)` 输出 PWM，R37 调占空比、4kHz/8kHz 5 秒平滑切频。
- **第 15/16 届国赛**：`PA6` 与 `PA7` 分挂两个独立定时器同时输出两路独立变频 PWM。

## 常见错误与调试方法

- **现象 1：程序烧进去后引脚毫无波形输出。**
  - **排查方法**：1）检查 `USER CODE BEGIN 2` 有没有调用 `HAL_TIM_PWM_Start(...)`；2）检查 CubeMX 里通道选的是 `PWM Generation CHx` 而不是 `Output Compare`（后者只会内部计时间不向引脚翻电平）；3）检查是不是不小心在每 100ms 都无条件执行了 `__HAL_TIM_SET_COUNTER(htim, 0)`。
- **现象 2：两路 PWM 频率相互串扰。**
  - **排查方法**：99% 是两路输出分配在了同一个定时器的 CH1 和 CH2，把其中一路改到 `TIM16` 或 `TIM17` 即可彻底解决。

## 独立练习任务

1. 按“唯一入门示例”配好 `PA6 (TIM3_CH1)`，并用第 9 章的 `Get_ADC_R37()` 将 `0~3.3V` 线性映射为 `10%~90%` 占空比，配合 `PWM_Set(&htim3, TIM_CHANNEL_1, 2000, duty)` 输出方波（可对照 [`code/stages/stage2_adc_pwm_ic_loop.c`](../code/stages/stage2_adc_pwm_ic_loop.c)）。
2. 为下一步测频自测做准备：按 B1/B2 将 `PA6` 的频率在 `1000Hz ~ 10000Hz` 之间以 500Hz 步长加减。

## 本章过关标准

- 牢记 `PSC = 80 - 1`、`ARR = 1000000 / freq - 1`、`CCR = (ARR + 1) * duty / 100` 三个公式。
- 明白多路独立变频 PWM 必须使用不同定时器（如 `TIM16` + `TIM17`），且绝不忘记调用 `HAL_TIM_PWM_Start()`。

---

**导航**：[上一章：ADC 模拟电压采集——R37 与 R38](./09-ADC模拟电压采集-R37与R38.md) | [返回目录](../README.md) | [下一章：定时器输入捕获与频率测量](./11-定时器输入捕获与频率测量.md)
