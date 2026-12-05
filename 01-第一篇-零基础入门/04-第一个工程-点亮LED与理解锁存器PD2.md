# 第 4 章：第一个工程——点亮 LED 与理解锁存器 PD2

## 本章学习目标

1. 从零完成 CT117E-M4 最小 CubeMX 配置（`Serial Wire` + **24MHz 外部晶振** + **80MHz 主频** + `PC8–PC15` + `PD2`）。
2. 彻底理解 74HC573 锁存器的“透明/锁定”机制，掌握为什么控制 LED 必须搭配 `PD2` 脉冲。
3. 编写统一驱动模块 [`bsp_led.h`](../code/modules/bsp_led.h) 与 [`bsp_led.c`](../code/modules/bsp_led.c)，在主循环完成 LED 点亮与流水灯实验。

## 前置知识

- [第 2 章：开发环境搭建与 CubeMX 初体验](./02-开发环境搭建与CubeMX初体验.md)
- [第 3 章：嵌入式必备 C 语言基础](./03-嵌入式必备C语言基础.md)

## 为什么比赛需要这个知识

LED 是几乎 100% 蓝桥杯省赛和国赛必考的模块，而且只要在初始化或显示时稍不留神，它就会出现三个让零基础同学崩溃的现象：
1. 刚上电 8 颗 LED 全微亮或全亮，不知道怎么灭掉；
2. 明明代码只点了 LD1，一旦加上 LCD 屏幕刷新，8 盏灯就开始疯狂乱闪；
3. 只控制单个引脚 `HAL_GPIO_TogglePin`，多盏灯状态一多直接乱套。

这一章带你用标准工程直接绕开上面全部坑。

## 核心概念讲解

### 1. 为什么非要用锁存器 74HC573（`PD2`）？

MCU 的引脚很宝贵。CT117E-M4 上，**LCD 屏幕需要占用 `PC0–PC15` 共 16 根数据线**，而 8 颗 LED（LD1–LD8）恰好复用在 `PC8–PC15` 这高 8 位上。

怎么让同一组铜线在给 LCD 传数据的时候，不去打扰 LED 呢？硬件设计者在 LED 前面加了一颗 **74HC573 锁存器**，把它的使能脚 `LE` 接到了 **`PD2`**：

```text
MCU (PC8 ~ PC15) ──┬──> 直接连到 LCD 高 8 位数据线（随时在变）
                   │
                   └──> [ 74HC573 锁存器 ] ──> LD1 ~ LD8（低电平点亮）
                              ▲
                          PD2 (LE 门锁)
                 PD2 = 高电平(SET)  -> 门打开，PC8~PC15 变化会立刻送到 LED
                 PD2 = 低电平(RESET)-> 门锁死，外面 PC8~PC15 怎么变，LED 保持原样！
```

所以控制 LED 的标准动作永远是**“先摆数据，再开门放行，立刻关门锁死”**：
1. 先把 `PC8–PC15` 设成想要的亮灭电平；
2. 拉高 `PD2`（放行数据）；
3. 立刻拉低 `PD2`（锁死状态）。

## CubeMX 配置步骤

新建 `STM32G431RBTx` 工程，按下面 5 步配置（这 5 步以后将成为你每次做题的固定起手式）：

| 配置项 | CubeMX 位置 | 填写/选择内容 | 关键目的 |
|---|---|---|---|
| **1. 调试接口** | `System Core -> SYS -> Debug` | `Serial Wire` | 保留 `PA13`/`PA14` 下载功能，**不选必锁死芯片** |
| **2. 外部晶振** | `System Core -> RCC -> HSE` | `Crystal/Ceramic Resonator` | 开启板载 **24MHz** 无源外部晶振（`PF0`/`PF1`） |
| **3. 时钟树** | `Clock Configuration` 选项卡 | Input Frequency 确认 `24` MHz，在 `HCLK (MHz)` 框输入 **`80`** 后按回车 | 自动算出 80MHz 系统主频，全书所有定时器公式均基于 80MHz |
| **4. LED 数据口** | 引脚图点 `PC8` ~ `PC15` | 设为 `GPIO_Output`，在 `GPIO` 面板把初始 `GPIO output level` 全选 **`High`** | 低电平点亮，所以初始高电平保证上电全灭 |
| **5. LED 锁存脚** | 引脚图点 `PD2` | 设为 `GPIO_Output`，初始 `GPIO output level` 选 **`Low`** | 平时锁死 74HC573，防止后续外设或 LCD 干扰 LED |

最后进入 `Project Manager -> Code Generator`，勾选 `Generate peripheral initialization as a pair of '.c/.h' files per peripheral`，点击右上角 `GENERATE CODE`。

## 最小可运行代码与示例

在工程中新建并添加统一驱动 [`code/modules/bsp_led.h`](../code/modules/bsp_led.h) 与 [`code/modules/bsp_led.c`](../code/modules/bsp_led.c)：

```c
/* 完整模块文件：code/modules/bsp_led.h */
#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "main.h"

void LED_Disp(uint8_t dsLED);

#endif
```

