# RTC 实时时钟国赛应试突击笔记

> [!NOTE]
> **核心考点解析**
> RTC 不是用来替代 `HAL_GetTick()` 的。
> 两个东西分工完全不同：
>
> - `HAL_GetTick()`：管 **开机后过了多少毫秒**
>
> - `RTC`：管 **现在是几月几日、几点几分几秒**
>
>
> 所以国赛如果考：
>
> - `TIME:235950`
>
> - `DATE:250615`
>
> - 日志上传带时间戳
>
> - LCD 显示当前时间
>
>
> 就要用 RTC。
>
> 如果只是：
>
> - 长按 2 秒
>
> - LED 0.1 秒闪烁
>
> - 持续 2 秒报警
>
> - 每秒占空比 ±1%
>
>
> 继续用 `HAL_GetTick()`，别把 RTC 想复杂。

---

## 第一阶段：CubeMX 针对性配置（抢夺 RTC 资源）

### 先给 RTC 找一个“钟表心脏”

RTC 要想走时，必须有低速时钟源。
常见两种：

- `LSE`：外部 32.768kHz 晶振，比较准

- `LSI`：内部低速 RC，精度差一点，但能用

如果比赛板支持，优先选：

```text
RCC -> LSE -> Crystal/Ceramic Resonator
```

然后在时钟树里，把 RTC Clock Source 选成：

```text
LSE
```

> [!CAUTION]
> **致命考点 / 避坑警告**
> RTC 不是靠 80MHz 主频直接走的。
> 它需要单独的低速时钟源。
>
> 如果 RTC 没有时钟源，后面代码写得再对，时间也不会正常走。

---

### 打开 RTC 的 Calendar 功能

CubeMX 左侧找到：

```text
Timers -> RTC
```

或者有的版本在：

```text
System Core -> RTC
```

开启：

```text
Activate Clock Source
Activate Calendar
```

大白话理解：

> **Clock Source 让 RTC 有时钟，Calendar 让 RTC 会显示年月日时分秒。**

---

### RTC 分频参数怎么填

如果你用的是：

```text
LSE = 32768Hz
```

最经典、最好背的配置是：

```text
Asynchronous Predivider = 127
Synchronous Predivider  = 255
```

因为：

```text
32768 / (127 + 1) / (255 + 1) = 1Hz
```

也就是 RTC 每 1 秒跳一次。

> [!TIP]
> **真正的得分点**
> RTC 的目标不是让你记寄存器，而是让它稳定变成：
>
> > **1 秒走一次的真实时钟。**
>
> 所以 LSE 下死记：
>
> ```text
> 127 / 255
> ```

---

### CubeMX 生成后你会看到什么

生成工程以后，一般会多出：

```c
#include "rtc.h"
```

还有：

```c
RTC_HandleTypeDef hrtc;
```

并且 `main()` 里会自动有：

```c
MX_RTC_Init();
```

你后面主要用这几个 HAL 函数：

```c
HAL_RTC_SetTime();
HAL_RTC_SetDate();
HAL_RTC_GetTime();
HAL_RTC_GetDate();
```

---

> [!IMPORTANT]
> **阶段核心结论**
> RTC 的 CubeMX 配置只背三句话：
>
> - RCC 里给 RTC 选低速时钟源，优先 `LSE`，板子不稳定或不可用就用 `LSI`
>
> - RTC 里开 `Calendar`
>
> - 低速时钟源目标是分出 1Hz；LSE 下常用 `127 / 255`
>
>
> 目标：让 RTC 每秒正常走一次。

---

## 第二阶段：底层运算与 RTC 函数（main.c 头部）

> [!NOTE]
> **核心考点解析**
> Keil 里 RTC 真正常用的代码只有四类：
>
> - 设置时间
>
> - 设置日期
>
> - 读取时间日期
>
> - 解析串口 `TIME/DATE` 命令
>
>
> 国赛不用先深挖 RTC 闹钟、低功耗、备份寄存器。
> 先把这四个动作写熟，就能应付大部分时间类题。

---

### 头文件先写好

