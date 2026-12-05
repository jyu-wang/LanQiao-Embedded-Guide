# 第 2 章：开发环境搭建与 CubeMX 初体验

## 本章学习目标

1. 完成 **STM32CubeMX + Keil MDK-ARM + STM32G4 固件包 + DAP-Link** 的基础开发环境准备。
2. 认识蓝桥杯赛场官方资源数据包里有什么文件、怎么在考试中合法借用它们。
3. 记住 Keil 工程中必须勾选的两个关键开关（`Use MicroLIB` 与 `Reset and Run`），彻底避免烧录不运行或串口无输出。

## 前置知识

- [第 1 章：认识 CT117E-M4 开发板与 STM32G431](./01-认识CT117E-M4开发板与STM32G431.md)

## 为什么比赛需要这个知识

蓝桥杯嵌入式比赛在考场电脑上已经预装好软件，但平时自己在宿舍或实验室练习时，最常见的劝退点就是“新建工程编译报错”、“下载器识别不到芯片”、“程序下进去了却得按一下黑键复位才跑”、“`printf` 死活不出东西”。这些问题百分之九十不是代码写错了，而是工程环境和工具链配置漏了一个勾。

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
3. **《嵌入式设计与开发实训指导》电子版**：**附录 B（STM32 常用库函数）** 列出了比赛常考的 HAL 库函数名与参数原型，闭卷考场上忘了参数可以直接打开文档翻查。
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
