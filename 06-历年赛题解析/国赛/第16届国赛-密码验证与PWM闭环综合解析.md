# 第 16 届蓝桥杯嵌入式国赛：密码验证与 PWM 输出综合题满分解析

> [!NOTE]
> **核心考点解析**
> 第16届蓝桥杯嵌入式国赛是一道非常典型的 **“RTC时间 + ADC密码输入 + 串口协议 + PWM输出 + 输入捕获反馈 + 日志统计 + LED状态”综合题**。它表面上像是在做密码锁，实际考的是你能不能把按键、ADC、RTC、串口、PWM、输入捕获、LCD、LED全部串成一个稳定状态机。
>
> 这题真正容易丢分的地方，不是 LCD 会不会亮，也不是 PWM 会不会出波，而是：**密码提交之后，系统状态、RETRY次数、串口返回、PWM输出、日志记录、页面显示有没有同步变对。**

> [!TIP]
> **真正的得分点**
> 尤其是下面这些地方，是这题真正的得分点：
> - 串口命令可能不带 `\n`，不要只靠换行触发解析。
> - IDLE 页面只显示题图要求内容，不要多加 AD 调试行。
> - PARA 页面题图没有箭头，不要自己加 `>` 或高亮。
> - 第一次密码错误显示 `RETRY:3`，之后才递减。
> - `RETRY:0` 后 LOCK 10 秒，锁定期间所有按键无效。
> - 远程 `PA6:1000:10%:3` 启动 PWM，但不改变当前页面。
> - `OF` 是输出频率，`CF` 是 R39 输入捕获采集频率，两者不要混。
> - R37/R38 一定按当前工程确认，别凭印象写反。

> [!NOTE]
> **关于原题文件**
> 蓝桥杯官方竞赛试题 PDF 版权归蓝桥杯大赛组委会所有，本开源仓库不直接分发原卷文件。请通过官方渠道获取对应届次试题并对照本解析阅读。

---

### 第一阶段：CubeMX 针对性配置（抢夺硬件资源）

在完成“起手式”（80MHz主频、LCD/LED引脚、按键配置、USART1、RTC、ADC、TIM、DMA）的基础上，第16届国赛要额外关注六类外设：**USART1 DMA、RTC、双ADC、TIM3输入捕获、TIM16 PWM、LED锁存**。

1. **USART1 串口通信配置**
    - 串口用于接收密码查询、密码设置、时间设置、日期设置、远程 PWM 输出命令。
    - USART1 设置为异步通信。
    - 波特率按题面要求设置为 `9600`。
    - 数据位 `8 Bits`，停止位 `1`，无校验。
    - 在 USART1 的 DMA Settings 中添加 `USART1_RX`。
    - DMA 模式建议选择 `Circular`。
    - 串口解析仍然可以用你熟悉的 `strstr + sscanf`，但是接收完成判断不要只等 `\n`。

2. **RTC 时间日期配置**
    - RTC 用于显示 IDLE 页面日期时间，也用于成功/失败日志时间戳。
    - 初始日期时间按题面：`25-06-15 23:59:50`。
    - 代码统一使用 `RTC_FORMAT_BIN`。
    - 读取 RTC 时必须先 `HAL_RTC_GetTime`，再 `HAL_RTC_GetDate`。
    - 串口命令：
        - `TIME:235950`
        - `DATE:250615`
    - 合法返回 `OK`，非法返回 `ERROR`。

3. **ADC 电压采集配置（R37 / R38）**
    - R37 用于密码字符输入，把 ADC 值映射成 `0~9、A~F、X/Y/Z、@/#/$/%/&/= /+`。
    - R38 用于 PWM 输出频率微调。
    - 当前 `16-final` 工程里我按实测和 adc.c 整理为：
        - R37：`hadc2`
        - R38：`hadc1`
    - 你比赛仍然可以用单次 ADC 读取模板，这题不是靠 ADC 平均滤波拉分。
    - 如果不确定 R37/R38 有没有写反，就临时在 LCD 上显示 ADC 值，确认后马上注释掉调试行。

4. **TIM3 输入捕获配置（R39测频）**
    - R39 对应 `PB4 = TIM3_CH1`，用于采集外部频率，显示为 OUTP 页面里的 `CF`。
    - 在 `Timers -> TIM3` 中，将 `Channel 1` 设为 **Input Capture direct mode**。
    - `Prescaler` 填 `80-1`，让计数频率变成 1MHz，也就是 1us 计数一次。
    - `Counter Period` 可以填最大值。
    - 在 NVIC Settings 中勾选 `TIM3 global interrupt`。
    - 这题继续用你熟悉的“两次捕获差值法”即可。

