# 串口 DMA 与 EEPROM 考前极简背诵版

> [!NOTE]
> **核心说明**
> 针对考场上“时间紧、任务重”的情况，这篇笔记砍掉了所有复杂的标志位、中断回调和状态机逻辑。 采用 **“串口 DMA 自动挡 + I2C 官方库封装”** 的极简写法。考前只需要在纸上默写两遍，上机直接套用，绝对稳拿满分！

---

## 模块一：串口 DMA 极简“偷懒”接收法

> [!TIP]
> **适用场景**
> 蓝桥杯历年真题中，几乎所有的串口接收指令都是简短的字符串（如 `"ST\r\n"` 或 `"123-789"`）。使用 DMA 循环接收配合 C 语言自带的 `strstr()` 函数，可以**完全不写任何中断回调函数**。

### 1. 考场 CubeMX 傻瓜配置

1. 开启 `USART1`，波特率默认 `9600`。
2. 切换到 **DMA Settings** 标签。
3. 点击 **ADD** 添加 `USART1_RX`。
4. 将下方的 **Mode** 修改为 **`Circular` (循环模式)**。

### 2. 考场必背代码模板

**第一步：在 `main.c` 开启 DMA 接收** 在进入 `while(1)` 之前，启动一次硬件搬运工：

```c
/* USER CODE BEGIN 2 */
// 启动 DMA，将串口数据后台无脑搬运进 rx_buf 数组，容量设大点防溢出
int fputc(int ch, FILE *f)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}

HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, 50);
/* USER CODE END 2 */
```

**第二步：在 `while(1)` 中套用“擦屁股三连”**

```c
/* USER CODE BEGIN WHILE */
while (1)
{
    // 白嫖 C 语言官方函数 strstr 找指令
    if(strstr((char*)rx_buf, "题目要求的指令\r\n") != NULL)
    {
        // 1. 写你的业务逻辑，比如给电脑回信
        printf("Got it\r\n");

        // 2. ⚠️ 必定要背的“擦屁股三连”（打断 -> 清空 -> 重启）
        HAL_UART_AbortReceive(&huart1);                       // 强行叫停 DMA 硬件
        memset(rx_buf, 0, sizeof(rx_buf));                    // 暴力清空整个数组
        HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, 50); // 重新让 DMA 从第 0 个格子开始接
    }
}
/* USER CODE END WHILE */
```
```c
/* USER CODE BEGIN WHILE */
while (1)
{
    // 1. 先用 strstr 判断是不是收到了一句完整的话（以 \n 结尾）
    if(strstr(rx_buf, "\n") != NULL)
    {
        int x = 0, y = 0; // 用来存抠出来的数字

        // =======================================================
        // 2. 业务判断区：用 sscanf 匹配格式并抠数字
        // =======================================================

        // 玩法 A：解析带括号的坐标，例如 "(48,92)\r\n"
        // 如果成功抠出了 2 个数字，sscanf 就会返回 2
        if (sscanf(rx_buf, "(%d,%d)", &x, &y) == 2)
        {
            printf("Got it\r\n"); // 匹配成功，回复电脑
            // 这里已经成功拿到了 x=48, y=92，可以赋值给你的全局变量了
        }

        // 玩法 B：解析带大括号的坐标，例如 "{200,3}\r\n"
        else if (sscanf(rx_buf, "{%d,%d}", &x, &y) == 2)
        {
            printf("Got it\r\n");
            // 执行删除坐标的逻辑...
        }

        // 玩法 C：如果题目也有纯文本指令，例如 "START\r\n"
        else if (strstr(rx_buf, "START") != NULL)
        {
            printf("System Started\r\n");
        }

        // 玩法 D：收到不认识的乱码指令
        else
        {
            printf("Error Command\r\n");
        }

        // =======================================================
        // 3. ⚠️ 极其致命：擦屁股三连（打断 -> 清空 -> 重启）
        // =======================================================
        // 只要收到了带 \n 的完整句子，不管有没有识别成功，都必须彻底清空重置 DMA！
        HAL_UART_AbortReceive(&huart1);                       // 强行叫停 DMA
        memset(rx_buf, 0, sizeof(rx_buf));                    // 暴力清空整个数组
        HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, 50); // 重新让 DMA 从第 0 个格子开始接
    }

    // ... 你的其他 10ms/100ms 任务 ...
}
/* USER CODE END WHILE */
```

