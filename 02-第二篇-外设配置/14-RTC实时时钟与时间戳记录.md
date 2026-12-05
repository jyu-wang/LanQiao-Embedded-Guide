# 第 14 章：RTC 实时时钟与时间戳记录

## 本章学习目标

1. 明确 **RTC（真实日历时钟）** 与 **`HAL_GetTick()`（毫秒计时器）** 的用途差异。
2. 打通**唯一入门配置**：用稳定的 **`LSI`**（`127` / `249`）配好 RTC，读写统一使用 **`RTC_FORMAT_BIN`**，并牢记 **`HAL_RTC_GetTime()` 后必须紧跟 `HAL_RTC_GetDate()`**。
3. 了解切换外部 `LSE` 的条件以及串口校时所需的合法性判断函数。

## 前置知识

- [第 12 章：串口 UART 通信与 DMA 不定长接收](./12-串口UART通信与DMA不定长接收.md)
- [第 13 章：I2C 总线与 AT24C02 掉电存储](./13-I2C总线与AT24C02掉电存储.md)

## 为什么比赛需要这个知识

省赛极少考 RTC，但**国赛（如第 16 届国赛）** 会要求在 LCD 实时显示 `yy-mm-dd hh:mm:ss`、在成功/失败验证时记录时间戳、或用串口 `TIME:123045` / `DATE:250801` 在线校时（非法格式回 `ERROR` 且不改原时钟）。只要踩准两条硬件铁律，RTC 只需十来行代码。

## 核心概念讲解

### 两个最容易让时间卡死的硬件陷阱

