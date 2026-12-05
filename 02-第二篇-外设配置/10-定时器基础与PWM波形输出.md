# 第 10 章：定时器基础与 PWM 波形输出

## 本章学习目标

1. 吃透 **80MHz 主频 -> `PSC = 80 - 1` -> 1MHz 计数基准** 的通用套路，掌握动态计算频率（ARR）和占空比（CCR）的黄金公式。
2. 学会在程序运行时动态修改 PWM 频率与占空比（`PWM_Set()`），避免重设导致波形卡死。
3. 牢记硬伤铁律：**同一个定时器共享唯一一个 `ARR` 寄存器，因此同一定时器的不同通道绝不能同时输出不同频率的 PWM**。

## 前置知识

- [第 4 章：第一个工程——点亮 LED 与理解锁存器 PD2](../01-第一篇-零基础入门/04-第一个工程-点亮LED与理解锁存器PD2.md)
- [第 9 章：ADC 模拟电压采集——R37 与 R38](./09-ADC模拟电压采集-R37与R38.md)

## 为什么比赛需要这个知识

“根据电位器电压或按键参数，从 `PA1` 或 `PA6`/`PA7` 输出不同频率与占空比的方波”，是蓝桥杯省赛、国赛最高频的拉分题之一（第 13、14、15、16 届全部有考）。只要公式记熟、定时器分配对，就能把这类题变成稳拿的送分项。

## 核心概念讲解

### 1. 定时器的三件核心参数：`PSC`、`ARR`、`CCR`

把定时器想象成一块每秒响 8000 万次的秒表（`80MHz`），我们只需要在 CubeMX 里设好三个参数：

```text
系统时钟 80MHz ──÷ (PSC + 1 = 80)──> 定时器步频 1MHz（每 1 微秒加 1）
                                          │
                  CNT 从 0 数到 ARR 归零 ──┴──> 决定 PWM 周期与频率
                  CNT < CCR 时输出高电平 ──────> 决定 PWM 占空比
```

在 **80MHz 主频**下，死背这套 **1MHz 黄金公式**：

| 参数 | 英文全称 | 固定填法 / 计算公式 | 举例（输出 2000Hz，40% 占空比） |
|---|---|---|---|
| **预分频** | `Prescaler (PSC)` | 永远填 **`80 - 1`** | `79` -> 得到 1MHz 基准（1,000,000 Hz） |
| **重装值** | `Counter Period (ARR)` | **`(1000000 / freq) - 1`** | `1000000 / 2000 - 1 = 499`（计数 500 次） |
| **比较值** | `Pulse (CCR)` | **`(ARR + 1) * duty / 100`** | `500 * 40 / 100 = 200` |

### 2. 必须避开的硬件限制：同一定时器不能输出不同频率！

一个定时器（比如 `TIM3`）内部虽然有 CH1、CH2、CH3、CH4 四个通道，但它们共用**同一个计数器 `CNT` 和同一个重装值 `ARR`**！
- 如果两路输出 **频率相同、只有占空比不同**：可以用同一定时器的两个通道（各自改各自通道的 `CCR`）。
- 如果两路输出 **要求各自独立调整频率**（比如第 15 届国赛两路电机 PWM、第 16 届省赛/国赛两路可调输出）：**必须拆成两个不同的定时器**（例如一路挂 `TIM3_CH1` 在 `PA6`，另一路挂 `TIM17_CH1` 在 `PA7` 或 `TIM2_CH2` 在 `PA1`）！

### 3. CT117E-M4 常用 PWM 引脚分配

| 引脚 | 常用 PWM 定时器通道 | 真题常见用途 |
|---|---|---|
| `PA1` | `TIM2_CH2`（或 `TIM15_CH1N`） | 第 14 届省赛 PWM 输出 |
| `PA6` | `TIM3_CH1` 或 `TIM16_CH1` | 第 15/16 届国赛常用 |
| `PA7` | `TIM3_CH2` 或 `TIM17_CH1` 或 `TIM1_CH1N` | 第 13/16 届国赛、第 16 届省赛 |

> [!TIP]
> 当 `PA6` 和 `PA7` 同时要输出**不同频率**的 PWM 时，`PA6` 可配成 `TIM16_CH1`，`PA7` 配成 `TIM17_CH1`（两个独立通用定时器），完美避开同用 `TIM3` 的冲突！

## CubeMX 配置步骤

以 `PA7` 配置 `TIM17_CH1`（或 `PA6` 配置 `TIM3_CH1`）输出初始 2000Hz、50% 占空比 PWM 为例：

1. 在芯片图点击 `PA6` -> 选择 `TIM3_CH1`（注意核对是否被其他功能占用）。
2. 左侧 `Timers -> TIM3`：`Channel1` 选择 **`PWM Generation CH1`**。
3. 在下方 `Parameter Settings -> Counter Settings` 中填写：
   - `Prescaler`：`80-1`
   - `Counter Period`：`500-1`（初始 2kHz）
   - `auto-reload preload`：**`Enable`**（建议开启，让动态修改 `ARR` 更平滑）
