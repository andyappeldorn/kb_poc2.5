#include "eeprom.h"
#include <avr/io.h>

uint8_t EEPROM_Read(uint8_t addr)
{
    while (NVMCTRL.STATUS & NVMCTRL_EEBUSY_bm)
        ;
    return *(volatile uint8_t *)(EEPROM_START + addr);
}

void EEPROM_Write(uint8_t addr, uint8_t data)
{
    while (NVMCTRL.STATUS & NVMCTRL_EEBUSY_bm)
        ;
    _PROTECTED_WRITE_SPM(NVMCTRL.CTRLA, NVMCTRL_CMD_NOCMD_gv);

    *(volatile uint8_t *)(EEPROM_START + addr) = data;

    _PROTECTED_WRITE_SPM(NVMCTRL.CTRLA, NVMCTRL_CMD_EEPERW_gv);

    while (NVMCTRL.STATUS & NVMCTRL_EEBUSY_bm)
        ;
}
