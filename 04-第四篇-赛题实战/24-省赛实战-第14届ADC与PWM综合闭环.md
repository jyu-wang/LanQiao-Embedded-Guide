# 第 24 章：省赛实战——第 14 届 ADC 与 PWM 综合闭环

## 本章学习目标

1. 完整走一遍“**读题拆表 -> CubeMX 抢占资源 -> 四轮编码 -> 联调验收**”的省赛实战全流程。
2. 独立攻克第 14 届省赛六大拉分核心：R37 线性映射占空比、高低频 5 秒匀速切换、切换完成前模式代号保持不变、B4 长短按锁定/解锁、参数 `R/K` 编辑后退出生效、速度保持 2 秒以上更新最大值。
3. 明确每一处易丢分细节在正式评测中如何自检过关。

## 前置知识

- [第 23 章：实战热身——双模块组合微项目训练](./23-实战热身-双模块组合微项目训练.md)

> [!NOTE]
> **关于官方原题文件**
> 蓝桥杯官方竞赛试题 PDF 版权归蓝桥杯大赛组委会所有，本开源仓库不直接分发原卷。请通过官方渠道获取“第 14 届蓝桥杯嵌入式省赛程序设计题”原题，对照本实战剖析完成练习。

## 为什么比赛需要这个知识

第 14 届省赛是蓝桥杯嵌入式从“纯拼外设”正式转向“**外设 + 精密业务逻辑状态机**”的分水岭真题！吃透这一道题，后面第 15、16 届的省赛套路就全部通了一半。

## 核心概念讲解：完整读题与三张拆解表

### 1. 识别硬件外设清单

| 题目功能需求 | 对应板载资源 / 引脚 | 驱动方式 |
|---|---|---|
| 采集电位器电压控制占空比 | **R37 (`PB15`)** -> `ADC2_IN15` | `ADC_Read_Avg(&hadc2, 4U)` |
| 从 `PA1` 输出 PWM 波（4kHz / 8kHz） | **`PA1`** -> `TIM2_CH2` | `PWM_Set(&htim2, TIM_CHANNEL_2, ...)` |
| 从 `PA7` 测量输入脉冲频率并计算速度 `v` | **`PA7`** -> `TIM3_CH2` | 输入捕获（16 位 `0xFFFFUL` + 开中断） |
| 数据 / 参数 / 统计三界面与指示灯 | `LCD`、`LD1–LD3`、`B1–B4` | 统一非阻塞时间片 |

### 2. 拆解三大业务表

- **界面表**：
  - `UI_DATA`：第 1 行 `DATA`、模式 `M=L` 或 `M=H`、占空比 `P=XX%`、速度 `V=XX.X`
  - `UI_PARA`：第 1 行 `PARA`、参数 `R=X`（1–10）、参数 `K=X`（1–10）
  - `UI_RECD`：第 1 行 `RECD`、切换次数 `N`、高频最大速度 `MH`、低频最大速度 `ML`
- **核心参数与缓冲**：
  - 正式生效：`para_R = 1, para_K = 1`；临时编辑：`edit_R = 1, edit_K = 1`（遵循第 17 章 Edit/Para 分离原则）。
  - 速度计算公式：$v = \frac{f_{\text{PA7}} \times 2 \pi \times R}{100 \times K}$（具体常数以原题公式为准，注意浮点算式）。
- **六大核心逻辑链条**：
  1. **线性映射**：解锁状态下，R37 电压 `<= 1.0V -> 10%`，`>= 3.0V -> 85%`，中间线性 `10.0f + (v - 1.0f) * 37.5f`。
  2. **5 秒渐变与防重入**：`UI_DATA` 下按 B2 触发高低频切换后，立即进入 `50` 步渐变（5s）；切换期间禁止再次按 B2 触发，且屏幕显示的 `M` 在 5s 彻底走完之前保持原样，走完那一拍才翻转为新模式并 `N++`。
  3. **B4 长短按分流**：在 `UI_DATA` 界面，长按 B4 满 2 秒锁定占空比（不再随 R37 变化），短按 B4 解锁（注意：只有锁定态下才允许解锁，详见原题按钮规范）。
  4. **2 秒稳定最大值**：参考第 19 章 `Stable_Hold_Task_100ms`，当前模式下的速度在连续 2 秒保持范围内有效后，刷新 `MH` 或 `ML`。
  5. **LED 指示**：LD1 常亮指示 `DATA` 页，LD2 在 5 秒切换期间以 `0.1s` 间隔闪烁、完成后立刻熄灭，LD3 指示占空比锁定状态。

