# 第 14 章：RTC 实时时钟与时间戳记录

## 本章学习目标

1. 明确 **RTC（日历时间戳）** 与 **`HAL_GetTick()`（相对毫秒计时）** 的本质分工，知道为什么国赛常考 RTC。
2. 掌握 CubeMX 配置 STM32G431 RTC（LSI/LSE 时钟源与预分频参数），避开 `BCD` 编码陷阱，统一使用 **`RTC_FORMAT_BIN`**。
3. 牢记 STM32 RTC 读时间硬件铁律：**必须先调用 `HAL_RTC_GetTime()`，紧接着立刻调用 `HAL_RTC_GetDate()`**，否则时间永远卡死不走！

## 前置知识

- [第 12 章：串口 UART 通信与 DMA 不定长接收](./12-串口UART通信与DMA不定长接收.md)
- [第 13 章：I2C 总线与 AT24C02 掉电存储](./13-I2C总线与AT24C02掉电存储.md)

## 为什么比赛需要这个知识

在省赛里几乎不考 RTC，但到了**国赛（如第 16 届国赛）**，题目会突然要求：
- “在屏幕显示当前 `年-月-日 时:分:秒`”；
- “记录最近一次密码验证成功和失败的时间戳”；
- “通过串口指令 `TIME:123045` 和 `DATE:250801` 校时，非法格式返回 `ERROR` 且不能修改当前时间”。

考场从头摸索 RTC 分频和读锁机制非常耗时，掌握这一章的标准模块 [`bsp_rtc.h`](../code/modules/bsp_rtc.h) / [`bsp_rtc.c`](../code/modules/bsp_rtc.c)，十几行代码就能彻底拿下 RTC 分。

## 核心概念讲解

### 1. 两个最容易让时间卡死的硬件陷阱

1. **陷阱一：只调 `HAL_RTC_GetTime()` 不调 `HAL_RTC_GetDate()`**
   STM32 的 RTC 内部有个影子寄存器锁定机制：当你调用 `HAL_RTC_GetTime()` 读取时分秒时，硬件会为了防止你读出“秒读到 59、刚进位到下一分钟时日期错位”，而**锁住影子寄存器**，直到你紧接着调用 `HAL_RTC_GetDate()` 才会解锁！**就算你的屏幕根本不显示日期，每次读时间也必须成对写这两句！**
2. **陷阱二：`RTC_FORMAT_BCD` vs `RTC_FORMAT_BIN`**
   - CubeMX 默认生成代码里常带有 `RTC_FORMAT_BCD`（比如想设 25 年得写成十六进制 `0x25`）。
   - 如果你自己写代码传了十进制 `25` 却忘了把格式改成 `RTC_FORMAT_BIN`，`25` 会被当成 `0x19` 变成 19 年！
   - **全书铁律：无论是读还是写，一律只用 `RTC_FORMAT_BIN`（直接传十进制整数）！**

### 2. RTC 时钟源怎么选？（LSE vs LSI）

| 时钟源 | 频率 | CubeMX 分频填法（使异步×同步=时钟源频率） | 赛场建议 |
|---|---|---|---|
| **LSE**（外部 32.768kHz 晶振） | `32768 Hz` | `AsynchPrediv = 128 - 1 (127)`，`SynchPrediv = 256 - 1 (255)` | 走时最准（$128 \times 256 = 32768$），前提是板子焊有 LSE 晶振且已起振 |
| **LSI**（内部低速 RC） | `32000 Hz`（STM32G4 约 32kHz） | `AsynchPrediv = 128 - 1 (127)`，`SynchPrediv = 250 - 1 (249)` | 如果发现切 LSE 后卡在时钟初始化死循环，立刻改用 LSI 保底（$128 \times 250 = 32000$） |

## CubeMX 配置步骤

1. 打开 `System Core -> RCC`：若采用 LSE，将 `Low Speed Clock (LSE)` 选为 `Crystal/Ceramic Resonator`；若采用保底 LSI，保持 LSE Disable 即可。
2. 打开 `Clock Configuration`：右下角 `RTC Clock Mux` 选择 `LSE` 或 `LSI`。
3. 打开 `Timers -> RTC`：
   - 勾选 **`Activate Clock Source`** 和 **`Activate Calendar`**。
   - `Parameter Settings -> Data Format`：改成 **`Binary data format`**（或在代码里显式传 `RTC_FORMAT_BIN`）。
   - `Asynchronous Predivider value` 填 `127`；`Synchronous Predivider value` 按时钟源填 `255`（LSE）或 `249`（LSI）。
   - 不需要开 RTC 闹钟和秒中断，主循环每 200ms 读一次刷新显示即可。

## 最小可运行代码与示例

本模块完整代码对应 [`code/modules/bsp_rtc.h`](../code/modules/bsp_rtc.h) 与 [`code/modules/bsp_rtc.c`](../code/modules/bsp_rtc.c)：