5. **PWM 输出配置（PA6 / PA7）**
    - 题面允许 PA6 或 PA7 输出，本工程第一版只实现 PA6，先把主链路跑通。
    - PA6 使用 `TIM16_CH1`。
    - TIM16 设置为 **PWM Generation CH1**，不是 no output。
    - `Prescaler` 填 `80-1`，计数频率 1MHz。
    - 注意：TIM3 已经给 R39 输入捕获用了，不要再拿 TIM3 做 PA6 PWM。
    - 如果后续要补 PA7，需要在 CubeMX 里重新找一个可用 PWM 通道，不能没有配置就瞎输出。

6. **LED 和按键配置**
    - LED：PC8~PC15。
    - 锁存：PD2。
    - 按键：
        - B1：PB0
        - B2：PB1
        - B3：PB2
        - B4：PA0
    - 按键按下为低电平，宏建议写成“按下为 1”。
    - LOCK 状态下所有按键无效。

> [!CAUTION]
> **避坑警告**
> 这题最容易在 CubeMX 阶段埋雷：USART1_RX DMA 没开 Circular、TIM3 输入捕获没开中断、PA6 没配成 TIM16_CH1 PWM、R37/R38 ADC 写反、RTC 读时间后忘了读日期。尤其是 PA6，当前工程不要再拿 TIM3 输出 PWM，因为 TIM3 已经给 R39 测频用了。

> [!IMPORTANT]
> **阶段核心结论**
> 这一阶段真正要背的是：**USART1_RX DMA Circular；RTC 用 BIN；R37/R38 先确认 ADC；R39=TIM3_CH1 输入捕获；PA6=TIM16_CH1 PWM；LED 用 PC8~PC15 + PD2 锁存。**

---

--------------------------------------------------------------------------------

### 第二阶段：main.c 头部变量和基础函数（不要拆太散）

这一部分就像第15届国赛一样，先把核心变量、底层函数、业务函数放在 `main.c` 的 `USER CODE` 区域里。比赛现场不要写得太工程化，先用你能背下来的结构把闭环跑起来。

