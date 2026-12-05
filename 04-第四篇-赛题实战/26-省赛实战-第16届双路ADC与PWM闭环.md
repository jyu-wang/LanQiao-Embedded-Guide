# 第 26 章：省赛实战——第 16 届双路 ADC 与 PWM 闭环

## 本章学习目标

1. 独立完成第 16 届省赛核心设计：**R37/R38 双路 ADC 采样 + 阶梯调节算法 + `PA7` PWM 输出 + `PA15` 输入捕获自环验证**。
2. 掌握参数界面中 **`DS`/`DR`（占空比步长/上限）与 `FS`/`FR`（频率步长/上限）的联动约束检查与非法自动回滚**。
3. 实现锁定状态下输出冻结、总运行时间统计以及最近一次异常快照记录。

## 前置知识

- [第 17 章：多界面切换与参数编辑回滚机制](../03-第三篇-逻辑算法/17-多界面切换与参数编辑回滚机制.md)
- [第 25 章：省赛实战——第 15 届双路输入捕获测频](./25-省赛实战-第15届双路输入捕获测频.md)

> [!NOTE]
> **关于官方原题文件**
> 蓝桥杯官方竞赛试题 PDF 版权归蓝桥杯大赛组委会所有，本开源仓库不直接分发原卷。请通过官方渠道获取“第 16 届蓝桥杯嵌入式省赛程序设计题”原题并对照本实战演练。

## 为什么比赛需要这个知识

第 16 届省赛几乎把之前学过的省赛基础盘全部装进了一张考卷里：双路 ADC（R37 控占空比、R38 控频率）、输入捕获、PWM 输出、锁定控制、四参数合法性回滚以及异常时刻快照。
而且很多人一读题就卡在“`DS`/`DR`、`FS`/`FR` 到底是什么？”这一步——把“台阶高度（步长）”与“区间上限（范围）”彻底分清，代码思路瞬间打通。

## 核心概念讲解

### 1. 硬件资源分配（一步不能错）

| 功能 | 板载资源 | 引脚与外设 | 注意事项 |
|---|---|---|---|
| 模拟通道 A（控占空比） | 电位器 R37 | **`PB15` -> `ADC2_IN15`** | 必须用 `ADC2` |
| 模拟通道 B（控频率） | 电位器 R38 | **`PB12` -> `ADC1_IN11`** | 必须用 `ADC1`，别记成 PA4 |
| PWM 输出 | `PA7` | **`TIM3_CH2` (或 `TIM17_CH1`)** | 避免用 `TIM1_CH1N` 互补通道 |
| 频率测量（闭环检验） | `PA15` | **`TIM2_CH1`** | **32 位定时器**，`0xFFFFFFFFUL` |

### 2. 拆解三大核心逻辑

1. **电压转阶梯输出（核心数学）**：
   - R37 电压 $V_{R37} \in [0, 3.3\text{V}]$ 均分为若干台阶，用步长 `DS` 在 `[10%, DR]` 之间调节：
     $$\text{max\_step} = \frac{\text{DR} - 10}{\text{DS}}, \quad \text{step} = \lfloor \frac{V_{R37}}{3.3\text{f}} \times \text{max\_step} \rfloor, \quad \text{duty} = 10 + \text{step} \times \text{DS}$$
   - R38 电压同理用步长 `FS` 在 `[1000Hz, FR]` 之间调节（超出上下限时钳位）。
2. **四参数联动合法性回滚（第 17 章知识直接应用）**：
   - 占空比至少能调节 1 个台阶，因此要求 **`10 + DS <= DR`**（即 `DS <= DR - 10`）；
   - 频率至少能调节 1 个台阶，因此要求 **`1000 + FS <= FR`**（即 `FS <= FR - 1000`）；
   - 一旦按 B1 退出 `UI_PARA` 时上述条件不成立，**四个参数全部回滚为进入参数页前的旧生效值！**
3. **锁定与异常快照**：
   - 在监控页按指定键切换 `UNLOCK`/`LOCK`；处于 `LOCK` 态时冻结 PWM 输出，无论怎么拧 R37/R38 都不再改频率和占空比。
   - 若实测/目标条件满足异常触发条件，通过**边沿锁定**记录一次异常时刻快照（包括异常时的电压/频率与当前累计运行时长 `xxHxxMxxS`）。

## CubeMX 配置步骤

1. **`ADC2`**：`PB15` 设为 `ADC2_IN15 Single-ended`。
2. **`ADC1`**：`PB12` 设为 `ADC1_IN11 Single-ended`。
3. **`TIM3` (PWM 输出)**：`PA7` 设为 `TIM3_CH2 -> PWM Generation CH2`，`PSC = 80-1`，`ARR = 1000-1`（初始 1000Hz），`Pulse = 100`（初始 10%），开启 `auto-reload preload`。
4. **`TIM2` (输入捕获)**：`PA15` 设为 `TIM2_CH1 -> Input Capture direct mode`，`PSC = 80-1`，`ARR = 4294967295`，**勾选 `TIM2 global interrupt`**。
5. 加上基础 `LED + Key + LCD`。