```c
#include "rtc.h"
#include "stdio.h"
#include "string.h"
#include "usart.h"
```

如果你要 LCD 显示时间，还需要：

```c
#include "lcd.h"
```

---

### 设置时间：`RTC_Set_Time`

比如要设置：

```text
23:59:50
```

就写：

```c
void RTC_Set_Time(uint8_t hour, uint8_t min, uint8_t sec)
{
    RTC_TimeTypeDef sTime = {0};

    sTime.Hours = hour;
    sTime.Minutes = min;
    sTime.Seconds = sec;
    sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    sTime.StoreOperation = RTC_STOREOPERATION_RESET;

    HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
}
```

大白话解释：

- `RTC_TimeTypeDef` 是时间结构体

- 把时、分、秒填进去

- `HAL_RTC_SetTime()` 把它写进 RTC

> [!CAUTION]
> **致命考点 / 避坑警告**
> 比赛里建议你统一用：
>
> ```c
> RTC_FORMAT_BIN
> ```
>
> 这样 `23` 就是数字 23。
> 不要 BIN 和 BCD 混着用，容易把自己搞晕。

---

### 设置日期：`RTC_Set_Date`

比如要设置：

```text
25-06-15
```

也就是 2025 年 6 月 15 日：

```c
void RTC_Set_Date(uint8_t year, uint8_t month, uint8_t date)
{
    RTC_DateTypeDef sDate = {0};

    sDate.Year = year;      // 25 表示 2025
    sDate.Month = month;
    sDate.Date = date;
    sDate.WeekDay = RTC_WEEKDAY_MONDAY;  // 比赛里星期一般不评分，给固定值即可

    HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
}
```

如果串口发来：

```text
DATE:250615
```

就是：

```text
year  = 25
month = 06
date  = 15
```

---

### 读取时间日期：先读 Time，再读 Date

```c
void RTC_Get_TimeDate(uint8_t *year, uint8_t *month, uint8_t *date,
                      uint8_t *hour, uint8_t *min, uint8_t *sec)
{
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};

    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

    *year = sDate.Year;
    *month = sDate.Month;
    *date = sDate.Date;

    *hour = sTime.Hours;
    *min = sTime.Minutes;
    *sec = sTime.Seconds;
}
```

> [!CAUTION]
> **致命考点 / 避坑警告**
> STM32 读取 RTC 时，一般要：
>
> ```c
> HAL_RTC_GetTime(...);
> HAL_RTC_GetDate(...);
> ```
>
> **先读 Time，再读 Date。**
>
> 只读 Time 不读 Date，时间寄存器可能不会正常同步刷新。

---

### 生成时间字符串：日志上传最常用

国赛日志可能要求上传类似：

```text
S:250615235950
```

也就是：

```text
年月日时分秒
```

封装成一个函数：

```c
void RTC_Get_String(char *buf)
{
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};

    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

    sprintf(buf, "%02d%02d%02d%02d%02d%02d",
            sDate.Year,
            sDate.Month,
            sDate.Date,
            sTime.Hours,
            sTime.Minutes,
            sTime.Seconds);
}
```

用法：

```c
char time_buf[20];

RTC_Get_String(time_buf);
printf("S:%s\r\n", time_buf);
```

> [!CAUTION]
> **致命考点 / 避坑警告**
> `time_buf` 必须是字符数组：
>
> ```c
> char time_buf[20];
> ```
>
> 不能写成：
>
> ```c
> char time_buf;
> ```
>
> `sprintf()` 后面接收字符串的变量必须是一整块数组空间。

---

> [!IMPORTANT]
> **阶段核心结论**
> RTC 底层函数就背四个：
>
> - `RTC_Set_Time()`
>
> - `RTC_Set_Date()`
>
> - `RTC_Get_TimeDate()`
>
> - `RTC_Get_String()`
>
>
> 其中读取 RTC 时一定记住：**先 GetTime，再 GetDate。**

---

## 第三阶段：主函数业务闭环（串口设置时间 / 日期）

