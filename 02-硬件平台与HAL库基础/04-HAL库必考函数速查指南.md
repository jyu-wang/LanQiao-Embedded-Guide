# 蓝桥杯嵌入式 HAL 库必考函数速查指南

官方提供的《嵌入式设计与开发实训指导》电子版文档中，**附录 B（STM32 常用库函数）**包含常用 HAL 库函数速查表。

你只需要在考场上打开这个文档，或者在 Keil 中输入前缀（如 `HAL_GPIO_`）后按下 `Ctrl+Alt+空格`，就能自动补全。

下面梳理比赛中最核心、最常考的 HAL 库函数，以及它们的参数填法和使用场景：

### 一、 去哪里找这些函数？

考场上，打开官方提供的《嵌入式设计与开发实训指导》PDF文档，翻到最后：

- **表 B.3**：GPIO 库函数
- **表 B.4**：USART 库函数
- **表 B.7**：ADC 库函数
- **表 B.8**：TIM 库函数
- **表 B.9**：NVIC 中断库函数

---

### 二、 必考外设 HAL 函数详析

#### 1. GPIO 模块 (引脚读写)

这是点灯、按键扫描的基础，对应《附录B.3》。

- **`HAL_GPIO_WritePin`**
    - **功能**：设置某个引脚输出高电平或低电平。用于控制 LED 亮灭或锁存器。
    - **参数**：`GPIO_TypeDef *GPIOx` (端口，如 `GPIOC`), `uint16_t GPIO_Pin` (引脚，如 `GPIO_PIN_8`), `GPIO_PinState PinState` (状态，`GPIO_PIN_SET` 为高，`GPIO_PIN_RESET` 为低)。
    - **用法示例**：`HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);`
- **`HAL_GPIO_ReadPin`**
    - **功能**：读取某个引脚当前的电平状态。用于独立按键扫描。
    - **参数**：端口 (如 `GPIOB`), 引脚 (如 `GPIO_PIN_0`)。
    - **返回**：`GPIO_PinState`（高电平返回 1，低电平返回 0）。
- **`HAL_GPIO_TogglePin`**
    - **功能**：翻转指定引脚的电平（高变低，低变高）。常用于 LED 闪烁。

#### 2. ADC 模块 (模拟电压采集)

比赛常考读取 R37/R38 电位器电压，对应《附录B.7》。这就是之前说的“打饭三步曲”。

- **`HAL_ADC_Start`**
    - **功能**：启动 ADC 转换。（点菜）
    - **参数**：`ADC_HandleTypeDef *hadc` (ADC句柄指针，如 `&hadc1` 或 `&hadc2`)。
- **`HAL_ADC_PollForConversion`**
    - **功能**：轮询等待转换完成。（等厨师做饭）
    - **参数**：ADC句柄 (如 `&hadc1`), `uint32_t Timeout` (超时时间，一般填 `10` 毫秒)。
- **`HAL_ADC_GetValue`**
    - **功能**：读取转换后的数字量结果。（端菜）
    - **返回**：`uint32_t` 类型的原始数据（12位 ADC 的范围是 0~4095）。拿到后除以 4095 再乘 3.3 就是真实电压。

#### 3. TIM 模块 (定时器、PWM与输入捕获)

省赛拉开分差的压轴核心，对应《附录B.8》。

- **`HAL_TIM_PWM_Start`**
    - **功能**：启动定时器的 PWM 输出波形。通常在 `main` 函数的初始化阶段调用一次即可。
    - **参数**：`TIM_HandleTypeDef *htim` (定时器句柄，如 `&htim2`), `uint32_t Channel` (通道号，如 `TIM_CHANNEL_2`)。
- **`HAL_TIM_IC_Start_IT`** (由 `HAL_TIM_IC_Start` 衍生)
    - **功能**：以中断方式启动输入捕获（测频率必备）。
    - **参数**：定时器句柄 (如 `&htim3`), 通道号 (如 `TIM_CHANNEL_2`)。
