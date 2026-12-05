/**
 * @file    bsp_key.h
 * @brief   独立按键 B1–B4（PB0/PB1/PB2/PA0）非阻塞扫描，支持短按、长按与 B3+B4 组合长按
 */
#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "main.h"

/*
 * 返回值约定：
 * 0      -> 无按键
 * 1 ~ 4  -> B1 ~ B4 短按
 * 11 ~ 14-> B1 ~ B4 长按（>= 1s）
 * 34     -> B3 + B4 组合长按（>= 1s）
 */
uint8_t Key_Scan(void);

#endif
