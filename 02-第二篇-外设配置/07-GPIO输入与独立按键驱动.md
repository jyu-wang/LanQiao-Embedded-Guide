# 第 7 章：GPIO 输入与独立按键驱动

## 本章学习目标

1. 理解机械按键按下与弹起时的物理抖动现象，知道为什么不能“读一次低电平就当成按了一次”。
2. 完成 CT117E-M4 四个独立按键 **B1 (`PB0`)、B2 (`PB1`)、B3 (`PB2`)、B4 (`PA0`)** 的 CubeMX 上拉输入配置。
3. 掌握并吃透 [`bsp_key.h`](../code/modules/bsp_key.h) / [`bsp_key.c`](../code/modules/bsp_key.c) 的三态非阻塞扫描状态机，**一次实现消抖、短按与长按分流**，保证长按绝不误触发短按。

## 前置知识

- [第 1 章：认识 CT117E-M4 开发板与 STM32G431](../01-第一篇-零基础入门/01-认识CT117E-M4开发板与STM32G431.md)
- [第 6 章：GPIO 输出与 LED 进阶控制](./06-GPIO输出与LED进阶控制.md)

## 为什么比赛需要这个知识

蓝桥杯每一届的界面切换、参数加减、模式锁定、数据清零全部靠这 4 颗独立按键（B1–B4）。
更关键的是，从第 14 届省赛开始，“**同一个按键既要支持短按，又要支持长按（如长按 2 秒锁定/清零）**”几乎成了标配！如果你写的是“按下瞬间就执行短按”，那么长按还没满 2 秒，短按功能早就被误触发了一次，考试直接扣分。

## 核心概念讲解

### 1. 机械抖动与三态状态机消抖

机械按键内部的金属弹片闭合与断开的瞬间，通常会产生 **5ms–15ms 的电平毛刺抖动**。用“状态机 + 10ms 时间片”消抖，不需要写任何 `HAL_Delay(20)`：

```text
                  [ state = 0: 空闲 ]
                     |            ▲
          读到按下(raw != 0)      | 读到松手或抖动(raw != key_id)
                     ▼            |
                  [ state = 1: 消抖确认 ]
                     |
          10ms 后仍然按下(raw == key_id)
                     ▼
                  [ state = 2: 持续按下计时 ]
           ┌─────────┴─────────┐
   持续达到 long_ticks     未达阈值就松手
   (立即或松手触发 LONG)   (松手时触发 SHORT)
```

> [!IMPORTANT]
> **长短按不冲突的黄金原则：短按必须在“松手时”才触发！**
> 只要一个按键题目规定了长按功能（比如 B4 长按 2s 锁定，短按切参数），你在按下瞬间绝对不能立刻返回 `KEY_B4_SHORT`，必须先忍住并计时：
> - 如果撑到了 200 拍（`200 * 10ms = 2.0s`），触发 `KEY_B4_LONG` 并打上标记 `long_fired = 1`；
> - 等手真正松开时：如果 `long_fired == 0`，才安全返回 `KEY_B4_SHORT`；如果已经触发过长按，松手时什么都不做直接回空闲态！

### 2. 上拉输入（Pull-up）的作用

CT117E-M4 上按键按下后把引脚接到 GND（低电平 `GPIO_PIN_RESET`），松手后悬空（若硬件外部上拉电阻较弱或未接外部上拉，CubeMX 开启内部 **Pull-up** 可以确保松手时引脚被稳稳拉在 3.3V 高电平 `GPIO_PIN_SET`）。

## CubeMX 配置步骤

在引脚图依次点击 **PB0、PB1、PB2、PA0**：

| 引脚 | 按键标号 | CubeMX 模式 | GPIO Pull-up/Pull-down | 有效电平 |
|---|---|---|---|---|
| `PB0` | B1 | `GPIO_Input` | **`Pull-up`** | 按下为 `0`（Low） |
| `PB1` | B2 | `GPIO_Input` | **`Pull-up`** | 按下为 `0`（Low） |
| `PB2` | B3 | `GPIO_Input` | **`Pull-up`** | 按下为 `0`（Low） |
| `PA0` | B4 | `GPIO_Input` | **`Pull-up`** | 按下为 `0`（Low） |

## 最小可运行代码与示例

本模块完整代码对应 [`code/modules/bsp_key.h`](../code/modules/bsp_key.h) 与 [`code/modules/bsp_key.c`](../code/modules/bsp_key.c)：

```c
/* 完整模块文件：code/modules/bsp_key.h */
#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "main.h"

typedef enum {
    KEY_NONE = 0,
    KEY_B1_SHORT, KEY_B2_SHORT, KEY_B3_SHORT, KEY_B4_SHORT,
    KEY_B1_LONG,  KEY_B2_LONG,  KEY_B3_LONG,  KEY_B4_LONG
} Key_Event_t;

Key_Event_t Key_Scan_Task(uint16_t long_ticks);

#endif
```

