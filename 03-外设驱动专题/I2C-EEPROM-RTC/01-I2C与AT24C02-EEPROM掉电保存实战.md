# I2C 与 AT24C02 EEPROM 掉电保存实战

> [!NOTE]
> **核心考点定位**
> I2C 在蓝桥杯中 **几乎只用于 AT24C02 EEPROM**
> 典型用途：**掉电保存参数 / 断电不丢数据**
> 目标：配置稳、读写稳、一次写对不返工

---

## 第一阶段｜CubeMX 起手式（防死机命脉）

> [!WARNING]
> **铁律**
> **新建工程后，先完成本阶段，再碰任何功能**

### 1. SYS 与时钟树

- **调试接口**
  - `System Core → SYS → Debug`
  - 选择 `Serial Wire`

- **时钟源**
  - `System Core → RCC → High Speed Clock (HSE)`
  - 选择 `Crystal / Ceramic Resonator`

- **主频**
  - `Clock Configuration`
  - `HCLK = 80 MHz`
  - 回车自动计算倍频

---

### 2. LCD / LED 引脚占位（防冲突）

- **PC0 ~ PC15**
  - 模式：`GPIO_Output`
  - 默认电平：`High`（LED 熄灭）

- **PD2（锁存器）**
  - 模式：`GPIO_Output`
  - 默认电平：`Low`
  - 👉 锁死 LED，防 LCD 刷屏乱闪

- **LCD 控制线**
  - `PA8 / PB5 / PB8 / PB9`
  - 模式：`GPIO_Output`

---

### 3. Keil 烧录与微库配置

- **CubeMX**
  - 勾选 `Generate peripheral initialization as a pair of '.c/.h' files`

- **Keil → Options for Target**
  - Target：勾选 `Use MicroLIB`
  - Debug：`CMSIS-DAP Debugger`
  - Flash Download：勾选 `Reset and Run`

> [!CAUTION]
> **致命点**
> **不勾 MicroLIB，sprintf 直接死机**

---

## 第二阶段｜I2C 策略选择与驱动移植

### 1. 硬件连接（无需 CubeMX 配置）

- EEPROM：**AT24C02**
- 引脚：
  - `PB6 → SCL`
  - `PB7 → SDA`

> [!TIP]
> **竞赛最优解**
> **不用 CubeMX 硬件 I2C**
> 直接使用官方提供的 **软件模拟 I2C**

---

### 2. 官方 I2C 驱动移植

- 从资源包获取：
  - `i2c_hal.c`
  - `i2c_hal.h`
- 放置：
  - `.c → Src`
  - `.h → Inc`
- Keil 中添加 `.c` 文件
- `main.c` 头部引入：
```c
#include "i2c_hal.h"
```

---

## 第三阶段｜AT24C02 读写函数（必须背）

> [!WARNING]
> **关键事实**
> 官方 **不会** 提供 EEPROM 读写封装
> **必须自己手写**

```c
/* USER CODE BEGIN 0 */
#include "i2c_hal.h"

// EEPROM 写 1 字节
void EEPROM_Write(uint8_t addr, uint8_t dat)
{
    I2CStart();
    I2CSendByte(0xA0);   // 写地址
    I2CWaitAck();
    I2CSendByte(addr);   // 内存地址
    I2CWaitAck();
    I2CSendByte(dat);    // 数据
    I2CWaitAck();
    I2CStop();

    // ⚠️ 必须延时，等待物理写入完成
    HAL_Delay(5);
}

// EEPROM 读 1 字节
uint8_t EEPROM_Read(uint8_t addr)
{
    uint8_t dat;

    I2CStart();
    I2CSendByte(0xA0);   // 写地址（定位）
    I2CWaitAck();
    I2CSendByte(addr);
    I2CWaitAck();

    I2CStart();
    I2CSendByte(0xA1);   // 读地址
    I2CWaitAck();
    dat = I2CReceiveByte();
    I2CSendNotAck();
    I2CStop();

    return dat;
}
/* USER CODE END 0 */
```

> [!CAUTION]
> **终极避坑**
> **没有 `HAL_Delay(5)` = 连续写必炸**

---

## 第四阶段｜主逻辑：掉电保存实战模板

> [!NOTE]
> **真题原型**
> **开机次数 / 参数断电不丢**

### 全局变量

```c
#include "lcd.h"
#include <stdio.h>

char lcd_buf[30];       // LCD 缓冲区 >20
uint8_t boot_count = 0;
```

---

### main 初始化逻辑（顺序不能错）

```c
LCD_Init();
LCD_Clear(Black);
LCD_SetBackColor(Black);
LCD_SetTextColor(White);

I2CInit();  // 软件 I2C 初始化

// 掉电保存闭环：先读 → 再改 → 再写
boot_count = EEPROM_Read(0x00);
boot_count++;
EEPROM_Write(0x00, boot_count);
```

---

### while 显示逻辑

```c
LCD_DisplayStringLine(Line1, (uint8_t *)"    EEPROM TEST     ");

sprintf(lcd_buf, "  Boot Count: %d    ", boot_count);
LCD_DisplayStringLine(Line3, (uint8_t *)lcd_buf);

HAL_Delay(100);
```

---

## 进阶｜保存大于 255 的数据（国赛常考）

> [!TIP]
> **核心思想**
> **拆高低字节，占用多个地址**

```c
uint16_t freq = 1000;

// 写
EEPROM_Write(0x10, freq >> 8);
EEPROM_Write(0x11, freq & 0xFF);

// 读
uint8_t high = EEPROM_Read(0x10);
uint8_t low  = EEPROM_Read(0x11);
uint16_t read_freq = (high << 8) | low;
```

---

## 考前速记卡片

> [!IMPORTANT]

- I2C 用软件模拟

- AT24C02：`0xA0 / 0xA1`

- 写完必须 `Delay(5)`

- 上电流程：**读 → 改 → 写**

- 多字节：移位拆分

**照此模板写，EEPROM 模块稳拿分。**

---

## 相关笔记

- [RTC 与 EEPROM 日志存储模板](./03-RTC与EEPROM日志存储模板.md)
- [串口 DMA 与 EEPROM 极简背诵版](../../04-工程框架与代码模板/05-串口DMA与EEPROM考前极简背诵版.md)
