# CT117E-M4 基础起步模板工程（`STM32G431RBT6`）

本目录源自作者备赛期间自建并在 Windows Keil MDK 编译通过（`0 Error(s), 0 Warning(s)`）的 **CT117E-M4 综合基础模板工程（`all_test`）**，适合学完 [第 05 章：建立贯穿全书的基础工程框架](../../01-第一篇-零基础入门/05-建立贯穿全书的基础工程框架.md) 后直接作为日常刷题与真题模拟的起步底板使用。

---

## 工程已预置的硬件与软件模块

| 类别 | 已配置资源 / 文件 | 对应引脚 / 作用说明 |
|---|---|---|
| CubeMX 工程 | [all_test.ioc](./all_test.ioc) | 完整引脚、DMA、RTC、USART1 与时钟配置 |
| Keil 工程 | [all_test.uvprojx](./MDK-ARM/all_test.uvprojx) | ARM MDK 5 工程配置与 [startup_stm32g431xx.s](./MDK-ARM/startup_stm32g431xx.s) |
| LED + 锁存器 | `gpio.c` + [main.c](./Core/Src/main.c) | `PC8–PC15` 与锁存脚 `PD2` |
| 独立按键 | `gpio.c` + [main.c](./Core/Src/main.c) | `PB0`、`PB1`、`PB2`、`PA0` |
| 板载 LCD | [lcd.c](./Core/Src/lcd.c)、[lcd.h](./Core/Src/lcd.h)、[fonts.h](./Core/Src/fonts.h) | CT117E-M4 官方 LCD 驱动，已统一转码为 UTF-8 |
| 软件 I2C | [i2c_hal.c](./Core/Src/i2c_hal.c)、[i2c_hal.h](./Core/Src/i2c_hal.h) | `PB6/PB7` I2C 时序驱动，可用于 AT24C02（`0xA0`/`0xA1`）与 MCP4017（`0x5E`/`0x5F`） |
| 串口 DMA | [usart.c](./Core/Src/usart.c)、[dma.c](./Core/Src/dma.c) | `USART1`（`PA9/PA10`）配合 DMA 不定长接收框架 |
| RTC 时钟 | [rtc.c](./Core/Src/rtc.c) | 实时日历时钟基础初始化 |
| 主循环架构 | [main.c](./Core/Src/main.c) | 内置基于 `HAL_GetTick()` 的按键/LCD/LED/串口/逻辑非阻塞轮询骨架 |

> [!NOTE]
> **关于默认时钟源的提示**
> 本模板的 [all_test.ioc](./all_test.ioc) 当前将系统主频配为 **HSI 80 MHz**（`SYSCLKFreq_VALUE=80000000`）。平时练习与软件逻辑调试完全可用；若赛题涉及精确串口波特率或高精度频率校准，建议在 CubeMX 中切换为 CT117E-M4 V1.2 板载 `24 MHz HSE -> PLL 80 MHz` 后再生成代码。

---

## 本地恢复与开箱编译步骤

为保证仓库轻量，本目录与 `code/past_exams/` 一样，未直接附带体积较大的 ST `Drivers/`（HAL/CMSIS 库）和 Keil 编译缓存。按以下步骤 1 分钟即可在 Windows Keil MDK 5 编译运行：

1. 将你本机任意一份 STM32G431 CubeMX 工程（或官方数据包示例工程）根目录下的 `Drivers/` 文件夹完整复制一份。
2. 粘贴到本模板目录 `code/template/` 下，使其与 `Core/`、`MDK-ARM/` 同级。
3. 双击打开 [all_test.uvprojx](./MDK-ARM/all_test.uvprojx)，按 `F7` 编译即可生成 `.hex` / `.axf` 下载到 CT117E-M4 开发板。
4. 后续也可以配合 [code/modules/](../modules/) 中的 `bsp_*.c`/`bsp_*.h` 按需叠加 ADC、PWM 或输入捕获驱动模块。
