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
#include <stdio.h>
#include <avr/io.h>

#define BOOT_TIMEOUT_MS     5000
#define BOOT_TICK_MS        10

int main(void)
{
    SYSTEM_Initialize();

    IO_ADDR1_SetDigitalInput();
    IO_ADDR1_SetPullUp();
    IO_ADDR2_SetDigitalInput();
    IO_ADDR2_SetPullUp();
    IO_ADDR3_SetDigitalInput();
    IO_ADDR3_SetPullUp();

    uint8_t addr_offset = (IO_ADDR1_GetValue() == 0) ? 1 : 0;

    printf("AVR-LA Bootloader v%d.%d\r\n",
           (BOOT_VERSION_VAL >> 4) & 0x0F, BOOT_VERSION_VAL & 0x0F);
    printf("  I2C addr: 0x%02X\r\n", I2C_REG_ADDRESS + addr_offset);

    EEPROM_Write(EEPROM_BOOT_VERSION, BOOT_VERSION_VAL);

    uint8_t boot_flag = EEPROM_Read(EEPROM_BOOT_FLAG);
    printf("  boot flag: 0x%02X\r\n", boot_flag);

    if (boot_flag == BOOT_FLAG_STAY_BOOT)
    {
        printf("  boot flag set — staying in bootloader\r\n");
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
                printf("  app CRC valid — jumping to app\r\n");
                NVM_JumpToApp();
            }
            else
            {
                printf("  app CRC invalid (calc=0x%04X stored=0x%04X)\r\n",
                       calc_crc, stored_crc);
            }
        }
        else
        {
            printf("  no app present (size_pages=0)\r\n");
        }
    }

    printf("  entering bootloader mode\r\n");

    I2C_REG_Initialize(addr_offset);

    while (1)
    {
        BOOT_REG_Process();
    }
}
