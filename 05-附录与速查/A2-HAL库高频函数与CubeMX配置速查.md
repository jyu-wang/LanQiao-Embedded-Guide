# 附录 A2：HAL 库高频函数与 CubeMX 配置速查

## 一、80MHz 主频下的定时器黄金参数公式

CubeMX 时钟树配置：**HSE = `24` MHz -> HCLK = `80` MHz**。所有定时器预分频统一设为 **`80 - 1`**，获得精确 **`1MHz`（1us/tick）** 计数基准：

| 场景 | Prescaler (PSC) | Counter Period (ARR) | Pulse (CCR) |
|---|---|---|---|
| **PWM 输出** | `80 - 1` | `1000000 / freq - 1` | `(ARR + 1) * duty / 100` |
| **TIM2 输入捕获（32 位）** | `80 - 1` | **`4294967295`** (`0xFFFFFFFFUL`) | — |
| **TIM3 等输入捕获（16 位）** | `80 - 1` | **`65535`** (`0xFFFFUL`) | — |

---

## 二、考场必须准确记忆的 HAL 函数与宏（按优先级分档）

### 第一档：必须背到能直接默写

| 模块 | 核心 API / 宏 | 一句话作用 |
|---|---|---|
| **系统调度** | `HAL_GetTick()` | 获取上电毫秒数，驱动非阻塞时间片 |
| **GPIO** | `HAL_GPIO_WritePin(port, pin, state)` | 写引脚高低电平（`LED_Disp` 核心） |
| | `HAL_GPIO_ReadPin(port, pin)` | 读按键电平（按下为 `GPIO_PIN_RESET`） |
| **串口 DMA** | `fputc(int ch, FILE *f)` + `HAL_UART_Transmit` | 重定向 `printf`（Keil 必勾 `Use MicroLIB`） |
| | `HAL_UART_Receive_DMA(&huart1, buf, size)` | 启动串口 DMA 后台接收 |
| | `HAL_UART_AbortReceive(&huart1)` | **停止当前串口接收**（重启三连第一步，非 `ReceiveAbort`） |
| | `__HAL_DMA_GET_COUNTER(huart1.hdmarx)` | 读 DMA 剩余空位，算已收长度 |
| **输入捕获** | `HAL_TIM_IC_Start_IT(&htimx, TIM_CHANNEL_y)` | 以中断方式启动输入捕获 |
| | `HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)` | 捕获回调（内部分支判断 `HAL_TIM_ACTIVE_CHANNEL_y`） |
| | `HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_y)` | 读当前捕获时刻计数器值 |

### 第二档：强烈建议背熟

| 模块 | 核心 API / 宏 | 一句话作用 |
|---|---|---|
| **PWM** | `HAL_TIM_PWM_Start(&htimx, TIM_CHANNEL_y)` | 启动 PWM 输出（初始化区必调） |
| | `HAL_TIM_PWM_Stop(&htimx, TIM_CHANNEL_y)` | 停止 PWM 输出（如第 16 届国赛限时结束） |
| | `__HAL_TIM_SET_AUTORELOAD(htim, arr)` | 动态改频率（写 `ARR`） |
| | `__HAL_TIM_SET_COMPARE(htim, ch, ccr)` | 动态改占空比（写 `CCR`） |
| **ADC** | `HAL_ADC_Start(&hadcx)` | 启动单次转换 |
| | `HAL_ADC_PollForConversion(&hadcx, 10)` | 等待转换结束 |
| | `HAL_ADC_GetValue(&hadcx)` | 读 12 位结果（`0~4095`） |
| | `HAL_ADC_Stop(&hadcx)` | 停止 ADC |
| **RTC** | `HAL_RTC_SetTime` / `HAL_RTC_SetDate` | 校时写日期（统一传 `RTC_FORMAT_BIN`） |
| | `HAL_RTC_GetTime` + `HAL_RTC_GetDate` | **必须成对先 Time 后 Date 调用** |

### 第三档：考场现查官方资料包即可

- **工程内置 HAL 头文件与芯片手册**：考场忘记结构体名或参数顺序时，直接打开工程树 `Drivers/STM32G4xx_HAL_Driver/Inc/` 下对应外设头文件（如 `stm32g4xx_hal_tim.h`、`stm32g4xx_hal_adc.h`、`stm32g4xx_hal_rtc.h`），或在 Keil 中敲前缀按 `Ctrl + Alt + Space` / 右键 `Go To Definition` 查阅；硬件寄存器与器件地址可翻考场下发的数据手册 PDF。
- **软件 I2C (`i2c_hal.h`)**：`I2CInit()`、`I2CStart()`、`I2CStop()`、`I2CSendByte()`、`I2CReceiveByte()`、`I2CWaitAck()`、`I2CSendNotAck()`。

---

**导航**：[上一篇：附录 A1 硬件引脚与资源冲突速查表](./A1-硬件引脚与资源冲突速查表.md) | [返回目录](../README.md) | [下一篇：附录 A3 考场代码模板速查库](./A3-考场代码模板速查库.md)
