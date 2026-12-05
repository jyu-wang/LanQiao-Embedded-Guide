# 第 24 章：省赛实战——第 14 届 ADC 与 PWM 综合闭环

## 本章学习目标

1. 完整走一遍“读题拆表 -> CubeMX 配置 -> 底层驱动 -> 主循环闭环 -> 验收”的省赛实战全流程。
2. 彻底掌握第 14 届省赛六大核心：R37 线性映射占空比、高低频 5 秒匀速切换、切换完成前模式代号保持不变、B4 长短按锁定/解锁、R/K 编辑退出生效、速度保持 2 秒以上更新最大值。
3. 结合下文完整可对照工程代码，实现每一项子功能的独立验证与联调过关。

## 前置知识

- [第 23 章：实战热身——双模块组合微项目训练](./23-实战热身-双模块组合微项目训练.md)
- [第 17 章：多界面切换与参数编辑回滚机制](../03-第三篇-逻辑算法/17-多界面切换与参数编辑回滚机制.md)
- [第 19 章：时间窗口类考点完全攻略](../03-第三篇-逻辑算法/19-时间窗口类考点完全攻略.md)

## 为什么比赛需要这一届实战

第 14 届省赛是蓝桥杯嵌入式从“单点拼外设”正式转向“外设 + 精密业务逻辑状态机”的分水岭真题。吃透这一届的完整源码实现，后面第 15、16 届的省赛套路就通了一大半。

## 核心概念讲解：赛题功能需求摘要与官网入口

