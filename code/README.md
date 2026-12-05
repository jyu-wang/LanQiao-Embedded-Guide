# 统一工程代码库（CT117E-M4 / STM32G431RBT6）

本目录收录《蓝桥杯嵌入式：从零基础到国奖》全书贯穿使用的模块化驱动代码（`modules/`）与四阶段演进示例（`stages/`），配合 STM32CubeMX 生成的 STM32G4 HAL 工程与赛场官方资源包（`lcd.c`、`i2c_hal.c`）使用。

---

## 目录结构

```text
code/
├── README.md                    # 本说明文件与编译验证记录
├── hal_mock/                    # 仅用于离线交叉编译器静态语法检查的最小桩头文件
│   ├── main.h
│   ├── lcd.h
│   └── i2c_hal.h
├── modules/                     # 全书统一外设驱动模块（可直接复制到 Keil 工程 Core/Inc 与 Core/Src）
│   ├── bsp_led.h / bsp_led.c
│   ├── bsp_key.h / bsp_key.c
│   ├── bsp_adc.h / bsp_adc.c
│   ├── bsp_pwm_ic.h / bsp_pwm_ic.c
│   ├── bsp_uart_dma.h / bsp_uart_dma.c
│   ├── bsp_eeprom.h / bsp_eeprom.c
│   └── bsp_rtc.h / bsp_rtc.c
├── stages/                      # 随教材章节递增的 4 个阶段主控逻辑参考
│   ├── stage1_led_key_lcd.c     # 阶段一：LED + 按键 + LCD + 非阻塞时间片（第 4–8 章）
│   ├── stage2_adc_pwm_ic_loop.c # 阶段二：R37 采电压控 PWM + 输入捕获测频闭环（第 9–11 章）
│   ├── stage3_uart_eeprom_rtc.c # 阶段三：串口 DMA 不定长解析 + EEPROM + RTC 日志（第 12–14 章）
│   └── stage4_contest_template.c# 阶段四：五任务竞赛总框架 + Edit/Para + 有限状态机（第 16–22 章）
├── template/                    # CT117E-M4 综合基础起步工程（见 ./template/README.md）
│   ├── README.md                # 预置模块说明与复制 Drivers/ 开箱编译指引
│   ├── all_test.ioc             # CubeMX 基础工程配置（LED/Key/LCD/I2C/USART1 DMA/RTC）
│   ├── Core/                    # 完整外设初始化、官方 LCD/I2C 驱动与五任务主循环骨架
│   └── MDK-ARM/                 # Keil MDK 工程（all_test.uvprojx + 启动文件）
└── past_exams/                  # 7 套作者自写历届真题完整 CubeMX + Keil 工程源码（见 ./past_exams/README.md）
    ├── README.md                # 7 套真题工程目录索引、Drivers/ 恢复编译方法与编译记录
    ├── 14th-provincial/         # 第 14 届省赛（Lanqiao14.ioc + Core + MDK-ARM）
    ├── 15th-provincial/         # 第 15 届省赛（Lanqiao15.ioc + Core + MDK-ARM）
    ├── 16th-provincial/         # 第 16 届省赛（Lanqiao6_new.ioc + Core + MDK-ARM）
    ├── 17th-provincial/         # 第 17 届省赛（lanqiao17.ioc + Core + MDK-ARM）
    ├── 13th-national/           # 第 13 届国赛（final-13.ioc + Core + MDK-ARM）
    ├── 15th-national/           # 第 15 届国赛（final-15.ioc + Core + MDK-ARM）
    └── 16th-national/           # 第 16 届国赛（Final16.ioc + Core + MDK-ARM）
```

> **起步工程与历届真题说明**：刷题起步可直接复用 [综合基础起步模板（`template/`）](./template/README.md)；查看已整理真题源码请进入 [历届真题工程目录（`past_exams/`）](./past_exams/README.md)。

---

## 在 STM32CubeMX + Keil MDK 中的使用方式

1. 使用 STM32CubeMX 为 `STM32G431RBTx` 生成基础工程（详见第 2 章与第 4 章），注意勾选 `Generate peripheral initialization as a pair of '.c/.h' files per peripheral`。
2. 从蓝桥杯官方资源数据包拷贝 `lcd.c`、`lcd.h`、`fonts.h`、`i2c_hal.c`、`i2c_hal.h` 到工程对应目录。
3. 按你当前学到的章节，将 `modules/` 中对应的 `bsp_*.h` 和 `bsp_*.c` 加入 Keil 工程，不要复制 `hal_mock/`（Keil 工程应使用 CubeMX 生成的真实 `main.h` 与官方头文件）。
4. 参考 `stages/` 中对应阶段的主循环组织方式，写入 `Core/Src/main.c` 的 `USER CODE` 保护区。

---

## 编译与硬件验证状态（如实记录）

- **静态编译检查（已执行并全部通过）**：
  1. 使用 `clang` 对全部 11 个 `.c` 文件（`modules/*.c` + `stages/*.c`，基于 `hal_mock/` 桩头文件）执行 C99 严格语法与类型检查：
     ```bash
     clang -std=c99 -Wall -Wextra -Werror -fsyntax-only \
       -I code/hal_mock -I code/modules code/modules/*.c code/stages/*.c
     ```
     检查结果：全部 11 个 `.c` 文件均返回退出码 `0`（0 error, 0 warning）。
  2. 使用 ARM 交叉编译器 `arm-none-eabi-gcc`（`-mcpu=cortex-m4 -mthumb -ffreestanding`，本机环境未安装 newlib C 标准库，故对不依赖 `<stdio.h>`/`<string.h>`/`<stdlib.h>` 的 6 个纯硬件驱动模块 `bsp_led.c`、`bsp_key.c`、`bsp_adc.c`、`bsp_pwm_ic.c`、`bsp_eeprom.c`、`bsp_rtc.c` 进行编译检查）：
     ```bash
     arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -std=c99 -ffreestanding \
       -Wall -Wextra -Werror -fsyntax-only -I code/hal_mock -I code/modules \
       code/modules/bsp_led.c code/modules/bsp_key.c code/modules/bsp_adc.c \
       code/modules/bsp_pwm_ic.c code/modules/bsp_eeprom.c code/modules/bsp_rtc.c
     ```
     检查结果：全部 6 个模块返回退出码 `0`（0 error, 0 warning）。
- **实体开发板验证状态**：
  `code/` 目录下的模块化代码与阶段参考工程**尚未在本轮重构中烧录到实体 CT117E-M4 V1.2 开发板进行上电实测**。各模块的硬件引脚映射（如 `PC8–PC15`、`PD2`、`PB15/ADC2_IN15`、`PB12/ADC1_IN11`、`PA15/TIM2_CH1`、`PB4/TIM3_CH1`、`PB6/PB7`）与驱动时序均依据 CT117E-M4 硬件原理图及作者历届参赛调试验证过的笔记整理。实际参赛练习时，请务必在手头开发板上完成逐模块烧录验证。