4. 在 `PWM Generation Channel 1` 中：
   - `Pulse`：`250`（初始 50%）
5. 不需要开定时器中断（纯硬件输出波形，不进中断）。

## 最小可运行代码与示例

本节核心函数实现位于 [`code/modules/bsp_pwm_ic.h`](../code/modules/bsp_pwm_ic.h) 与 [`code/modules/bsp_pwm_ic.c`](../code/modules/bsp_pwm_ic.c)：

```c
/* 代码片段 1：main.c 初始化阶段（USER CODE BEGIN 2）必须手动启动 PWM！ */
HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
```

```c
/* 代码片段 2：来自 code/modules/bsp_pwm_ic.c 的动态调频调占空比函数 */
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
```

## 关键代码逐步拆解

1. **`HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1)`**：CubeMX 只生成初始化代码，不会帮你打开引脚脉冲输出！初始化区漏写这句是输出引脚恒为低电平的第一大原因。
2. **为什么有 `if (htim->Instance->CNT > arr) __HAL_TIM_SET_COUNTER(htim, 0U);`？**
   试想当前处于 1000Hz（`ARR = 999`），此刻计数器 `CNT` 刚好数到了 `800`，突然你把频率改成 5000Hz（`ARR = 199`）。如果没清 `CNT`，`CNT` 会一路继续数到 `65535` 溢出回 0 才会触发下一次重装，导致波形卡顿好几十毫秒！加这一句判断，仅在超过新周期时把 `CNT` 归零（注意不要在每 100ms 都无条件强行归零 `CNT`，否则一直没机会跑完一个完整周期反而发不出波形）。
3. **停止输出（如第 16 届国赛要求平时 PA6/PA7 不输出）**：既可以调用 `HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1)`，也可以在需要输出时调用 `PWM_Set` 再 `HAL_TIM_PWM_Start`、结束时 `Stop` 并确认输出关断。

## 竞赛应用场景

- **第 14 届省赛**：PA1 输出 PWM，占空比由 R37 电压映射，高低频（4kHz / 8kHz）5 秒渐变切换。
- **第 16 届省赛**：PA7 输出 PWM，频率随参数 `FS` 或 R38 电压变化。
- **第 15/16 届国赛**：PA6、PA7 双通道分别独立控制不同频率的 PWM，或者远程串口命令 `PA6:2000:50%:5` 指定输出持续时间后自动停止。

## 常见错误与调试方法

- **现象 1：修改了占空比或频率，输出纹丝不动。**
  - **排查方法**：1）检查初始化阶段有没有调用 `HAL_TIM_PWM_Start()`；2）检查 `PWM_Set` 里是不是每 100ms 在频率没变时无脑清零了 `CNT`；3）如果使用了高级定时器 `TIM1`（如 `PA7 -> TIM1_CH1N` 互补通道），启动函数必须是 **`HAL_TIMEx_PWMN_Start()`**，新手极其容易漏掉 `Ex` 和 `N`，因此**优先选通用定时器 `TIM2`/`TIM3`/`TIM16`/`TIM17`！**
- **现象 2：改到 10Hz 时 PWM 输出异常。**
  - **排查方法**：在 1MHz 基准下，16 位定时器（`TIM3`/`TIM16`/`TIM17`）最大计数值是 `65535`，对应最低输出频率是 $1000000 / 65536 \approx 15.26\text{ Hz}$。所以低于 16Hz 时，1MHz 基准的 16 位定时器会溢出（需要改大 `PSC`）。

## 独立练习任务

1. 在现有工程中开启 `PA6`（`TIM3_CH1`）输出 PWM，用第 9 章的 R37 电压线性映射成 `10% ~ 90%` 占空比（参考 [`code/stages/stage2_adc_pwm_ic_loop.c`](../code/stages/stage2_adc_pwm_ic_loop.c)），并在 LCD 上同时打印当前频率和占空比。
2. 加上 B1/B2 按键：按 B1 把频率加 500Hz，按 B2 把频率减 500Hz（限制在 `1000Hz ~ 10000Hz`），为下一章“输入捕获测量自己输出的 PWM”做准备。

## 本章过关标准

- 能闭卷写出 80MHz 主频下 `PSC = 80 - 1`、`ARR = 1000000 / freq - 1`、`CCR = (ARR + 1) * duty / 100` 三个公式。
- 明白为什么同一定时器不能输出两路不同频率，以及为什么优先选 `TIM2`/`TIM3`/`TIM16`/`TIM17` 而尽量避开 `TIM1` 互补通道。

---

**导航**：[上一章：ADC 模拟电压采集——R37 与 R38](./09-ADC模拟电压采集-R37与R38.md) | [返回目录](../README.md) | [下一章：定时器输入捕获与频率测量](./11-定时器输入捕获与频率测量.md)
