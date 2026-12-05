# 串口通信与 DMA 接收应试笔记（国赛增强版）

> [!NOTE]
> **核心考点解析**
> 串口在蓝桥杯里本质上就干两件事：
>
> - **把板子里的状态发出去**：比如 `printf("OK\r\n")`、上传数据、返回状态。
> - **把电脑发来的命令收进来**：比如改参数、设置时间、添加坐标、启动 PWM。
>
> 省赛里，串口可能只是“收一个短命令”。
> 国赛里，串口更像“系统入口”，电脑发来的字符串会直接决定你的模式、参数、数组、日志和输出动作。
>
> 所以你这套路线不用推翻：
>
> > **DMA 循环接收 → 找 `\n` 判断一句话收完 → `strstr/strcmp/sscanf` 拆命令 → 擦屁股三连**
>
> 你真正要升级的不是“接收方式”，而是：
>
> > **收到字符串以后，能不能把它合法地拆成参数，并且真正驱动系统状态变化。**

---

## 第一阶段：CubeMX 针对性配置（抢夺硬件资源）

> [!TIP]
> **真正的得分点**
> 串口配置不是为了炫技，而是为了让板子真的能“听”和“说”。
>
> 国赛串口题最怕的不是解析不会，而是：
>
> - 串口助手发了，板子根本收不到
> - 板子 `printf` 了，电脑根本看不到
> - 波特率不一致，收到一堆乱码
>
> 所以 CubeMX 这里先别贪多，先把最稳的一套打通。

### USART1：先按最常用的 9600 配

蓝桥杯里如果题目没特别说明，先按最保守、最好背的配置：

- `USART1`
- `Asynchronous`
- `Baud Rate = 9600`
- `Word Length = 8 Bits`
- `Parity = None`
- `Stop Bits = 1`

常见引脚是：

- `PA9  -> USART1_TX`
- `PA10 -> USART1_RX`

> [!CAUTION]
> **致命考点 / 避坑警告**
> TX/RX、波特率、串口号，任何一个错了，后面代码写得再漂亮都没用。
>
> 考场排查顺序：
>
> - 串口助手选对 COM 口了吗？
> - 波特率是不是 9600？
> - 代码里用的是 `huart1` 还是 `huart2`？
> - CubeMX 有没有真的开启 USART1？

### DMA 自动挡：推荐作为国赛保底主模板

如果题目要收命令，进入 `USART1 -> DMA Settings`：

- 添加 `USART1_RX`
- `Mode` 选 `Circular`

> [!TIP]
> **真正的得分点**
> DMA 自动挡的价值是：你不用一个字节一个字节管接收。
>
> 它适合国赛里这种短指令：
>
> - `GET`
> - `[1]`
> - `(48,92)`
> - `TIME:235950`
> - `DATE:250615`
> - `PA6:1000:10%:3`

> [!CAUTION]
> **致命考点 / 避坑警告**
> DMA 自动挡不是工业协议栈。
>
> 它适合“短命令、一条一条发、收到就处理”的比赛场景。
> 如果题目真给连续超长数据流，这套就要升级成空闲中断或环形缓冲解析。
>
> 但蓝桥杯国赛大多数命令题，用这套足够保底。

### 中断接收：作为备用方案

如果你不想用 DMA，也可以开 `USART1 global interrupt`，然后用 `HAL_UART_Receive_IT()` 一字节一字节拼字符串。

> [!CAUTION]
> **致命考点 / 避坑警告**
> 中断接收最容易错的不是回调函数名，而是忘了“再次启动接收”。
>
> 只写一次：
>
> ```c
> HAL_UART_Receive_IT(&huart1, &rx_dat, 1);
> ```
>
> 只能收到一个字节。
> 正确做法是：初始化启动一次，回调里每次再启动一次。

