# 串口 DMA 与 strtol 变长参数解析

> [!NOTE]
> **核心思想**
> DMA 后台收数据，主循环判断一帧是否收完，收到后用 `strstr` / `sscanf` / `strtol` 解析，处理完重启 DMA 接收。

---

## 一、蓝桥杯串口一般怎么考

蓝桥杯串口题一般不是高速通信，而是短字符串命令解析。常见格式如下：

| 类型 | 示例 | 推荐方法 |
|---|---|---|
| 查询类 | `?`、`#` | `cmd[0]` 判断 |
| 文本指令 | `START`、`STOP` | `strstr` |
| 单参数 | `[1]`、`S=2` | `sscanf` |
| 双参数 | `{10,20}`、`10-20` | `sscanf` |
| 多参数列表 | `(10,20,30,40)` | `strtol` |
| 错误指令 | 格式不对 | 回复 `Error` |

> [!TIP]
> **选型原则**
> 固定格式用 `sscanf`，关键词用 `strstr`，数字数量不固定用 `strtol`。

---

## 二、串口整体流程

```text
UART_Start()
    ↓
开启 DMA 接收
    ↓
DMA 自动把串口数据放入 rx_buf
    ↓
while(1) 里不断调用 UART_Task()
    ↓
判断 DMA 接收长度是否 20ms 不变
    ↓
如果不变，认为一帧收完
    ↓
补 '\0'，变成字符串
    ↓
UART_Parse(rx_buf)
    ↓
printf 回复
    ↓
UART_Restart()
```

核心口诀：**DMA 后台收，长度稳定判帧，解析完重启。**

---

## 三、全局变量

```c
#define RX_SIZE 100

char rx_buf[RX_SIZE];

uint16_t last_len = 0;
uint32_t stable_tick = 0;
```

| 变量 | 作用 |
|---|---|
| `rx_buf` | DMA 接收缓冲区 |
| `last_len` | 上一次检测到的接收长度 |
| `stable_tick` | 长度最后一次变化的时间 |

---

## 四、printf 重定向

```c
int fputc(int ch, FILE *f)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}
```

作用：让 `printf()` 通过 `USART1` 发送出去。例如调用 `printf("Got it\r\n");` 就会从串口发送 `Got it`。

记忆：**`printf` 找 `fputc`，`fputc` 找串口，所以 `printf` 从串口发出去。**

注意：DMA 负责接收，`printf` 负责发送（不是 DMA 发送，只是 DMA 接收）。

---

## 五、UART_Start：第一次启动 DMA 接收

```c
void UART_Start(void)
{
    memset(rx_buf, 0, sizeof(rx_buf));
    last_len = 0;
    stable_tick = HAL_GetTick();

    HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, RX_SIZE);
}
```

这个函数在 `while(1)` 前调用一次：

```c
UART_Start();

while(1)
{
    UART_Task();
}
```

含义：清空缓冲区，让 DMA 开始把 `USART1` 收到的数据搬进 `rx_buf`。

---

## 六、UART_Restart：处理完一帧后重启接收

固定模板如下：

```c
void UART_Restart(void)
{
    HAL_UART_AbortReceive(&huart1);
    memset(rx_buf, 0, sizeof(rx_buf));
    last_len = 0;
    stable_tick = HAL_GetTick();
    HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, RX_SIZE);
}
```

“清理三连”：

```c
HAL_UART_AbortReceive(&huart1);
memset(rx_buf, 0, sizeof(rx_buf));
HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buf, RX_SIZE);
```

对应动作：停止当前接收 -> 清空旧数据 -> 重新开启 DMA 接收。

> [!IMPORTANT]
> **关于 Stop 函数选择**
> `HAL_UART_DMAStop()` 不是绝对错，但比赛模板统一用 `HAL_UART_AbortReceive()`。因为目标是终止当前串口接收任务，而不是泛泛地停止 DMA。

---

## 七、UART_Task：DMA 长度稳定判帧

```c
void UART_Task(void)
{
    uint16_t len;

    len = RX_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx);

    if(len != last_len)
    {
        last_len = len;
        stable_tick = HAL_GetTick();
        return;
    }

    if(len > 0 && HAL_GetTick() - stable_tick >= 20)
    {
        if(len >= RX_SIZE)
            len = RX_SIZE - 1;

        rx_buf[len] = '\0';

        UART_Parse(rx_buf);

        UART_Restart();
    }
}
```

