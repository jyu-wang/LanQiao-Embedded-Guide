# 图片资源与来源说明（IMAGE-CREDITS）

> 本文件记录 `LanQiao-Embedded-Guide` `v2.5.1` 图文教材升级中 `assets/` 目录下全部 **33 张图片**的来源、对应章节、校准标准、脱敏状态与当前缺失实景清单。  
> 所有实操截图均严格对齐新版教材的唯一入门配置，绝不使用 AI 生成的虚假 CubeMX / Keil / 4T 评测界面，亦不虚构硬件实验照片。

---

## 一、资源总览与规范

- **统一硬件/芯片**：CT117E-M4（V1.1 / V1.2，主控 `STM32G431RBT6` LQFP64）
- **实操软件版本**：STM32CubeMX `6.17.0` + Keil uVision5（MDK-ARM ARMCLANG `V6.24`）
- **官方原理图依据**：`DP2025_ES / CT117E_M4开发板原理图/SCH_CT117E_M4_V1.2.pdf`（4T Tech，2023-08-30，V1.1/V1.2 互为兼容版）
- **隐私脱敏检查**：全部截图与示意图均已裁剪或覆盖本机用户名、Windows 用户目录、编译器绝对用户名路径、竞赛账号、准考证号与 Keil License 信息。
- **版权避让原则**：不收录蓝桥杯历史真题原卷 PDF 截图，亦不收录出版教材样章图片。

---

## 二、已收录图片清单（33 张）

### 1. `assets/ch01-board/`（第 1 章 & 首页总览）

| 文件名 | 对应章节 | 来源与制作方式 | 配置一致性 / 脱敏说明 |
| :--- | :--- | :--- | :--- |
| `board-layout-map.png` | `README.md`、第 1 章 | 基于 `SCH_CT117E_M4_V1.2.pdf` 自行绘制的硬件模块与引脚速查图（非实物摄影图） | 对齐 G431RBT6、24MHz HSE、PA6 PWM、PA15 IC、PB15 ADC 等 |
| `ct117e-schematic-key-circuits.png` | 第 1 章 | 裁剪并标注自官方 `SCH_CT117E_M4_V1.2.pdf` 第 2 页 | 含 LED+74LS573、B1–B4 按键、R37/R38 电位器、R39/R40 NE555 |

### 2. `assets/ch02-setup/`（第 2 章：CubeMX 与 Keil 起步）

| 文件名 | 对应章节 | 来源与制作方式 | 配置一致性 / 脱敏说明 |
| :--- | :--- | :--- | :--- |
| `cubemx-mcu-selector.png` | 第 2 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | 搜索选中 `STM32G431RBT6` (LQFP64) |
| `cubemx-sys-swd.png` | 第 2 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | `SYS -> Debug = Serial Wire`（PA13/PA14 防锁死） |
| `cubemx-project-manager.png` | 第 2 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | `D:\LQ_Project\LanQiao_Demo` + `MDK-ARM`，已裁除个人目录 |
| `cubemx-code-generator.png` | 第 2 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | 勾选独立 `.c/.h` 生成 + `GENERATE CODE` |
| `keil-compiler-version.png` | 第 2 章 | Keil uVision5 实机真截图 + 标注（`v2.5.1` 新增） | `Target -> ARM Compiler` 选型（AC6/AC5）与 `Single Precision` 浮点开启 |
| `keil-use-microlib.png` | 第 2 章 | Keil uVision5 实机真截图 + 标注 | `Target -> Use MicroLIB` 已勾选 |
| `keil-reset-and-run.png` | 第 2 章 | Keil uVision5 实机真截图 + 标注 | `Flash Download -> Reset and Run` 已勾选 |

### 3. `assets/ch04-led/`（第 4 章 & 第 6 章：时钟树与 LED / PD2）

| 文件名 | 对应章节 | 来源与制作方式 | 配置一致性 / 脱敏说明 |
| :--- | :--- | :--- | :--- |
| `led-74hc573-latch-principle.png` | 第 4 章、第 6 章 | `SCH_CT117E_M4_V1.2.pdf` U1 74LS573 原理图裁剪 + 锁存时序图 | `PC8–PC15` 与 `PD2 -> LE` |
| `cubemx-rcc-hse.png` | 第 4 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | `RCC -> HSE = Crystal/Ceramic Resonator`（PF0/PF1） |
| `cubemx-clock-80mhz.png` | 第 4 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | `24MHz HSE -> PLL -> 80MHz HCLK`（注明与部分历史真题 `16MHz HSI` 的区别） |
| `cubemx-led-gpio.png` | 第 4 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | `PC8–PC15` 初始 `High`、`PD2` 初始 `Low` |

### 4. `assets/ch07-key/` ~ `assets/ch15-conflict/`（第 7–15 章外设篇）