```c
/* USER CODE BEGIN Includes */
#include "lcd.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* USER CODE BEGIN PV */
char lcd_buf[30];

/* 页面状态：OUTP 不靠 B1 手动切换，只由密码验证结果进入 */
#define UI_IDLE 0
#define UI_PARA 1
#define UI_OUTP 2
#define UI_RECD 3
uint8_t ui_state = UI_IDLE;

/* OUTP 里的输出状态 */
#define OUT_NONE    0
#define OUT_SUCCESS 1
#define OUT_FAIL    2
#define OUT_LOCK    3
uint8_t out_state = OUT_NONE;

/* PARA 默认参数 */
uint16_t para_f = 10;      // KHz
uint8_t  para_d = 20;      // %
uint8_t  para_t = 5;       // s
uint8_t  para_ch = 0;      // 0-PA6 1-PA7，当前工程只真正输出 PA6
uint8_t  para_sel = 0;     // 0-F 1-D 2-T 3-CH

/* 密码 */
char password[11] = "A35#";
char input_pwd[11] = {0};
uint8_t input_len = 0;

/* RETRY 逻辑：retry_cnt 是剩余次数，retry_show 是页面显示值 */
uint8_t retry_cnt = 3;
uint8_t retry_show = 3;
uint32_t fail_tick = 0;
uint32_t lock_tick = 0;

/* 统计记录 */
uint16_t sn = 0, fn = 0;
uint8_t has_s = 0, has_f = 0;
float last_s_freq = 0.0f;
float last_f_freq = 0.0f;
RTC_TimeTypeDef last_s_time;
RTC_TimeTypeDef last_f_time;

/* PWM 输出 */
uint8_t pwm_running = 0;
uint8_t pwm_remote = 0;
uint32_t pwm_start_tick = 0;
uint16_t pwm_time_s = 0;
float out_freq_khz = 0.0f;
uint8_t out_duty = 0;

/* 输入捕获 */
uint32_t cap1 = 0, cap2 = 0;
uint8_t cap_sta = 0;
uint32_t cap_freq = 0;

/* 串口 DMA */
#define RX_SIZE 100
char rx_buf[RX_SIZE];
uint16_t last_len = 0;
uint32_t stable_tick = 0;

/* 时间片 */
uint32_t key_tick = 0;
uint32_t uart_tick = 0;
uint32_t logic_tick = 0;
uint32_t lcd_tick = 0;
uint32_t led_tick = 0;
uint8_t led3_flash = 0;
/* USER CODE END PV */

/* USER CODE BEGIN 0 */

/* printf 重定向：当前工程保留 printf 即可，不要再额外套 UART_SendStr */
int fputc(int ch, FILE *f)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}

/* LED：led 的 bit0 对应 LD1，bit1 对应 LD2 */
void LED_Disp(uint8_t led)
{
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_All, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOC, led << 8, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}

/* ADC 单次读取：你比赛用这个就够，不必强行 8 次平均 */
uint16_t ADC_Read(ADC_HandleTypeDef *hadc)
{
    uint16_t value;
    HAL_ADC_Start(hadc);
    HAL_ADC_PollForConversion(hadc, 10);
    value = HAL_ADC_GetValue(hadc);
    HAL_ADC_Stop(hadc);
    return value;
}

uint8_t ADC_To_Byte(ADC_HandleTypeDef *hadc)
{
    return ADC_Read(hadc) * 255 / 4095;
}

/* R37：密码字符输入，当前工程用 hadc2 */
char Get_Input_Char(void)
{
    uint8_t v = ADC_To_Byte(&hadc2);

    if(v <= 99)  return '0' + v / 10;
    if(v <= 109) return 'A';
    if(v <= 119) return 'B';
    if(v <= 129) return 'C';
    if(v <= 139) return 'D';
    if(v <= 149) return 'E';
    if(v <= 159) return 'F';
    if(v <= 169) return 'X';
    if(v <= 179) return 'Y';
    if(v <= 189) return 'Z';
    if(v <= 199) return '@';
    if(v <= 209) return '#';
    if(v <= 219) return '$';
    if(v <= 229) return '%';
    if(v <= 239) return '&';
    if(v <= 249) return '=';
    return '+';
}

/* R38：输出频率微调，当前工程用 hadc1
   0V -> -500Hz，1.65V -> 0Hz，3.3V -> +500Hz */
int16_t Get_Freq_Adjust(void)
{
    uint16_t adc = ADC_Read(&hadc1);
    return (int16_t)((int32_t)adc * 1000 / 4095 - 500);
}

/* PA6 = TIM16_CH1，1MHz 计数 */
void PWM_A_Set(uint32_t freq, uint8_t duty)
{
    uint32_t arr;
    uint32_t ccr;

    if(freq == 0) freq = 1;
    if(duty > 100) duty = 100;

    arr = 1000000 / freq - 1;
    ccr = (arr + 1) * duty / 100;

    __HAL_TIM_SET_AUTORELOAD(&htim16, arr);
    __HAL_TIM_SET_COMPARE(&htim16, TIM_CHANNEL_1, ccr);
    __HAL_TIM_SET_COUNTER(&htim16, 0);
}

void PWM_Stop(void)
{
    __HAL_TIM_SET_COMPARE(&htim16, TIM_CHANNEL_1, 0);
    pwm_running = 0;
}

void Start_PWM_By_Para(void)
{
    int32_t freq;

    freq = para_f * 1000 + Get_Freq_Adjust();
    if(freq < 1) freq = 1;

    out_freq_khz = freq / 1000.0f;
    out_duty = para_d;
    pwm_time_s = para_t;
    pwm_remote = 0;
    pwm_running = 1;
    pwm_start_tick = HAL_GetTick();

    last_s_freq = out_freq_khz;
    PWM_A_Set(freq, para_d);
}

void Start_PWM_Remote(uint32_t freq, uint8_t duty, uint16_t time_s)
{
    out_freq_khz = freq / 1000.0f;
    out_duty = duty;
    pwm_time_s = time_s;
    pwm_remote = 1;      // 远程启动不改变页面状态
    pwm_running = 1;
    pwm_start_tick = HAL_GetTick();

    PWM_A_Set(freq, duty);
}
```

---

--------------------------------------------------------------------------------

### 第三阶段：按键、密码、串口、输入捕获核心业务