## 最小可运行代码与示例

下面代码展示了第 16 届省赛最核心的两段逻辑：参数退出统一校验回滚 + 阶梯映射控制 PWM（代码片段，完整工程底盘参考 [`code/stages/stage4_contest_template.c`](../code/stages/stage4_contest_template.c)）：

```c
/* 代码片段：第 16 届省赛参数结构体与合法性校验回滚 */
typedef struct {
    int ds; /* 占空比步长 (%)，默认 1 */
    int dr; /* 占空比上限 (%)，默认 80 */
    int fs; /* 频率步长 (Hz)，默认 100 */
    int fr; /* 频率上限 (Hz)，默认 2000 */
} Para16_t;

static Para16_t s_para = {1, 80, 100, 2000};
static Para16_t s_edit = {1, 80, 100, 2000};

static uint8_t Check_And_Apply_Para16(void)
{
    uint8_t valid = 1U;
    if (s_edit.ds < 1 || s_edit.dr > 100 || s_edit.ds > (s_edit.dr - 10))   valid = 0U;
    if (s_edit.fs < 100 || s_edit.fr > 10000 || s_edit.fs > (s_edit.fr - 1000)) valid = 0U;

    if (valid) { s_para = s_edit; return 1U; }
    else       { s_edit = s_para; return 0U; } /* 不合法，恢复旧参数 */
}

/* 100ms 业务逻辑：未锁定时根据双路 ADC 计算阶梯 PWM */
void Pro16_Update_PWM_100ms(uint8_t is_locked)
{
    if (is_locked) return;

    float v_r37 = ADC_Read_Avg(&hadc2, 4U);
    float v_r38 = ADC_Read_Avg(&hadc1, 4U);

    int d_steps = (s_para.dr - 10) / s_para.ds;
    int d_idx   = (int)((v_r37 / 3.3f) * (float)(d_steps + 1));
    if (d_idx > d_steps) d_idx = d_steps;
    uint8_t duty = (uint8_t)(10 + d_idx * s_para.ds);

    int f_steps = (s_para.fr - 1000) / s_para.fs;
    int f_idx   = (int)((v_r38 / 3.3f) * (float)(f_steps + 1));
    if (f_idx > f_steps) f_idx = f_steps;
    uint32_t freq = (uint32_t)(1000 + f_idx * s_para.fs);

    PWM_Set(&htim3, TIM_CHANNEL_2, freq, duty);
}
```

## 关键代码逐步拆解

1. **为什么台阶下标用 `(int)((v / 3.3f) * (steps + 1))` 并夹紧 `if (idx > steps) idx = steps`？**
   如果直接写 `(int)((v / 3.3f) * steps)`，因为电位器很少能精确采到 `3.3000V`（往往最高 `3.29V`），向下取整后永远差最后 1 个台阶到不了上限 `DR` / `FR`！按 `(steps + 1)` 均分区间并限制上限为 `steps`，让 `0V ~ 3.3V` 均匀覆盖包含终点在内的全部台阶（具体分段区间边界如“每段占比”务必与当届原题表逐一对照）。
2. **运行时长 `00H00M00S` 的精确计数**：不要在 `LCD_Task()` 里每秒自增，而在 `main` 循环利用独立的 `sec_tick` 比较 `HAL_GetTick() - sec_tick >= 1000U`，满 1000ms 给 `total_sec++`，显示时分解成 `total_sec/3600`、`(total_sec%3600)/60`、`total_sec%60` 即可，永远不漂移。

## 竞赛应用场景 & 常见错误调试

- **常见错误 1**：把 `ADC1` 和 `ADC2` 对应 R37/R38 写反，结果拧 R37 频率在变、拧 R38 占空比在变。
- **常见错误 2**：进入 `PARA` 界面编辑过程中把 `s_edit.ds` 调到了比 `dr - 10` 还大，按 B1 退出后 `PWM` 页面直接按非法步长除零或乱算 -> 务必确保在 `UI_PARA` 退出瞬间执行 `Check_And_Apply_Para16()`。

## 独立练习任务

1. 对照第 16 届省赛官方原题，按四轮编码流程在开发板上独立写完该题（用杜邦线把 `PA7` 接到 `PA15` 验证实测频率与输出一致）。
2. 故意设置 `DS = 80, DR = 85`（此时 `80 > 85 - 10` 非法），按下 B1 退出 `PARA` 页面后再回到 `PARA` 页面查看数值是否已完整回滚为修改前的值。

## 本章过关标准

- 到这里，**第 14、15、16 届省赛三大核心题型已全部打通！** 如果能不看参考在 2.5–3 小时内完整复现其中任意一届省赛代码并自测通过，你已经具备冲击**蓝桥杯嵌入式省赛一等奖**的扎实实力。接下来最后两章，我们正式向**国赛**发起冲锋！

---

**导航**：[上一章：省赛实战——第 15 届双路输入捕获测频](./25-省赛实战-第15届双路输入捕获测频.md) | [返回目录](../README.md) | [下一章：国赛实战——第 13 与 15 届综合题剖析](./27-国赛实战-第13与15届综合题剖析.md)