- **`HAL_TIM_ReadCapturedValue`**
    - **功能**：读取输入捕获通道抓到的计数值。只能在捕获中断回调函数中使用。
    - **参数**：定时器句柄, 通道号。
    - **返回**：`uint32_t` 类型的计数值。用于计算两次上升沿的时间差来求频率。
- **如何动态改 PWM（无需背，靠理解）**： 改变频率用 `__HAL_TIM_SET_AUTORELOAD(&htim, 值)`，改变占空比用 `__HAL_TIM_SET_COMPARE(&htim, 通道, 值)`。

#### 4. USART 模块 (串口通信)

对应《附录B.4》。

- **`HAL_UART_Transmit`**
    - **功能**：阻塞式发送数据到串口。不过比赛一般重定向 `printf`，很少直接用它。
- **`HAL_UART_Receive_IT`**
    - **功能**：开启串口中断接收。每次收到数据都会进中断。
    - **参数**：`USART_HandleTypeDef *husart` (如 `&huart1`), `uint8_t *pData` (存数据的变量地址), `uint16_t Size` (接收长度，写 1 代表一个字节一个字节收)。

#### 5. SysTick 与系统延时

系统滴答定时器函数，无需 CubeMX 配置自带。

- **`HAL_Delay`**
    - **功能**：毫秒级死循环延时。
    - **参数**：`uint32_t Delay` (延时毫秒数)。
- **`HAL_GetTick`**
    - **功能**：获取系统上电以来的毫秒数。**时间片轮询架构的核心**，用于替代 `HAL_Delay` 实现非阻塞逻辑。

#### 6. 中断相关的回调函数 (Callback)

这些函数不需要你在 `main.c` 里面调用，而是**需要你自己重写（填空）**。当事件发生时，系统会自动跳进去执行。

- **`void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)`**
    - **何时用**：测频率时，捕获到上升沿自动进入。在这个函数里用 `HAL_TIM_ReadCapturedValue` 读数据。
- **`void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)`**
    - **何时用**：串口接收中断开启后，收到数据自动进入。在这个函数里把收到的字符存进数组，并再次调用 `HAL_UART_Receive_IT` 准备下一次接收。

---

### 考场通关秘籍 (终极心法)

1. **遇到不会填的参数怎么办？** 如果在手写 `HAL_TIM_PWM_Start` 时忘了第二个参数怎么填，直接打开 PDF 附录 B.8 查表，表格里明确写了参数类型是 `uint32_t Channel`。然后在 Keil 中输入 `TIM_CHANNEL_` 并按下 `Ctrl+Alt+空格`，列表就会把所有通道弹出来让你选。
2. **句柄参数 (`hadc`, `htim` 等) 从哪来？** 只要你在 CubeMX 里开启了对应外设，CubeMX 就会在代码开头自动生成 `extern TIM_HandleTypeDef htim2;` 这样的变量。你调用函数时，只需要加个取地址符 `&` 传进去即可（比如 `&htim2`）。
3. **I2C 和 SPI 需要背吗？**
    - **I2C**：蓝桥杯考场会提供 `i2c_hal.c` 和 `i2c_hal.h` 底层驱动。你不需要用 `HAL_I2C_` 开头的函数，直接调用赛点提供的 `I2CStart()`, `I2CSendByte()` 即可。
    - **SPI**：如果考到扩展板的 Flash 芯片，你需要使用 `HAL_SPI_TransmitReceive()` 收发数据，在附录 B.5 可以直接查到它的参数格式。

---

## 相关笔记

- [冲刺国奖学习路线与 HAL 函数定位指南](../01-备赛路线与考情分析/01-冲刺国奖学习路线与HAL函数定位指南.md)
- [STM32 终极整合模板](../04-工程框架与代码模板/03-STM32终极整合模板.md)
