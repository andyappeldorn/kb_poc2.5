/*
 * AVR-LA I2C Bootloader
 *
 * @file main.c
 */

#include "i2c_registers.h"
#include "eeprom.h"
#include "nvm_write.h"
#include "mcc_generated_files/system/system.h"
#include "mcc_generated_files/system/pins.h"
#include "mcc_generated_files/i2c_client/twi0.h"
#include <avr/io.h>

int main(void)
{
    SYSTEM_Initialize();

    /* Disable TWI until I2C_REG_Initialize configures it fully.
     * MCC init enables TWI with interrupts disabled (SCTRLA=0x21),
     * which ACKs addresses but clock-stretches indefinitely. */
    TWI0.SCTRLA = 0;

    IO_ADDR1_SetDigitalInput();
    IO_ADDR1_SetPullUp();
    IO_ADDR2_SetDigitalInput();
    IO_ADDR2_SetPullUp();
    IO_ADDR3_SetDigitalInput();
    IO_ADDR3_SetPullUp();

    uint8_t addr_offset = (IO_ADDR1_GetValue() == 0) ? 1 : 0;

    EEPROM_Write(EEPROM_BOOT_VERSION, BOOT_VERSION_VAL);

    uint8_t boot_flag = EEPROM_Read(EEPROM_BOOT_FLAG);

    if (boot_flag == BOOT_FLAG_STAY_BOOT)
    {
        EEPROM_Write(EEPROM_BOOT_FLAG, BOOT_FLAG_RUN_APP);
    }
    else
    {
        uint8_t size_pages = EEPROM_Read(EEPROM_APP_SIZE_PAGES);
        if (size_pages > 0)
        {
            uint16_t stored_crc = (uint16_t)EEPROM_Read(EEPROM_APP_CRC_L)
                                | ((uint16_t)EEPROM_Read(EEPROM_APP_CRC_H) << 8);
            uint16_t calc_crc = NVM_CalcAppCRC(size_pages);

            if (calc_crc == stored_crc)
            {
                NVM_JumpToApp();
            }
        }
    }

    I2C_REG_Initialize(addr_offset);

    while (1)
    {
        BOOT_REG_Process();
    }
}