> [!NOTE]
> **关于官方原题与推荐测评方式**
> 蓝桥杯官方竞赛试题 PDF 版权归蓝桥杯大赛组委会所有，本仓库不直接分发原卷。**强烈建议先前往 [4T 评测网（四梯评测网）](https://www.4t.wiki/) 独立完成该届真题并运行自动测评，遇到卡点或测评不通过后再回来对照本章题解复盘**；也可前往 [蓝桥杯大赛官网](https://dasai.lanqiao.cn/) 获取官方真题题面与资源包。

| 维度 | 赛题功能需求摘要（原创归纳，完整题图与原卷请于官网获取） |
|---|---|
| **官方原题与测评入口** | 在 [4T 评测网（四梯评测网）](https://www.4t.wiki/) 刷第 14 届省赛真题并提交自动测评，或到 [蓝桥杯大赛官网](https://dasai.lanqiao.cn/) 获取原卷对照 |
| **完整参考工程源码** | [14th-provincial 工程目录](../code/past_exams/14th-provincial/) · [main.c](../code/past_exams/14th-provincial/Core/Src/main.c) · [Lanqiao14.ioc](../code/past_exams/14th-provincial/Lanqiao14.ioc) · [使用说明](../code/past_exams/README.md) |
| **硬件外设** | R37 电位器（`PB15 / ADC2_IN15`）、PWM 输出（`PA1 / TIM2_CH2`）、输入捕获测频（`PA7 / TIM3_CH2`）、LED/Key/LCD |
| **三大界面** | `DATA`（模式 `M=L/H`、占空比 `P`、实时速度 `V`）；`PARA`（参数 `R`、`K`，范围 `1~10`）；`RECD`（切换次数 `N`、高频最大速度 `MH`、低频最大速度 `ML`） |
| **按键规则** | `B1` 切换界面（退出 `PARA` 参数才生效）；`B2` 在 `DATA` 触发高低频切换（5s 内不可重入）、在 `PARA` 选 `R/K`；`B3/B4` 调参；`B4` 在 `DATA` 长按 `>=2s` 锁定占空比、解锁状态下不可再解锁 |
| **核心算法** | R37 `1V~3V` 线性映射占空比 `10%~85%`；高低频 `4kHz<->8kHz` 5 秒匀速过渡；速度持续保持 2 秒以上才刷新对应模式最大值 |
| **LED 指示** | `LD1` 亮表示处于 `DATA` 界面；`LD2` 在 5 秒模式切换期间 `0.1s` 闪烁、完成后熄灭；`LD3` 表示占空比已锁定 |

---

## 完整解题拆解与全流程实现代码（含 CubeMX 配置与关键代码拆解）

> [!TIP]
> **阅读与实操建议**
> 下文完整保留了原实战全流程代码（从 CubeMX 配置、变量与回调函数，到全部页面显示、按键与主循环），建议先自己按“读题三张表”试着搭出骨架，再逐段对照核查思路与边界细节。

> [!NOTE]
> **核心考点解析**
> 第14届蓝桥杯嵌入式省赛是一道非常典型、非常值得反复吃透的 **“ADC + PWM + 输入捕获 + 业务状态机”综合题**。它表面上看起来模块很多，但真正把题拆开之后，你会发现它其实就是把我们平时最熟悉的几个模块——**ADC采样、PWM输出、输入捕获、按键、LCD、LED**——用一套完整业务串起来了。

这道题最容易拉开差距的地方，并不是 CubeMX 配不出来，而是：**你能不能把题意精准翻译成代码。**

> [!TIP]
> **真正的得分点 尤其是下面这些地方，都是这题真正的得分点：**
>
> - R37 电压到占空比的分段线性映射
> - 高频 / 低频模式切换时 5 秒渐变，而不是瞬间跳变
> - DATA 界面的 M 在切换完成前不能变化
> - B4 在数据界面下要区分长按和短按
> - 参数界面修改的是临时值，退出参数界面后才生效
> - 速度最大值统计必须满足“保持 2 秒以上”
> - LCD 行号和内容必须严格按题图来
> - LED2 只在切换期间闪烁，结束后必须熄灭

所以这题特别适合你现在这种复习方式：**用固定模板，去套复杂业务。** 只要模板稳，业务拆得清，这题其实非常适合拿来练“综合题闭环能力”。

---

## 第一阶段：CubeMX 针对性配置（抢夺硬件资源）

在完成“起手式”（80MHz主频、LCD/LED引脚、按键配置、勾选微库）的基础上，针对第14届真题进行如下核心配置：

1. **ADC2 采集配置 (R37电位器)**
    - 根据原理图，R37对应引脚 `PB15`。
    - 在 `Analog` -> `ADC2` 中勾选 **IN15 Single-ended**（默认12位分辨率）。
2. **TIM2 PWM 输出配置 (PA1引脚)**
    - 题目要求从 `PA1` 输出 PWM 波。
    - 在 `Timers` -> `TIM2` 中，`Channel 2` 选 **PWM Generation CH2**。
    - `Prescaler` 填 **80-1**（1MHz基准）。
    - `Counter Period` (ARR) 暂时填 **250-1**（对应初始低频 4KHz）。
3. **TIM3 脉冲捕获配置 (PA7引脚)**
    - 题目要求从 `PA7` 测量频率。
    - 在 `Timers` -> `TIM3` 中，`Channel 2` 选 **Input Capture direct mode**。
    - `Prescaler` 填 **80-1**。
    - `Counter Period` 填 **65535**（⚠️**避坑**：TIM3是16位定时器，最大值是65535）。
    - `NVIC Settings` 中**务必勾选 TIM3 global interrupt**。

> [!CAUTION]
> **避坑警告**
> 这里一定要记住一个避坑点： TIM3 是 **16 位定时器**，最大值就是 65535，不是别的数。 最后，NVIC Settings 中一定要勾选 TIM3 global interrupt，不然输入捕获中断根本进不去。

> [!IMPORTANT]
> **阶段核心结论**
> 这一阶段你真正要记住的结论就一句话： ADC2 读 R37，TIM2_CH2 在 PA1 输出 PWM，TIM3_CH2 在 PA7 做输入捕获，**TIM2 和 TIM3 都按 1MHz 基准来配。**

---

---

## 第二阶段：底层运算与回调函数（main.c 头部）

这一部分就是老老实实写在 `main.c` 的 `PV` 和 `0` 区域里，不要拆得太零散。变量先定义清楚，再把底层函数一次性写完，考试时最省脑子。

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

uint32_t key_tick = 0;
uint32_t logic_tick = 0;
uint32_t lcd_tick = 0;

uint8_t ui_state = 0;      // 0-DATA 1-PARA 2-RECD
uint8_t para_sel = 0;      // 0-R 1-K

uint8_t para_R = 1, para_K = 1;           // 正式参数
uint8_t para_R_buf = 1, para_K_buf = 1;   // 参数界面临时修改值

float volt_r37 = 0.0f;     // R37 电压
float pwm_duty = 10.0f;    // 当前占空比
float pwm_freq = 4000.0f;  // 当前 PWM 频率
uint8_t pwm_mode = 0;      // 0-低频 1-高频（真实模式）
uint8_t show_mode = 0;     // LCD显示模式，切换完成前不变
uint32_t freq_pa7 = 0;     // PA7 捕获得到的频率
float speed_val = 0.0f;    // 当前速度

uint8_t is_locked = 0;     // 0-解锁 1-锁定

uint8_t change_flag = 0;   // 1 表示正在渐变切换
uint8_t target_mode = 0;   // 目标模式
uint8_t change_count = 0;  // 0~50，控制 5 秒切换

uint32_t switch_N = 0;     // 模式切换次数
float max_MH = 0.0f;       // 高频最大速度
float max_ML = 0.0f;       // 低频最大速度
float last_speed = -1.0f;  // 上一次用于比较的速度
uint8_t keep_cnt = 0;      // 保持时间计数（100ms一次，20次就是2秒）

uint8_t b4_down_flag = 0;  // B4 是否按下中
uint32_t b4_down_time = 0; // B4 按下时间

uint32_t cap1 = 0, cap2 = 0;
uint8_t cap_sta = 0;
/* USER CODE END PV */

/* USER CODE BEGIN 0 */

/* 读取 ADC2，也就是 R37 电压 */
float Get_ADC_Volt(void)
{
    HAL_ADC_Start(&hadc2);
    HAL_ADC_PollForConversion(&hadc2, 10);
    return HAL_ADC_GetValue(&hadc2) * 3.3f / 4095.0f;
}

/* 更新 PWM 输出
   这里默认 TIM2 已经配成 1MHz 计数频率
   频率 = 1000000 / ARR  ->  ARR = 1000000 / freq */
void Update_PWM(float freq, float duty)
{
    uint32_t arr;
    uint32_t ccr;

    arr = 1000000 / freq;
    ccr = arr * duty / 100.0f;

    __HAL_TIM_SET_AUTORELOAD(&htim2, arr - 1);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, ccr);
    __HAL_TIM_SET_COUNTER(&htim2, 0);
}

/* TIM3 输入捕获中断回调
   第一次中断记录 cap1
   第二次中断记录 cap2
   两次差值就是一个周期对应的计数值 */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    uint32_t temp;

    if(htim->Instance == TIM3)
    {
        if(cap_sta == 0)
        {
            cap1 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
            cap_sta = 1;
        }
        else
        {
            cap2 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);

            if(cap2 >= cap1) temp = cap2 - cap1;
            else temp = 65535 - cap1 + cap2 + 1;

            if(temp != 0)
                freq_pa7 = 1000000 / temp;

            cap_sta = 0;
        }
    }
}

