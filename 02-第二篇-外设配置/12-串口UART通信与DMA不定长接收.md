# 第 12 章：串口 UART 通信与 DMA 不定长接收

## 本章学习目标

1. 完成板载虚拟串口 **`USART1` (`PA9` TX / `PA10` RX，常用波特率 `9600`)** 的 CubeMX 配置与 `printf` 重定向。
2. 理解为什么省赛/国赛中“只判断 `\r\n` 换行符”非常危险，彻底淘汰对换行符的依赖。
3. 掌握全书统一的 [`bsp_uart_dma.h`](../code/modules/bsp_uart_dma.h) / [`bsp_uart_dma.c`](../code/modules/bsp_uart_dma.c) 模块：**DMA 循环后台接收 + `__HAL_DMA_GET_COUNTER` 20ms 长度稳定判帧 + `AbortReceive` 清理三连**。

## 前置知识

- [第 2 章：开发环境搭建与 CubeMX 初体验](../01-第一篇-零基础入门/02-开发环境搭建与CubeMX初体验.md)（记得 Keil 勾选 `Use MicroLIB`）
- [第 3 章：嵌入式必备 C 语言基础](../01-第一篇-零基础入门/03-嵌入式必备C语言基础.md)

## 为什么比赛需要这个知识

串口在省赛偶尔考，在**国赛则是几乎 100% 必考的核心大头**！
很多同学平时用自己的串口调试助手习惯勾选“发送新行”，在代码里写死 `if (strstr(rx_buf, "\n") != NULL)` 才去解析命令。结果一上国赛评测系统，评测机直接发送不带换行的 `?`、`#`、`[1]`、`(230,0)`、`SET:A35#`——串口明明收到字节了，程序却傻傻等不到 `\n`，整道题的串口分直接归零！

## 核心概念讲解

### 1. 发送靠 `printf` 重定向，接收靠 DMA 后台自动搬运

- **发送**：只要重定向标准库的 `fputc()` 并勾选 Keil `Use MicroLIB`，后面想发任何回复只需要一行 `printf("OK\r\n");` 或 `printf("(%d,%d)", x, y);`，比手拼 `HAL_UART_Transmit` 缓冲方便十倍。
- **接收为什么选 DMA 长度稳定法？**
  - 单字节中断（`HAL_UART_Receive_IT`）：每收 1 个字节进一次中断，自己写下标拼字符串，同样面临不知道一帧什么时候结束的问题。
  - **DMA 长度稳定判帧**：开一条 DMA 通道在后台把串口收到的字节默默搬进 `rx_dma[100]`。主循环每轮看一眼已收到多少字节（`100 - __HAL_DMA_GET_COUNTER`），只要长度在变化说明还在发；**只要收到过数据且连续 20ms 长度不再变化**，就说明发送方这一句话发完了！

```text
UART_DMA_Start() ──> DMA 自动往 s_rx_dma[] 搬字节
                          │
主循环每轮调用 UART_DMA_PollFrame()：
  ├── len = 100 - __HAL_DMA_GET_COUNTER(huart1.hdmarx)
  ├── len != s_last_len ? ──是──> s_last_len = len; s_stable_tick = HAL_GetTick(); (等它发完)
  └── len > 0 且稳定 >= 20ms ? ──是──> 拷贝加 '\0' -> 去末尾空白 -> UART_DMA_Restart() -> 返回 1 交给业务解析！
```

### 2. 必须背牢的“重启三连”

处理完一帧命令后，如果不强行打断并复位 DMA，DMA 指针会一直往后跑，新旧命令混在一起。每次取走一帧，必须执行清理三连：
1. `HAL_UART_AbortReceive(&huart1);`（停止当前接收任务）
2. `memset(s_rx_dma, 0, sizeof(s_rx_dma));`（清空旧数据）
3. `HAL_UART_Receive_DMA(&huart1, s_rx_dma, UART_RX_BUF_SIZE);`（从头重开 DMA）

## CubeMX 配置步骤

1. **USART1 基本配置**：
   - `Connectivity -> USART1` -> `Mode` 选择 **`Asynchronous`**（异步串口）。
   - 核对右下芯片引脚图：TX 是否为 **`PA9`**，RX 是否为 **`PA10`**（⚠️若 CubeMX 默认配到了 `PC4`/`PC5` 等其他引脚，必须手动改回 `PA9`/`PA10`，因为板上 DAP-Link 虚拟串口只连在 `PA9`/`PA10`！）。
   - `Parameter Settings`：`Baud Rate` 设为题目要求（最常用 **`9600`** Bits/s，偶尔 `115200`），`Word Length = 8 Bits`，`Parity = None`，`Stop Bits = 1`。
2. **开启 DMA 接收**：
   - 进入 `USART1 -> DMA Settings` -> 点击 `Add` -> 选择 **`USART1_RX`**。
   - `Mode` 选 **`Normal`** 或 **`Circular`**（配合 `UART_DMA_Restart()` 每次收完自动重启，两种都稳；推荐 `Circular` 并确保 `UART_RX_BUF_SIZE` 大于最长指令，如 `100`）。
   - 保持 `DMA` 全局中断（CubeMX 添加 DMA 后自动勾选）开启，不强制要求开 `USART1 global interrupt`（纯轮询 DMA 计数值即可，若同时需备用中断可勾选）。
3. **Keil 必检**：打开 Keil `Options for Target -> Target` 勾选 **`Use MicroLIB`**。

## 最小可运行代码与示例

本模块完整代码对应 [`code/modules/bsp_uart_dma.h`](../code/modules/bsp_uart_dma.h) 与 [`code/modules/bsp_uart_dma.c`](../code/modules/bsp_uart_dma.c)：