| 文件名 | 对应章节 | 来源与制作方式 | 配置一致性 / 脱敏说明 |
| :--- | :--- | :--- | :--- |
| `cubemx-key-gpio-pullup.png` | 第 7 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | `PA0 / PB0 / PB1 / PB2` 设 `GPIO_Input + Pull-up` |
| `key-fsm-debounce.png` | 第 7 章 | 作者自绘非阻塞 10ms 四态按键状态机图 | 覆盖抬手判断与 800ms 即刻触发两种赛场模板 |
| `cubemx-lcd-pinout.png` | 第 8 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | `PC0–PC15` 与 `PA8/PB5/PB8/PB9` 设为 `GPIO_Output` |
| `keil-add-lcd-driver.png` | 第 8 章 | Keil uVision5 实机真截图 + 标注 | 加入 `lcd.c` 与配置 `Include Paths`，无个人路径露出 |
| `lcd-10-lines-coordinate.png` | 第 8 章 | 作者自绘 320×240 10 行×20 字符布局与防残影对比图 | 对齐 `Line0–Line9` 与 20 字符空格补齐 |
| `cubemx-adc2-r37-config.png` | 第 9 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | `ADC2 -> IN15 Single-ended (PB15)` |
| `cubemx-tim3-pwm-config.png` | 第 10 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | `TIM3_CH1 (PA6)`，`PSC=79 / ARR=499 / Pulse=250`（2kHz 50%） |
| `cubemx-tim2-ic-config.png` | 第 11 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | `TIM2_CH1 (PA15)`，`PSC=79 / ARR=4294967295 / Rising Edge` |
| `cubemx-tim2-nvic.png` | 第 11 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | 勾选 `TIM2 global interrupt` |
| `cubemx-usart1-config.png` | 第 12 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | `USART1 Asynchronous 9600-8-N-1`（核对 `PA9/PA10`） |
| `cubemx-usart1-dma-circular.png` | 第 12 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | `DMA Settings -> USART1_RX -> Circular` |
| `keil-add-i2c-driver.png` | 第 13 章 | Keil uVision5 实机真截图 + 标注 | 加入 `i2c_hal.c` 且实测编译 `0 Error(s), 0 Warning(s)`，已涂白编译器路径用户名 |
| `eeprom-at24c02-timing.png` | 第 13 章 | 作者自绘 AT24C02 字节写与随机读时序图 | 强调 `HAL_Delay(5)` 写周期与单字节读末尾 `SendNotAck()` |
| `cubemx-rtc-config.png` | 第 14 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | `LSI 32kHz -> 127/249 + Binary data format` |
| `cubemx-all-peripherals-pinout.png` | 第 15 章 | STM32CubeMX 6.17.0 实机真截图 + 标注 | 全部外设开启无冲突，确认 `PB6/PB7` 保持空闲 |

### 5. `assets/part3-algo/`（第 5 章及第 3 篇逻辑算法核心图）

| 文件名 | 对应章节 | 来源与制作方式 | 说明 |
| :--- | :--- | :--- | :--- |
| `timeslice-5-tasks-timeline.png` | 第 5 章、第 16 章 | 作者自绘 5 任务非阻塞时间片轮询时间轴 | 按 `Key 10ms / LED 20ms / UART 20ms / ADC 50ms / LCD 100ms` 绘制 |
| `edit-para-rollback-flow.png` | 第 17 章 | 作者自绘 `Edit_* -> Check_Para() -> 提交/回滚` 流程图 | 覆盖 11~16 届上下限合法性校验套路 |
| `time-window-comparison.png` | 第 19 章 | 作者自绘 4 类时间窗口模式对比图 | 5 秒锁定、2 秒稳定记录、2 秒报警消抖、3 秒滑动增量 |
| `fsm-final15-final16.png` | 第 20 章 | 作者自绘国赛两大 FSM 转移图 | 15 届国赛 `IDLE/BUSY/WAIT` + 16 届国赛密码锁定状态机 |
| `array-delete-shift.png` | 第 22 章 | 作者自绘定长数组删除前移示意图 | `Pts[i] = Pts[i+1]` 左移补位 + 越界游标保护 |

---

## 三、本轮如实记录的缺失实景照片清单

经排查本机与 Windows 备赛资料目录，以下 4 类实景照片目前**暂无可用原始照片**；为遵循“绝不使用 AI 生成虚假硬件图或界面图”的原则，本版如实留空并在相应步骤采用原理图及软件实机截图替代，后续有真机实拍时可直接补充进 `assets/`：

1. **CT117E-M4 开发板俯视实物标注照片**（当前第 1 章以基于官方原理图绘制的 `board-layout-map.png` 与真原理图裁剪 `ct117e-schematic-key-circuits.png` 替代）。
2. **真机通电运行后的 LCD 彩屏实拍图 & LED 亮灭实拍图**（第 4 章、第 8 章及第 4 篇赛题工程尚未附带相机实拍图）。
3. **4T 线上评测平台实战提交 / 得分界面真实截图**（暂无未脱敏真实评测记录截图）。
4. **串口调试助手真实硬件收发日志截图**（第 12 章已提供 CubeMX 配置实拍图，上位机实收截图留待后续实机补录）。
5. **Keil `Pack Installer` 与 CubeMX `Manage embedded software packages` 在线/本地安装向导截图**（`v2.5.1` 编撰期间远程 ROG 主机离线，依据绝不重装/不伪造界面的原则暂以文字分步操作配合 B 站及图文参考教程替代）。
