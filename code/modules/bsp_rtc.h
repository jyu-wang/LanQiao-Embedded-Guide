/**
 * @file    bsp_rtc.h
 * @brief   RTC 日历读写与日期/时间合法性校验（严格使用 RTC_FORMAT_BIN）
 */
#ifndef __BSP_RTC_H
#define __BSP_RTC_H

#include "main.h"

void    RTC_Set_Time(uint8_t hour, uint8_t min, uint8_t sec);
void    RTC_Set_Date(uint8_t year, uint8_t month, uint8_t date);
void    RTC_Get_DateTime(uint8_t *year, uint8_t *month, uint8_t *date,
                         uint8_t *hour, uint8_t *min, uint8_t *sec);
uint8_t RTC_Time_IsValid(int h, int m, int s);
uint8_t RTC_Date_IsValid(int y, int mon, int d);

#endif