> [!TIP]
> **为什么要先判断**
> `\n` 再用 `sscanf`？ 因为 DMA 是按字节一个个往数组里填的。如果电脑发了 `(48,92)`，当 DMA 刚填到 `(48,9` 时，如果直接用 `sscanf`，它可能会提前匹配失败或者匹配出错。 **先用** **strstr** **确认收到了** **\n****（代表整句话发完了），然后再放** **sscanf** **进去咬人，这是绝对不会错位的考场满分逻辑！**

> [!CAUTION]
> **避坑警告：为什么一定要写“擦屁股三连”？**
> DMA 是纯硬件行为。如果不强行打断（Abort）并重新启动，DMA 的指针会一直往后走。由于 `memset` 填满了 `\0`，会导致 `strstr` 函数被骗过，造成“点十几次发送才回复一次”的致命 Bug！

---

## 模块二：AT24C02 (EEPROM) 无脑读写版

> [!TIP]
> **破局思路**
> **绝对不要自己去写 I2C 的底层时序！** 考场的资源数据包里会提供现成的 `i2c_hal.c` 和 `i2c_hal.h`。你只需要把它们拷进工程，然后**死记硬背下面这两个“写信与收信”的函数**。

### 1. 必背：向 EEPROM 写入一个字节（写信）

AT24C02 的器件**写地址**是 `0xA0`。你需要按顺序发送：起始信号 -> 器件地址 -> 内存地址 -> 数据 -> 停止信号。

```c
void EEPROM_Write(uint8_t addr, uint8_t data)
{
    I2CStart();             // 起始信号
    I2CSendByte(0xA0);      // 发器件写地址 (0xA0)
    I2CWaitAck();           // 等待响应

    I2CSendByte(addr);      // 发你要存在哪个位置 (如 0x01)
    I2CWaitAck();

    I2CSendByte(data);      // 发你要存的真实数据
    I2CWaitAck();

    I2CStop();              // 停止信号

    HAL_Delay(5);           // ⚠️ 极其致命：写完必须延时 5ms！EEPROM 内部烧写需要时间！
}
```

### 2. 必背：从 EEPROM 读取一个字节（收信）

读取的过程需要先“假装写”一次地址，告诉芯片你要读哪里，然后再正式开始读。器件**读地址**是 `0xA1`。

```c
uint8_t EEPROM_Read(uint8_t addr)
{
    uint8_t val = 0;

    // 第一步：先假装写，告诉它你要读哪个地址
    I2CStart();
    I2CSendByte(0xA0);      // 发器件写地址 (0xA0)
    I2CWaitAck();
    I2CSendByte(addr);      // 发你要读的位置 (如 0x01)
    I2CWaitAck();

    // 第二步：正式开始读数据
    I2CStart();             // 再次发送起始信号
    I2CSendByte(0xA1);      // 发器件读地址 (0xA1)
    I2CWaitAck();

    val = I2CReceiveByte(); // 接收数据
    I2CSendNotAck();        // ⚠️ 致命规定：读完最后一个字节必须发“非应答(NotAck)”告诉它结束了
    I2CStop();              // 停止信号

    return val;             // 把读到的数据返回
}
```

> [!IMPORTANT]
> **考场终极口诀**
>
> - **串口 DMA**：`strstr` 找指令 -> `Abort` 叫停 -> `memset` 清空 -> `Receive_DMA` 重启！
> - **EEPROM 写**：写完一定要 `HAL_Delay(5)`！
> - **EEPROM 读**：读完一定要 `I2CSendNotAck()`！

---

## 相关笔记

- [I2C 与 AT24C02 EEPROM 掉电保存实战](../03-外设驱动专题/I2C-EEPROM-RTC/01-I2C与AT24C02-EEPROM掉电保存实战.md)
- [串口通信与 DMA 接收应试笔记](../03-外设驱动专题/UART/01-串口通信与DMA接收应试笔记.md)
