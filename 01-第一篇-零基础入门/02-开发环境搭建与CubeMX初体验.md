# 第 2 章：开发环境搭建与 CubeMX 初体验

## 本章学习目标

1. 完成 **Keil MDK5（含授权与 AC5/AC6 编译器）、STM32G4xx DFP、STM32CubeMX、STM32CubeG4 HAL 固件包、DAP-Link 驱动与串口助手** 的从零安装配置。
2. 弄清 Keil 芯片支持包与 CubeMX 固件包的区别，以及 AC5 / AC6 编译器对仓库真题工程的兼容处理。
3. 认识蓝桥杯赛场官方资源数据包里有什么文件、怎么在考试中合法借用它们，并记住 Keil 中 `Use MicroLIB` 与 `Reset and Run` 两个关键开关。

## 前置知识

- [第 1 章：认识 CT117E-M4 开发板与 STM32G431](./01-认识CT117E-M4开发板与STM32G431.md)

## 为什么比赛需要这个知识

蓝桥杯嵌入式比赛在考场电脑上已经预装好软件，但平时自己在宿舍或实验室练习时，最常见的劝退点就是“新建工程编译报错”、“下载器识别不到芯片”、“程序下进去了却得按一下黑键复位才跑”、“`printf` 死活不出东西”。这些问题百分之九十不是代码写错了，而是工程环境和工具链配置漏了一个勾。

## 从零开始安装开发环境

如果你拿到一台还没有安装任何嵌入式软件的全新 Windows 电脑，严格按下面 **8 步顺序**安装即可。作者在本教材配套真题工程中实测并稳定通过的版本基线如下：

| 组件 | 作者实测基线版本 | 新手装机建议 |
|---|---|---|
| **Keil MDK5** | MDK-ARM V5（配套 ARMCLANG `V6.24`） | 安装新版 MDK 5.37+ 配合 **Community Edition** 免费非商业授权；路径全英文 |
| **STM32G4xx_DFP** | `1.2.0`（省赛旧工程）/ `2.2.0`（国赛与模板） | 装最新版 `2.x`（若直接打开旧省赛工程可按提示安装 `1.2.0` 或切编译器） |
| **STM32CubeMX** | `6.16.0` / `6.17.0` | 从 ST 官网下载最新版 `6.x` 即可（新版已自带内置 JRE，无需单独配置 Java） |
| **STM32Cube_FW_G4** | `V1.6.2` / `V1.6.3` | 通过 CubeMX 内部包管理器或本地 ZIP 导入安装与当前 CubeMX 匹配的最新版 |