这一阶段是第16届国赛的主干。按键不要写复杂，底层用你能背的模板，真正变化的是 `Key_Task()` 里的题目业务。

```c
/* 按下为 1 */
#define B1 (!HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0))
#define B2 (!HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1))
#define B3 (!HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2))
#define B4 (!HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0))

/* 短按返回 1~4，长按返回 11~14 */
uint8_t Key_Scan(void)
{
    static uint8_t state = 0;
    static uint8_t key_num = 0;
    static uint32_t tick_start = 0;
    static uint8_t long_flag = 0;
    uint8_t press = (B1 || B2 || B3 || B4);

    if(state == 0 && press)
    {
        state = 1;
    }
    else if(state == 1 && press)
    {
        state = 2;
        tick_start = HAL_GetTick();
        long_flag = 0;

        if(B1) key_num = 1;
        else if(B2) key_num = 2;
        else if(B3) key_num = 3;
        else if(B4) key_num = 4;
    }
    else if(state == 1 && !press)
    {
        state = 0;
    }
    else if(state == 2 && press)
    {
        if(HAL_GetTick() - tick_start >= 2000)
            long_flag = 1;
    }
    else if(state == 2 && !press)
    {
        state = 0;
        if(long_flag) return key_num + 10;
        return key_num;
    }

    return 0;
}

uint8_t Is_Special(char c)
{
    return (c == '@' || c == '#' || c == '$' || c == '%' ||
            c == '&' || c == '=' || c == '+');
}

uint8_t Password_Legal(char *p)
{
    uint8_t len = strlen(p);
    uint8_t has_num = 0, has_alpha = 0, has_sp = 0;

    if(len < 4 || len > 10) return 0;

    for(uint8_t i = 0; i < len; i++)
    {
        if(p[i] >= '0' && p[i] <= '9') has_num = 1;
        else if(p[i] >= 'A' && p[i] <= 'Z') has_alpha = 1;
        else if(Is_Special(p[i])) has_sp = 1;
        else return 0;

        if(i >= 2)
        {
            if(p[i] == p[i-1] && p[i-1] == p[i-2]) return 0;

            if(p[i] >= '0' && p[i] <= '9' &&
               p[i-1] >= '0' && p[i-1] <= '9' &&
               p[i-2] >= '0' && p[i-2] <= '9')
            {
                if(p[i] == p[i-1] + 1 && p[i-1] == p[i-2] + 1) return 0;
                if(p[i] == p[i-1] - 1 && p[i-1] == p[i-2] - 1) return 0;
            }
        }
    }

    return has_num && has_alpha && has_sp;
}

void Submit_Password(void)
{
    RTC_TimeTypeDef t;
    RTC_DateTypeDef d;

    HAL_RTC_GetTime(&hrtc, &t, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &d, RTC_FORMAT_BIN);

    if(strcmp(input_pwd, password) == 0)
    {
        sn++;
        has_s = 1;
        last_s_time = t;

        retry_cnt = 3;
        retry_show = 3;

        printf("S:%02d%02d%02d%02d%02d%02d",
               d.Year, d.Month, d.Date, t.Hours, t.Minutes, t.Seconds);

        ui_state = UI_OUTP;
        out_state = OUT_SUCCESS;
        Start_PWM_By_Para();
    }
    else
    {
        fn++;
        has_f = 1;
        last_f_time = t;
        last_f_freq = cap_freq / 1000.0f;

        printf("F:%02d%02d%02d%02d%02d%02d",
               d.Year, d.Month, d.Date, t.Hours, t.Minutes, t.Seconds);

        ui_state = UI_OUTP;

        if(retry_cnt == 0)
        {
            out_state = OUT_LOCK;
            retry_show = 0;
            lock_tick = HAL_GetTick();
        }
        else
        {
            out_state = OUT_FAIL;
            retry_show = retry_cnt;    // 第一次错误显示 RETRY:3
            retry_cnt--;
            fail_tick = HAL_GetTick();
        }
    }

    input_len = 0;
    input_pwd[0] = '\0';
}

void Key_Task(void)
{
    uint8_t key = Key_Scan();

    if(out_state == OUT_LOCK) return;
    if(key == 0) return;

    if(key == 1)
    {
        if(ui_state == UI_IDLE) ui_state = UI_PARA;
        else if(ui_state == UI_PARA) ui_state = UI_RECD;
        else if(ui_state == UI_RECD) ui_state = UI_IDLE;
    }
    else if(key == 2)
    {
        if(ui_state == UI_IDLE)
        {
            if(input_len < 10)
            {
                input_pwd[input_len++] = Get_Input_Char();
                input_pwd[input_len] = '\0';
            }
        }
        else if(ui_state == UI_PARA)
        {
            para_sel = (para_sel + 1) % 4;
        }
        else if(ui_state == UI_OUTP && out_state == OUT_SUCCESS)
        {
            PWM_Stop();
            ui_state = UI_IDLE;
            out_state = OUT_NONE;
        }
    }
    else if(key == 12)
    {
        if(ui_state == UI_IDLE)
        {
            input_len = 0;
            input_pwd[0] = '\0';
        }
        else if(ui_state == UI_RECD)
        {
            sn = 0;
            fn = 0;
            has_s = 0;
            has_f = 0;
        }
    }
    else if(key == 3)
    {
        if(ui_state == UI_IDLE)
        {
            Submit_Password();
        }
        else if(ui_state == UI_PARA)
        {
            if(para_sel == 0) para_f++;
            else if(para_sel == 1 && para_d <= 95) para_d += 5;
            else if(para_sel == 2) para_t++;
            else if(para_sel == 3) para_ch ^= 1;
        }
    }
    else if(key == 4)
    {
        if(ui_state == UI_PARA)
        {
            if(para_sel == 0 && para_f > 1) para_f--;
            else if(para_sel == 1 && para_d >= 5) para_d -= 5;
            else if(para_sel == 2 && para_t > 1) para_t--;
            else if(para_sel == 3) para_ch ^= 1;
        }
    }
}

void UART_Start(void)
{
    memset(rx_buf, 0, sizeof(rx_buf));
    last_len = 0;
    stable_tick = HAL_GetTick();
    HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, RX_SIZE);
}

void UART_Parse(char *cmd)
{
    int hh, mm, ss;
    int yy, mo, dd;
    int freq, duty, time_s;
    char new_pwd[12];

    if(strcmp(cmd, "?") == 0)
    {
        printf("%s", password);
    }
    else if(sscanf(cmd, "SET:%10s", new_pwd) == 1)
    {
        if(Password_Legal(new_pwd))
        {
            strcpy(password, new_pwd);
            printf("OK");
        }
        else printf("ERROR");
    }
    else if(sscanf(cmd, "TIME:%2d%2d%2d", &hh, &mm, &ss) == 3)
    {
        if(hh < 24 && mm < 60 && ss < 60)
        {
            RTC_TimeTypeDef t = {0};
            t.Hours = hh;
            t.Minutes = mm;
            t.Seconds = ss;
            HAL_RTC_SetTime(&hrtc, &t, RTC_FORMAT_BIN);
            printf("OK");
        }
        else printf("ERROR");
    }
    else if(sscanf(cmd, "DATE:%2d%2d%2d", &yy, &mo, &dd) == 3)
    {
        if(mo >= 1 && mo <= 12 && dd >= 1 && dd <= 31)
        {
            RTC_DateTypeDef d = {0};
            d.Year = yy;
            d.Month = mo;
            d.Date = dd;
            HAL_RTC_SetDate(&hrtc, &d, RTC_FORMAT_BIN);
            printf("OK");
        }
        else printf("ERROR");
    }
    else if(sscanf(cmd, "PA6:%d:%d%%:%d", &freq, &duty, &time_s) == 3)
    {
        if(freq > 0 && duty >= 0 && duty <= 100 && time_s > 0)
        {
            Start_PWM_Remote(freq, duty, time_s);
            printf("OK");
        }
        else printf("ERROR");
    }
    else if(strstr(cmd, "PA7:") == cmd)
    {
        printf("ERROR");       // 当前工程只做 PA6，PA7 不瞎输出
    }
    else
    {
        printf("ERROR");
    }
}

void UART_Task(void)
{
    uint16_t len = RX_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx);

    if(len != last_len)
    {
        last_len = len;
        stable_tick = HAL_GetTick();
        return;
    }

    if(len > 0 && HAL_GetTick() - stable_tick >= 20)
    {
        if(len >= RX_SIZE) len = RX_SIZE - 1;
        rx_buf[len] = '\0';

        UART_Parse(rx_buf);

        HAL_UART_DMAStop(&huart1);
        memset(rx_buf, 0, sizeof(rx_buf));
        last_len = 0;
        stable_tick = HAL_GetTick();
        HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, RX_SIZE);
    }
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    uint32_t diff;

    if(htim->Instance == TIM3 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
    {
        if(cap_sta == 0)
        {
            cap1 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
            cap_sta = 1;
        }
        else
        {
            cap2 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);

            if(cap2 >= cap1) diff = cap2 - cap1;
            else diff = 0xFFFFFFFF - cap1 + cap2 + 1;

            if(diff != 0) cap_freq = 1000000 / diff;
            cap_sta = 0;
        }
    }
}
/* USER CODE END 0 */
```