1. **必须成对调用 `GetTime` + `GetDate`**：STM32 读取时间后会把影子寄存器锁住（防止跨分钟时日期读错），直到紧接着调用一次 `HAL_RTC_GetDate()` 才会解锁！**就算你完全不显示日期，也必须把 `HAL_RTC_GetDate` 写在后面，否则秒数永远定死不变！**
2. **读写代码一律传 `RTC_FORMAT_BIN`**：CubeMX 自动生成 `MX_RTC_Init()` 的初值部分有时会带 `RTC_FORMAT_BCD`（十六进制 BCD 格式，见 [`code/past_exams/16th-national/Core/Src/rtc.c`](../code/past_exams/16th-national/Core/Src/rtc.c#L72)），不要管它；我们在自己写的读取与校时函数里**全部统一传 `RTC_FORMAT_BIN`**（直接按十进制整数 `25`、`12`、`59` 读写），省心且不易错。

## CubeMX 配置步骤（唯一入门示例：`LSI` + `Binary`）

先用最稳妥、**绝对不会卡死在起振初始化的 `LSI`** 作为唯一入门示例（仓库第 16 届国赛真题 `Final16.ioc` 与模板 `all_test.ioc` 也未额外依赖外部晶振）：

1. 左侧进入 `Timers -> RTC`：勾选 **`Activate Clock Source`** 与 **`Activate Calendar`**。
2. 打开 `Clock Configuration`：右下角 `RTC Clock Mux` 保持或选为 **`LSI`**（32,000 Hz）。
3. 回到 `RTC -> Parameter Settings`：
   - `Data Format` 改成 **`Binary data format`**；
   - `Asynchronous Predivider value` 填 **`127`**，`Synchronous Predivider value` 填 **`249`**（$128 \times 250 = 32000\text{Hz} \rightarrow 1\text{Hz}$）。
4. 不开闹钟和秒中断，在主循环每 100–200ms 读一次即可。

![CubeMX RTC LSI 127/249 与 Binary 格式配置](../assets/ch14-rtc/cubemx-rtc-config.png)

> 核对点：确认已勾选 `Activate Clock Source` + `Activate Calendar`，下方参数分频为 `127 / 249` 且 `Data Format` 为 `Binary data format`，随后生成代码并用下面 `GetTime` + `GetDate` 成对写法测试走时。

## 最小可运行代码与示例（唯一入门示例：真题极简读写）

下面直接给出第 16 届国赛 [`Final16/Core/Src/main.c`](../code/past_exams/16th-national/Core/Src/main.c#L438-L446) 中的真实成对读法与简洁校时函数（模块化复用版见 [`code/modules/bsp_rtc.c`](../code/modules/bsp_rtc.c)）：

```c
/* 代码片段 1：每 100~200ms 读取并显示当前时间（务必成对调用！） */
RTC_TimeTypeDef t;
RTC_DateTypeDef d;

HAL_RTC_GetTime(&hrtc, &t, RTC_FORMAT_BIN);
HAL_RTC_GetDate(&hrtc, &d, RTC_FORMAT_BIN);

sprintf(lcd_buf, "  %02d-%02d-%02d  ", d.Year, d.Month, d.Date);
LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);
sprintf(lcd_buf, "  %02d:%02d:%02d  ", t.Hours, t.Minutes, t.Seconds);
LCD_DisplayStringLine(Line6, (uint8_t *)lcd_buf);
```

```c
/* 代码片段 2：串口校时写入函数（来自 code/modules/bsp_rtc.c） */
void RTC_Set_Time(uint8_t hour, uint8_t min, uint8_t sec)
{
    RTC_TimeTypeDef sTime = {0};
    sTime.Hours = hour; sTime.Minutes = min; sTime.Seconds = sec;
    sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    sTime.StoreOperation = RTC_STOREOPERATION_RESET;
    HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
}

void RTC_Set_Date(uint8_t year, uint8_t month, uint8_t date)
{
    RTC_DateTypeDef sDate = {0};
    sDate.Year = year; sDate.Month = month; sDate.Date = date;
    sDate.WeekDay = RTC_WEEKDAY_MONDAY;
    HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
}
```

## 其他配置方案（按题面拓展）

### 方案 A：切换外部低速晶振 `LSE`（精度更高）
若题目明确强调长时间走时精度且当前开发板外接 32.768kHz 晶振正常起振：
- `RCC -> Low Speed Clock (LSE)` 选 `Crystal/Ceramic Resonator`；
- `Clock Configuration -> RTC Clock Mux` 选 **`LSE`**；
- `RTC` 异步分频填 **`127`**，同步分频填 **`255`**（$128 \times 256 = 32768\text{Hz}$）。若下载后卡死在时钟初始化，立刻切回入门例的 **`LSI`（`127` / `249`）**。

### 方案 B：串口校时前先做时间与日期合法性校验
第 16 届国赛会发来 `TIME:256100` 或 `DATE:250229` 等非法指令，务必先校验通过再调用 `RTC_Set_Time`/`Date`（已收进 [`code/modules/bsp_rtc.c`](../code/modules/bsp_rtc.c)）：

```c
uint8_t RTC_Time_IsValid(int h, int m, int s)
{
    return (h >= 0 && h <= 23 && m >= 0 && m <= 59 && s >= 0 && s <= 59);
}

uint8_t RTC_Date_IsValid(int y, int mon, int d)
{
    static const uint8_t mdays[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (y < 0 || y > 99 || mon < 1 || mon > 12 || d < 1) return 0;
    uint8_t max_d = mdays[mon - 1];
    if (mon == 2 && ((2000 + y) % 4 == 0)) max_d = 29;
    return (d <= max_d);
}
```

## 关键代码逐步拆解

1. **`RTC_TimeTypeDef sTime = {0};` 必须初始化为 0**：局部结构体不清零时，`SubSeconds` 等字段带有随机值会导致设置时间偶发失败。
2. **注意 CubeMX 重生成默认初值**：如果自己在 `MX_RTC_Init()` 之外调用 `RTC_Set_Time` 和 `RTC_Set_Date` 设好上电默认日期时间，就不受 CubeMX 初值是否是 BCD 的干扰。

## 竞赛应用场景

- **第 16 届国赛**：LCD 显示 `年-月-日 时:分:秒`、串口 `TIME:`/`DATE:` 合法校时、验证成功/失败事件保存 RTC 时间戳快照。

## 常见错误与调试方法

- **现象 1：LCD 上的时钟秒数卡在一个数不动。**
  - **排查方法**：99% 是只写了 `HAL_RTC_GetTime()`，漏掉了紧跟着的 `HAL_RTC_GetDate()`！
- **现象 2：设置 `15:45:00` 读出 `21:69:00` 或年月日错位。**
  - **排查方法**：检查所有自己写的 `Get`/`Set` 是否全部用了 `RTC_FORMAT_BIN`。

## 独立练习任务

1. 按“唯一入门示例”配好 `LSI` RTC，对照 [`code/stages/stage3_uart_eeprom_rtc.c`](../code/stages/stage3_uart_eeprom_rtc.c) 在 LCD 第 5、6 行打印实时日期和时间。
2. 加上串口校时命令 `TIME:235955`，发完观察 5 秒跨过零点时日期是否正常加 1，再发 `TIME:256100` 确认返回 `ERROR` 且时钟未错乱。

## 本章过关标准

- 牢记“先 `GetTime` 后 `GetDate`”和“统一传 `RTC_FORMAT_BIN`”。
- 熟悉 `LSI (127/249)` 与 `LSE (127/255)` 的差异及排错方法。

---

**导航**：[上一章：I2C 总线与 AT24C02 掉电存储](./13-I2C总线与AT24C02掉电存储.md) | [返回目录](../README.md) | [下一章：外设综合配置与引脚冲突排查](./15-外设综合配置与引脚冲突排查.md)
