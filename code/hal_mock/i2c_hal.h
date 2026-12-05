/**
 * @file    i2c_hal.h
 * @brief   仅用于本地离线静态检查的蓝桥杯官方软件 I2C 驱动最小接口桩。
 *          真实工程请使用官方资源包中的 i2c_hal.h / i2c_hal.c。
 */
#ifndef __HAL_MOCK_I2C_HAL_H
#define __HAL_MOCK_I2C_HAL_H

#include <stdint.h>

void    I2CInit(void);
void    I2CStart(void);
void    I2CStop(void);
uint8_t I2CWaitAck(void);
void    I2CSendAck(void);
void    I2CSendNotAck(void);
void    I2CSendByte(uint8_t cSendByte);
uint8_t I2CReceiveByte(void);

#endif