## CubeMX 配置步骤

按第 15 章起手式建工程后，补加以下 3 项外设（`PA1` 和 `PA7` 注意分属 `TIM2` 与 `TIM3` 两个定时器，互不干扰）：

1. **`ADC2`**：`PB15` 配为 `ADC2_IN15 Single-ended`。
2. **`TIM2` (PWM 输出，PA1)**：`Channel2 -> PWM Generation CH2`，`Prescaler = 80-1`，`Counter Period = 250-1`（初始 4kHz），`Pulse = 25`（初始 10%），开启 `auto-reload preload`。
3. **`TIM3` (输入捕获，PA7)**：`Channel2 -> Input Capture direct mode`，`Prescaler = 80-1`，`Counter Period = 65535`（⚠️16 位定时器），勾选 **`TIM3 global interrupt`**。

## 最小可运行代码与示例

下面给出第 14 届核心业务逻辑在 `100ms Logic_Task` 与 `Key_Task` 中的精炼整合（代码片段，外设初始化与基础模块直接调用 `code/modules/`）：

```c
/* 代码片段：第 14 届省赛核心状态变量与 100ms 业务逻辑闭环 */
static uint8_t  s_mode_high = 0U;   /* 0=L(4kHz), 1=H(8kHz) */
static uint8_t  s_locked    = 0U;   /* 0=解锁, 1=锁定 */
static uint16_t s_sw_ticks  = 0U;   /* 5秒切换倒计时(50拍) */
static uint32_t s_cur_freq  = 4000UL;
static float    s_cur_duty  = 10.0f;
static uint16_t s_hold_cnt  = 0U;
static float    s_last_v    = 0.0f;

void Pro14_Key_Task(Key_Event_t evt)
{
    if (evt == KEY_B1_SHORT)
    {
        if (s_ui == UI_PARA) { s_para_R = s_edit_R; s_para_K = s_edit_K; }
        s_ui = (UiPage_t)((s_ui + 1U) % 3U);
        if (s_ui == UI_PARA) { s_edit_R = s_para_R; s_edit_K = s_para_K; s_edit_idx = 0U; }
        LCD_Clear(Black);
    }
    else if (evt == KEY_B2_SHORT)
    {
        if (s_ui == UI_DATA && s_sw_ticks == 0U) s_sw_ticks = 50U; /* 启动 5 秒切换 */
        else if (s_ui == UI_PARA) s_edit_idx ^= 1U;
    }
    else if (evt == KEY_B4_LONG && s_ui == UI_DATA)
    {
        s_locked = 1U; /* 长按 2s 锁定占空比 */
    }
    else if (evt == KEY_B4_SHORT && s_ui == UI_DATA && s_locked)
    {
        s_locked = 0U; /* 解锁状态只允许在锁定后短按触发 */
    }
}

void Pro14_Logic_100ms(void)
{
    float v_r37 = ADC_Read_Avg(&hadc2, 4U);
    if (!s_locked)
    {
        if (v_r37 <= 1.0f)      s_cur_duty = 10.0f;
        else if (v_r37 >= 3.0f) s_cur_duty = 85.0f;
        else                    s_cur_duty = 10.0f + (v_r37 - 1.0f) * 37.5f;
    }

    if (s_sw_ticks > 0U)
    {
        s_sw_ticks--;
        if (s_mode_high == 0U) s_cur_freq += 80UL; /* 4000->8000，50拍每拍+80 */
        else                   s_cur_freq -= 80UL;

        if (s_sw_ticks == 0U)
        {
            s_mode_high ^= 1U;
            s_cur_freq = s_mode_high ? 8000UL : 4000UL;
            s_switch_cnt++;
        }
    }
    PWM_Set(&htim2, TIM_CHANNEL_2, s_cur_freq, (uint8_t)(s_cur_duty + 0.5f));

    /* 计算当前速度并用稳定 2 秒窗口刷新 MH / ML */
    float cur_v = (float)s_pa7_freq * 2.0f * 3.14f * (float)s_para_R / (100.0f * (float)s_para_K);
    float diff = (cur_v > s_last_v) ? (cur_v - s_last_v) : (s_last_v - cur_v);
    if (diff < 0.2f) /* 容忍微小测频误差 */
    {
        if (s_hold_cnt < 200U) s_hold_cnt++;
        if (s_hold_cnt >= 20U)
        {
            if (s_mode_high && cur_v > s_max_h) s_max_h = cur_v;
            if (!s_mode_high && cur_v > s_max_l) s_max_l = cur_v;
        }
    }
    else
    {
        s_last_v = cur_v;
        s_hold_cnt = 0U;
    }
}
```