> [!IMPORTANT]
> **阶段核心结论**
> 串口 CubeMX 只背三句话：
>
> - 发数据：`USART1 + 9600 + printf 重定向`
> - 收命令：优先 `USART1_RX DMA Circular`
> - 如果用中断：必须开 `USART1 global interrupt`

---

## 第二阶段：底层运算与回调函数（main.c 头部）

> [!NOTE]
> **核心考点解析**
> 串口底层代码不要写得花。
>
> 国赛真正好用的结构是：
>
> - `printf` 负责“说话”
> - DMA 负责“自动收”
> - `UART_Parse()` 负责“看懂命令”
> - 处理完以后执行“擦屁股三连”

### printf 重定向：先让板子会说话

把这段写在 `/* USER CODE BEGIN 0 */` 区域。
它的作用很简单：以后所有 `printf()` 都从 USART1 发出去。

```c
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int fputc(int ch, FILE *f)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}
```

> [!CAUTION]
> **致命考点 / 避坑警告**
> `printf` 不出东西，优先查：
>
> - Keil 有没有勾选 `Use MicroLIB`
> - CubeMX 有没有初始化 USART1
> - 串口助手波特率是否一致
> - 代码里是不是写成了错误的 `huartx`

### DMA 接收变量：别再写成一个字符

接收缓冲区必须是数组，不能写成单个变量。

```c
/* USER CODE BEGIN PV */
char rx_buf[80];          // DMA 接收缓冲区，国赛命令稍微长一点，建议 80 起步
uint8_t uart_ready = 0;   // 可选：收到完整命令的标志

int value_R = 0;          // 示例业务变量
uint8_t work_mode = 0;    // 示例模式变量
uint8_t work_scene = 1;   // 示例场景变量

int cur_x = 0, cur_y = 0; // 示例当前位置
/* USER CODE END PV */
```

> [!CAUTION]
> **致命考点 / 避坑警告**
> 下面这种是错的：
>
> ```c
> char rx_buf;
> ```
>
> 因为 DMA 要往“一片数组空间”里灌数据。
> 你只给一个字符，它后面写出去就是乱写内存，轻则接收异常，重则程序乱飞。

### DMA 启动：初始化后立刻开启自动接收

写在 `/* USER CODE BEGIN 2 */`：

```c
memset(rx_buf, 0, sizeof(rx_buf));
HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, sizeof(rx_buf) - 1);
```

为什么 `sizeof(rx_buf) - 1`？

> [!TIP]
> **真正的得分点**
> 字符串最后最好留一个 `\0`，这样 `strstr/strcmp/sscanf` 才更安全。
> 所以 80 字节数组，接收长度写 79，最后一个位置留给字符串结束符。

### 去掉回车换行：让 `strcmp/sscanf` 不抽风

串口助手常常发的是：

```text
GET\r\n
```

但你想判断的是：

```text
GET
```

所以处理前先把末尾的 `\r\n` 去掉。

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

> [!CAUTION]
> **致命考点 / 避坑警告**
> 不清理 `\r\n`，你写：
>
> ```c
> strcmp(rx_buf, "GET")
> ```
>
> 可能永远匹配不上，因为真实内容是：
>
> ```text
> GET\r\n
> ```

### 擦屁股三连：处理完一条命令后重启 DMA

这就是你最熟的“暴力但好用”的比赛写法。

```c
void UART_Restart_DMA(void)
{
    HAL_UART_AbortReceive(&huart1);
    memset(rx_buf, 0, sizeof(rx_buf));
    HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, sizeof(rx_buf) - 1);
}
```

> [!TIP]
> **真正的得分点**
> 处理完一条命令后，不要让旧数据残留在数组里。
>
> 口诀：
>
> > **停掉 → 清空 → 重启**
>
> 也就是：
>
> ```c
> HAL_UART_AbortReceive();
> memset();
> HAL_UART_Receive_DMA();
> ```