> **精选外部参考教程（可配合实操对照）**
> - **视频首选（B 站手把手演示）**：`Alice_西风` — [《【蓝桥杯】【嵌入式】官方环境配置（2025）》](https://www.bilibili.com/video/BV1LeR2YBE9Z/)（完整演示资源包工具、CubeMX 与 Keil 安装细节）
> - **图文首选（魔乐社区 / CSDN）**：`ZEROTWO_零贰` — [《【蓝桥杯】蓝桥杯嵌入式组实训（一）》](https://modelers.csdn.net/699fa7117bbde9200b99da1b.html)（含 CubeMX 离线固件包与 Keil DFP 离线安装流程）
> - **CubeMX 建工程补充**：阿里云开发者社区 — [《蓝桥杯 STM32G431 使用 STM32CubeMX 创建工程点亮 LED》](https://developer.aliyun.com/article/1460449)

---

### 1. 安装 Keil MDK5

- **软件用途**：负责编写 C 业务代码、调用编译器生成 `.hex/.axf` 可执行文件、连接下载器烧录与单步调试。
- **推荐版本**：`Keil MDK 5.37` 及以上版本（推荐官方最新版）；若希望原生自带经典 AC5 编译器，也常见使用 `5.32`–`5.36`。
- **官方下载**：[Keil MDK 官方下载页](https://www.keil.com/download/product/)（填写学校邮箱或基本信息后下载 `MDK5xx.EXE`）。
- **简明安装步骤**：
  1. 双击安装包，安装目录和 Pack 存放目录**必须全英文、无空格、无中文**（例如 `C:\Keil_v5` 或 `D:\Keil_v5`）。
  2. 填写姓名/邮箱信息（纯英文即可）等待安装完成；若弹出驱动安装提示窗口全部点击允许/安装。
- **注意事项**：绝对不要安装到带中文用户名或桌面目录下，否则后续 `armclang` / `armlink` 调用路径极易报 `cannot open source input file`。
- **参考教程**：[BV1LeR2YBE9Z 视频中 Keil 安装片段](https://www.bilibili.com/video/BV1LeR2YBE9Z/)。

---

### 2. 配置合法授权及所需编译器

- **软件用途**：解锁完整编译代码容量（无 32KB 评估版限制，CT117E-M4 工程接入 LCD/HAL 后极易超过 32KB），并确认项目使用的 ARM 编译器（`AC6` / `AC5`）就绪。
- **推荐方案与官方链接**：学生备赛与非商业学习直接申请 Arm 官方免费正版授权——[Keil MDK Community Edition 官方页面](https://www.keil.arm.com/mdk-community/)（免费注册 Arm 账号，无 32KB 代码大小限制，合法解锁 `Arm Compiler 6`）。
- **简明配置步骤**：
  1. 联网打开 Keil uVision5，点击菜单 `File -> License Management...`，切换到 **`User-Based License`** 选项卡，点击 **`Activate / Deactivate...`**。
  2. 在弹出的 `Arm License Management Utility` 右上角点击 `License Server...`，填入官方社区授权服务器地址 `https://mdk-preview.keil.arm.com` 并点击 `Query`。
  3. 选中列表中的 **`Keil MDK Community`** 点击 `Activate`，按提示登录免费 Arm 账号即完成激活。
  4. 在工程中点击魔术棒 `Options for Target -> Target` 选项卡，查看 `ARM Compiler` 下拉框选型：

![Keil 编译器版本选择（AC6 / AC5）与硬件浮点开关](../assets/ch02-setup/keil-compiler-version.png)

> **关键说明：AC5 与 AC6 对本仓库历届真题工程的兼容规律**
> - **`AC6 (ARMCLANG)`**（新版 Keil 默认自带，`Keil MDK Community` 原生支持）：编译速度快、报错提示清晰。本仓库 **`code/template/` 起步模板** 与 **第 13 / 15 / 16 届国赛真题工程**（`uAC6=1`）默认使用 AC6。
> - **`AC5 (ARMCC)`**：Keil `5.37` 起已不再默认内置，若直接打开老版 CubeMX 生成的工程（例如本仓库 **第 14 / 15 / 16 / 17 届省赛原始真题工程**，`uAC6=0`），新版 Keil 会提示找不到 `Default Compiler Version 5`。
> - **两种解决办法**：① 最推荐做法是点开 `Options for Target -> Target -> ARM Compiler` 直接切到 **`Use default compiler version 6`**（如个别老文件报零散语法警告，用最新版 CubeMX 重新勾选 `MDK-ARM` 生成一次即可）；② 若需原封不动编译 AC5 旧工程，可参考社区教程向 `Keil_v5\ARM\ARMCC` 目录单独补装 AC5 工具链。

---

### 3. 安装 STM32G4xx DFP 芯片支持包

- **软件用途**：向 Keil 提供 `STM32G431RBT6` 的芯片型号列表、寄存器头文件、启动文件与 Flash 烧录算法（`.FLM`）；**不装它，Keil 打开工程就会报错找不到设备且无法点击下载**。
- **推荐版本**：`Keil.STM32G4xx_DFP` `1.2.0`（配套老真题）或 `2.x` 最新版（如 `2.2.0`）。
- **官方下载**：[Keil STM32G4xx_DFP 官方版本页](https://www.keil.arm.com/packs/stm32g4xx_dfp-keil/versions/)。
- **简明安装步骤**：
  - **方法 A（离线包，最快，推荐）**：从上方官网下载或竞赛资料包中找到 `Keil.STM32G4xx_DFP.x.x.x.pack`，**直接双击**即可自动安装到 Keil 的 `Packs` 目录。
  - **方法 B（Keil 内在线安装）**：在 Keil 工具栏点击绿色 `Pack Installer` 图标，待右侧列表刷新完成后，搜索 `STM32G431RBTx` 并点击右侧 `Keil::STM32G4xx_DFP` 的 `Install`。
- **注意事项**：如果安装离线 `.pack` 时弹出提示找不到 Keil 路径，先运行一次 Keil 主程序再双击 `.pack`；若同时需要无警告打开本仓库第 14–17 届省赛 `.uvprojx`，可一并安装 `1.2.0` 或直接切为当前已装版本。
- **参考教程**：[魔乐社区文章「离线安装 G4 芯片包到 Keil5」小节](https://modelers.csdn.net/699fa7117bbde9200b99da1b.html)。

---

### 4. 安装 STM32CubeMX

- **软件用途**：图形化配置引脚复用、外部 24MHz 晶振与 80MHz 时钟树，并一键生成带 `USER CODE` 保护区的 HAL 库工程骨架。
- **推荐版本**：`6.x`（作者实测使用 **`6.16.0` / `6.17.0`**，官网最新版即可）。
- **官方下载**：[ST 官方 STM32CubeMX 页面](https://www.st.com/en/development-tools/stm32cubemx.html)（下载 `en.stm32cubemx-win-v6-xx-x.zip`，登录免费 ST 账号或通过 ST Guest 下载）。
- **简明安装步骤**：解压安装包后以管理员身份运行安装向导，**安装目录必须全程纯英文（如 `C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeMX` 或 `D:\STM32CubeMX`）**，按默认勾选一路下一步完成安装。
- **注意事项**：CubeMX 生成工程和存放仓库的默认用户路径尽量避免中文目录；若在 `Project Manager` 中修改 `Firmware Package` 路径，也要保证纯英文。

---

### 5. 安装 STM32CubeG4 HAL 固件包

- **软件用途**：包含生成初始化代码所需的全部底层驱动源码（`Drivers/STM32G4xx_HAL_Driver`）和芯片模板；CubeMX 根据版本规则从该固件包拷贝代码进你的工程。
- **推荐版本**：与当前 CubeMX 配套的 `STM32Cube FW_G4` 最新版（作者实测使用 **`V1.6.2` / `V1.6.3`**）。
- **官方下载**：[ST 官方 STM32CubeG4 固件包页面](https://www.st.com/en/embedded-software/stm32cubeg4.html)。
- **简明安装步骤**：
  - **方式 A（在线安装，最省心）**：打开 CubeMX，点击菜单 `Help -> Manage embedded software packages`，切到 `STMicroelectronics` 选项卡，展开 **`STM32G4`**，勾选最新版本后点击底部 `Install`。
  - **方式 B（离线本地安装，断网备赛必会）**：如果在官方页或选手包下载了 `stm32cube_fw_g4_vxxx.zip`，同样在 `Manage embedded software packages` 窗口点击左下角 **`From Local...`**，选中该压缩包即可直接导入（**不要提前自己手动解压乱放**，交给 `From Local` 自动解包到仓库目录）。
- **注意事项**：如果本仓库某个 `.ioc`（如 `1.6.2`）比你本地装的版本略旧，CubeMX 打开时会询问 `Migrate`（迁移到新版）或 `Continue`，正常练习选择 `Migrate` 即可兼容；下表把新手最容易混的两个“G4 支持包”一次分清：

| 对比维度 | Keil `STM32G4xx_DFP`（芯片支持包） | CubeMX `STM32CubeG4`（HAL 固件包） |
|---|---|---|
| **谁来使用** | **Keil uVision5** | **STM32CubeMX** |
| **里面有什么** | 芯片型号定义、启动文件 `.s`、芯片头与 Flash 烧录算法 `.FLM` | `STM32G4xx_HAL_Driver` 外设驱动源码与中间件模板 |
| **常见安装包格式** | `.pack`（如 `Keil.STM32G4xx_DFP.2.2.0.pack`） | `.zip`（如 `stm32cube_fw_g4_v163.zip`） |
| **安装入口** | 双击 `.pack` 或 Keil `Pack Installer` | CubeMX `Help -> Manage embedded software packages` |
| **缺少时的典型报错** | Keil 打开找不到芯片、`Device not found`、无法擦写 Flash | CubeMX 点 `GENERATE CODE` 时提示下载/缺失 Firmware Package |

- **参考教程**：[魔乐社区文章「离线安装芯片包到 CubeMX 文件目录下」小节](https://modelers.csdn.net/699fa7117bbde9200b99da1b.html)。

---

### 6. 配置 DAP-Link 下载器与驱动

- **组件用途**：CT117E-M4 开发板通过左上角 USB 口板载了 **CMSIS-DAP（DAP-Link）** 调试与虚拟串口二合一芯片，一根线同时负责烧录调试和串口打印。
- **驱动要求**：Windows 10 / 11 对标准 CMSIS-DAP HID 设备和 USB 虚拟串口均**免驱即插即用**，无需额外买 ST-Link，也无需专门装 CH340（CT117E-M4 板载非 CH340 方案）。
- **简明配置步骤**：
  1. 用一根**确认带数据传输功能**的 USB 线把 CT117E-M4 连上电脑，确认板上电源指示灯亮起。
  2. 右键“此电脑 -> 管理 -> 设备管理器”，确认在`人体学输入设备`下出现 `CMSIS-DAP`（或便携设备/通用串行总线控制器中识别正常），且在`端口 (COM 和 LPT)` 下新增一个 `USB 串行设备 (COMx)`（若有黄色感叹号，换一条 USB 数据线或重插主板背面 USB 口，必要时使用资料包中的串口/DAP 驱动补装）。
  3. 在 Keil 工程中进入 `Options for Target -> Debug`，右上角下拉选择 **`CMSIS-DAP Debugger`**；点旁边 `Settings` 进入后，检查右上角 `SW Device` 列表是否正常读出 **`IDCODE`**（通常为 `0x2BA01477` 或对应内核 ID），并切到 `Flash Download` 确认勾选 `Reset and Run`（具体操作看下文“两个不勾必踩坑的 Keil 开关”）。
- **参考教程**：[BV1LeR2YBE9Z 视频中 CMSIS-DAP 下载验证](https://www.bilibili.com/video/BV1LeR2YBE9Z/) 与 [阿里云文章调试器配置小节](https://developer.aliyun.com/article/1460449)。

---

### 7. 准备官方竞赛资源包及串口助手

- **组件用途**：获取赛题允许合法复制的底层驱动（`lcd.c/h`、`fonts.h`、`i2c_hal.c/h`）、CT117E-M4 官方原理图 PDF，以及调试串口协议必备的上位机助手。
- **官方下载**：前往 [蓝桥杯大赛官网（电子赛）](https://dasai.lanqiao.cn/) 比赛资料与通知栏，下载最新一届嵌入式设计与开发选手官方资源数据包（或向校内集训队老师/同学获取当年统一下发的实训数据包）。
- **准备建议**：
  1. 把官方资源包里的 `lcd` 驱动文件夹、资料包自带驱动与原理图 PDF 解压到**纯英文固定目录**（如 `D:\LanQiao_Refs`），避免每次做题在深层目录里翻找。
  2. 安装一款轻便无捆绑的串口调试助手（可用官方资料包内置串口工具，或常用的 XCOM / SSCOM / VOFA+），设置好与本教材一致的 **`9600` 波特率、8 数据位、无校验、1 停止位**。
- **注意事项**：比赛时务必使用考场发给你的那一版 `lcd.c` 和 `i2c_hal.c`，平时练习不要去改 `lcd.c` 底层函数签名，确保考场直接复用零失误。

---

### 8. 检查环境是否安装成功

在继续阅读下一节新建第一个工程前，逐项勾选下面 4 条确认整个环境已打通：

- [ ] Keil 打开无报错，`File -> License Management` 已激活（如 `Keil MDK Community`），`Pack Installer` 中可见 `STM32G431RBTx`。
- [ ] 打开本仓库 [`code/template/MDK-ARM/all_test.uvprojx`](../code/template/MDK-ARM/all_test.uvprojx) 并按下 `F7` 编译，输出窗口提示 **`0 Error(s)`**。
- [ ] 打开 STM32CubeMX，点击 `ACCESS TO MCU SELECTOR` 能搜出 `STM32G431RBT6`，且在 `Help -> Manage embedded software packages` 中能看到已安装绿色标记的 `STM32CubeG4`。
- [ ] 插上 CT117E-M4 后，设备管理器能看见串口号 `COMx`，且 Keil `Debug -> CMSIS-DAP Debugger -> Settings` 能读出芯片 `SW Device IDCODE`（暂无开发板的同学可先完成前 3 项，再接着学下方 CubeMX 基础流程）。

---

## 核心概念讲解

### 1. 工具链分工：CubeMX 管配置，Keil 管写逻辑

很多零基础同学一开始分不清 CubeMX 和 Keil 分别干什么：

| 工具 | 作用 | 赛场定位 |
|---|---|---|
| **STM32CubeMX** | 图形化点选引脚、配时钟树、开外设与中断，然后一键生成 C 语言初始化框架 | 开局前 10 分钟用它把硬件框架点出来，**千万别手写几百行底层寄存器初始化** |
| **Keil MDK-ARM (uVision5)** | 编写业务逻辑、调用 HAL 库函数、编译工程、通过 DAP-Link 下载并在线调试 | 后续 3 个多小时几乎全在 Keil 里写业务、编译和下载调试 |
| **CMSIS-DAP (DAP-Link)** | 板载 USB 下载与串口二合一调试芯片 | 免驱接入电脑，既管烧录程序又负责把板子的 `USART1` 数据传给电脑串口助手 |

### 2. 赛场官方资源数据包里有什么？

进入蓝桥杯考场后，桌面或指定盘符会提供一个“竞赛资源数据包”，里面一般包含 4 类宝贵资源（平时练真题务必对照官网或校内培训提供的同款资源包）：

1. **参考工程与底层驱动（最重要）**：`lcd.c`、`lcd.h`、`fonts.h`（屏幕显示官方驱动）、`i2c_hal.c`、`i2c_hal.h`（软件模拟 I2C 官方驱动）。比赛规定可以直接拷贝进自己的工程使用。
2. **开发板原理图 PDF**：用来查不常用的引脚或跳线帽连接。
3. **芯片与器件数据手册（PDF）**：如 STM32G431 数据手册 / 参考手册、AT24C02、MCP4017 等器件手册（具体以当年考场下发为准；考场通常**不提供**《嵌入式设计与开发实训指导》电子版，忘了 HAL 函数名或参数时，直接打开工程内的 `Drivers/STM32G4xx_HAL_Driver/Inc/*.h` 头文件或在 Keil 中用 `Ctrl + Alt + 空格` / `Go To Definition` 现场查阅最可靠）。
4. **串口调试助手 / 辅助工具**：用来测试串口收发协议。

### 3. 两个不勾必踩坑的 Keil 开关

CubeMX 每次重新生成代码后，用 Keil 打开工程时一定要第一时间确认下面两项（尤其是自己第一次新建工程时）：

1. **Target ->勾选 `Use MicroLIB`**：只要你在代码里用到了 `printf` 重定向（串口打印调试或答题输出），不勾选微库会导致程序卡死在半主机模式（Semihosting），板子表现为“一运行 `printf` 就死机不动”。

   ![Keil Target 页务必勾选 Use MicroLIB](../assets/ch02-setup/keil-use-microlib.png)

   > 核对点：点击工具栏魔术棒（`Options for Target`）-> 切到 `Target` 选项卡 -> 确认红框处 `Use MicroLIB` 已打勾。

2. **Debug -> Settings -> Flash Download -> 勾选 `Reset and Run`**：不勾选的话，每次点完 `LOAD` 下载程序，程序虽然写进了 Flash 但单片机不会自动复位启动，你必须每次手动按板子上的黑色 `RESET` 键才会生效，非常容易误以为代码没烧进去。

   ![Keil Flash Download 务必勾选 Reset and Run](../assets/ch02-setup/keil-reset-and-run.png)

   > 核对点：进入 `Debug` 选项卡 -> 点右上角 `Settings` -> 切到 `Flash Download` -> 确认 `Reset and Run` 已打勾后再点确定保存。

> [!IMPORTANT]
> **Keil 代码自动补全快捷键**
> 考场不用死背几十个长长的 HAL 函数名。只要写过一次编译，在 Keil 里输入前缀（比如 `HAL_TIM_` 或 `TIM_CHANNEL_`），按下 `Ctrl + Alt + 空格`（或 `Ctrl + Space`）就能弹出补全列表；或者在函数上右键选择 `Go To Definition` 直接看参数定义。

## CubeMX 配置步骤

下面是新建一个合法 `STM32G431RBTx` 工程时的基础设置标准（具体点第一个灯会在第 4 章实战展开）：

1. **芯片选型**：打开 CubeMX -> `ACCESS TO MCU SELECTOR` -> 左上角 `Part Number` 输入并选中 **`STM32G431RBT6`**（封装 `LQFP64`）-> 点击右上角 **`Start Project`**。

   ![CubeMX 芯片选型页面搜索 STM32G431RBT6](../assets/ch02-setup/cubemx-mcu-selector.png)

   > 核对点：确认底部列表选中的是 `STM32G431RBT6`（128KB Flash / 32KB RAM / LQFP64），再进入主界面。

2. **调试接口（防锁死）**：左侧 `System Core` -> 点击 `SYS` -> 右侧 `Mode` 中将 `Debug` 改为 **`Serial Wire`**。

   ![CubeMX System Core SYS 选择 Serial Wire](../assets/ch02-setup/cubemx-sys-swd.png)

   > 核对点：右侧芯片图 `PA13`、`PA14` 变绿并标注为 `SYS_JTMS-SWDIO`、`SYS_JTCK-SWCLK`，这一步完成后再继续配后续外设。

3. **工程管理（Project Manager）**：切到顶部 `Project Manager` -> 先在左侧 `Project` 页填写工程信息，再点 `Code Generator` 生成代码：
   - `Project Name` 与 `Project Location`：**路径与工程名全程使用纯英文、不含空格和中文**（中文路径极易导致 Keil 编译异常或找不到头文件路径）；`Toolchain / IDE` 选择 **`MDK-ARM`**。

   ![CubeMX Project Manager 英文路径与 MDK-ARM 设置](../assets/ch02-setup/cubemx-project-manager.png)

   - 切到左侧 `Code Generator` 选项卡：勾选 **`Generate peripheral initialization as a pair of '.c/.h' files per peripheral`**，让每个外设生成独立的 `.c/.h`，避免 `main.c` 膨胀到上千行；最后点击右上角 **`GENERATE CODE`**。

   ![CubeMX Code Generator 独立文件勾选与生成代码](../assets/ch02-setup/cubemx-code-generator.png)

   > 下一步：代码生成后打开 Keil 工程，立刻对照上方“两个不勾必踩坑的 Keil 开关”检查 `Use MicroLIB` 与 `Reset and Run`。

## 最小可运行代码与示例

CubeMX 生成代码后，你在 `Core/Src/main.c` 中会看到大量如下形式的保护注释区间：

```c
/* 代码片段：CubeMX 自动生成的 USER CODE 保护区间示意 */
/* USER CODE BEGIN Includes */
/* 你的头文件引用必须写在这两行注释之间 */
/* USER CODE END Includes */

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();

  /* USER CODE BEGIN 2 */
  /* 你的外设启动与一次初始化代码写在这里 */
  /* USER CODE END 2 */

  while (1)
  {
    /* USER CODE BEGIN WHILE */
    /* 你的非阻塞时间片任务写在这里 */
    /* USER CODE END WHILE */
  }
}
```

## 关键代码逐步拆解

- **`USER CODE BEGIN ...` / `USER CODE END ...` 铁律**：比赛做到一半如果突然发现需要补开一个定时器或 ADC，你需要回到 CubeMX 勾选外设并再次点击 `GENERATE CODE`。**写在 `BEGIN` 和 `END` 之间的所有代码都会被 CubeMX 完整保留；写在区间外面的代码会被无情清空！** 这是新手重生成工程后代码“神秘消失”的头号原因。
- **`HAL_Init()` 与 `SystemClock_Config()`**：这两句是 HAL 库硬件抽象层与 `80 MHz` 系统时钟树的地基，千万不要删改它们的调用顺序。顺便说明：CT117E-M4 V1.2 板载外部晶振为 **`24 MHz`**，考场推荐用 `HSE 24 MHz -> PLL 80 MHz`；而仓库收录的 `code/template/` 与 7 套历史真题 `.ioc` 原工程采用了 `HSI 16 MHz -> PLL 80 MHz`（`.ioc` 内 `HSE_VALUE=8000000` 为未启用 HSE 时的默认残留参数），两种配法主频同为 `80 MHz`，后续外设公式完全通用。

## 竞赛应用场景

- 所有省赛、国赛的第一步，都是花 5–10 分钟用本套标准把 CubeMX 工程建好、把 `lcd.c`/`i2c_hal.c` 复制进工程目录、配置好 Keil `Use MicroLIB` 与 `Reset and Run` 并点一次空工程编译确认 `0 Error(s), 0 Warning(s)`。

## 常见错误与调试方法

- **现象 1：Keil 提示 `No target connected` 或 `Cannot access target`。**
  - **排查方法**：1）检查 USB 数据线是否插紧到开发板 DAP-Link 口（确保不是只有供电没有数据线的充电线）；2）检查上一次工程是不是忘了在 CubeMX 开 `SYS -> Serial Wire`。若不幸锁死，按住开发板上的 `RESET` 键不要松，在 Keil 点 `LOAD` 下载的瞬间松开 `RESET` 键即可救回。
- **现象 2：CubeMX 里找不到 `STM32G431RBTx` 或生成时提示下载固件包失败。**
  - **排查方法**：提前安装与 CubeMX 版本匹配的 `STM32Cube_FW_G4` 离线固件包（`Help -> Manage embedded software packages`）。考场电脑通常已离线预装好该固件包。
- **现象 3：下载程序后板子无任何反应，按一下复位键才跑。**
  - **排查方法**：进入 Keil `Options for Target -> Debug -> Settings -> Flash Download`，勾选 `Reset and Run`。

## 独立练习任务

1. 在自己电脑上安装并打开 STM32CubeMX 与 Keil MDK-ARM，新建一个纯英文路径的 `STM32G431RBTx` 测试工程，配置 `SYS -> Serial Wire` 并生成代码。
2. 在 Keil 中打开生成的工程，确认 `Target -> Use MicroLIB` 与 `Flash Download -> Reset and Run` 的位置，完成一次空工程编译并确认 `0 Error(s)`。
3. 记住 `USER CODE BEGIN / END` 规则，试着在 `USER CODE BEGIN 2` 中写一行注释后回 CubeMX 重新生成一次代码，验证注释是否被保留。

## 本章过关标准

- 能在纯英文路径下独立使用 CubeMX 生成可编译通过的 Keil 工程，且再次生成代码时不丢失个人代码。
- 养成“新建工程先检查 `Serial Wire`、`Use MicroLIB`、`Reset and Run`”的条件反射。

---

**导航**：[上一章：认识 CT117E-M4 开发板与 STM32G431](./01-认识CT117E-M4开发板与STM32G431.md) | [返回目录](../README.md) | [下一章：嵌入式必备 C 语言基础](./03-嵌入式必备C语言基础.md)
