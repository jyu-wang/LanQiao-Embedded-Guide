# 第 7 章：GPIO 输入与独立按键驱动

## 本章学习目标

1. 理解机械按键按下与弹起时的物理抖动现象，知道为什么不能“读一次低电平就当成按了一次”。
2. 完成 CT117E-M4 四个独立按键 **B1 (`PB0`)、B2 (`PB1`)、B3 (`PB2`)、B4 (`PA0`)** 的 CubeMX 上拉输入配置。
3. 掌握并吃透最简单实用的 **`Key_Scan()` 非阻塞按键模板**（先掌握 15 行纯短按版，再升级支持短按、长按与组合键不冲突的完整版，对应 [`bsp_key.h`](../code/modules/bsp_key.h) / [`bsp_key.c`](../code/modules/bsp_key.c)）。

## 前置知识

- [第 1 章：认识 CT117E-M4 开发板与 STM32G431](../01-第一篇-零基础入门/01-认识CT117E-M4开发板与STM32G431.md)
- [第 6 章：GPIO 输出与 LED 进阶控制](./06-GPIO输出与LED进阶控制.md)

## 为什么比赛需要这个知识

蓝桥杯每一届的界面切换、参数加减、模式锁定、数据清零全部靠这 4 颗独立按键（B1–B4）。
更关键的是，从第 14 届省赛开始，“**同一个按键既要支持短按，又要支持长按（如长按 1–2 秒锁定/清零）**”几乎成了标配！如果你写的是“按下瞬间就执行短按”，那么长按还没满 1 秒，短按功能早就被误触发了一次，考试直接扣分。

## 核心概念讲解

### 1. 傻瓜式状态机消抖（两句话记住原理）

机械按键金属弹片闭合与断开的瞬间，通常会产生 **5ms–15ms 的电平毛刺抖动**。用“状态机 + 10ms 时间片”消抖，根本不需要写 `HAL_Delay(20)`：

```text
没按时等按下 (state == 0)
   └── 检测到低电平 -> state = 1（等下一次 10ms 再确认）
10ms 后还按着 (state == 1)
   └── 确认真按下了 -> 记录是哪个键并记下 tick_start = HAL_GetTick() -> state = 2
按住保持阶段 (state == 2)
   ├── 若持续按住 >= 1000ms -> 标记 long_flag = 1
   └── 一旦松手 -> state = 0，根据 long_flag 返回长按(11~14)或短按(1~4)
```

> [!IMPORTANT]
> **长短按不冲突的黄金原则：要区分长短按的键，必须在“松手时”才返回键值！**
> 这样就算题目要求“短按 `B4` 改参数，长按 `B4` 锁住状态”，只要你按住不放，短按绝不会被提前误触发；等手真正松开的一瞬间，根据按住时间是否超过 1 秒一次性返回 `4` 或 `14`。

![独立按键 10ms 四态非阻塞状态机](../assets/ch07-key/key-fsm-debounce.png)

> 图解要点：日常做题若只用短按或抬手判定，记住左侧流程即可；若题目明确要求“按住满 800ms / 1s 立刻生效不等松手”，则采用状态 3（`WAIT_UP`）锁住连发。

### 2. 上拉输入（Pull-up）的作用

CT117E-M4 上按键按下后把引脚接到 GND（低电平 `GPIO_PIN_RESET`），松手后悬空，CubeMX 开启内部 **`Pull-up`** 可以确保松手时引脚被稳稳拉在 3.3V 高电平 `GPIO_PIN_SET`。

## CubeMX 配置步骤

在引脚图依次点击 **PB0、PB1、PB2、PA0**：

| 引脚 | 按键标号 | CubeMX 模式 | GPIO Pull-up/Pull-down | 有效电平 |
|---|---|---|---|---|
| `PB0` | B1 | `GPIO_Input` | **`Pull-up`** | 按下为 `0`（Low） |
| `PB1` | B2 | `GPIO_Input` | **`Pull-up`** | 按下为 `0`（Low） |
| `PB2` | B3 | `GPIO_Input` | **`Pull-up`** | 按下为 `0`（Low） |
| `PA0` | B4 | `GPIO_Input` | **`Pull-up`** | 按下为 `0`（Low） |

![CubeMX 独立按键 PA0 与 PB0-PB2 上拉输入配置](../assets/ch07-key/cubemx-key-gpio-pullup.png)

> 核对点：切到 `System Core -> GPIO`，确认红框内 `PA0`、`PB0`、`PB1`、`PB2` 四行的 `GPIO mode` 均为 `Input mode` 且 `GPIO Pull-up/Pull-down` 均为 **`Pull-up`**，随后生成代码并进入下面的按键扫描模板。

## 最小可运行代码与示例

### 入门版：只用短按的 15 行极简模板（最容易默写）

如果你刚起步练习或者某道题完全不需要长按，直接背下这 15 行（返回 `1~4`，每按一次只触发一次）：

```c
/* 代码片段：纯短按极简扫描模板（每 10ms 调一次） */
#define B1 (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET)
#define B2 (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_RESET)
#define B3 (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2) == GPIO_PIN_RESET)
#define B4 (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET)

uint8_t Key_Scan_ShortOnly(void)
{
    static uint8_t state = 0;
    uint8_t press = (B1 || B2 || B3 || B4);

    if (state == 0 && press) state = 1;
    else if (state == 1 && press) {
        state = 2;
        if (B1) return 1;
        if (B2) return 2;
        if (B3) return 3;
        if (B4) return 4;
    }
    else if (state == 2 && !press) state = 0; /* 等手松开 */
    else if (state == 1 && !press) state = 0; /* 抖动复位 */

    return 0;
}
```

