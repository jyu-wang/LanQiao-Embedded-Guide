/**
 * @file    bsp_key.h
 * @brief   独立按键 B1–B4（PB0/PB1/PB2/PA0）非阻塞状态机扫描，支持短按与长按分流
 */
#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "main.h"

typedef enum {
    KEY_NONE = 0,
    KEY_B1_SHORT,
    KEY_B2_SHORT,
    KEY_B3_SHORT,
    KEY_B4_SHORT,
    KEY_B1_LONG,
    KEY_B2_LONG,
    KEY_B3_LONG,
    KEY_B4_LONG
} Key_Event_t;

/**
 * @brief  每 10ms 调用一次，返回消抖后的短按或长按事件
 * @param  long_ticks 长按判定阈值（以 10ms 为 1 拍；例如 80=0.8s，200=2.0s）
 */
Key_Event_t Key_Scan_Task(uint16_t long_ticks);

#endif
