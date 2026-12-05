# 历届真题完整工程源码库（CT117E-M4 / STM32G431RBT6）

本目录收录作者备赛与实战期间实际编写并编译通过的 **7 套蓝桥杯嵌入式真题完整 CubeMX + Keil MDK 工程源码**，涵盖第 14–17 届省赛与第 13/15/16 届国赛。

> [!TIP]
> **推荐刷题顺序**
> 先前往 [4T 评测网（四梯评测网）](https://www.4t.wiki/) 独立阅读题目、从零完成工程并提交自动测评；卡住或通过后，再对照 [第四篇：赛题实战](../../04-第四篇-赛题实战/24-省赛实战-第14届ADC与PWM综合闭环.md) 的拆解与本目录对应完整工程代码进行复盘。官方原题原卷请于 [蓝桥杯大赛官网](https://dasai.lanqiao.cn/) 获取。

---

## 工程清单与教材对应关系

| 届次与类型 | 工程目录 | 核心入口文件 | CubeMX 配置 | Keil 工程文件 | 原机 Keil 编译记录 | 对应教材章节 |
|---|---|---|---|---|---|---|
| 第 14 届省赛 | [14th-provincial/](./14th-provincial/) | [main.c](./14th-provincial/Core/Src/main.c)（530 行） | [Lanqiao14.ioc](./14th-provincial/Lanqiao14.ioc) | [Lanqiao14.uvprojx](./14th-provincial/MDK-ARM/Lanqiao14.uvprojx) | `0 Error(s), 0 Warning(s)` | [第 24 章 · 第 14 届省赛实战](../../04-第四篇-赛题实战/24-省赛实战-第14届ADC与PWM综合闭环.md) |
| 第 15 届省赛 | [15th-provincial/](./15th-provincial/) | [main.c](./15th-provincial/Core/Src/main.c)（542 行） | [Lanqiao15.ioc](./15th-provincial/Lanqiao15.ioc) | [Lanqiao15.uvprojx](./15th-provincial/MDK-ARM/Lanqiao15.uvprojx) | `0 Error(s), 0 Warning(s)` | [第 25 章 · 第 15 届省赛实战](../../04-第四篇-赛题实战/25-省赛实战-第15届双路输入捕获测频.md) |
| 第 16 届省赛 | [16th-provincial/](./16th-provincial/) | [main.c](./16th-provincial/Core/Src/main.c)（589 行） | [Lanqiao6_new.ioc](./16th-provincial/Lanqiao6_new.ioc) | [Lanqiao6_new.uvprojx](./16th-provincial/MDK-ARM/Lanqiao6_new.uvprojx) | `0 Error(s), 0 Warning(s)` | [第 26 章 · 第 16 届省赛实战](../../04-第四篇-赛题实战/26-省赛实战-第16届双路ADC与PWM闭环.md) |
| 第 17 届省赛 | [17th-provincial/](./17th-provincial/) | [main.c](./17th-provincial/Core/Src/main.c)（662 行） | [lanqiao17.ioc](./17th-provincial/lanqiao17.ioc) | [lanqiao17.uvprojx](./17th-provincial/MDK-ARM/lanqiao17.uvprojx) | `0 Error(s), 4 Warning(s)`（见下方说明） | [第 27 章 · 第 17 届省赛实战](../../04-第四篇-赛题实战/27-省赛实战-第17届压力流量与PWM闭环.md) |
| 第 13 届国赛 | [13th-national/](./13th-national/) | [main.c](./13th-national/Core/Src/main.c)（767 行） | [final-13.ioc](./13th-national/final-13.ioc) | [final-13.uvprojx](./13th-national/MDK-ARM/final-13.uvprojx) | `0 Error(s), 0 Warning(s)` | [第 28 章 · 第 13 届国赛实战](../../04-第四篇-赛题实战/28-国赛实战-第13届频率测量与双路电压记录.md) |
| 第 15 届国赛 | [15th-national/](./15th-national/) | [main.c](./15th-national/Core/Src/main.c)（1205 行） | [final-15.ioc](./15th-national/final-15.ioc) | [final-15.uvprojx](./15th-national/MDK-ARM/final-15.uvprojx) | `0 Error(s), 0 Warning(s)` | [第 29 章 · 第 15 届国赛实战](../../04-第四篇-赛题实战/29-国赛实战-第15届串口坐标协议与路径行进.md) |
| 第 16 届国赛 | [16th-national/](./16th-national/) | [main.c](./16th-national/Core/Src/main.c)（1147 行） | [Final16.ioc](./16th-national/Final16.ioc) | [Final16.uvprojx](./16th-national/MDK-ARM/Final16.uvprojx) | `0 Error(s), 0 Warning(s)` | [第 30 章 · 第 16 届国赛实战](../../04-第四篇-赛题实战/30-国赛实战-第16届密码验证与PWM闭环.md) |

---

## 为什么不含 `Drivers/`，以及如何快速恢复编译

为了保持 Git 仓库轻量、便于跨平台阅读和离线分发，本目录对原始 Windows Keil 工程做了精简：**保留全部 `*.ioc`、`Core/Inc/`、`Core/Src/`、`MDK-ARM/*.uvprojx` 与 `MDK-ARM/startup_stm32g431xx.s`**，移除了体积较大的 STM32Cube G4 `Drivers/`（每套约 15–25 MB）、包含本机路径的 `.mxproject`，以及 Keil 编译缓存（`Objects/`、`Listings/`、`*.uvguix.*`、`*.axf`、`*.hex` 等）。

要在你自己的 Windows Keil MDK 5 环境中恢复可编译工程，推荐以下两种方法：

### 推荐方式 A（零改动、最快且最稳妥）

1. 在你电脑上找到任意一份能够正常编译的 CT117E-M4（`STM32G431RBT6`）基础模板工程（或官方数据包自带的 HAL 示例工程）。
2. 将该模板工程根目录下的 `Drivers/` 整个文件夹复制并粘贴到目标真题工程目录下（与 `Core/`、`MDK-ARM/` 同级）。
3. 双击打开 `MDK-ARM/*.uvprojx`，直接按 `F7` 编译即可生成 `.hex`/`.axf` 并下载到开发板。

### 方式 B（通过 STM32CubeMX 查看或重新生成）

1. 使用 STM32CubeMX 打开对应目录下的 `*.ioc` 文件（如 [Lanqiao14.ioc](./14th-provincial/Lanqiao14.ioc)），可以直观核对全套引脚分配、时钟树与外设参数。
2. 点击 `GENERATE CODE` 重新生成 `Drivers/` 后再用 Keil 编译。需要注意：若 `*.ioc` 版本与你本机安装的 STM32CubeG4 FW 包版本不一致，CubeMX 重新生成可能会改动部分外设初始化或 `MDK-ARM` 工程选项，建议优先采用方式 A。

---

## 验证状态与版权边界说明

- **编译验证记录与时钟说明**：上述 7 套工程在上传整理前均于作者 Windows Keil MDK 5（ARM Compiler V5）原工程目录内留有完整构建日志，全部实现 `0 Error(s)`（前 6 套为 `0 Warning(s)`；`17th-provincial` 原日志中的 4 条 `last line of file ends without a newline` 警告已在 `v2.3.0` 为 `led.h`/`led.c`/`key.h`/`key.c` 补齐末尾换行符，未改变代码逻辑）。**关于时钟源的统一说明**：CT117E-M4 V1.2 板载外部晶振为 `24 MHz`（正式考场推荐选用 HSE `24 MHz -> 80 MHz`），而这 7 套真题原 `.ioc` 均实际配置为内部 `HSI 16 MHz -> 80 MHz`（文件内 `HSE_VALUE=8000000` 是 CubeMX 未开启外部晶振时的默认残留值），系统主频同样是 `80 MHz`，所有定时器分频与波特率完全正常。本次纳入仓库时移除了 `Drivers/` 与构建产物，对原先使用 GBK/GB18030 编码及个别乱码注释（`lcd.c` 与 `15th-national/Core/Src/main.c` 节标题注释）的文件统一规范为完整 UTF-8；在当前 macOS 环境未重新运行 Keil 链接或上电烧录。
- **版权与授权边界**：
  - 作者独立编写的应用层与板级业务代码（如 `main.c`、`key.c`/`key.h`、`led.c`/`led.h`）按本仓库 [MIT License](../../LICENSE-CODE) 开源；
  - STM32CubeMX 自动生成的外设初始化框架与启动文件保留 STMicroelectronics 原文件版权声明；
  - 板级 `lcd.c`/`lcd.h`/`fonts.h`、`i2c_hal.c`/`i2c_hal.h` 保留 CT117E-M4 官方资源包原有文件头；
  - 本目录**不包含**任何蓝桥杯官方竞赛真题 PDF 原卷。
