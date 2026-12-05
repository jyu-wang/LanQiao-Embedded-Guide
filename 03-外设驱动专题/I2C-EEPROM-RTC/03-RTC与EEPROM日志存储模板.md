# RTC 与 EEPROM 日志存储模板

> [!NOTE]
> **核心结论**
> EEPROM 和 RTC 不是每年都考，但国赛一旦考，现场从零写很慢。你不用背大工程，只背“字节参数保存 + RTC 时间戳 + 最近记录”三件事。

## 1. EEPROM 参数保存/恢复

适合第13届的 X/Y 参数保存。

```c
#define EE_X_ADDR 0
#define EE_Y_ADDR 1

uint8_t para_x = 1;
uint8_t para_y = 1;

void Para_Load(void)
{
    para_x = EEPROM_ReadByte(EE_X_ADDR);
    para_y = EEPROM_ReadByte(EE_Y_ADDR);

    if(para_x < 1 || para_x > 4) para_x = 1;
    if(para_y < 1 || para_y > 4) para_y = 1;
}

void Para_Save(void)
{
    EEPROM_WriteByte(EE_X_ADDR, para_x);
    HAL_Delay(5);
    EEPROM_WriteByte(EE_Y_ADDR, para_y);
    HAL_Delay(5);
}
```

> [!TIP]
> **真正得分点**
> EEPROM 最容易错的不是驱动，而是“边界恢复”。读出来如果是 0xFF，必须给默认值，否则 LCD 会显示奇怪参数。

## 2. RTC 设置时间和日期

适合第16届：`TIME:235950`、`DATE:250615`。

```c
uint8_t Time_IsValid(int h, int m, int s)
{
    return h >= 0 && h < 24 && m >= 0 && m < 60 && s >= 0 && s < 60;
}

uint8_t Date_IsValid(int yy, int mo, int dd)
{
    return yy >= 0 && yy <= 99 && mo >= 1 && mo <= 12 && dd >= 1 && dd <= 31;
}

void RTC_Set_Time(uint8_t h, uint8_t m, uint8_t s)
{
    RTC_TimeTypeDef t = {0};
    t.Hours = h;
    t.Minutes = m;
    t.Seconds = s;
    t.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    t.StoreOperation = RTC_STOREOPERATION_RESET;
    HAL_RTC_SetTime(&hrtc, &t, RTC_FORMAT_BIN);
}

void RTC_Set_Date(uint8_t yy, uint8_t mo, uint8_t dd)
{
    RTC_DateTypeDef d = {0};
    d.Year = yy;
    d.Month = mo;
    d.Date = dd;
    d.WeekDay = RTC_WEEKDAY_MONDAY;
    HAL_RTC_SetDate(&hrtc, &d, RTC_FORMAT_BIN);
}
```

## 3. RTC 读取并格式化显示

注意 HAL RTC 读取顺序一般是先 Time 再 Date，否则日期寄存器可能不同步。

```c
RTC_TimeTypeDef rtc_t;
RTC_DateTypeDef rtc_d;

void RTC_Read(void)
{
    HAL_RTC_GetTime(&hrtc, &rtc_t, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &rtc_d, RTC_FORMAT_BIN);
}

void RTC_Show_Idle(void)
{
    char buf[30];
    RTC_Read();

    sprintf(buf, "    %02d-%02d-%02d", rtc_d.Year, rtc_d.Month, rtc_d.Date);
    LCD_DisplayStringLine(Line6, (uint8_t *)buf);

    sprintf(buf, "    %02d:%02d:%02d", rtc_t.Hours, rtc_t.Minutes, rtc_t.Seconds);
    LCD_DisplayStringLine(Line7, (uint8_t *)buf);
}
```

## 4. 日志结构体：最近一次成功/失败

第16届不是要求你保存很多条，而是显示次数和最近一次记录。这个模板够用。

```c
typedef struct {
    uint8_t valid;
    uint8_t yy, mo, dd;
    uint8_t hh, mi, ss;
    float freq_khz;
} LoginLog;

uint16_t success_num = 0;
uint16_t fail_num = 0;
LoginLog last_success = {0};
LoginLog last_fail = {0};
```

## 5. 写入日志

```c
void Save_Log(LoginLog *log, float freq_khz)
{
    RTC_Read();
    log->valid = 1;
    log->yy = rtc_d.Year;
    log->mo = rtc_d.Month;
    log->dd = rtc_d.Date;
    log->hh = rtc_t.Hours;
    log->mi = rtc_t.Minutes;
    log->ss = rtc_t.Seconds;
    log->freq_khz = freq_khz;
}

void Login_Success(void)
{
    success_num++;
    Save_Log(&last_success, cap_freq / 1000.0f);
    printf("S:%02d%02d%02d%02d%02d%02d", rtc_d.Year, rtc_d.Month, rtc_d.Date, rtc_t.Hours, rtc_t.Minutes, rtc_t.Seconds);
}

void Login_Fail(void)
{
    fail_num++;
    Save_Log(&last_fail, cap_freq / 1000.0f);
    printf("F:%02d%02d%02d%02d%02d%02d", rtc_d.Year, rtc_d.Month, rtc_d.Date, rtc_t.Hours, rtc_t.Minutes, rtc_t.Seconds);
}
```

## 6. 显示 REC 页面

```c
void LCD_Show_REC(void)
{
    char buf[30];

    LCD_DisplayStringLine(Line2, (uint8_t *)"        RECD        ");

    sprintf(buf, "    SN=%d", success_num);
    LCD_DisplayStringLine(Line4, (uint8_t *)buf);

    if(last_success.valid)
        sprintf(buf, "    ST=%.1f@%02d:%02d:%02d", last_success.freq_khz, last_success.hh, last_success.mi, last_success.ss);
    else
        sprintf(buf, "    ST=NA");
    LCD_DisplayStringLine(Line5, (uint8_t *)buf);

    sprintf(buf, "    FN=%d", fail_num);
    LCD_DisplayStringLine(Line6, (uint8_t *)buf);

    if(last_fail.valid)
        sprintf(buf, "    FT=%.1f@%02d:%02d:%02d", last_fail.freq_khz, last_fail.hh, last_fail.mi, last_fail.ss);
    else
        sprintf(buf, "    FT=NA");
    LCD_DisplayStringLine(Line7, (uint8_t *)buf);
}
```

> [!CAUTION]
> **致命避坑**
> 第16届日志不是“按下键就显示个次数”这么简单。成功/失败时要同时更新次数、最近时间、最近频率，还要串口主动上报。

---

## 相关笔记

- [I2C 与 AT24C02 EEPROM 掉电保存实战](./01-I2C与AT24C02-EEPROM掉电保存实战.md)
- [RTC 实时时钟国赛突击笔记](./02-RTC实时时钟国赛突击笔记.md)