/* LCD 显示函数
   注意：题图是第 1~10 行，而程序里通常写 Line0~Line9
   所以：图上第2行 -> Line1，第4行 -> Line3，第5行 -> Line4，第6行 -> Line5 */
void LCD_Show(void)
{
    if(ui_state == 0)   // DATA
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        DATA        ");

        sprintf(lcd_buf, "        M=%c         ", show_mode ? 'H' : 'L');
        LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "        P=%.0f%%       ", pwm_duty);
        LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "        V=%.1f        ", speed_val);
        LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);
    }
    else if(ui_state == 1)   // PARA
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        PARA        ");

        if(para_sel == 0) LCD_SetBackColor(Green);
        else LCD_SetBackColor(Black);
        sprintf(lcd_buf, "        R=%d         ", para_R_buf);
        LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);

        if(para_sel == 1) LCD_SetBackColor(Green);
        else LCD_SetBackColor(Black);
        sprintf(lcd_buf, "        K=%d         ", para_K_buf);
        LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);

        LCD_SetBackColor(Black);
    }
    else if(ui_state == 2)   // RECD
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        RECD        ");

        sprintf(lcd_buf, "        N=%lu        ", switch_N);
        LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "       MH=%.1f       ", max_MH);
        LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "       ML=%.1f       ", max_ML);
        LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);
    }
}

/* LED 显示函数
   这题最稳的思路不是“改某个灯”，而是每次都先默认全灭，再按题意计算谁亮 */
void LED_Show(void)
{
    uint8_t led_ctrl = 0xFF;

    if(ui_state == 0)
        led_ctrl &= ~(1 << 0);   // LD1：数据界面亮

    if(change_flag)
    {
        if((HAL_GetTick() / 100) % 2 == 0)
            led_ctrl &= ~(1 << 1);   // LD2：切换期间闪烁
    }

    if(is_locked)
        led_ctrl &= ~(1 << 2);   // LD3：锁定亮

    /* LD4~LD8 默认保持灭 */
    LED_Disp(led_ctrl);
}

