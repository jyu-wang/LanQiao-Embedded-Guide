# 第 12 章：串口 UART 通信与 DMA 不定长接收

## 本章学习目标

1. 记住**唯一入门配置**：`USART1` 引脚锁定 **`PA9 / PA10`**、常用波特率 **`9600`**、开启 **`USART1_RX` DMA `Circular`** 并勾选 Keil **`Use MicroLIB`**。
2. 掌握发送（`fputc` 重定向 `printf`）与接收（**DMA 长度稳定 20ms 判帧 + 重启 DMA**）这套不依赖 `\r\n` 换行符的考场标准写法。
3. 了解 `115200` / `Normal` DMA 与单字节中断 `HAL_UART_Receive_IT` 的切换方式。

## 前置知识

- [第 2 章：开发环境搭建与 CubeMX 初体验](../01-第一篇-零基础入门/02-开发环境搭建与CubeMX初体验.md)（勾选 `Use MicroLIB`）
- [第 3 章：嵌入式必备 C 语言基础](../01-第一篇-零基础入门/03-嵌入式必备C语言基础.md)

## 为什么比赛需要这个知识

国赛串口题几乎 100% 必考，而评测机发送指令（如 `?`、`#`、`[1]`、`SET:A35#`）时**经常不带 `\r\n` 换行符**！如果死等 `\n` 才解析，评测时明明收到数据却毫无响应。采用“DMA 长度连续 20ms 不变即判收完一帧”，无论发不发换行都能 100% 稳健触发。

## 核心概念讲解

### 发送靠 `printf`，接收靠 DMA 20ms 长度稳定法

- **发送**：只要重定向 `fputc()` 并勾选 Keil `Use MicroLIB`，后面发送任意回复只需要一行 `printf("OK\r\n");` 或 `printf("(%d,%d)", x, y);`。
- **接收原理**：打开 DMA 后台自动往 `rx_buf[100]` 搬数据，主循环每轮读一次 `__HAL_DMA_GET_COUNTER` 算出当前已收字节数 `len`：
  - `len` 还在变 -> 说明电脑还在发，记下 `stable_tick = HAL_GetTick();` 继续等；
  - `len > 0` 且连续 **`20ms`** 不再变化 -> 说明这一句话彻底发完了！立刻补 `\0`、交给 `UART_Parse()` 处理，然后重启 DMA 准备下一句。

## CubeMX 配置步骤（唯一入门示例：`USART1` + `DMA Circular`）

仓库里全部带串口的真题（第 13/15/16 届国赛）和起步模板（`code/template/`）统一使用这套唯一标准：

1. `Connectivity -> USART1`：`Mode` 选择 **`Asynchronous`**。
2. **核对右下芯片引脚图（关键！）**：确认 TX 为 **`PA9`**、RX 为 **`PA10`**（CubeMX 有时会默认配到 `PC4`/`PC5`，务必手动点回 `PA9`/`PA10`，板上 DAP-Link 只接在这两个脚！）。
3. `Parameter Settings`：`Baud Rate` = **`9600`**，`Word Length` = `8 Bits`，`Parity` = `None`，`Stop Bits` = `1`。

   ![CubeMX USART1 异步串口与 PA9/PA10 引脚核对](../assets/ch12-uart/cubemx-usart1-config.png)

4. `DMA Settings`：点击 `Add` 添加 **`USART1_RX`**，将 `Mode` 改为 **`Circular`**（配合下面代码每次读完手动重启，不丢帧也不溢出）。

   ![CubeMX USART1 DMA Settings 添加 Circular 模式接收](../assets/ch12-uart/cubemx-usart1-dma-circular.png)

5. **Keil 勾选**：打开 `Options for Target -> Target`，勾选 **`Use MicroLIB`**（第 2 章已配过的可再次确认）。

   > 下一步：确认上述两图与你的工程完全一致后生成代码，随后粘贴下方的 `fputc` 重定向与 `UART_Task()` 即可测试串口收发。

## 最小可运行代码与示例（唯一入门示例：第 15 届国赛实战写法）

下面直接采用作者 `final-15`（第 15 届国赛 `Core/Src/main.c`）真实跑通的简洁代码（若想直接引入模块化文件，也可用现成的 [`code/modules/bsp_uart_dma.c`](../code/modules/bsp_uart_dma.c)）：

```c
/* 代码片段 1：main.c USER CODE BEGIN 0 中重定向 printf */
#include <stdio.h>
#include <string.h>

#define RX_SIZE 100
char rx_buf[RX_SIZE];

int fputc(int ch, FILE *f)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}

void UART_Restart_DMA(void)
{
    HAL_UART_AbortReceive(&huart1);
    memset(rx_buf, 0, RX_SIZE);
    HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, RX_SIZE);
}

void UART_ClearEnd(char *s)
{
    int len = strlen(s);
    while (len > 0 && (s[len - 1] == '\r' || s[len - 1] == '\n' || s[len - 1] == ' '))
    {
        s[len - 1] = '\0';
        len--;
    }
}
```

