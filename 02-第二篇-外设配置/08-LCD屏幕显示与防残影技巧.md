# 第 8 章：LCD 屏幕显示与防残影技巧

## 本章学习目标

1. 掌握把官方资源包中的 `lcd.c`、`lcd.h`、`fonts.h` 移植到 CubeMX 工程的标准步骤。
2. 熟练使用 `LCD_Init()`、`LCD_Clear()`、`LCD_SetBackColor()`、`LCD_SetTextColor()`、`LCD_DisplayStringLine()` 显示动态变量。
3. 掌握蓝桥杯 LCD 显示四大防扣分铁律：**切屏才清屏、尾补空格防残影、题图行号减 1、缓冲开 32 字节**。

## 前置知识

- [第 6 章：GPIO 输出与 LED 进阶控制](./06-GPIO输出与LED进阶控制.md)
- [第 7 章：GPIO 输入与独立按键驱动](./07-GPIO输入与独立按键驱动.md)

## 为什么比赛需要这个知识

LCD 是评测老师和现场评分肉眼第一眼看到的结果！而且蓝桥杯对 LCD 的排版检查极其严格：第几行写什么、保留几位小数、单位是大写还是小写、切换界面有没有残影，甚至有题目专门要求某一行局部高亮显示。把屏幕写干净、写稳、不闪烁也不抢 LED，就稳稳保住了大半界面显示分。

## 核心概念讲解

### 1. 官方驱动与 10 行坐标体系

CT117E-M4 搭载 2.4 寸 320×240 横屏 TFT-LCD，官方资源包已经帮我们写好了全部底层像素与字库驱动（`lcd.c` / `lcd.h` / `fonts.h`）。我们不用去读懂那几百行寄存器，只要记住屏幕默认字体下刚好是 **10 行（`Line0` ~ `Line9`）、每行最多 20 个英文字符**：

```text
+----------------------------------------+
| Line0  (题图第 1 行)                    |
| Line1  (题图第 2 行，常写界面标题 DATA)  |
| Line2  (题图第 3 行)                    |
| Line3  (题图第 4 行，常写第 1 个数据)    |
| ...                                    |
| Line9  (题图第 10 行)                   |
+----------------------------------------+
 每行宽度：20 个 ASCII 字符（下标 0 ~ 19）
```

![CT117E-M4 彩屏 10 行坐标与 20 字符防残影写法图解](../assets/ch08-lcd/lcd-10-lines-coordinate.png)

> 看图记牢：`Line0–Line9` 每行固定占 `24px` 高度、`20` 个字符宽度，改数字位数变少时必须补空格覆写，不要靠 `LCD_Clear` 暴力刷屏。

> [!CAUTION]
> **必须牢记的四大显示铁律**
> 1. **题图行号减 1**：比赛试题通常从“第 1 行”或“第 2 行”开始标注，而代码里的 `Line0` 才是屏幕第 1 行、`Line1` 是第 2 行！
> 2. **绝对不要在 `LCD_Task()` 里每 100ms 调用 `LCD_Clear(Black)`**：整屏清黑再重画会肉眼可见地疯狂闪烁！正确做法是：**只在 `Key_Task()` 切换大界面时调用一次 `LCD_Clear(Black)`**，平时刷新只直接用 `LCD_DisplayStringLine` 覆盖对应行。
> 3. **字符串末尾必须多补空格**：如果上一拍显示 `"F=10000Hz"`，下一拍变成 `"F=50Hz"`，没有后缀空格盖住末尾的话，屏幕上就会变成 `"F=50Hz0Hz"`（残影）！养成习惯，每条 `sprintf` 格式串末尾都留 4–6 个空格。
> 4. **缓冲区 `lcd_buf` 至少开 22 字节以上（推荐 `char lcd_buf[32];`）**：防止空格数一多发生数组越界。

### 2. 如何实现某一行高亮（如第 16 届省赛选中参数高亮）

