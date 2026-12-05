#include "bsp_eeprom.h"
#include "i2c_hal.h"

void EEPROM_Init(void)
{
    I2CInit();
}

void EEPROM_WriteByte(uint8_t addr, uint8_t dat)
{
    I2CStart();
    I2CSendByte(0xA0U);
    I2CWaitAck();
    I2CSendByte(addr);
    I2CWaitAck();
    I2CSendByte(dat);
    I2CWaitAck();
    I2CStop();

    /* AT24C02 内部擦写周期最长约 5ms，写完必须延时等待 */
    HAL_Delay(5U);
}

uint8_t EEPROM_ReadByte(uint8_t addr)
{
    uint8_t dat;

    I2CStart();
    I2CSendByte(0xA0U);
    I2CWaitAck();
    I2CSendByte(addr);
    I2CWaitAck();

    I2CStart();
    I2CSendByte(0xA1U);
    I2CWaitAck();
    dat = I2CReceiveByte();
    I2CSendNotAck(); /* 单字节读完务必发送 NACK */
    I2CStop();

    return dat;
}

void EEPROM_WriteU16(uint8_t addr, uint16_t val)
{
    EEPROM_WriteByte(addr, (uint8_t)((val >> 8U) & 0xFFU));
    EEPROM_WriteByte((uint8_t)(addr + 1U), (uint8_t)(val & 0xFFU));
}

uint16_t EEPROM_ReadU16(uint8_t addr)
{
    uint16_t hi = EEPROM_ReadByte(addr);
    uint16_t lo = EEPROM_ReadByte((uint8_t)(addr + 1U));
    return (uint16_t)((hi << 8U) | lo);
}