```c
/* 完整模块文件：code/modules/bsp_key.c */
#include "bsp_key.h"

static uint8_t Key_ReadRaw(void)
{
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET) return 1U;
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_RESET) return 2U;
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2) == GPIO_PIN_RESET) return 3U;
    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET) return 4U;
    return 0U;
}

Key_Event_t Key_Scan_Task(uint16_t long_ticks)
{
    static uint8_t  key_state = 0U;
    static uint8_t  key_id = 0U;
    static uint16_t hold_cnt = 0U;
    static uint8_t  long_fired = 0U;

    uint8_t raw = Key_ReadRaw();
    Key_Event_t evt = KEY_NONE;

    switch (key_state)
    {
        case 0U:
            if (raw != 0U)
            {
                key_id = raw;
                hold_cnt = 0U;
                long_fired = 0U;
                key_state = 1U;
            }
            break;

        case 1U:
            if (raw == key_id) key_state = 2U;
            else               key_state = 0U;
            break;

        case 2U:
            if (raw == key_id)
            {
                if (hold_cnt < 0xFFFFU) hold_cnt++;
                if ((long_ticks > 0U) && (!long_fired) && (hold_cnt >= long_ticks))
                {
                    long_fired = 1U;
                    evt = (Key_Event_t)(KEY_B1_LONG + (key_id - 1U));
                }
            }
            else
            {
                if (!long_fired)
                {
                    evt = (Key_Event_t)(KEY_B1_SHORT + (key_id - 1U));
                }
                key_state = 0U;
                key_id = 0U;
                hold_cnt = 0U;
                long_fired = 0U;
            }
            break;

        default:
            key_state = 0U;
            break;
    }

    return evt;
}
```

## 关键代码逐步拆解

1. **为什么 `Key_Scan_Task` 必须每 10ms 调一次？** 状态 0 到状态 1 刚好隔 10ms，这天然起到了 10ms 硬件消抖的作用；状态 2 里每次进来 `hold_cnt++`，因此 `long_ticks = 80` 就是 `0.8s`，`long_ticks = 200` 就是 `2.0s`，时间换算极其直观。
2. **`long_ticks = 0U` 的含义**：如果某个项目不需要任何长按功能，直接传 `0U`，则永远只会在松手时返回短按事件。
3. **按下即生效的长按 vs 松手才生效的长按**：这套模板会在持续按住满 `long_ticks` 那一刻立刻触发 `KEY_Bx_LONG`（而且 `long_fired = 1` 保证只触发一次），很多题目比如“长按 2 秒锁定/清零，要求按住满 2 秒立刻响应”，用它最顺手。如果某题要求“长按超过 2 秒后松手才生效”，只需把 `KEY_Bx_LONG` 的返回挪到 `else`（松手分支）的 `if (hold_cnt >= long_ticks)` 里即可。

## 竞赛应用场景

- **第 14 届省赛**：B4 在统计界面长按 2 秒复位、在数据界面短按/长按锁定 R37 调节占空比。
- **第 15 届省赛**：B3 在 RECD 界面长按清零突变/超限记录，在其他界面短按切参数。
- **第 16 届省赛**：B1 切换界面、B2 选择参数、B3/B4 加减数值，部分界面长按恢复默认或解锁。

## 常见错误与调试方法

- **现象 1：B1、B2、B3 都灵敏，唯独 B4 按了完全没反应。**
  - **排查方法**：100% 把 B4 写成了 `GPIOB, GPIO_PIN_3` 或者 `GPIOA, GPIO_PIN_3`——记住 **B4 是 `GPIOA, GPIO_PIN_0`**！
- **现象 2：按一下按键跳了两三次界面（连击）。**
  - **排查方法**：检查主循环调用 `Key_Task()` 的时间片是不是忘了写 `s_key_tick = now;`，导致每几十微秒就进了一次扫描，状态机消抖形同虚设。

## 独立练习任务

1. 把 `bsp_key.h` 和 `bsp_key.c` 加入你的工程，实现：短按 B1 点亮/翻转 LD1，短按 B2 点亮/翻转 LD2，长按 B4 满 2 秒点亮 LD8 报警，短按 B4 清除 LD8。
2. 思考并尝试改造：如果某道题要求“在界面 1 下，长按 B3 超过 1 秒后每 100ms 连发一次数值加 1”，应该在状态 2 的哪个位置修改？

## 本章过关标准

- 记住 B1–B4 引脚（`PB0/PB1/PB2/PA0`）与 CubeMX `Pull-up` 配置。
- 理解“10ms 消抖 + 按下计时 + 松手判定短按”的三态状态机原理，能熟练调用 `Key_Scan_Task()` 完成短按与长按分流。

---

**导航**：[上一章：GPIO 输出与 LED 进阶控制](./06-GPIO输出与LED进阶控制.md) | [返回目录](../README.md) | [下一章：LCD 屏幕显示与防残影技巧](./08-LCD屏幕显示与防残影技巧.md)