> [!IMPORTANT]
> **阶段核心结论**
> main.c 头部只要打好四块：
>
> - `fputc`：让板子会说话
> - `rx_buf[]`：给 DMA 一片接收空间
> - `UART_ClearEnd()`：去掉 `\r\n`
> - `UART_Restart_DMA()`：处理完重开接收

---

## 第三阶段：主函数业务闭环（套用时间片模板）

> [!NOTE]
> **核心考点解析**
> 国赛串口题不是“收到就完事”。
>
> 真正得分链路是：
>
> > **收到字符串 → 判断格式 → 拆出参数 → 检查范围 → 修改系统状态 → 返回正确响应**
>
> 你可以继续用 `strstr + sscanf`，但必须加上：
>
> - `sscanf` 返回值检查
> - 参数范围检查
> - 非法命令不改变系统状态

### 主循环里先判断一句话有没有收完

你原来的思路保留。
只要发现 `\n`，就认为一条命令收完，可以开始解析。

```c
if(strstr(rx_buf, "\n") != NULL)
{
    UART_ClearEnd(rx_buf);   // 先擦掉 \r\n
    UART_Parse(rx_buf);      // 再进入国赛命令解析
    UART_Restart_DMA();      // 最后擦屁股三连
}
```

> [!CAUTION]
> **致命考点 / 避坑警告**
> 不要在 DMA 还没收到 `\n` 时就解析。
>
> 比如电脑发 `START\r\n`，DMA 可能刚收到 `STA`，你就开始 `strstr`，很容易误判。
> 先等 `\n`，再处理，最稳。

### 命令总入口：用首字符分流，别到处乱写

国赛命令多的时候，主循环不要堆一坨 `if`。
写一个总入口，先判断命令长什么样。

```c
void UART_Parse(char *cmd)
{
    int x, y;
    int scene;
    int h, m, s;
    int yy, mon, day;
    int freq, duty, time_s;

    if(strlen(cmd) == 0)
    {
        return;
    }

    // 查询状态：?
    if(strcmp(cmd, "?") == 0)
    {
        if(work_mode == 0) printf("Idle\r\n");
        else printf("Busy\r\n");
    }

    // 查询位置：#
    else if(strcmp(cmd, "#") == 0)
    {
        printf("(%d,%d)\r\n", cur_x, cur_y);
    }

    // 设置场景：[1]
    else if(sscanf(cmd, "[%d]", &scene) == 1)
    {
        if(scene >= 1 && scene <= 4)
        {
            work_scene = scene;
            printf("Got it\r\n");
        }
        else
        {
            printf("Error\r\n");
        }
    }

    // 单组坐标：(48,92)
    else if(sscanf(cmd, "(%d,%d)", &x, &y) == 2)
    {
        if(x >= 0 && x <= 999 && y >= 0 && y <= 999)
        {
            cur_x = x;
            cur_y = y;
            printf("Got it\r\n");
        }
        else
        {
            printf("Error\r\n");
        }
    }

    // 设置时间：TIME:235950
    else if(sscanf(cmd, "TIME:%2d%2d%2d", &h, &m, &s) == 3)
    {
        if(h >= 0 && h <= 23 && m >= 0 && m <= 59 && s >= 0 && s <= 59)
        {
            // RTC_SetTime(h, m, s);  // 真考 RTC 时再替换成实际函数
            printf("OK\r\n");
        }
        else
        {
            printf("Error\r\n");
        }
    }

    // 设置日期：DATE:250615
    else if(sscanf(cmd, "DATE:%2d%2d%2d", &yy, &mon, &day) == 3)
    {
        if(mon >= 1 && mon <= 12 && day >= 1 && day <= 31)
        {
            // RTC_SetDate(yy, mon, day);  // 真考 RTC 时再替换成实际函数
            printf("OK\r\n");
        }
        else
        {
            printf("Error\r\n");
        }
    }

    // 远程 PWM：PA6:1000:10%:3
    else if(sscanf(cmd, "PA6:%d:%d%%:%d", &freq, &duty, &time_s) == 3)
    {
        if(freq >= 1000 && freq <= 20000 &&
           duty >= 5 && duty <= 95 &&
           time_s >= 1 && time_s <= 10)
        {
            // pwm_freq = freq;
            // pwm_duty = duty;
            // pwm_time = time_s;
            // pwm_run_flag = 1;
            printf("OK\r\n");
        }
        else
        {
            printf("Error\r\n");
        }
    }

    // 普通命令：GET
    else if(strcmp(cmd, "GET") == 0)
    {
        printf("Value:%d\r\n", value_R);
    }

    // 其它命令全部错误
    else
    {
        printf("Error\r\n");
    }
}
```