### 1. 已接收长度计算

```c
len = RX_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx);
```

`__HAL_DMA_GET_COUNTER()` 表示 DMA 还剩多少个位置没填，因此 `已收到长度 = 总长度 - DMA剩余长度`。例如 `RX_SIZE = 100`，DMA 剩余 `94`，则 `len = 6`，说明已经收到 6 个字符。

### 2. 为什么判断 `len != last_len`

```c
if(len != last_len)
{
    last_len = len;
    stable_tick = HAL_GetTick();
    return;
}
```

如果接收长度还在变化，说明数据可能还没发完，先刷新时间戳暂不解析。

### 3. 为什么 20ms 不变就解析

```c
if(len > 0 && HAL_GetTick() - stable_tick >= 20)
```

已经收到数据，并且 20ms 内长度没有变化，就认为一帧收完。

优点：不依赖 `\r\n`、不需要串口空闲中断、不需要额外回调函数。即使评测发的是 `?`、`#`、`[2]`、`{10,20}`、`(10,20,30,40)`、`START` 这种无换行命令，也能稳定触发解析。

---

## 八、解析三件套

### 1. `strstr`：判断有没有关键词

适合文本命令：

```c
if(strstr(cmd, "START") != NULL)
{
    printf("System Started\r\n");
}
else if(strstr(cmd, "STOP") != NULL)
{
    printf("System Stopped\r\n");
}
```

在 `cmd` 里面找有没有 `"START"`，找到就返回非空指针，找不到返回 `NULL`。

### 2. `sscanf`：解析固定格式

适合 `[1]`、`{10,20}`、`10-20`、`A:10,B:20` 等固定格式：

```c
int x, y, s;

if(sscanf(cmd, "[%d]", &s) == 1)
{
    printf("Scene=%d\r\n", s);
}
else if(sscanf(cmd, "{%d,%d}", &x, &y) == 2)
{
    printf("Point=%d,%d\r\n", x, y);
}
else if(sscanf(cmd, "%d-%d", &x, &y) == 2)
{
    printf("Data=%d,%d\r\n", x, y);
}
else if(sscanf(cmd, "A:%d,B:%d", &x, &y) == 2)
{
    printf("A=%d,B=%d\r\n", x, y);
}
```

记忆：`sscanf` 返回成功解析出来的变量个数。例如 `sscanf(cmd, "{%d,%d}", &x, &y) == 2` 表示成功从 `{x,y}` 里面提取出了两个整数。

### 3. `strtol`：解析数字数量不固定的列表

适合 `(10,20)`、`(10,20,30,40)`、`(1,2,3,4,5,6)` 等变长列表：

```c
uint8_t Get_Numbers(char *cmd, int *num, uint8_t *cnt, uint8_t max_cnt)
{
    char *p = cmd;
    char *end;

    *cnt = 0;

    while(*p)
    {
        if((*p >= '0' && *p <= '9') || *p == '-')
        {
            int v = strtol(p, &end, 10);

            if(end == p)
                return 0;

            if(*cnt >= max_cnt)
                return 0;

            num[(*cnt)++] = v;
            p = end;
        }
        else
        {
            p++;
        }
    }

    return 1;
}
```

例如输入 `(10,20,30,40)`，解析结果为 `num[0]=10, num[1]=20, num[2]=30, num[3]=40, cnt=4`，之后可以两个一组处理：

```c
for(i = 0; i < cnt; i += 2)
{
    Add_Point(num[i], num[i + 1]);
}
```

---

## 九、UART_Parse 全能模板