```c
/* 完整模块文件：code/modules/bsp_led.c */
#include "bsp_led.h"

void LED_Disp(uint8_t dsLED)
{
    /* PC8~PC15 为低电平点亮；先全部拉高确保 8 盏灯全部熄灭 */
    HAL_GPIO_WritePin(GPIOC, (uint16_t)0xFF00U, GPIO_PIN_SET);
    /* 再将需要点亮的对应位拉低 */
    HAL_GPIO_WritePin(GPIOC, (uint16_t)((uint16_t)dsLED << 8U), GPIO_PIN_RESET);

    /* PD2 给一个高脉冲：透明放行 PC8~PC15 状态到 74HC573，随后锁死 */
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}
```

在 `Core/Src/main.c` 中的调用片段（`USER CODE BEGIN 2` 与 `USER CODE BEGIN WHILE`）：

```c
/* 代码片段：验证上电全灭与 LD1 闪烁 */
/* USER CODE BEGIN 2 */
LED_Disp(0x00U); /* 上电先手动刷新一次，确保全部熄灭并锁存 */
/* USER CODE END 2 */

while (1)
{
    LED_Disp(0x01U); /* bit0=1 -> 只亮 LD1 */
    HAL_Delay(500);
    LED_Disp(0x00U); /* 全灭 */
    HAL_Delay(500);
}
```

> [!NOTE]
> 上面仅为了在第一章快速看到实验现象临时用了 `HAL_Delay(500)`；从下一章（第 5 章）开始，我们将彻底淘汰主循环里的长 `HAL_Delay()`，改用非阻塞时间片。

## 关键代码逐步拆解

1. **`HAL_GPIO_WritePin(GPIOC, (uint16_t)0xFF00U, GPIO_PIN_SET);`**
   为什么先写 `0xFF00U`（即 `PC8–PC15`）全高？注意千万不能直接传 `GPIO_PIN_All`（`0xFFFFU`）去全高，因为 `PC0–PC7` 是 LCD 的低 8 位数据线！只拉高高 8 位 `0xFF00U`（等效于 `GPIO_PIN_8 | ... | GPIO_PIN_15`），既灭掉了全部 8 盏灯，又不会乱动低 8 位引脚。
2. **`(uint16_t)((uint16_t)dsLED << 8U)`**
   `dsLED` 的 `bit0`–`bit7` 分别对应 `LD1`–`LD8`，而物理引脚是从 `PC8` 开始，所以必须先强制转成 `uint16_t` 再左移 8 位，交给 `HAL_GPIO_WritePin(..., GPIO_PIN_RESET)` 把对应位拉低点亮。
3. **两句 `PD2` 写操作**
   先 `SET` 后 `RESET`，在硬件上制造了一个干净的锁存更新脉冲，写完之后 `PD2` 立刻回到低电平锁定状态。

## 竞赛应用场景

- 所有蓝桥杯省赛/国赛的指示灯需求，最终都会汇聚成一个 `uint8_t led_mask` 传给 `LED_Disp(led_mask)`。比如第 14 届省赛“LD1 指示当前模式、LD2 切换期间 0.1s 闪烁、LD3 锁定状态指示”，第 15 届省赛“LD1/LD2/LD3 指示界面与突变超限、LD8 报警指示”。

## 常见错误与调试方法

- **现象 1：下载完成后所有 LED 一起微亮或全亮，调用 `LED_Disp(0x00U)` 没熄灭。**
  - **排查方法**：1）检查 CubeMX 里有没有漏配 `PD2` 为 `GPIO_Output`；2）检查 `Clock Configuration` 里的 HSE 输入晶振是不是错填成了 8MHz（应为 **24MHz**）；3）确认 `main()` 进入循环前有调用 `LED_Disp(0x00U);`。
- **现象 2：单独烧录没问题，加上 LCD 后 LED 跟着屏幕闪。**
  - **排查方法**：确认是不是手写操作了 `PD2` 忘了拉低，或者官方 `lcd.c` 内部操作结束后没有还原锁存状态——记住：**永远只通过 `LED_Disp()` 统一修改灯，且 `LED_Disp()` 最后一行一定是 `PD2 = RESET`**。

## 独立练习任务

1. 用 CubeMX 从零建立你的第一个工程，把 [`code/modules/bsp_led.h`](../code/modules/bsp_led.h) 与 [`code/modules/bsp_led.c`](../code/modules/bsp_led.c) 加入工程并编译烧录（若暂未连接开发板，先完成 Keil 编译 0 Error）。
2. 修改主循环代码，实现“LD1 到 LD8 流水灯”以及“奇数灯（`0x55U`）与偶数灯（`0xAAU`）交替闪烁”。

## 本章过关标准

- 能在 3 分钟内不看笔记点出“Serial Wire + HSE 24MHz + HCLK 80MHz + PC8–PC15/PD2”的基础 CubeMX 配置。
- 能脱手写出 `LED_Disp(uint8_t dsLED)` 的全部 4 行核心逻辑，并解释清楚每一行的硬件意义。

---

**导航**：[上一章：嵌入式必备 C 语言基础](./03-嵌入式必备C语言基础.md) | [返回目录](../README.md) | [下一章：建立贯穿全书的基础工程框架](./05-建立贯穿全书的基础工程框架.md)
