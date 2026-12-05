/**
 * @file    bsp_eeprom.h
 * @brief   基于官方软件 I2C（PB6/PB7）的 AT24C02 EEPROM 掉电存储驱动
 */
#ifndef __BSP_EEPROM_H
#define __BSP_EEPROM_H

#include "main.h"

void     EEPROM_Init(void);
void     EEPROM_WriteByte(uint8_t addr, uint8_t dat);
uint8_t  EEPROM_ReadByte(uint8_t addr);
void     EEPROM_WriteU16(uint8_t addr, uint16_t val);
uint16_t EEPROM_ReadU16(uint8_t addr);

#endif