> [!NOTE]
> **核心考点解析**
> 国赛里 RTC 很少孤零零出现，通常会和串口绑定：
>
> - 上位机发 `TIME:235950`
>
> - 你拆出 `23,59,50`
>
> - 写入 RTC
>
> - 返回 `OK`
>
>
> 所以 RTC 最好和你的 DMA 串口模板一起背。

---

### 串口设置时间：`TIME:235950`

```c
void Parse_Time(char *cmd)
{
    int h, m, s;

    if(sscanf(cmd, "TIME:%2d%2d%2d", &h, &m, &s) == 3)
    {
        if(h >= 0 && h <= 23 &&
           m >= 0 && m <= 59 &&
           s >= 0 && s <= 59)
        {
            RTC_Set_Time(h, m, s);
            printf("OK\r\n");
        }
        else
        {
            printf("Error\r\n");
        }
    }
    else
    {
        printf("Error\r\n");
    }
}
```

大白话解释：

```text
TIME:235950
```

会被拆成：

```text
23
59
50
```

范围合法才写 RTC。

> [!CAUTION]
> **致命考点 / 避坑警告**
> `sscanf()` 成功不代表数据合法。
>
> 必须检查：
>
> - 小时：`0~23`
>
> - 分钟：`0~59`
>
> - 秒：`0~59`
>

---

### 串口设置日期：`DATE:250615`

```c
void Parse_Date(char *cmd)
{
    int y, mon, d;

    if(sscanf(cmd, "DATE:%2d%2d%2d", &y, &mon, &d) == 3)
    {
        if(y >= 0 && y <= 99 &&
           mon >= 1 && mon <= 12 &&
           d >= 1 && d <= 31)
        {
            RTC_Set_Date(y, mon, d);
            printf("OK\r\n");
        }
        else
        {
            printf("Error\r\n");
        }
    }
    else
    {
        printf("Error\r\n");
    }
}
```

> [!TIP]
> **真正的得分点**
> 日期不用一开始就写大小月、闰年。
> 国赛应急模板先保底：
>
> - 年：`0~99`
>
> - 月：`1~12`
>
> - 日：`1~31`
>
>
> 如果题目明确要求大小月/闰年，再额外补。

---

### 串口 DMA 里怎么接 RTC 命令

你原来的 DMA 自动挡模板可以继续用，只需要在业务区加入 `TIME/DATE` 分支。

```c
char rx_buf[80];

if(strstr(rx_buf, "\n") != NULL)
{
    UART_ClearEnd(rx_buf);

    if(strncmp(rx_buf, "TIME:", 5) == 0)
    {
        Parse_Time(rx_buf);
    }
    else if(strncmp(rx_buf, "DATE:", 5) == 0)
    {
        Parse_Date(rx_buf);
    }
    else
    {
        printf("Error\r\n");
    }

    HAL_UART_AbortReceive(&huart1);
    memset(rx_buf, 0, sizeof(rx_buf));
    HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, sizeof(rx_buf) - 1);
}
```

这里的动作链就是：

```text
收到一整句 -> 清掉 \r\n -> 判断 TIME/DATE -> 设置 RTC -> 返回 OK/Error -> 擦屁股三连
```

> [!CAUTION]
> **致命考点 / 避坑警告**
> `rx_buf` 必须是数组：
>
> ```c
> char rx_buf[80];
> ```
>
> 不能写成：
>
> ```c
> char rx_buf;
> ```
>
> DMA 接收的是一整串字符，必须有缓冲区。

---

### 清理串口尾巴：`UART_ClearEnd`

```c
void UART_ClearEnd(char *s)
{
    int len = strlen(s);

    while(len > 0)
    {
        if(s[len - 1] == '\r' || s[len - 1] == '\n')
        {
            s[len - 1] = '\0';
            len--;
        }
        else
        {
            break;
        }
    }
}
```

大白话解释：

串口助手发来的通常是：

```text
TIME:235950\r\n
```

你要先变成：

```text
TIME:235950
```

再去 `sscanf()`。

---

### LCD 显示当前 RTC 时间

如果题目要求 LCD 上显示当前时间，可以单独封装：