很多省赛或国赛题会要求：“当前选中的参数行背景/文字高亮”。方法非常简单：在打印那一行之前调用 `LCD_SetBackColor(Green)`（或题目指定色），打完这一行**立刻恢复** `LCD_SetBackColor(Black)`，否则后面所有行全都会变成绿色背景！

## CubeMX 配置步骤

官方 `lcd.c` 内部直接使用 `GPIOC`、`GPIOB`、`GPIOA` 寄存器操作屏幕引脚，因此 CubeMX 里只需要把全部 LCD 引脚配置为普通 `GPIO_Output`（或者注意不要和其他复用外设弄混）即可：

| 引脚分组 | 引脚列表 | CubeMX 配置 | 备注 |
|---|---|---|---|
| LCD 16 位数据线 | `PC0 ~ PC7`、`PC8 ~ PC15` | `GPIO_Output` | `PC8~PC15` 在第 4 章已设为输出（高电平） |
| LCD 控制线 | `PA8` (RD)、`PB5` (WR)、`PB8` (RS)、`PB9` (CS) | `GPIO_Output` | 保持默认输出配置即可 |

1. **在 CubeMX 芯片视图确认全部 LCD 引脚为绿色 `GPIO_Output`**：先核对顶部 `PB9(CS)、PB8(RS)、PB5(WR)` 以及两侧/底部的 `PC0–PC15`、`PA8(RD)` 均已开启输出（注意 `PB6/PB7` 保持灰色空闲留给第 13 章 I2C）：

![CubeMX LCD 数据线与控制线引脚确认](../assets/ch08-lcd/cubemx-lcd-pinout.png)

2. **移植动作**：将官方资料包里的 `lcd.h`、`fonts.h` 放入工程 `Core/Inc`（或你的 `BSP/Inc`），将 `lcd.c` 放入 `Core/Src` 并添加到 Keil 工程树中，同时确认 `Options for Target -> C/C++ -> Include Paths` 已包含头文件目录：

![Keil 添加官方 lcd.c 并检查头文件路径](../assets/ch08-lcd/keil-add-lcd-driver.png)

> 下一步：按 F7 编译确认 `0 Error(s)`，即可在 `main.c` 中加入下方的 `LCD_Init()` 初始化测试代码。

## 最小可运行代码与示例

下面代码展示了标准 `LCD_Init` 初始化顺序以及带高亮切换的 `LCD_Task`（代码片段，可对照 [`code/stages/stage1_led_key_lcd.c`](../code/stages/stage1_led_key_lcd.c)）：

```c
/* 代码片段 1：main.c 初始化顺序（USER CODE BEGIN 2） */
LED_Disp(0x00);          /* 先锁存灭掉所有 LED */
LCD_Init();              /* 初始化 LCD 控制器 */
LCD_Clear(Black);        /* 清成纯黑底色 */
LCD_SetBackColor(Black); /* 文字背景色设为黑 */
LCD_SetTextColor(White); /* 文字前景色设为白 */
```

```c
/* 代码片段 2：支持多界面、尾部空格防残影与选中行高亮的 LCD_Task */
static char s_lcd_buf[32];

void LCD_Task(void)
{
    if (ui_page == UI_DATA)
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        DATA        ");
        sprintf(s_lcd_buf, "     V=%.2f V       ", (double)volt_r37);
        LCD_DisplayStringLine(Line3, (uint8_t *)s_lcd_buf);
        sprintf(s_lcd_buf, "     F=%lu Hz       ", (unsigned long)freq_hz);
        LCD_DisplayStringLine(Line4, (uint8_t *)s_lcd_buf);
    }
    else
    {
        LCD_DisplayStringLine(Line1, (uint8_t *)"        PARA        ");

        if (edit_idx == 0) LCD_SetBackColor(Green);
        sprintf(s_lcd_buf, "     PH=%d          ", edit_ph);
        LCD_DisplayStringLine(Line3, (uint8_t *)s_lcd_buf);
        LCD_SetBackColor(Black); /* 用完立刻恢复默认黑底，防止污染下一行 */

        if (edit_idx == 1) LCD_SetBackColor(Green);
        sprintf(s_lcd_buf, "     DS=%d          ", edit_ds);
        LCD_DisplayStringLine(Line4, (uint8_t *)s_lcd_buf);
        LCD_SetBackColor(Black);
    }
}
```