> [!CAUTION]
> **避坑警告**
> `UART_Parse()` 里能用 `strstr/sscanf`，但 `UART_Task()` 不要只等 `\n`。这就是第16届和省赛简单串口题不一样的地方：命令可能很短，评测可能直接发 `?` 或 `PA6:1000:10%:3`，所以用 DMA 长度稳定 20ms 判断更稳。

---

--------------------------------------------------------------------------------

### 第四阶段：LCD、LED、Logic 与主循环（时间片轮询）

这里仍然不要拆太散。LCD 页面严格照题图：IDLE 不加 AD 行，PARA 不加箭头，OUTP 分成功/失败/锁定，RECD 显示统计。

```c
void LCD_Show_IDLE(void)
{
    RTC_TimeTypeDef t;
    RTC_DateTypeDef d;

    HAL_RTC_GetTime(&hrtc, &t, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &d, RTC_FORMAT_BIN);

    LCD_Clear(Black);
    LCD_SetBackColor(Black);
    LCD_SetTextColor(White);

    LCD_DisplayStringLine(Line2, (uint8_t *)"        IDLE        ");

    sprintf(lcd_buf, "     UN:%s        ", input_pwd);
    LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);

    sprintf(lcd_buf, "     %02d-%02d-%02d      ", d.Year, d.Month, d.Date);
    LCD_DisplayStringLine(Line6, (uint8_t *)lcd_buf);

    sprintf(lcd_buf, "     %02d:%02d:%02d      ", t.Hours, t.Minutes, t.Seconds);
    LCD_DisplayStringLine(Line7, (uint8_t *)lcd_buf);

    /* 调 R37/R38 时可以临时打开，正式评测必须注释掉
    sprintf(lcd_buf, "     AD:%03u %c       ", ADC_To_Byte(&hadc2), Get_Input_Char());
    LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);
    */
}

void LCD_Show_PARA(void)
{
    LCD_Clear(Black);
    LCD_SetBackColor(Black);
    LCD_SetTextColor(White);

    LCD_DisplayStringLine(Line2, (uint8_t *)"        PARA        ");

    sprintf(lcd_buf, "     F:%dKHz       ", para_f);
    LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);

    sprintf(lcd_buf, "     D:%d%%         ", para_d);
    LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);

    sprintf(lcd_buf, "     T:%d          ", para_t);
    LCD_DisplayStringLine(Line6, (uint8_t *)lcd_buf);

    sprintf(lcd_buf, "     CH:%s        ", para_ch ? "PA7" : "PA6");
    LCD_DisplayStringLine(Line7, (uint8_t *)lcd_buf);
}

void LCD_Show_OUTP(void)
{
    LCD_Clear(Black);
    LCD_SetBackColor(Black);
    LCD_SetTextColor(White);
    LCD_DisplayStringLine(Line2, (uint8_t *)"        OUTP        ");

    if(out_state == OUT_SUCCESS)
    {
        uint8_t left = pwm_time_s - (HAL_GetTick() - pwm_start_tick) / 1000;

        sprintf(lcd_buf, "     T:%02d         ", left);
        LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "     OF:%.1fKHz    ", out_freq_khz);
        LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "     OD:%d%%        ", out_duty);
        LCD_DisplayStringLine(Line6, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "     CF:%.1fKHz    ", cap_freq / 1000.0f);
        LCD_DisplayStringLine(Line7, (uint8_t *)lcd_buf);
    }
    else if(out_state == OUT_FAIL)
    {
        LCD_DisplayStringLine(Line4, (uint8_t *)"        FAIL        ");
        sprintf(lcd_buf, "     RETRY:%d      ", retry_show);
        LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);
    }
    else if(out_state == OUT_LOCK)
    {
        uint8_t wait = 10 - (HAL_GetTick() - lock_tick) / 1000;

        LCD_DisplayStringLine(Line4, (uint8_t *)"        LOCK        ");
        LCD_DisplayStringLine(Line5, (uint8_t *)"     RETRY:0       ");
        sprintf(lcd_buf, "     WAIT:%d       ", wait);
        LCD_DisplayStringLine(Line6, (uint8_t *)lcd_buf);
    }
}

void LCD_Show_RECD(void)
{
    LCD_Clear(Black);
    LCD_SetBackColor(Black);
    LCD_SetTextColor(White);
    LCD_DisplayStringLine(Line2, (uint8_t *)"        RECD        ");

    if(has_s)
    {
        sprintf(lcd_buf, "     SN=%d         ", sn);
        LCD_DisplayStringLine(Line4, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "ST=%.1f@%02d:%02d:%02d",
                last_s_freq, last_s_time.Hours, last_s_time.Minutes, last_s_time.Seconds);
        LCD_DisplayStringLine(Line5, (uint8_t *)lcd_buf);
    }
    else
    {
        LCD_DisplayStringLine(Line4, (uint8_t *)"     SN=NA        ");
        LCD_DisplayStringLine(Line5, (uint8_t *)"     ST=NA        ");
    }

    if(has_f)
    {
        sprintf(lcd_buf, "     FN=%d         ", fn);
        LCD_DisplayStringLine(Line6, (uint8_t *)lcd_buf);

        sprintf(lcd_buf, "FT=%.1f@%02d:%02d:%02d",
                last_f_freq, last_f_time.Hours, last_f_time.Minutes, last_f_time.Seconds);
        LCD_DisplayStringLine(Line7, (uint8_t *)lcd_buf);
    }
    else
    {
        LCD_DisplayStringLine(Line6, (uint8_t *)"     FN=NA        ");
        LCD_DisplayStringLine(Line7, (uint8_t *)"     FT=NA        ");
    }
}

void LCD_Task(void)
{
    if(ui_state == UI_IDLE) LCD_Show_IDLE();
    else if(ui_state == UI_PARA) LCD_Show_PARA();
    else if(ui_state == UI_OUTP) LCD_Show_OUTP();
    else if(ui_state == UI_RECD) LCD_Show_RECD();
}

void Logic_Task(void)
{
    if(pwm_running && HAL_GetTick() - pwm_start_tick >= pwm_time_s * 1000)
    {
        PWM_Stop();

        if(!pwm_remote)
        {
            ui_state = UI_IDLE;
            out_state = OUT_NONE;
            input_len = 0;
            input_pwd[0] = '\0';
        }
    }

    if(out_state == OUT_FAIL && HAL_GetTick() - fail_tick >= 3000)
    {
        ui_state = UI_IDLE;
        out_state = OUT_NONE;
        input_len = 0;
        input_pwd[0] = '\0';
    }

    if(out_state == OUT_LOCK && HAL_GetTick() - lock_tick >= 10000)
    {
        retry_cnt = 3;
        retry_show = 3;
        ui_state = UI_IDLE;
        out_state = OUT_NONE;
        input_len = 0;
        input_pwd[0] = '\0';
    }
}

void LED_Task(void)
{
    uint8_t led = 0;

    if(pwm_running) led |= 0x01;           // LD1
    if(out_state == OUT_LOCK) led |= 0x02; // LD2

    if(B4 && ui_state == UI_IDLE && out_state != OUT_LOCK)
    {
        if(HAL_GetTick() - led_tick >= 200)
        {
            led_tick = HAL_GetTick();
            led3_flash = !led3_flash;
        }
        if(led3_flash) led |= 0x04;        // LD3
    }
    else
    {
        led3_flash = 0;
    }

    LED_Disp(led);
}

/* USER CODE BEGIN 2 */
LCD_Init();
LCD_Clear(Black);

HAL_TIM_IC_Start_IT(&htim3, TIM_CHANNEL_1);
HAL_TIM_PWM_Start(&htim16, TIM_CHANNEL_1);
PWM_Stop();

UART_Start();
/* USER CODE END 2 */

/* USER CODE BEGIN WHILE */
while (1)
{
    uint32_t now = HAL_GetTick();

    if(now - key_tick >= 20)
    {
        key_tick = now;
        Key_Task();
    }

    if(now - uart_tick >= 10)
    {
        uart_tick = now;
        UART_Task();
    }

    if(now - logic_tick >= 50)
    {
        logic_tick = now;
        Logic_Task();
        LED_Task();
    }

    if(now - lcd_tick >= 200)
    {
        lcd_tick = now;
        LCD_Task();
    }
}
/* USER CODE END WHILE */
```