```c
void LCD_Show_RTC(void)
{
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};
    char disp_buf[30];

    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

    sprintf(disp_buf, "    %02d:%02d:%02d     ",
            sTime.Hours,
            sTime.Minutes,
            sTime.Seconds);
    LCD_DisplayStringLine(Line3, (uint8_t *)disp_buf);

    sprintf(disp_buf, "    20%02d-%02d-%02d   ",
            sDate.Year,
            sDate.Month,
            sDate.Date);
    LCD_DisplayStringLine(Line4, (uint8_t *)disp_buf);
}
```

> [!CAUTION]
> **致命考点 / 避坑警告**
> 这里一定是：
>
> ```c
> char disp_buf[30];
> ```
>
> 不是：
>
> ```c
> char disp_buf;
> ```
>
> LCD 显示字符串必须有字符数组来装。

---

### 主循环里怎么放 RTC 显示

RTC 显示一般 1 秒刷新一次就够了。

```c
uint32_t rtc_tick = 0;

while(1)
{
    if(HAL_GetTick() - rtc_tick >= 1000)
    {
        rtc_tick = HAL_GetTick();

        LCD_Show_RTC();
    }
}
```

> [!TIP]
> **真正的得分点**
> RTC 和 `HAL_GetTick()` 是搭配使用，不是互相替代：
>
> - `HAL_GetTick()` 控制“多久刷新一次”
>
> - `RTC` 提供“现在几点几分几秒”
>

---

## 第四阶段：CubeMX 自动生成代码里的 BIN / BCD 问题

CubeMX 可能会生成类似代码：

```c
sTime.Hours = 0x0;
sTime.Minutes = 0x0;
sTime.Seconds = 0x0;
HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BCD);

sDate.WeekDay = RTC_WEEKDAY_MONDAY;
sDate.Month = RTC_MONTH_JANUARY;
sDate.Date = 0x1;
sDate.Year = 0x0;
HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BCD);
```

这不是不能用，但如果你自己业务代码全写 `RTC_FORMAT_BIN`，最好不要混着来。

更适合比赛的统一写法是：

```c
sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
sTime.StoreOperation = RTC_STOREOPERATION_RESET;
sTime.Hours = 0;
sTime.Minutes = 0;
sTime.Seconds = 0;
HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN);

sDate.WeekDay = RTC_WEEKDAY_MONDAY;
sDate.Month = 1;
sDate.Date = 1;
sDate.Year = 25;
HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
```

> [!CAUTION]
> **致命考点 / 避坑警告**
> 考场不要一会儿 BCD，一会儿 BIN。
>
> 最稳策略：
>
> > **自己写的 RTC 代码统一用 `RTC_FORMAT_BIN`。**
>
> 如果 CubeMX 自动生成区域你不想动，至少保证你自己的设置、读取、显示函数全程格式一致。

---

## 这模块考前最该背什么

- RTC 管真实日期时间，`HAL_GetTick()` 管开机毫秒节拍

- CubeMX：RTC 要有低速时钟源，优先 `LSE`，不行就 `LSI`，然后开 `Calendar`

- LSE 下 RTC 分频常用：`127 / 255`，LSI 则以 CubeMX 自动配置或实际工程为准

- 设置时间：`HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN)`，记得补 `DayLightSaving / StoreOperation`

- 设置日期：`HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN)`

- 读取 RTC：先 `HAL_RTC_GetTime`，再 `HAL_RTC_GetDate`

- 串口时间：`sscanf(cmd, "TIME:%2d%2d%2d", &h,&m,&s)`

- 串口日期：`sscanf(cmd, "DATE:%2d%2d%2d", &y,&mon,&d)`

- 字符串缓冲区必须是数组：`char buf[30]`，不是 `char buf;`

- 自己写 RTC 业务时统一用 `RTC_FORMAT_BIN`

---

## 相关笔记

- [RTC 与 EEPROM 日志存储模板](./03-RTC与EEPROM日志存储模板.md)
- [第 16 届国赛密码验证与 PWM 解析](../../06-历年赛题解析/国赛/第16届国赛-密码验证与PWM闭环综合解析.md)
