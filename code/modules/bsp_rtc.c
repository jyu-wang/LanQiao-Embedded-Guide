#include "bsp_rtc.h"

void RTC_Set_Time(uint8_t hour, uint8_t min, uint8_t sec)
{
    RTC_TimeTypeDef sTime = {0};

    sTime.Hours          = hour;
    sTime.Minutes        = min;
    sTime.Seconds        = sec;
    sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    sTime.StoreOperation = RTC_STOREOPERATION_RESET;

    HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
}

void RTC_Set_Date(uint8_t year, uint8_t month, uint8_t date)
{
    RTC_DateTypeDef sDate = {0};

    sDate.Year    = year;
    sDate.Month   = month;
    sDate.Date    = date;
    sDate.WeekDay = RTC_WEEKDAY_MONDAY;

    HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
}

void RTC_Get_DateTime(uint8_t *year, uint8_t *month, uint8_t *date,
                      uint8_t *hour, uint8_t *min, uint8_t *sec)
{
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};

    /* 硬件规定：必须先 GetTime，再 GetDate 才能解锁影子寄存器 */
    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

    if (year)  *year  = sDate.Year;
    if (month) *month = sDate.Month;
    if (date)  *date  = sDate.Date;
    if (hour)  *hour  = sTime.Hours;
    if (min)   *min   = sTime.Minutes;
    if (sec)   *sec   = sTime.Seconds;
}

uint8_t RTC_Time_IsValid(int h, int m, int s)
{
    return (h >= 0 && h <= 23 && m >= 0 && m <= 59 && s >= 0 && s <= 59) ? 1U : 0U;
}

uint8_t RTC_Date_IsValid(int y, int mon, int d)
{
    static const uint8_t mdays[12] = {31U,28U,31U,30U,31U,30U,31U,31U,30U,31U,30U,31U};
    uint8_t max_d;

    if (y < 0 || y > 99 || mon < 1 || mon > 12 || d < 1) return 0U;
    max_d = mdays[mon - 1];
    if (mon == 2 && ((2000 + y) % 4 == 0)) max_d = 29U;
    return (d <= (int)max_d) ? 1U : 0U;
}