> [!CAUTION]
> **LCD 避坑**
> 这题 LCD 页面要按题图来，别自己加说明文字。之前为了调 R37/R38 临时加的 `AD:` 行，正式评测前必须注释掉。PARA 页面题图没有箭头，所以不要为了“选中效果”擅自加 `>`。

---

--------------------------------------------------------------------------------

### 第五阶段：测试顺序（先自测再评测）

这题评测前建议按下面顺序测，不要一上来就全功能评测。

1. **LCD 初始显示**
    - 上电显示 `IDLE`。
    - 显示 `UN:`。
    - 显示日期和时间。
    - 没有 AD 调试行。

2. **B1 页面切换**
    - IDLE -> PARA -> RECD -> IDLE。
    - 不能通过 B1 手动切到 OUTP。

3. **PARA 参数调节**
    - B2 切换 F/D/T/CH。
    - B3 增加。
    - B4 减少。
    - 页面不显示箭头。

4. **串口 RTC**
    - 发 `TIME:235950`，应返回 `OK`。
    - 发 `DATE:250615`，应返回 `OK`。
    - IDLE 页面时间日期跟着变化。

5. **串口密码**
    - 发 `?`，返回当前密码。
    - 发 `SET:B289#1#`，合法返回 `OK`。
    - 发非法密码，返回 `ERROR`。

