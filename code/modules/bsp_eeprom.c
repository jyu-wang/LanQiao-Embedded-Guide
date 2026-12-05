#include "bsp_eeprom.h"
#include "i2c_hal.h"

void EEPROM_Init(void)
{
    I2CInit();
}

void EEPROM_WriteByte(uint8_t addr, uint8_t dat)
{
    I2CStart();
    I2CSendByte(0xA0);
    I2CWaitAck();
    I2CSendByte(addr);
    I2CWaitAck();
    I2CSendByte(dat);
    I2CWaitAck();
    I2CStop();

    /* AT24C02 内部擦写需要约 5ms，写完务必延时 */
    HAL_Delay(5);
}

uint8_t EEPROM_ReadByte(uint8_t addr)
{
    uint8_t dat;

    I2CStart();
    I2CSendByte(0xA0);
    I2CWaitAck();
    I2CSendByte(addr);
    I2CWaitAck();

    I2CStart();
    I2CSendByte(0xA1);
    I2CWaitAck();
    dat = I2CReceiveByte();
    I2CSendNotAck(); /* 单字节读完必须发 NACK */
    I2CStop();

    return dat;
}

void EEPROM_WriteU16(uint8_t addr, uint16_t val)
{
    EEPROM_WriteByte(addr, (uint8_t)(val >> 8));
    EEPROM_WriteByte((uint8_t)(addr + 1), (uint8_t)(val & 0xFF));
}

uint16_t EEPROM_ReadU16(uint8_t addr)
{
    uint16_t hi = EEPROM_ReadByte(addr);
    uint16_t lo = EEPROM_ReadByte((uint8_t)(addr + 1));
    return (uint16_t)((hi << 8) | lo);
}