## 关键代码逐步拆解

1. **为什么 `s_pa7_freq` 在这里用了 `TIM3_CH2` 而不是默认的 `TIM3_CH1`？** 在 [`code/modules/bsp_pwm_ic.c`](../code/modules/bsp_pwm_ic.c) 中我们示例了 `TIM3_CH1`；做第 14 届省赛时，只需在 `IC_Capture_Handler` 里判断 `HAL_TIM_ACTIVE_CHANNEL_2` 并传 `TIM_CHANNEL_2` 即可，其余两次差值算法和 `0xFFFFUL` 溢出处理完全一样！
2. **`PWM_Set` 传入占空比的四舍五入**：`(uint8_t)(s_cur_duty + 0.5f)` 避免浮点强转截断（比如 `84.99f` 变成 `84%`），或者直接用高精度计算 `CCR = (ARR + 1) * duty_float / 100.0f` 输出更精准的小数占空比。
3. **5 秒切换期间为什么模式代号最后才翻？** 上面代码中 `s_mode_high ^= 1U;` 严格放在 `if (s_sw_ticks == 0U)` 里面，确保渐变途中 `DATA` 页始终显示旧模式，渐变完成瞬间切换并让 `LED_Task` 停止闪烁 `LD2`。

## 竞赛应用场景 & 常见错误调试

- **常见错误 1**：在 `UI_PARA` 刚按下 B3 修改 `R` 或 `K`，结果在还没按 B1 退出前，`DATA` 后台计算的速度就已经变了 -> 务必使用 `s_edit_R/K` 与 `s_para_R/K` 分离！
- **常见错误 2**：快速把速度拧上去又立刻拧下来，最大值居然也更新了 -> 排查 `s_hold_cnt` 是否在波动分支里正确归零。

## 独立练习任务

1. 找来第 14 届省赛官方原题图，核对每一行 LCD 显示位置（`Line1`、`Line3`、`Line4`、`Line5`）、小数点位数与字母大小写，完整写出工程并上板调试（将 `PA1` 和 `PA7` 用杜邦线自环或者接外部信号源，验证 4kHz/8kHz 切换、2s 保持和 B4 长短按）。
2. （并行客观题热身）刷完 [附录 A6](../05-附录与速查/A6-历届省赛客观题真题解析-13至16届.md) 中“第 16 届省赛客观题”10 道题。

## 本章过关标准

- 能完整复现第 14 届省赛全部外设配置与六大核心逻辑，屏幕无残影、LD2 闪烁在 5s 结束时稳定熄灭、参数退出才生效。

---

**导航**：[上一章：实战热身——双模块组合微项目训练](./23-实战热身-双模块组合微项目训练.md) | [返回目录](../README.md) | [下一章：省赛实战——第 15 届双路输入捕获测频](./25-省赛实战-第15届双路输入捕获测频.md)