6. **按键密码输入**
    - 转 R37，B2 短按输入字符。
    - B2 长按清空输入。
    - B3 提交密码。

7. **成功输出**
    - 正确密码后串口返回 `S:YYMMDDHHMMSS`。
    - 进入 OUTP 成功页面。
    - LD1 点亮。
    - PA6 输出 PWM。
    - 输出时间到后回 IDLE。

8. **失败与锁定**
    - 错误密码后返回 `F:YYMMDDHHMMSS`。
    - 第一次错误显示 `RETRY:3`。
    - RETRY 到 0 后显示 LOCK。
    - LOCK 期间 LD2 点亮，按键无效。
    - 10 秒后回 IDLE。

9. **远程 PWM**
    - 发 `PA6:1000:10%:3`。
    - 返回 `OK`。
    - PA6 输出 1000Hz、10%、3秒。
    - 不改变当前页面。
    - 当前工程里 `PA7:` 可以先返回 `ERROR`。

10. **RECD 统计**
    - 成功后 SN/ST 更新。
    - 失败后 FN/FT 更新。
    - 无记录显示 `NA`。
    - RECD 页面 B2 长按清空所有记录。

> [!IMPORTANT]
> **最终背诵清单**
> 第16届国赛最该背的不是一堆复杂模块，而是下面 8 个小闭环：
> - `UART_Task`：DMA 长度稳定 20ms 后解析，不依赖换行。
> - `UART_Parse`：`? / SET / TIME / DATE / PA6` 五类命令。
> - `Password_Legal`：长度、数字、字母、特殊字符、三连相同、三连递增递减。
> - `Key_Scan`：短按 1~4，长按 11~14。
> - `Submit_Password`：成功、失败、锁定三种状态切换。
> - `PWM_A_Set`：PA6 = TIM16_CH1，1MHz 计数。
> - `HAL_TIM_IC_CaptureCallback`：TIM3_CH1 两次捕获差值测 R39。
> - `LCD_Task`：严格按题图显示，别加额外调试内容。

> [!TIP]
> **这题不该纠结什么**
> LCD 不一定非要封装 `LCD_ShowLine`，你继续用 `LCD_DisplayStringLine` 可以；ADC 不一定非要 8 次平均，单次读取够用；输入捕获两次差值法可以继续用；当前工程先把 PA6 跑通最重要，PA7 不要没配置就乱写。

---

## 相关笔记

- [第 16 届国赛做题流程与防乱套方法论](./第16届国赛-做题流程与防乱套方法论.md)
- [RTC 实时时钟国赛突击笔记](../../03-外设驱动专题/I2C-EEPROM-RTC/02-RTC实时时钟国赛突击笔记.md)