> [!TIP]
> **真正的得分点**
> 国赛串口解析不是为了写复杂，而是为了稳。
>
> 你只要把常见格式背下来：
>
> ```c
> sscanf(cmd, "(%d,%d)", &x, &y)
> sscanf(cmd, "[%d]", &scene)
> sscanf(cmd, "TIME:%2d%2d%2d", &h, &m, &s)
> sscanf(cmd, "DATE:%2d%2d%2d", &yy, &mon, &day)
> sscanf(cmd, "PA6:%d:%d%%:%d", &freq, &duty, &time_s)
> ```
>
> 就已经能吃掉一大批国赛串口命令题。

> [!CAUTION]
> **致命考点 / 避坑警告**
> `sscanf` 必须检查返回值。
>
> 例如：
>
> ```c
> if(sscanf(cmd, "PA6:%d:%d%%:%d", &freq, &duty, &time_s) == 3)
> ```
>
> 这里的 `== 3` 很关键。
> 如果不检查，半截命令也可能被你当成合法命令。

### 多组坐标：国赛进阶版，但不用写复杂

国赛如果出现：

```text
(48,92,90,100,200,3,20,60)
```

本质就是把一串数字两两成组存进数组。

```c
typedef struct
{
    int x;
    int y;
} Point;

Point point_list[105];
uint8_t point_num = 0;
```

下面这段不用一字不差硬背，但要理解思路：
**括号里拆数字，数字个数必须是偶数，然后两个一组存坐标。**

```c
uint8_t Parse_MultiPoint(char *cmd)
{
    int nums[210];
    int num_cnt = 0;
    char *p = cmd;

    if(*p != '(') return 0;
    p++;

    while(*p && *p != ')')
    {
        int value = 0;

        if(*p < '0' || *p > '9') return 0;

        while(*p >= '0' && *p <= '9')
        {
            value = value * 10 + (*p - '0');
            p++;
        }

        if(value < 0 || value > 999) return 0;

        nums[num_cnt++] = value;

        if(*p == ',')
        {
            p++;
        }
        else if(*p == ')')
        {
            break;
        }
        else
        {
            return 0;
        }
    }

    if(*p != ')') return 0;
    if(num_cnt == 0 || num_cnt % 2 != 0) return 0;

    point_num = 0;

    for(uint8_t i = 0; i < num_cnt; i += 2)
    {
        point_list[point_num].x = nums[i];
        point_list[point_num].y = nums[i + 1];
        point_num++;
    }

    return 1;
}
```

主解析里这样用：

```c
if(cmd[0] == '(')
{
    if(Parse_MultiPoint(cmd))
    {
        printf("Got it\r\n");
    }
    else
    {
        printf("Error\r\n");
    }
}
```

> [!CAUTION]
> **致命考点 / 避坑警告**
> 多组坐标一定要检查“数字个数必须是偶数”。
>
> ```text
> (48,92,90)
> ```
>
> 这种不能硬解析，否则后面路径计算一定乱。

### 删除坐标：数组前移就够了

如果题目要求删除：

```text
(200,3)-
```

处理方式就是：先解析 `(200,3)`，然后在数组里找到它，后面的点整体往前挪。