/* USER CODE END 0 */
```

这一段代码建议你整体看，不要自己拆成很多碎块去背。因为这题底层其实就这么几个函数，拆太碎反而容易把逻辑记乱。

---

## 第三阶段：主函数业务闭环（套用时间片模板）

这一段就是整题的灵魂部分。你会发现，如果前面变量和底层函数都写顺了，这里其实就是把题目业务一个一个塞进 `10ms / 100ms / 100ms` 的框架里。

```c
int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_ADC2_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();

  /* USER CODE BEGIN 2 */
  LCD_Init();
  LCD_Clear(Black);
  LCD_SetBackColor(Black);
  LCD_SetTextColor(White);

  /* 上电初始状态
     R=1, K=1, N=0, 低频模式, 解锁状态, DATA界面 */
  ui_state = 0;
  para_sel = 0;

  para_R = 1;
  para_K = 1;
  para_R_buf = 1;
  para_K_buf = 1;

  switch_N = 0;
  pwm_mode = 0;
  show_mode = 0;
  pwm_freq = 4000.0f;
  pwm_duty = 10.0f;
  is_locked = 0;

  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
  HAL_TIM_IC_Start_IT(&htim3, TIM_CHANNEL_2);

  Update_PWM(pwm_freq, pwm_duty);
  LCD_Clear(Black);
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

          /* 数据界面下，B4 要区分长按和短按
             解锁状态：长按超过2秒松手 -> 锁定
             锁定状态：短按松手 -> 解锁 */
          if(ui_state == 0)
          {
              if(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET)
              {
                  if(b4_down_flag == 0)
                  {
                      b4_down_flag = 1;
                      b4_down_time = HAL_GetTick();
                  }
              }
              else
              {
                  if(b4_down_flag == 1)
                  {
                      uint32_t press_time;
                      press_time = HAL_GetTick() - b4_down_time;

                      if(is_locked == 0)
                      {
                          if(press_time >= 2000)
                              is_locked = 1;
                      }
                      else
                      {
                          if(press_time < 2000)
                              is_locked = 0;
                      }

                      b4_down_flag = 0;
                  }
              }
          }
          else
          {
              b4_down_flag = 0;
          }

          /* 普通按键功能 */
          if(key_val == 1)
          {
              /* 从参数界面退出时，参数才真正生效 */
              if(ui_state == 1)
              {
                  para_R = para_R_buf;
                  para_K = para_K_buf;
              }

              ui_state = (ui_state + 1) % 3;
              LCD_Clear(Black);

              /* 每次从 DATA 进入 PARA，默认选中 R */
              if(ui_state == 1)
              {
                  para_sel = 0;
                  para_R_buf = para_R;
                  para_K_buf = para_K;
              }
          }
          else if(key_val == 2)
          {
              if(ui_state == 0)
              {
                  /* DATA界面：B2 切换高低频模式
                     切换期间 5 秒内不能再次触发 */
                  if(change_flag == 0)
                  {
                      change_flag = 1;
                      change_count = 0;
                      target_mode = !pwm_mode;
                      show_mode = pwm_mode;   // 切换完成前，屏幕显示模式保持不变
                      switch_N++;

                      /* 一旦开始切换，就把稳定统计清掉，防止旧数据污染新模式 */
                      last_speed = -1.0f;
                      keep_cnt = 0;
                  }
              }
              else if(ui_state == 1)
              {
                  /* PARA界面：B2 切换 R / K */
                  para_sel = !para_sel;
              }
          }
          else if(key_val == 3)
          {
              /* PARA界面：B3 参数加 1，循环到 1~10 */
              if(ui_state == 1)
              {
                  if(para_sel == 0)
                  {
                      para_R_buf++;
                      if(para_R_buf > 10) para_R_buf = 1;
                  }
                  else
                  {
                      para_K_buf++;
                      if(para_K_buf > 10) para_K_buf = 1;
                  }
              }
          }
          else if(key_val == 4)
          {
              /* PARA界面：B4 参数减 1，1 再减就回到 10 */
              if(ui_state == 1)
              {
                  if(para_sel == 0)
                  {
                      if(para_R_buf == 1) para_R_buf = 10;
                      else para_R_buf--;
                  }
                  else
                  {
                      if(para_K_buf == 1) para_K_buf = 10;
                      else para_K_buf--;
                  }
              }
          }
      }

      /* =========================
         任务 2：100ms 核心业务逻辑
         ========================= */
      if(HAL_GetTick() - logic_tick >= 100)
      {
          float diff;
          logic_tick = HAL_GetTick();

          /* 先读取 R37 电压 */
          volt_r37 = Get_ADC_Volt();

          /* 解锁状态下，R37 控制占空比
             小于等于1V -> 10%
             大于等于3V -> 85%
             1V~3V 线性映射 */
          if(is_locked == 0)
          {
              if(volt_r37 <= 1.0f) pwm_duty = 10.0f;
              else if(volt_r37 >= 3.0f) pwm_duty = 85.0f;
              else pwm_duty = 10.0f + (volt_r37 - 1.0f) * 75.0f / 2.0f;
          }

          /* 模式切换要求 5 秒渐变
             我们每 100ms 进一次逻辑层，所以总共 50 步
             4000Hz 和 8000Hz 差 4000，每步改 80Hz，刚好满足题意 */
          if(change_flag == 1)
          {
              change_count++;

              if(target_mode == 1)
                  pwm_freq = 4000.0f + 80.0f * change_count;
              else
                  pwm_freq = 8000.0f - 80.0f * change_count;

              if(change_count >= 50)
              {
                  change_flag = 0;
                  pwm_mode = target_mode;
                  show_mode = pwm_mode;

                  if(pwm_mode == 1) pwm_freq = 8000.0f;
                  else pwm_freq = 4000.0f;
              }
          }

          /* 更新 PWM 输出 */
          Update_PWM(pwm_freq, pwm_duty);

          /* 速度公式：v = f * 2πR / (100K)
             π 取 3.14 */
          speed_val = freq_pa7 * 2.0f * 3.14f * para_R / (100.0f * para_K);

          /* 最大值统计
             只有非切换状态下，速度保持 2 秒以上，才允许纳入统计 */
          if(change_flag == 0)
          {
              if(last_speed < 0)
              {
                  last_speed = speed_val;
                  keep_cnt = 1;
              }
              else
              {
                  diff = fabsf(speed_val - last_speed);

                  if(diff < 0.1f)
                  {
                      if(keep_cnt < 20) keep_cnt++;

                      if(keep_cnt >= 20)
                      {
                          if(pwm_mode == 1)
                          {
                              if(speed_val > max_MH) max_MH = speed_val;
                          }
                          else
                          {
                              if(speed_val > max_ML) max_ML = speed_val;
                          }
                      }
                  }
                  else
                  {
                      last_speed = speed_val;
                      keep_cnt = 1;
                  }
              }
          }
          else
          {
              last_speed = -1.0f;
              keep_cnt = 0;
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

这一段主循环建议你直接整体默写，不要自己再拆散。因为这题最值钱的地方就是：**所有复杂业务都能被稳稳地塞进你熟悉的三段式模板里。**

---

## 第 14 届真题满分核心解析（必考套路）

这题真正应该背下来的，不是某一行代码，而是下面这些“必会思路”。

**占空比分段线性映射**

- 当 R37 在 1V ~ 3V 之间时，占空比从 10% 线性变化到 85%。

- 这个地方考试时不要现场推公式，直接记：`10.0f + (volt_r37 - 1.0f) * 75.0f / 2.0f`。

- 也就是：1V以下钉 **10%**，3V以上钉 **85%**，中间 `(V-1)*75/2 + 10`。

**5 秒渐变切频**

- 这题最大坑之一，就是很多人会把模式切换写成瞬间从 4kHz 变到 8kHz，这是错的。题目要求必须 **5 秒均匀变化**。

- 你这套模板正好每 100ms 跑一次业务层，所以最简单的写法就是：

    - 5秒 = 50步

    - 8000 - 4000 = 4000

    - 4000 / 50 = 80Hz

- 也就是说，每次 100ms 把频率改 **80Hz** 就够了。

**show_mode 和 pwm_mode 必须分开**

- 很多人会偷懒只用一个 `pwm_mode`，结果一按切换，屏幕上的 M 立刻就变了，这和题目不符。

- 这题一定要分：

    - `pwm_mode`：真实模式

    - `show_mode`：屏幕显示模式

- 切换没结束时，`show_mode` 绝不能变。

**B4 长短按必须单独处理**

- 普通 `Key_Scan()` 很适合短按，但长按题最怕的就是你只靠 `Key_Scan()` 去猜时长。

- 这题最稳的办法就是：

    - 普通按键功能继续走 `Key_Scan()`。

    - B4 在数据界面下直接**读原始电平**，自己算按下多久。

- 这样最稳，也最符合题意。

**最大值统计不是“比当前大就更新”**

- 这题的最大值统计有一个非常关键的门槛：**必须保持 2 秒以上，才有资格纳入统计**。

- 所以正确逻辑不是“速度一大就更新最大值”，而是：

    - 先判断当前速度和上一次速度差得大不大。

    - 差得小，说明稳定，计数器加 1。

    - 差得大，说明不稳定，重新计时。

- 只有稳定到 20 次（也就是 2 秒）之后，才允许和 `max_MH` / `max_ML` 比较。

**LED 每次都先全灭，再按题意点亮**

- 这题 LED 最容易出错的原因，不是你没写判断，而是你没有从 `0xFF` 开始重新计算状态，导致上一次的灯状态残留到下一次。

- 最稳的思路就是：

    - 先默认**全灭**。

    - 再判断 LD1、LD2、LD3。

    - LD4~LD8 一直不动。

- 这样错误最少。

**LCD 行号一定要按题图换算**

- 这一点你已经踩过坑了，所以这里再强调一次：

    - 题图第 2 行 -> 程序 `Line1`

    - 题图第 4 行 -> 程序 `Line3`

    - 题图第 5 行 -> 程序 `Line4`

    - 题图第 6 行 -> 程序 `Line5`

- ⚠️**避坑**：如果你直接照题图写 Line2、Line4、Line5、Line6，评测就很容易扣你显示位置分。

**这题考前最该背什么**

- 如果你时间不多，最应该死记硬背的其实就下面这些：

    - ADC2 读 R37 。

    - TIM2_CH2 在 PA1 输出 PWM 。

    - TIM3_CH2 在 PA7 输入捕获 。

    - 10ms 扫按键，100ms 算业务，100ms 刷显示。

    - R37 占空比映射公式。

    - 速度 = 频率 × 2 × 3.14 × R ÷ (100 × K)。

    - 5秒 = 50步 = 每步80Hz。

    - `show_mode` 和 `pwm_mode` 分开。

    - 参数界面改临时值，退出才生效。

    - B4 长按锁定，短按解锁。

    - 稳定 2 秒才更新最大值。

    - LED 每次先全灭再点亮。

    - 题图 2/4/5/6 行，对应代码 1/3/4/5 行。

- 如果这些你都能顺着讲出来，这题你基本就真的吃透了。

**最后的总结**

- 第14届这题最有价值的地方，不是它考了多少个外设，而是它特别典型地体现了蓝桥杯嵌入式综合题的本质：

- **不是单个模块难，而是把多个你都“会一点”的模块，拼成一个稳定完整的闭环。**

- 所以你学这题的真正目标，不应该只是“把第14届做出来”，而应该是借它练出一种能力：

- **把题意翻译成“变量 + 条件 + 时间片”的能力。**

- 只要你把这个能力练出来，后面再遇到 15 届、16 届这种综合题，你就会越来越顺手。

---

## 本章常见错误总结与独立练习任务

1. **常见错误自查提示**：动手联调遇到异常时，重点回顾本篇上文标注的 `CAUTION` / `避坑` 提示块以及 [附录 A7：考前自查与赛场避坑终极清单](../05-附录与速查/A7-考前自查与赛场避坑终极清单.md)。

### 独立练习任务

1. 对照官网原题图，核对每一行 LCD 显示坐标、小数位数与字母大小写，完整敲通或移植下方代码到真实开发板工程并烧录运行。
2. 用杜邦线将 `PA1`（PWM 输出）短接到 `PA7`（输入捕获），依次实测：R37 调占空比、B2 触发 5 秒平滑切换时 `LD2` 0.1s 闪烁、B4 长按锁定占空比以及停稳 2 秒后 `MH/ML` 更新。
3. （并行客观题）刷完 [附录 A6](../05-附录与速查/A6-历届省赛客观题真题解析-13至16届.md) 中“第 16 届省赛客观题”10 道题。

## 本章过关标准

- 能在开发板上独立跑通第 14 届省赛全部外设与业务闭环，切屏无残影、`LD2` 闪烁 5s 结束必灭、参数退出才生效。

---

**导航**：[上一章：实战热身——双模块组合微项目训练](./23-实战热身-双模块组合微项目训练.md) | [返回目录](../README.md) | [下一章：省赛实战——第 15 届双路输入捕获测频](./25-省赛实战-第15届双路输入捕获测频.md)