## 关键代码逐步拆解

1. **`(uint8_t *)s_lcd_buf` 强转**：官方 `LCD_DisplayStringLine` 的第二个参数签名是 `uint8_t *`，而标准 `sprintf` 用 `char *`，强转成 `(uint8_t *)` 可以消除 Keil 编译器的指针符号性警告。
2. **为什么切屏清屏要放在 `Key_Task()` 按键切界面那一刻，而不是放在 `LCD_Task()` 里？** 因为按键事件只发生一瞬间，放进去保证绝对只清屏 1 次；如果放在 `LCD_Task()` 里忘了清标志，就会变成 100ms 清一次屏，闪到怀疑人生。
3. **验证官方 `lcd.c` 与 LED 是否打架**：如果官方 `lcd.c` 里没有动 `PD2`（正常官方库里只动 `GPIOC` 和 LCD 控制脚），只要你在 `LCD_Init()` 前调用一次 `LED_Disp(0x00)` 确保 `PD2` 为低电平，后续刷屏就完全不会影响 LED。如果发现刷屏时灯微亮，排查 `lcd.c` 是否有老旧版本误操作了 `PD2` 或 CubeMX 里忘了把 `PD2` 初始设为 Low。

## 竞赛应用场景

- 所有省赛、国赛必考模块。
- **第 15 届省赛**：DATA / PARA / RECD 三界面切换，高频显示需要切换单位（如 `>1000Hz` 显示成 `KHz` 保留两位小数），最考验尾部补空格防残影。
- **第 16 届省赛**：选中参数时行背景高亮或反白，用到本节的局部 `LCD_SetBackColor` 恢复技巧。

## 常见错误与调试方法

- **现象 1：屏幕全白或全黑，一个字都不显示。**
  - **排查方法**：1）检查 CubeMX 里 `PC0–PC7`、`PA8`、`PB5`、`PB8`、`PB9` 有没有全设为 `GPIO_Output`；2）检查 `main()` 初始化里是不是漏了 `LCD_Init()` 或漏设 `LCD_SetTextColor(White)`（如果背景和字体同为黑色也看不见字）。
- **现象 2：屏幕显示一半正常，最后几行文字突然偏移或乱码。**
  - **排查方法**：检查传入 `LCD_DisplayStringLine` 的字符串长度是否超过 20 个字符导致自动换行或越界；用 `strlen` 估算一下固定部分加数字的最大宽度，控制在 20 字符以内。

## 独立练习任务

1. 在现有工程中移植官方 `lcd.c` / `lcd.h` / `fonts.h` 并补全 CubeMX LCD 引脚，把仓库 [`code/stages/stage1_led_key_lcd.c`](../code/stages/stage1_led_key_lcd.c) 的逻辑集成到你的工程里：实现 B1 切换 DATA/PARA 界面（单次清屏）、B2/B3 加减参数值、LD1 常亮且 LCD 刷新时完全不干扰 LED。
2. 在 PARA 界面加上“高亮底色”效果：按 B4 切换高亮第 3 行或第 4 行，检查高亮背景是否不会溢出到其他行。
3. （并行客观题热身）刷完 [附录 A6](../05-附录与速查/A6-历届省赛客观题真题解析-13至16届.md) 中“第 13 届省赛客观题”10 道题。

## 本章过关标准

- 能独立完成 `lcd.c`/`lcd.h`/`fonts.h` 移植与 CubeMX 全套 LCD 引脚配置。
- 写出的界面切换既无闪烁也无末尾数字残影，且刷屏过程中 8 颗 LED 绝对稳定不乱闪。

---

**导航**：[上一章：GPIO 输入与独立按键驱动](./07-GPIO输入与独立按键驱动.md) | [返回目录](../README.md) | [下一章：ADC 模拟电压采集——R37 与 R38](./09-ADC模拟电压采集-R37与R38.md)