```c
uint8_t Delete_Point(int x, int y)
{
    for(uint8_t i = 0; i < point_num; i++)
    {
        if(point_list[i].x == x && point_list[i].y == y)
        {
            for(uint8_t j = i; j < point_num - 1; j++)
            {
                point_list[j] = point_list[j + 1];
            }

            point_num--;
            return 1;
        }
    }

    return 0;
}
```

> [!TIP]
> **真正的得分点**
> 国赛里的“删除”通常不需要链表。
>
> 数组就够：
>
> > **找到位置 → 后面元素整体前移 → 数量减 1**

### 串口和主业务怎么闭环

解析函数里不要只打印，还要改变量。
比如：

```c
else if(sscanf(cmd, "[%d]", &scene) == 1)
{
    if(scene >= 1 && scene <= 4)
    {
        work_scene = scene;       // 真的改变系统状态
        scene_update_flag = 1;    // 通知主循环刷新 PWM 或 LCD
        printf("Got it\r\n");
    }
    else
    {
        printf("Error\r\n");
    }
}
```

> [!CAUTION]
> **致命考点 / 避坑警告**
> 串口题最大坑：
>
> - 电脑发命令
> - 板子也回了 `OK`
> - 但是程序内部变量没变
>
> 评测看的是系统状态有没有变化，不是只看你会不会回字符串。

> [!IMPORTANT]
> **阶段核心结论**
> 国赛串口解析不要复杂化。
>
> 你就坚持：
>
> > **DMA 收一整句 → ClearEnd 去换行 → sscanf 拆数字 → 检查范围 → 改系统变量 → 回应 OK/Error → 擦屁股三连**

---

## 附录：中断接收备用模板

> [!NOTE]
> **核心考点解析**
> 如果你临场不想用 DMA，或者题目要求一字节一字节处理，就用这个中断版。
>
> 但你平时主推 DMA 自动挡即可。

```c
uint8_t rx_dat;
char it_rx_buf[80];
uint8_t it_rx_index = 0;
uint8_t it_rx_flag = 0;

HAL_UART_Receive_IT(&huart1, &rx_dat, 1);

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART1)
    {
        if(it_rx_index < sizeof(it_rx_buf) - 1)
        {
            it_rx_buf[it_rx_index++] = rx_dat;

            if(rx_dat == '\n')
            {
                it_rx_buf[it_rx_index] = '\0';
                it_rx_flag = 1;
                it_rx_index = 0;
            }
        }
        else
        {
            it_rx_index = 0;
            memset(it_rx_buf, 0, sizeof(it_rx_buf));
        }

        HAL_UART_Receive_IT(&huart1, &rx_dat, 1);
    }
}
```

> [!CAUTION]
> **致命考点 / 避坑警告**
> 中断版一定别在回调里写太复杂的业务。
>
> 回调里只收数据、置标志。
> 真正的命令判断放到主循环里。

---

## 这模块考前最该背什么

- `USART1 + 9600 + 8N1` 是默认黄金配置。
- `printf` 重定向核心就是 `fputc`。
- DMA 自动挡主口诀：**收一句 → 清换行 → 解析 → 擦屁股三连**。
- 判断一句话收完：`strstr(rx_buf, "\n") != NULL`。
- 去掉回车换行：`UART_ClearEnd(rx_buf)`。
- `sscanf` 必须检查返回值，比如 `== 2`、`== 3`。
- 带百分号的格式：`"PA6:%d:%d%%:%d"`。
- 常背格式：`(%d,%d)`、`[%d]`、`TIME:%2d%2d%2d`、`DATE:%2d%2d%2d`。
- 合法命令要**改系统变量**，非法命令要 `Error`，不能悄悄乱改。
- 最后永远记住：**串口题不是收到了就有分，而是收到后系统真的跟着变。**

---

## 相关笔记

- [串口不定长协议解析模板](./02-串口不定长协议解析模板.md)
- [串口 DMA 与 strtol 变长参数解析](./03-串口DMA与strtol变长参数解析.md)