```c
void UART_Parse(char *cmd)
{
    int x = 0, y = 0;
    int s = 0;
    int num[20];
    uint8_t cnt = 0;
    uint8_t i;
    char *p;

    /* 去掉末尾换行 */
    p = strchr(cmd, '\r');
    if(p) *p = '\0';

    p = strchr(cmd, '\n');
    if(p) *p = '\0';

    /* 1. 查询状态 */
    if(cmd[0] == '?')
    {
        printf("Status\r\n");
    }

    /* 2. 查询坐标 */
    else if(cmd[0] == '#')
    {
        printf("Position\r\n");
    }

    /* 3. 单参数：[s] */
    else if(cmd[0] == '[')
    {
        if(sscanf(cmd, "[%d]", &s) == 1)
        {
            if(s >= 1 && s <= 4)
            {
                printf("Scene=%d\r\n", s);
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

    /* 4. 双参数：{x,y} */
    else if(cmd[0] == '{')
    {
        if(sscanf(cmd, "{%d,%d}", &x, &y) == 2)
        {
            printf("Delete %d,%d\r\n", x, y);
        }
        else
        {
            printf("Error\r\n");
        }
    }

    /* 5. 多坐标列表：(x,y,x,y,...) */
    else if(cmd[0] == '(')
    {
        if(Get_Numbers(cmd, num, &cnt, 20) == 0)
        {
            printf("Error\r\n");
        }
        else if(cnt == 0 || cnt % 2 != 0)
        {
            printf("Error\r\n");
        }
        else
        {
            for(i = 0; i < cnt; i += 2)
            {
                x = num[i];
                y = num[i + 1];

                /* 这里写题目业务逻辑 */
                /* Add_Point(x, y); */
            }

            printf("Got it\r\n");
        }
    }

    /* 6. 文本指令 START */
    else if(strstr(cmd, "START") != NULL)
    {
        printf("System Started\r\n");
    }

    /* 7. 文本指令 STOP */
    else if(strstr(cmd, "STOP") != NULL)
    {
        printf("System Stopped\r\n");
    }

    /* 8. 横杠格式：10-20 */
    else if(sscanf(cmd, "%d-%d", &x, &y) == 2)
    {
        printf("Data=%d,%d\r\n", x, y);
    }

    /* 9. 冒号格式：A:10,B:20 */
    else if(sscanf(cmd, "A:%d,B:%d", &x, &y) == 2)
    {
        printf("A=%d,B=%d\r\n", x, y);
    }

    /* 10. 其他格式错误 */
    else
    {
        printf("Error\r\n");
    }
}
```

---

## 十、main 里怎么用

```c
int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_DMA_Init();
    MX_USART1_UART_Init();

    UART_Start();

    while (1)
    {
        UART_Task();

        Key_Task();
        LCD_Task();
        LED_Task();
        Logic_Task();
    }
}
```

注意：`UART_Task()` 必须在 `while(1)` 里频繁调用，不要在主循环里写长时间 `HAL_Delay()`。

---

## 十一、考场怎么快速改

### 1. 题目给 `[1]`

```c
else if(cmd[0] == '[')
{
    if(sscanf(cmd, "[%d]", &s) == 1)
    {
        printf("Got it\r\n");
    }
    else
    {
        printf("Error\r\n");
    }
}
```

### 2. 题目给 `{x,y}`

```c
else if(cmd[0] == '{')
{
    if(sscanf(cmd, "{%d,%d}", &x, &y) == 2)
    {
        printf("Got it\r\n");
    }
    else
    {
        printf("Error\r\n");
    }
}
```

### 3. 题目给 `A:10,B:20`

```c
else if(sscanf(cmd, "A:%d,B:%d", &x, &y) == 2)
{
    printf("Got it\r\n");
}
```

### 4. 题目给 `10-20`

```c
else if(sscanf(cmd, "%d-%d", &x, &y) == 2)
{
    printf("Got it\r\n");
}
```

### 5. 题目给 `(10,20,30,40)`

```c
else if(cmd[0] == '(')
{
    if(Get_Numbers(cmd, num, &cnt, 20) && cnt % 2 == 0)
    {
        for(i = 0; i < cnt; i += 2)
        {
            Add_Point(num[i], num[i + 1]);
        }

        printf("Got it\r\n");
    }
    else
    {
        printf("Error\r\n");
    }
}
```

---

## 十二、背诵总结

> [!TIP]
> **串口解析总口诀**
> DMA 后台收，`GET_COUNTER` 算长度；
> 20ms 不变判一帧，补零变字符串；
> 文本 `strstr`，固定 `sscanf`，列表 `strtol`；
> 处理完后，`AbortReceive` + `memset` + `Receive_DMA`。

核心只需背熟 6 个函数：`fputc()`、`UART_Start()`、`UART_Task()`、`UART_Parse()`、`Get_Numbers()`、`UART_Restart()`。

---

## 相关笔记

- [串口通信与 DMA 接收应试笔记](./01-串口通信与DMA接收应试笔记.md)
- [串口不定长协议解析模板](./02-串口不定长协议解析模板.md)