```c
/* 代码片段 1：main.c 中重定向 printf（USER CODE BEGIN 0） */
#include <stdio.h>

int fputc(int ch, FILE *f)
{
    (void)f;
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1U, HAL_MAX_DELAY);
    return ch;
}
```

```c
/* 完整模块关键代码：code/modules/bsp_uart_dma.c 节选 */
uint8_t UART_DMA_PollFrame(char *out_cmd, size_t max_len)
{
    uint16_t rem = __HAL_DMA_GET_COUNTER(huart1.hdmarx);
    uint16_t len = (rem <= UART_RX_BUF_SIZE) ? (uint16_t)(UART_RX_BUF_SIZE - rem) : 0U;

    if (len != s_last_len)
    {
        s_last_len = len;
        s_stable_tick = HAL_GetTick();
        return 0U;
    }

    if ((len > 0U) && ((HAL_GetTick() - s_stable_tick) >= 20U))
    {
        size_t copy_len = (len < (max_len - 1U)) ? (size_t)len : (max_len - 1U);
        memcpy(out_cmd, s_rx_dma, copy_len);
        out_cmd[copy_len] = '\0';
        UART_Trim(out_cmd);
        UART_DMA_Restart();
        return (out_cmd[0] != '\0') ? 1U : 0U;
    }

    return 0U;
}
```

```c
/* 代码片段 2：main.c 初始化与主循环用法 */
UART_DMA_Start();
printf("System Ready\r\n");

while (1)
{
    char cmd[UART_RX_BUF_SIZE];
    if (UART_DMA_PollFrame(cmd, sizeof(cmd)))
    {
        /* 在这里根据 cmd 字符串做 strcmp / sscanf / strtol 分流 */
        if (strcmp(cmd, "?") == 0) printf("OK\r\n");
        else                        printf("ERROR\r\n");
    }
}
```

## 关键代码逐步拆解

1. **`len = UART_RX_BUF_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx);`**：DMA 计数寄存器是**递减**的——初始填 100，每收到 1 个字节减 1；所以“总数减去剩余数”刚好就是当前已经收到多少字节。
2. **`UART_Trim(out_cmd);`**：不管电脑发送端带不带 `\r\n` 或末尾空格，在交给业务解析前统一裁剪掉末尾的 `\r`、`\n` 和 `' '`。这样后续用 `strcmp(cmd, "?") == 0` 时，无论是带换行还是不带换行都能百分百精确匹配！
3. **20ms 判帧时长够不够？** 在常见 `9600bps` 波特率下，传输 1 个字节大约耗时 1ms，连续发送的一帧命令字节间隔远小于 5ms，20ms 空白足以稳健判出帧尾，同时不会明显拖慢主循环。

## 竞赛应用场景

- **第 13 届国赛**：支持 `X`、`Y`、`PA1`、`PA4`、`PA5`、`#` 等多种不定长短命令查询。
- **第 15 届国赛**：`?`、`#`、`[1]`、`{x,y}`、`(x1,y1,x2,y2,...)` 无换行多命令协议。
- **第 16 届国赛**：`?`、`SET:...`、`TIME:...`、`DATE:...`、`PA6:freq:duty%:sec` 等复杂指令解析与非法命令回复 `ERROR`。

## 常见错误与调试方法

- **现象 1：程序烧进去后 `printf` 卡死不动。**
  - **排查方法**：Keil 的 `Target` 选项卡忘了勾选 **`Use MicroLIB`**！
- **现象 2：串口助手连上了对应 COM 口，但既收不到打印也收不到指令。**
  - **排查方法**：1）99% 的新手在 CubeMX 打开 `USART1` 后没检查引脚，CubeMX 默认把 STM32G431 的 `USART1` 分配给了 `PC4`/`PC5` 而不是板载 DAP-Link 连接的 **`PA9`/`PA10`**！2）核对波特率（9600 vs 115200）是否和串口助手一致。
- **现象 3：收到的第一条命令正常，第二条命令开始粘包或完全没反应。**
  - **排查方法**：检查是否调用了 `UART_DMA_Restart()`，且 `MX_DMA_Init()` 在 `MX_USART1_UART_Init()` 之前执行（CubeMX 正常会自动保证顺序，别自己手动调换）。

## 独立练习任务

1. 把 `bsp_uart_dma.h/.c` 加入你的工程，配置 `USART1` (`PA9`/`PA10`, `9600`) 与 DMA RX，在电脑打开串口助手，实现发送 `"?"` 回复 `"OK\r\n"`、发送 `"LED:1"` 点亮 LD1、发送 `"LED:0"` 熄灭 LD1、发送其他任何字符回复 `"ERROR\r\n"`。
2. 故意取消勾选串口助手的“发送新行（`\r\n`）”，再次测试上面的命令是否依然能够立即响应！
3. （并行客观题热身）刷完 [附录 A6](../05-附录与速查/A6-历届省赛客观题真题解析-13至16届.md) 中“第 14 届省赛客观题”10 道题。

## 本章过关标准

- 养成配置 `USART1` 时立刻核对 **`PA9`/`PA10` + `9600` + `Use MicroLIB`** 的习惯。
- 彻底理解并能手写出“DMA 剩余计数判帧 + 裁剪尾空白 + `AbortReceive` 清理三连”的无换行接收框架。

---

**导航**：[上一章：定时器输入捕获与频率测量](./11-定时器输入捕获与频率测量.md) | [返回目录](../README.md) | [下一章：I2C 总线与 AT24C02 掉电存储](./13-I2C总线与AT24C02掉电存储.md)
