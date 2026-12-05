# 第 26 章：省赛实战——第 16 届双路 ADC 与 PWM 闭环

## 本章学习目标

1. 掌握第 16 届省赛“双路 ADC (`R37/R38`) + PWM 输出 (`PA7`) + 输入捕获闭环 (`PA15`)”完整工程实现。
2. 彻底理解并实现参数步长 `DS/FS` 与上限 `DR/FR` 的联动合法性检查及退出非法回滚机制。
3. 掌握锁定控制、总运行时间统计与最近一次异常时刻快照记录的规范写法。

## 前置知识

- [第 17 章：多界面切换与参数编辑回滚机制](../03-第三篇-逻辑算法/17-多界面切换与参数编辑回滚机制.md)
- [第 25 章：省赛实战——第 15 届双路输入捕获测频](./25-省赛实战-第15届双路输入捕获测频.md)

## 为什么比赛需要这一届实战

第 16 届省赛把双路电位器、PWM 输出、输入捕获、参数合法性联动回滚与异常快照全部融合在一道题里，是检验你省赛综合实力最贴近最新命题风格的试金石。

## 核心概念讲解：赛题功能需求摘要与官网入口

> [!NOTE]
> **关于官方原题与推荐测评方式**
> 蓝桥杯官方竞赛试题 PDF 版权归蓝桥杯大赛组委会所有，本仓库不直接分发原卷。**强烈建议先前往 [4T 评测网（四梯评测网）](https://www.4t.wiki/) 独立完成该届真题并运行自动测评，遇到卡点或测评不通过后再回来对照本章题解复盘**；也可前往 [蓝桥杯大赛官网](https://dasai.lanqiao.cn/) 获取官方真题题面与资源包。

| 维度 | 赛题功能需求摘要（原创归纳，完整题图与原卷请于官网获取） |
|---|---|
| **官方原题与测评入口** | 在 [4T 评测网（四梯评测网）](https://www.4t.wiki/) 刷第 16 届省赛真题并提交自动测评，或到 [蓝桥杯大赛官网](https://dasai.lanqiao.cn/) 获取原卷对照 |
| **完整参考工程源码** | [16th-provincial 工程目录](../code/past_exams/16th-provincial/) · [main.c](../code/past_exams/16th-provincial/Core/Src/main.c) · [Lanqiao6_new.ioc](../code/past_exams/16th-provincial/Lanqiao6_new.ioc) · [使用说明](../code/past_exams/README.md) |
| **硬件外设** | `R37 (PB15 / ADC2_IN15)` 控占空比；`R38 (PB12 / ADC1_IN11)` 控频率；`PA7 (TIM3_CH2)` 输出 PWM；`PA15 (TIM2_CH1)` 32 位捕获 |
| **三大界面** | `PWM` 监控界面（频率、占空比、捕获测频、`UNLOCK/LOCK`、运行时长）；`RECD`（最近异常记录）；`PARA`（`DS`, `DR`, `FS`, `FR`） |
| **参数规则** | 默认 `DS=1, DR=80, FS=100, FR=2000`；退出 `PARA` 时校验 `10+DS<=DR` 且 `1000+FS<=FR`，非法则本次修改无效恢复原值 |
| **核心逻辑** | 解锁状态下按阶梯步长映射 `R37 -> Duty (10%~DR)` 与 `R38 -> Freq (1000Hz~FR)`；锁定状态下冻结当前输出；异常边沿记录快照 |
| **LED 指示** | `LD1`~`LD3` 按界面、锁定或异常状态指示，`LD4~LD7` 始终灭，`LD8` 按题目条件指示 |

---

## 完整解题拆解与全流程实现代码（含 CubeMX 配置与关键代码拆解）

> [!TIP]
> **阅读与实操建议**
> 下文完整保留了原实战全流程代码（从 CubeMX 配置、变量与回调函数，到全部页面显示、按键与主循环），建议先自己按“读题三张表”试着搭出骨架，再逐段对照核查思路与边界细节。

> [!NOTE]
> **核心考点解析**
> 第16届蓝桥杯嵌入式省赛是一道非常典型、非常值得反复吃透的 **“双路模拟量采集 + PWM 输出 + 输入捕获 + 锁定控制 + 异常记录”综合题**。它表面上看起来模块很多，但真正拆开之后，你会发现它其实就是把我们平时最熟悉的几个模块——**ADC 采样、PWM 输出、输入捕获、按键、LCD、LED**——通过一套完整业务闭环串了起来。

这道题最容易拉开差距的地方，并不是 CubeMX 本身，而是：**你能不能把题意里这些离散的小要求，稳定地翻译成“变量 + 条件 + 时间片”的程序结构。**

> [!TIP]
> **真正的得分点**
> 尤其是下面这些地方，都是这题真正的得分点：
>
> - 模拟信号 A 通过 `R37` 以**阶梯方式**调节 PWM 占空比
>
> - 模拟信号 B 通过 `R38` 以**阶梯方式**调节 PWM 频率
>
> - PWM 输出不是任意范围，而是从 **10% 到 DR**、从 **1000Hz 到 FR**
>
> - `DS` 和 `FS` 不是结果本身，而是“步长参数”
>
> - 锁定后，占空比和频率都要保持不变，与 A/B 电压无关
>
> - 通过 `PA15` 捕获脉冲频率，并与 `PA7` 输出频率做比较
>
> - 频率差值 **大于 1000Hz** 时，进入“异常”状态
>
> - 统计界面只记录**最近一次异常发生时刻**的系统状态，并在异常持续期间不更新
>
> - B2 在监控界面下要区分短按和长按，短按切换锁定，长按清零运行时长
>
> - 参数退出时要自动校验，参数非法就恢复旧值并返回监控界面
>
> - LCD 三界面内容、大小写、行位置都必须严格扣题图
>

所以这题特别适合你现在这种复习方式：**用固定模板，去套复杂业务。**
只要你的模板稳、时间片清楚、业务层不乱，这题是非常适合拿来练“综合闭环能力”的。

---

## 第一阶段：CubeMX 针对性配置（抢夺硬件资源）

在完成“起手式”（80MHz 主频、LCD / LED 引脚、按键配置、勾选 MicroLIB）的基础上，第16届真题要额外关注的核心外设有 4 个：

- `ADC2` 采模拟信号 A（R37）

- `ADC1` 采模拟信号 B（R38）

- `TIM2_CH1` 在 `PA15` 输入捕获

- `TIM3_CH2` 在 `PA7` 输出 PWM

**ADC2 采集配置（R37，对应模拟信号 A）**

题面明确写了：

- 模拟信号 A 对应电位器 `R37`

按这块板子的资源分配，`R37` 对应 `PB15`，也就是 `ADC2_IN15`。所以在 CubeMX 里：

- `Analog -> ADC2`

- 勾选 `IN15 Single-ended`

默认 12 位分辨率即可。

**ADC1 采集配置（R38，对应模拟信号 B）**

题面写了：

- 模拟信号 B 对应电位器 `R38`

按板子资源分配，`R38` 一般走 `PB12`，也就是 `ADC1_IN11`。所以在 CubeMX 里：

- `Analog -> ADC1`

- 勾选 `IN11 Single-ended`

这一点你以后要形成习惯：

> [!IMPORTANT]
> **关键理解**
> `PB15 / PB12 / PA15 / PA7` 这些是**原理图和板级资源**告诉你的；
> `ADC2_IN15 / ADC1_IN11 / TIM2_CH1 / TIM3_CH2` 这些是 **MCU 手册 / CubeMX 复用功能** 告诉你的。

也就是说：

- 原理图告诉你“接到了哪根脚”

- CubeMX 告诉你“这根脚能配成什么功能”

**TIM2 输入捕获配置（PA15，脉冲单元）**

题面要求：

- 通过 `PA15` 采集一路脉冲信号

所以在 CubeMX 里：

- `Timers -> TIM2`

- `Channel 1 -> Input Capture direct mode`

- 对应引脚 `PA15`

参数建议：

- `Prescaler = 80 - 1`

- `Counter Period = 4294967295`

- `Counter Mode = Up`

这里有一个绝对要背下来的坑：

> [!CAUTION]
> **致命考点**
> `TIM2` 是 **32 位定时器**，不是 16 位。
> 所以溢出时不能按 `0xFFFF` 算，要按 `0xFFFFFFFF` 算。

然后在 `NVIC Settings` 中务必勾选：

- `TIM2 global interrupt`

**TIM3 PWM 输出配置（PA7）**

题面要求：

- 通过 `PA7` 输出频率、占空比可调的 PWM 信号

所以在 CubeMX 里：

- `Timers -> TIM3`

- `Channel 2 -> PWM Generation CH2`

- 对应引脚 `PA7`

参数建议：

- `Prescaler = 80 - 1`

- `Counter Period = 1000 - 1`

这里先给一个能启动的默认值就行，因为真正的 PWM 频率和占空比会在程序里动态修改。

**按键与 LCD 资源**

按键还是你的老模板：

- `B1 -> PB0`

- `B2 -> PB1`

- `B3 -> PB2`

- `B4 -> PA0`

LCD 你已经特别说明了：

> [!IMPORTANT]
> **LCD 资源前提**
> 你的 LCD 接的是 **PC0 ~ PC15**。

这一点和你前面几届用的模板一致，所以底层驱动不用重写，继续用你自己的 `lcd.h / lcd.c` 即可。

> [!IMPORTANT]
> **阶段核心结论**
> 这一阶段真正要记住的结论就一句话：
> **ADC2 读 R37，ADC1 读 R38，TIM2_CH1 在 PA15 输入捕获，TIM3_CH2 在 PA7 输出 PWM，TIM2 按 32 位算溢出，TIM3 做动态 PWM 输出。**

---

---

## 第二阶段：底层运算与回调函数（main.c 头部）

这一部分和你前面几届一样，建议老老实实写在 `main.c` 的 `PV` 和 `0` 区域里，不要拆得太碎。第16届最怕的地方不是函数太多，而是你把“监控状态、参数状态、异常记录状态”写乱。

```c
/* USER CODE BEGIN Includes */
#include "lcd.h"
#include "led.h"
#include "key.h"
#include <stdio.h>
#include <math.h>
/* USER CODE END Includes */

/* USER CODE BEGIN PV */
char lcd_buf[30];

/* 时间片 */
uint32_t key_tick = 0;
uint32_t logic_tick = 0;
uint32_t lcd_tick = 0;

/* 界面状态 */
uint8_t ui_state = 0;      // 0-PWM 1-RECD 2-PARA
uint8_t para_sel = 0;      // 0-DS 1-DR 2-FS 3-FR

/* 参数 */
uint8_t  para_DS = 1;      // 占空比步长
uint8_t  para_DR = 80;     // 占空比范围上限
uint16_t para_FS = 100;    // 频率步长
uint16_t para_FR = 2000;   // 频率范围上限

/* 进入参数界面前备份，参数非法时回滚 */
uint8_t  old_DS = 1;
uint8_t  old_DR = 80;
uint16_t old_FS = 100;
uint16_t old_FR = 2000;

/* 模拟量电压 */
float volt_A = 0.0f;
float volt_B = 0.0f;

/* 当前 PWM 输出 */
uint32_t pwm_freq = 1000;
uint8_t  pwm_duty = 10;

/* PA15 输入捕获得到的频率 */
uint32_t cap_freq = 0;

/* 系统状态 */
uint8_t is_lock = 0;       // 0-UNLOCK 1-LOCK
uint8_t is_error = 0;      // 0-正常 1-异常

/* 最近一次异常记录，仅在“刚进入异常”时更新 */
uint32_t rec_cf = 1000;
uint8_t  rec_cd = 10;
uint32_t rec_df = 0;
uint32_t rec_xf = 0;
uint32_t rec_time = 0;

/* 运行时长（秒） */
uint32_t run_time_s = 0;
uint32_t sec_tick = 0;

/* 输入捕获状态机 */
uint32_t cap1 = 0, cap2 = 0;
uint8_t cap_sta = 0;
/* USER CODE END PV */

/* USER CODE BEGIN 0 */

/* 读取 ADC1，也就是 R38，对应模拟信号 B */
float Get_ADC1_R38(void)
{
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 10);
    return HAL_ADC_GetValue(&hadc1) * 3.3f / 4095.0f;
}

/* 读取 ADC2，也就是 R37，对应模拟信号 A */
float Get_ADC2_R37(void)
{
    HAL_ADC_Start(&hadc2);
    HAL_ADC_PollForConversion(&hadc2, 10);
    return HAL_ADC_GetValue(&hadc2) * 3.3f / 4095.0f;
}

/* 获取 TIM2 实际输入捕获计数时钟
   不建议把 1MHz 直接写死在代码里，最好按实际配置算 */
uint32_t Get_TIM2_CLK(void)
{
    RCC_ClkInitTypeDef clkconfig;
    uint32_t flash_latency;
    uint32_t pclk1;
    uint32_t timclk;

    HAL_RCC_GetClockConfig(&clkconfig, &flash_latency);

    pclk1 = HAL_RCC_GetPCLK1Freq();

    if(clkconfig.APB1CLKDivider == RCC_HCLK_DIV1)
        timclk = pclk1;
    else
        timclk = pclk1 * 2;

    return timclk / (htim2.Init.Prescaler + 1);
}

/* 更新 TIM3_CH2 的 PWM 输出
   这里默认 TIM3 已经按 1MHz 基准配置，所以 ARR = 1000000 / freq */
void Update_PWM_Output(void)
{
    uint32_t arr;
    uint32_t ccr;

    arr = 1000000 / pwm_freq;
    ccr = arr * pwm_duty / 100;

    __HAL_TIM_SET_AUTORELOAD(&htim3, arr - 1);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, ccr);
    __HAL_TIM_SET_COUNTER(&htim3, 0);
}

/* 把运行秒数转成题目要求的 xxHyyMzzS 格式 */
void Get_RunTime_String(char *buf, uint32_t sec)
{
    uint32_t h, m, s;

    h = sec / 3600;
    m = (sec % 3600) / 60;
    s = sec % 60;

    sprintf(buf, "%02ldH%02ldM%02ldS", h, m, s);
}

/* 退出参数界面时做参数合法性检查
   如果参数无效，就恢复修改前的旧值并返回监控界面 */
void Check_Param_Valid_And_Exit(void)
{
    uint8_t valid = 1;

    /* DS 至少能调 1 个台阶：10 + DS <= DR */
    if(para_DS > (para_DR - 10)) valid = 0;

    /* FS 至少能调 1 个台阶：1000 + FS <= FR */
    if(para_FS > (para_FR - 1000)) valid = 0;

    if(valid == 0)
    {
        para_DS = old_DS;
        para_DR = old_DR;
        para_FS = old_FS;
        para_FR = old_FR;
    }

    ui_state = 0;
    LCD_Clear(Black);
}

/* TIM2_CH1 输入捕获回调
   PA15 -> 定时器脉冲输入频率检测 */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    uint32_t temp;
    uint32_t tim_clk;

    if(htim->Instance == TIM2 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
    {
        tim_clk = Get_TIM2_CLK();

        if(cap_sta == 0)
        {
            cap1 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
            cap_sta = 1;
        }
        else
        {
            cap2 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);

            if(cap2 >= cap1)
                temp = cap2 - cap1;
            else
                temp = 0xFFFFFFFF - cap1 + cap2 + 1;

            if(temp != 0)
                cap_freq = tim_clk / temp;

            cap_sta = 0;
        }
    }
}

/* LCD 显示函数
   注意：题图是第 1~10 行，而程序里通常写 Line0~Line9
   所以：图上第2行 -> Line1，第4行 -> Line3，第5行 -> Line4，第6行 -> Line5，第7行 -> Line6，第8行 -> Line7 */
void LCD_Show(void)
{
    char time_buf[20];

    if(ui_state == 0)   // PWM 监控界面
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        PWM         ");

        sprintf(lcd_buf, "     CF=%ldHz      ", pwm_freq);
        LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "      CD=%d%%        ", pwm_duty);
        LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "     DF=%ldHz      ", cap_freq);
        LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "    ST=%s      ", is_lock ? "LOCK" : "UNLOCK");
        LCD_DisplayStringLine(Line6, (uint8_t *)lcd_buf);

        Get_RunTime_String(time_buf, run_time_s);
        sprintf(lcd_buf, "    %s       ", time_buf);
        LCD_DisplayStringLine(Line7, (uint8_t *)lcd_buf);
    }
    else if(ui_state == 1)   // RECD 统计界面
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        RECD        ");

        sprintf(lcd_buf, "     CF=%ldHz      ", rec_cf);
        LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "      CD=%d%%        ", rec_cd);
        LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "     DF=%ldHz      ", rec_df);
        LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "     XF=%ldHz      ", rec_xf);
        LCD_DisplayStringLine(Line6, (uint8_t *)lcd_buf);

        Get_RunTime_String(time_buf, rec_time);
        sprintf(lcd_buf, "    %s       ", time_buf);
        LCD_DisplayStringLine(Line7, (uint8_t *)lcd_buf);
    }
    else if(ui_state == 2)   // PARA 参数界面
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        PARA        ");

        if(para_sel == 0) LCD_SetBackColor(Green);
        else LCD_SetBackColor(Black);
        sprintf(lcd_buf, "      DS=%d%%       ", para_DS);
        LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);

        if(para_sel == 1) LCD_SetBackColor(Green);
        else LCD_SetBackColor(Black);
        sprintf(lcd_buf, "      DR=%d%%       ", para_DR);
        LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);

        if(para_sel == 2) LCD_SetBackColor(Green);
        else LCD_SetBackColor(Black);
        sprintf(lcd_buf, "     FS=%dHz      ", para_FS);
        LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);

        if(para_sel == 3) LCD_SetBackColor(Green);
        else LCD_SetBackColor(Black);
        sprintf(lcd_buf, "     FR=%dHz      ", para_FR);
        LCD_DisplayStringLine(Line6, (uint8_t *)lcd_buf);

        LCD_SetBackColor(Black);
    }
}

/* LED 显示函数
   依然保持“先全灭，再按题意点亮”的最稳思路 */
void LED_Show(void)
{
    uint8_t led_ctrl = 0xFF;

    if(ui_state == 0)
        led_ctrl &= ~(1 << 0);   // LD1：监控界面亮

    if(is_lock)
        led_ctrl &= ~(1 << 1);   // LD2：锁定亮

    if(is_error)
        led_ctrl &= ~(1 << 2);   // LD3：异常亮

    /* LD4~LD7 始终保持灭 */
    LED_Disp(led_ctrl);
}

/* USER CODE END 0 */
```

这一段底层代码建议你整体背，不要自己拆得很碎。因为第16届真正最容易乱的地方，就是：**PWM 当前状态、捕获输入状态、最近异常记录状态、参数界面备份状态** 混在一起，最后全乱掉。

---

## 第三阶段：主函数业务闭环（套用时间片模板）

这一段就是整题真正的主干。你会发现，第16届虽然模块多，但只要你继续坚持那套熟悉的三段式模板：

- `10ms` 处理按键

- `100ms` 处理业务

- `100ms` 刷新显示

它一样能被塞得非常规整。

```c
int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_ADC2_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();

  /* USER CODE BEGIN 2 */
  LCD_Init();
  LCD_Clear(Black);
  LCD_SetBackColor(Black);
  LCD_SetTextColor(White);

  /* 上电初始状态
     监控界面，解锁，00H00M00S
     DS=1, DR=80, FS=100, FR=2000
     PWM 输出初始 CF=1000Hz, CD=10% */
  ui_state = 0;
  para_sel = 0;

  para_DS = 1;
  para_DR = 80;
  para_FS = 100;
  para_FR = 2000;

  old_DS = para_DS;
  old_DR = para_DR;
  old_FS = para_FS;
  old_FR = para_FR;

  pwm_freq = 1000;
  pwm_duty = 10;
  cap_freq = 0;

  is_lock = 0;
  is_error = 0;

  run_time_s = 0;
  rec_cf = pwm_freq;
  rec_cd = pwm_duty;
  rec_df = cap_freq;
  rec_xf = 0;
  rec_time = 0;

  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
  Update_PWM_Output();
  /* USER CODE END 2 */

  while (1)
  {
      /* =========================
         任务 1：10ms 按键轮询
         ========================= */
      if(HAL_GetTick() - key_tick >= 10)
      {
          uint8_t key_val;
          key_tick = HAL_GetTick();
          key_val = Key_Scan();

          /* 监控界面下，B2 要区分短按和长按
             短按：切换锁定/解锁
             长按超过2秒松手：清零运行时长
             这里为了不改 key.c，仍然在 main.c 中单独读取 B2 原始电平处理长按 */
          static uint8_t  b2_down_flag = 0;
          static uint32_t b2_down_time = 0;

          if(ui_state == 0)
          {
              if(HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_RESET)
              {
                  if(b2_down_flag == 0)
                  {
                      b2_down_flag = 1;
                      b2_down_time = HAL_GetTick();
                  }
              }
              else
              {
                  if(b2_down_flag == 1)
                  {
                      uint32_t press_time;
                      press_time = HAL_GetTick() - b2_down_time;

                      if(press_time >= 2000)
                      {
                          run_time_s = 0;
                      }

                      b2_down_flag = 0;
                  }
              }
          }
          else
          {
              b2_down_flag = 0;
          }

          if(key_val == 1)   // B1：切界面
          {
              if(ui_state == 0) ui_state = 1;
              else if(ui_state == 1) ui_state = 2;
              else
              {
                  Check_Param_Valid_And_Exit();
                  continue;
              }

              LCD_Clear(Black);

              /* 每次进入参数界面，默认选中 DS，并备份旧参数 */
              if(ui_state == 2)
              {
                  para_sel = 0;
                  old_DS = para_DS;
                  old_DR = para_DR;
                  old_FS = para_FS;
                  old_FR = para_FR;
              }
          }
          else if(key_val == 2)   // B2：短按
          {
              if(ui_state == 2)
              {
                  /* 参数界面：切换 DS / DR / FS / FR */
                  para_sel++;
                  if(para_sel > 3) para_sel = 0;
              }
              else if(ui_state == 0)
              {
                  /* 监控界面：短按切换锁定 / 解锁 */
                  is_lock = !is_lock;
              }
          }
          else if(key_val == 3)   // B3：加
          {
              if(ui_state == 2)
              {
                  if(para_sel == 0)
                  {
                      para_DS += 1;
                      if(para_DS > 100) para_DS = 100;
                  }
                  else if(para_sel == 1)
                  {
                      para_DR += 10;
                      if(para_DR > 100) para_DR = 100;
                  }
                  else if(para_sel == 2)
                  {
                      para_FS += 100;
                      if(para_FS > 10000) para_FS = 10000;
                  }
                  else if(para_sel == 3)
                  {
                      para_FR += 1000;
                      if(para_FR > 10000) para_FR = 10000;
                  }
              }
          }
          else if(key_val == 4)   // B4：减
          {
              if(ui_state == 2)
              {
                  if(para_sel == 0)
                  {
                      if(para_DS > 1) para_DS -= 1;
                  }
                  else if(para_sel == 1)
                  {
                      if(para_DR > 10) para_DR -= 10;
                  }
                  else if(para_sel == 2)
                  {
                      if(para_FS > 100) para_FS -= 100;
                  }
                  else if(para_sel == 3)
                  {
                      if(para_FR > 1000) para_FR -= 1000;
                  }
              }
          }
      }

      /* =========================
         任务 2：100ms 核心业务逻辑
         ========================= */
      if(HAL_GetTick() - logic_tick >= 100)
      {
          uint32_t step_cnt;
          uint32_t max_step;
          uint32_t diff_freq;

          logic_tick = HAL_GetTick();

          /* 系统运行时长：1 秒加 1 */
          if(HAL_GetTick() - sec_tick >= 1000)
          {
              sec_tick = HAL_GetTick();
              run_time_s++;
          }

          /* 解锁状态下，A / B 电压参与调节；锁定状态下输出保持不变 */
          if(is_lock == 0)
          {
              volt_A = Get_ADC2_R37();
              volt_B = Get_ADC1_R38();

              /* 占空比调节：10% ~ DR，步长 DS */
              max_step = (para_DR - 10) / para_DS;
              step_cnt = (uint32_t)(volt_A / 3.3f * (max_step + 1));
              if(step_cnt > max_step) step_cnt = max_step;
              pwm_duty = 10 + step_cnt * para_DS;

              /* 频率调节：1000Hz ~ FR，步长 FS */
              max_step = (para_FR - 1000) / para_FS;
              step_cnt = (uint32_t)(volt_B / 3.3f * (max_step + 1));
              if(step_cnt > max_step) step_cnt = max_step;
              pwm_freq = 1000 + step_cnt * para_FS;

              Update_PWM_Output();
          }

          /* 频率异常判断：|DF - CF| > 1000Hz */
          if(cap_freq > pwm_freq) diff_freq = cap_freq - pwm_freq;
          else diff_freq = pwm_freq - cap_freq;

          if(diff_freq > 1000)
          {
              /* 只在“刚进入异常”的那一刻更新 RECD 缓存 */
              if(is_error == 0)
              {
                  rec_cf = pwm_freq;
                  rec_cd = pwm_duty;
                  rec_df = cap_freq;
                  rec_xf = diff_freq;
                  rec_time = run_time_s;
              }

              is_error = 1;
          }
          else
          {
              is_error = 0;
          }
      }

      /* =========================
         任务 3：100ms LCD 与 LED 刷新显示
         ========================= */
      if(HAL_GetTick() - lcd_tick >= 100)
      {
          lcd_tick = HAL_GetTick();
          LCD_Show();
          LED_Show();
      }
  }
}
```

这一段主循环建议你整体默写，不要自己再拆成很多碎块，因为第16届最值钱的地方就是：**所有复杂业务都可以被稳稳地塞进你熟悉的三段式模板里。**

---

## 第 16 届真题满分核心解析（必考套路）

这题真正该背下来的，不是某一行代码，而是下面这些“必会思路”。

**模拟量调节不是连续线性，而是“阶梯式参数调节”**

第16届最容易写错的地方，就是很多人看到 `0~3.3V` 就直接去写线性映射。

但题目其实不是让你直接连续映射，而是：

- A 路通过 `DS` 步长，在 `10% ~ DR` 之间做阶梯调节

- B 路通过 `FS` 步长，在 `1000Hz ~ FR` 之间做阶梯调节

所以这题真正的思路是：

- 先根据“总范围 / 步长”算出一共有多少级台阶

- 再根据当前电压对应到第几级台阶

- 最后再用“起始值 + 级数 × 步长”算结果

这和第14届那种“1~3V 线性插值”不是一回事。

**DS 和 FS 是步长，不是结果本身**

这个地方很容易记混。

- `DS`：控制占空比每次增加多少

- `DR`：控制占空比最高能到多少

- `FS`：控制频率每次增加多少

- `FR`：控制频率最高能到多少

也就是说：

- `DS / FS` 决定“台阶多高”

- `DR / FR` 决定“天花板多高”

考试时如果把它们互相写反，后面所有测试点都会跟着错。

**锁定后，A/B 电压再变都不能影响输出**

这一点是第16届的核心业务点。

题面明确要求：

> 锁定后，PA7 输出的 PWM 脉冲信号频率、占空比保持不变，与 A、B 两路模拟信号电压无关。

所以最稳的逻辑就是：

- `if(is_lock == 0)` 才去读 ADC、更新 PWM

- `if(is_lock == 1)` 直接保持当前值不动

不要在锁定后还继续改 `pwm_freq` 或 `pwm_duty`。

**B2 一定要同时理解“短按”和“长按”**

第16届里，B2 是最容易翻车的键。

- 在监控界面下，**短按** B2：切换锁定 / 解锁

- 在监控界面下，**长按超过 2 秒松手**：系统运行时长清零

- 并且题目还专门强调：**B2 长按不能触发短按功能**

所以你复习这题时，一定要记住：

> 第16届不是“B2 只有一个功能”，而是一个标准的“短按 + 长按互斥”题。

**异常判断不是看超限，而是看频差**

这题的“异常”不是第15届那种 `f > PH` 的超限判断，而是：

$$
|DF - CF| > 1000Hz
$$

其中：

- `CF` 是当前输出 PWM 频率

- `DF` 是 PA15 捕获到的输入频率

只要两者差值大于 1000Hz，就进入异常状态。这个逻辑一定要和第15届区分开，不要套错。

**RECD 不是实时刷新，而是记录最近一次异常时刻的状态**

这点非常关键。

第16届的统计界面不是“当前状态实时显示”，而是：

- 记录最近一次异常发生时刻的：

    - `CF`

    - `CD`

    - `DF`

    - `XF`

    - 系统运行时长

- 并且异常持续期间不更新

所以你要写成：

- 只在 `is_error` 从 `0 -> 1` 的那个瞬间更新 `rec_*`

- 如果一直处于异常，不要反复刷写缓存

这就是为什么要写：

- `if(is_error == 0)` 时才去更新 `rec_cf / rec_cd / rec_df / rec_xf / rec_time`

**参数退出时必须自动校验**

题面专门写了：

- `DS` 必须小于对应范围参数 `DR`，而且至少能调一个步长

- `FS` 必须小于对应范围参数 `FR`，而且至少能调一个步长

- 如果参数非法，本次修改无效，自动恢复原值并回到监控界面

这一步很多人容易漏掉。最稳的做法就是：

- 进入参数界面时备份旧值

- 退出参数界面时统一校验

- 如果非法，直接恢复旧值

**LED 每次都先全灭，再按题意点亮**

第16届 LED 的逻辑其实不难，难的是你会不会乱加条件。

题目要求非常明确：

- `LD1`：监控界面亮

- `LD2`：锁定状态亮

- `LD3`：异常状态亮

- `LD4~LD7`：始终灭

所以最稳的写法还是那句老话：

- 先 `led_ctrl = 0xFF`

- 再按条件清对应位

- 最后统一 `LED_Disp()`

不要试图在别的地方顺手改灯状态。

**LCD 行号一定要按题图换算**

这一点和前两届一样，必须反复提醒：

- 题图第 2 行 -> 程序 `Line1`

- 题图第 4 行 -> 程序 `Line3`

- 题图第 5 行 -> 程序 `Line4`

- 题图第 6 行 -> 程序 `Line5`

- 题图第 7 行 -> 程序 `Line6`

- 题图第 8 行 -> 程序 `Line7`

⚠️ 如果你直接按题图写 `Line2 / 4 / 5 / 6 / 7 / 8`，评测很容易直接扣你显示位置分。

---

## 这题考前最该背什么

如果你时间不多，最应该死记硬背的其实就下面这些：

- `ADC2` 读 `R37`（模拟信号 A）

- `ADC1` 读 `R38`（模拟信号 B）

- `TIM2_CH1` 在 `PA15` 输入捕获，**32 位定时器**

- `TIM3_CH2` 在 `PA7` 输出 PWM

- `10ms` 扫按键，`100ms` 算业务，`100ms` 刷显示

- 占空比范围：`10% ~ DR`，步长 `DS`

- 频率范围：`1000Hz ~ FR`，步长 `FS`

- 锁定后，PWM 频率和占空比保持不变

- 异常判断：`|DF - CF| > 1000Hz`

- 统计界面只在“刚进入异常”时更新一次

- B2：短按切锁定 / 解锁，长按清零运行时长

- 参数非法时恢复旧值

- LED：`LD1 监控 / LD2 锁定 / LD3 异常`

- 题图 `2/4/5/6/7/8` 行，对应代码 `1/3/4/5/6/7` 行

如果这些你都能顺着讲出来，这题你基本就真的吃透了。

---

## 最后的总结

第16届这题最有价值的地方，不是它让你学会了“用 ADC 调 PWM”，而是它特别典型地体现了蓝桥杯嵌入式综合题的又一种本质：

> **不是你能不能把每个模块单独写出来，而是你能不能把“输入采集 + 参数修正 + 输出控制 + 捕获比较 + 异常记录”稳定地组织成一个系统。**

所以你学这题的真正目标，不应该只是“把第16届做出来”，而应该是借它练出一种更强的能力：

> **把多来源输入、多状态输出、多界面显示和多条件判断，全部塞进统一时间片框架里的能力。**

这一步一旦练出来，后面再遇到那种“模块很多、条件很多、显示很多”的综合题，你脑子就不会乱，代码也会越写越稳。

---

## 本章常见错误总结与独立练习任务

1. **常见错误自查提示**：动手联调遇到异常时，重点回顾本篇上文标注的 `CAUTION` / `避坑` 提示块以及 [附录 A7：考前自查与赛场避坑终极清单](../05-附录与速查/A7-考前自查与赛场避坑终极清单.md)。

### 独立练习任务

1. 完整复现工程并用杜邦线短接 `PA7` 与 `PA15`，检查输出 `CF`/`CD` 与捕获实测是否吻合。
2. 故意在 `PARA` 界面设置不满足 `10+DS<=DR` 的非法组合并按 B1 退出，确认参数自动恢复为修改前有效值。

## 本章过关标准

- 若能独立在 2.5–3 小时内完成第 14、15、16、17 届任意一届省赛完整源码并自测过关，你已具备扎实冲击省一的实力；完成下一章第 27 章（第 17 届省赛）后，第 28–31 章将正式进入国赛挑战。

---

**导航**：[上一章：省赛实战——第 15 届双路输入捕获测频](./25-省赛实战-第15届双路输入捕获测频.md) | [返回目录](../README.md) | [下一章：省赛实战——第 17 届压力流量与 PWM 闭环](./27-省赛实战-第17届压力流量与PWM闭环.md)