```c
/* 代码片段 2：USER CODE BEGIN 2 开启首次接收；主循环里每轮调用 UART_Task() */
HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, RX_SIZE);

void UART_Task(void)
{
    static uint16_t last_len = 0;
    static uint32_t stable_tick = 0;

    uint16_t len = RX_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx);

    if (len != last_len)
    {
        last_len = len;
        stable_tick = HAL_GetTick();
        return;
    }

    if (len > 0 && HAL_GetTick() - stable_tick >= 20)
    {
        if (len >= RX_SIZE) len = RX_SIZE - 1;
        rx_buf[len] = '\0';
        UART_ClearEnd(rx_buf);

        /* 在这里写命令分流，比如： */
        if (strcmp(rx_buf, "?") == 0) printf("OK\r\n");
        else                           printf("ERROR\r\n");

        UART_Restart_DMA();
        last_len = 0;
        stable_tick = HAL_GetTick();
    }
}
```

## 其他配置方案（按题面拓展）

### 方案 A：切换波特率或 DMA `Normal` 模式
- 若题目明确要求波特率 **`115200`**：仅需在 CubeMX `USART1 -> Parameter Settings -> Baud Rate` 改为 `115200`，代码一行也不用改（20ms 判帧依然适用）。
- 若 DMA 配为 `Normal`（单次接收）：由于上面 `UART_Restart_DMA()` 在每帧解析完都会先 `AbortReceive` 再重新调用 `HAL_UART_Receive_DMA`，因此 `Normal` 和 `Circular` 两种模式在这套代码下都能正常工作。

### 方案 B：只用串口单字节中断（`HAL_UART_Receive_IT`）
如果某个轻量练习不想开 DMA，也可勾选 `USART1 global interrupt`，初始化调用 `HAL_UART_Receive_IT(&huart1, &rx_byte, 1)`，在 `HAL_UART_RxCpltCallback` 中把 `rx_byte` 逐个塞进数组，同样配一个 20ms 超时或结束符触发解析并重新 `Receive_IT`。不过正式比赛统一推荐 DMA 入门例，写法更干净、不频繁打断主循环。

## 关键代码逐步拆解

1. **`RX_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx)`**：DMA 剩余计数器是倒数的，初值 `100`，每收到 1 字节减 1，相减即得已接收字节数。
2. **`UART_ClearEnd(rx_buf)`**：顺手删掉末尾可能自带的 `\r`、`\n`、空格，保证 `strcmp(rx_buf, "?") == 0` 在电脑勾选或取消“发送新行”时都完全一致。
3. **`HAL_UART_AbortReceive(&huart1)`**：在清空 `rx_buf` 前停掉正在进行的 DMA 接收，再从头开启，彻底杜绝新旧指令拼接污染。

## 竞赛应用场景

- **第 13 届国赛**：`X`、`Y`、`PA1`、`PA4`、`PA5`、`#` 多长度查询命令。
- **第 15 届国赛**：`?`、`#`、`[1..4]`、`{x,y}`、`(x1,y1,...)` 无换行多指令协议。
- **第 16 届国赛**：`?`、`SET:`、`TIME:`、`DATE:`、`PA6:...` 全协议。

## 常见错误与调试方法

- **现象 1：程序烧进去后 `printf` 卡死不动。**
  - **排查方法**：Keil `Target` 选项卡忘了勾选 **`Use MicroLIB`**！
- **现象 2：串口助手连了对应 COM 口，既收不到也不回。**
  - **排查方法**：99% 是 CubeMX 开 `USART1` 后引脚默认落在了 `PC4/PC5`，必须改回 **`PA9` (TX) / `PA10` (RX)**。
- **现象 3：第一条命令有效，第二条粘包或失灵。**
  - **排查方法**：检查是否遗漏 `UART_Restart_DMA()` 及 `last_len = 0;`，且确保 `MX_DMA_Init()` 在 `MX_USART1_UART_Init()` 之前（CubeMX 默认顺序即可）。

## 独立练习任务

1. 按“唯一入门示例”配置 `USART1 (PA9/PA10, 9600)` + `USART1_RX` DMA `Circular`，勾选 `Use MicroLIB`，测试串口助手发 `"?"` 回 `"OK\r\n"`、发其他内容回 `"ERROR\r\n"`。
2. 取消勾选串口助手“发送新行”，确认命令依然能稳定在 20ms 后立刻响应。
3. （并行客观题热身）刷完 [附录 A6](../05-附录与速查/A6-历届省赛客观题真题解析-13至16届.md) 中“第 14 届省赛客观题”10 道题。

## 本章过关标准

- 记住 `USART1` 三必检：`PA9/PA10`、`9600`、`Use MicroLIB`。
- 能写出不依赖 `\n` 的 `UART_Task()` 20ms 稳定判帧 + `UART_Restart_DMA()` 清理流程。

---

**导航**：[上一章：定时器输入捕获与频率测量](./11-定时器输入捕获与频率测量.md) | [返回目录](../README.md) | [下一章：I2C 总线与 AT24C02 掉电存储](./13-I2C总线与AT24C02掉电存储.md)