```c
/* 完整模块关键代码：code/modules/bsp_rtc.c */
#include "bsp_rtc.h"

void RTC_Set_Time(uint8_t hour, uint8_t min, uint8_t sec)
{
    RTC_TimeTypeDef sTime = {0};

    sTime.Hours          = hour;
    sTime.Minutes        = min;
    sTime.Seconds        = sec;
    sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    sTime.StoreOperation = RTC_STOREOPERATION_RESET;

    HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
}

void RTC_Set_Date(uint8_t year, uint8_t month, uint8_t date)
{
    RTC_DateTypeDef sDate = {0};

    sDate.Year    = year;
    sDate.Month   = month;
    sDate.Date    = date;
    sDate.WeekDay = RTC_WEEKDAY_MONDAY; /* 竞赛一般不考星期，固定值即可 */

    HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
}

void RTC_Get_DateTime(uint8_t *year, uint8_t *month, uint8_t *date,
                      uint8_t *hour, uint8_t *min, uint8_t *sec)
{
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};

    /* 硬件规定：必须先 GetTime，再 GetDate 才能解锁影子寄存器 */
    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

    if (year)  *year  = sDate.Year;
    if (month) *month = sDate.Month;
    if (date)  *date  = sDate.Date;
    if (hour)  *hour  = sTime.Hours;
    if (min)   *min   = sTime.Minutes;
    if (sec)   *sec   = sTime.Seconds;
}

uint8_t RTC_Time_IsValid(int h, int m, int s)
{
    return (h >= 0 && h <= 23 && m >= 0 && m <= 59 && s >= 0 && s <= 59) ? 1U : 0U;
}

uint8_t RTC_Date_IsValid(int y, int mon, int d)
{
    static const uint8_t mdays[12] = {31U,28U,31U,30U,31U,30U,31U,31U,30U,31U,30U,31U};
    uint8_t max_d;

    if (y < 0 || y > 99 || mon < 1 || mon > 12 || d < 1) return 0U;
    max_d = mdays[mon - 1];
    if (mon == 2 && ((2000 + y) % 4 == 0)) max_d = 29U;
    return (d <= (int)max_d) ? 1U : 0U;
}
```

## 关键代码逐步拆解

1. **`RTC_TimeTypeDef sTime = {0};` 必须初始化为 0**：局部结构体如果不清零，里面的 `SubSeconds` 等未赋字段装着随机垃圾值，写入 HAL 库偶尔会出现莫名失败。
2. **`RTC_Time_IsValid` 与 `RTC_Date_IsValid`**：第 16 届国赛明确考到了“先判断串口发来的时间和日期是否合法（包括每月天数和闰年 2 月），合法才调用 `RTC_Set_Time`/`Date` 并回 `OK`，非法直接回 `ERROR` 且保持原时钟不变”。**先校验，再写入**，这是国赛写串口校时的标准范式。
3. **如何在验证记录日志时打时间戳？** 当事件发生（如一次超限或密码错误），调用 `RTC_Get_DateTime(&yy, &mo, &dd, &hh, &mm, &ss)` 存进日志结构体，格式输出 `sprintf(buf, "%02u%02u%02u%02u%02u%02u", ...)` 即可。

## 竞赛应用场景

- **第 16 届国赛**：串口远程校准 `TIME:hhmmss` 与 `DATE:yymmdd`，并在系统成功/失败验证日志中附带准确时间戳。

## 常见错误与调试方法

- **现象 1：LCD 上的时钟秒数永远停在一个数字一动不动。**
  - **排查方法**：99% 是只写了 `HAL_RTC_GetTime()`，忘了紧跟着调用 `HAL_RTC_GetDate()` 解锁影子寄存器！
- **现象 2：设置时间 `15:45:00`，读出来变成了 `21:69:00` 或乱码。**
  - **排查方法**：检查是不是在 CubeMX 或 `HAL_RTC_SetTime` 中混用了 `RTC_FORMAT_BCD` 和 `RTC_FORMAT_BIN`。统一改成 `RTC_FORMAT_BIN`。
- **现象 3：下载程序后卡在 `SystemClock_Config()` 死循环。**
  - **排查方法**：开启了 `LSE` 但板载外部低速晶振起振失败或超时，将 RTC 时钟源切为 `LSI`（`127` / `249`）再测试。

## 独立练习任务

1. 把 `bsp_rtc.h/.c` 搭配第 12、13 章模块整合进 [`code/stages/stage3_uart_eeprom_rtc.c`](../code/stages/stage3_uart_eeprom_rtc.c) 骨架：在 LCD 上实时显示 `HH:MM:SS`，并支持串口发 `"TIME:235955"` 改时间、发 `"TIME:256100"` 返回 `"ERROR"`。
2. 观察时间从 `23:59:55` 跳到 `00:00:00` 时，日期是否也同步加了一天。

## 本章过关标准

- 牢记“成对调用 `GetTime` + `GetDate`”与“统一使用 `RTC_FORMAT_BIN`”。
- 能配合串口校验函数实现安全的时间/日期写入与时间戳格式化输出。

---

**导航**：[上一章：I2C 总线与 AT24C02 掉电存储](./13-I2C总线与AT24C02掉电存储.md) | [返回目录](../README.md) | [下一章：外设综合配置与引脚冲突排查](./15-外设综合配置与引脚冲突排查.md)