### 完整考场版：短按 + 长按 + B3/B4 组合长按（对应 `code/modules/bsp_key.c`）

全书统一模块 [`code/modules/bsp_key.h`](../code/modules/bsp_key.h) 与 [`code/modules/bsp_key.c`](../code/modules/bsp_key.c) 在上面基础上只多加了 `HAL_GetTick()` 计时，约定返回值：`1~4` 为短按、`11~14` 为长按、`34` 为 B3+B4 同时长按、`0` 为无操作：

```c
/* 完整模块文件：code/modules/bsp_key.c */
#include "bsp_key.h"

#define B1 (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET)
#define B2 (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_RESET)
#define B3 (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2) == GPIO_PIN_RESET)
#define B4 (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET)

static uint8_t Key_Read(void)
{
    if (B3 && B4) return 34; /* 组合键优先判断 */
    if (B1) return 1;
    if (B2) return 2;
    if (B3) return 3;
    if (B4) return 4;
    return 0;
}

uint8_t Key_Scan(void)
{
    static uint8_t  state = 0;
    static uint8_t  key_num = 0;
    static uint32_t tick_start = 0;
    static uint8_t  long_flag = 0;

    uint8_t key_now = Key_Read();
    uint8_t press = (key_now != 0);

    if (state == 0 && press)
    {
        state = 1;                  /* 第 1 次检测到按下，等 10ms 消抖 */
    }
    else if (state == 1 && press)
    {
        state = 2;                  /* 10ms 后仍按下，确认按键有效 */
        key_num = key_now;
        tick_start = HAL_GetTick();
        long_flag = 0;
    }
    else if (state == 1 && !press)
    {
        state = 0;                  /* 抖动，退回空闲 */
    }
    else if (state == 2 && press)
    {
        if (HAL_GetTick() - tick_start >= 1000)
        {
            long_flag = 1;          /* 按住超过 1 秒记为长按 */
        }
    }
    else if (state == 2 && !press)
    {
        state = 0;                  /* 松手后再返回键值，一次按键只返回一次 */
        if (long_flag)
        {
            return (key_num == 34) ? 34 : (uint8_t)(key_num + 10);
        }
        return (key_num == 34) ? 0 : key_num;
    }

    return 0;
}
```

## 关键代码逐步拆解

1. **为什么 `Key_Scan()` 必须每 10ms 调一次？** 状态 `0` 到状态 `1` 刚好隔 10ms，这天然完成了 10ms 消抖；状态 `2` 直接用 `HAL_GetTick() - tick_start >= 1000` 判断 1 秒（若题目要求 2 秒长按，改成 `>= 2000` 即可，不用自己去数扫描次数）。
2. **`if (B3 && B4) return 34;` 为什么放第一行？** 如果用户两只手同时按下 B3 和 B4 想触发组合键（如第 16 届省赛/国赛清零功能），总有一根手指会稍微先碰到 1ms，放到最前面优先判断才能稳定命中。
3. **直观好记的返回值**：写主逻辑时直接写 `uint8_t key = Key_Scan(); if (key == 1) ... else if (key == 14) ...`，再也不用背一大串英文枚举名。

## 竞赛应用场景

- **第 14 届省赛**：B4 在统计界面长按 2 秒复位、在数据界面控制锁定/解锁。
- **第 15 届省赛**：B3 在 RECD 界面长按（`key == 13`）清零突变/超限记录，在其他界面短按切参数。
- **第 17 届省赛**：`B1/B2` 确认即触发、`B3/B4` 松手区分短按（`3`/`4`）与长按（`13`/`14`）分别执行零点标定与累计流量清零。

## 常见错误与调试方法

- **现象 1：B1、B2、B3 都灵敏，唯独 B4 按了完全没反应。**
  - **排查方法**：100% 把 B4 写成了 `GPIOB, GPIO_PIN_3` 或者 `GPIOA, GPIO_PIN_3`——记住 **B4 是 `GPIOA, GPIO_PIN_0`**！
- **现象 2：按一下按键跳了两三次界面（连击）。**
  - **排查方法**：检查主循环调用 `Key_Task()` 的时间片是不是忘了写 `key_tick = now;`，导致每几十微秒就进了一次扫描，状态机消抖形同虚设。

## 独立练习任务

1. 把 `bsp_key.h` 和 `bsp_key.c` 加入你的工程，实现：短按 B1（`key == 1`）翻转 LD1，短按 B2（`key == 2`）翻转 LD2，长按 B4（`key == 14`）点亮 LD8 报警，短按 B4（`key == 4`）清除 LD8。
2. 如果某道题要求“按住满 2 秒**不等松手**就立刻触发长按报警”，想一想只需把 `if (HAL_GetTick() - tick_start >= 2000)` 的触发语句放到哪一行？

## 本章过关标准

- 记住 B1–B4 引脚（`PB0/PB1/PB2/PA0`）与 CubeMX `Pull-up` 配置。
- 理解“10ms 消抖 + `HAL_GetTick()` 计时 + 松手返回”的状态机原理，能闭卷默写出纯短按或完整短/长按版 `Key_Scan()`。

---

**导航**：[上一章：GPIO 输出与 LED 进阶控制](./06-GPIO输出与LED进阶控制.md) | [返回目录](../README.md) | [下一章：LCD 屏幕显示与防残影技巧](./08-LCD屏幕显示与防残影技巧.md)
