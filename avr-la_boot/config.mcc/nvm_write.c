#include "nvm_write.h"
#include "i2c_registers.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <string.h>

/*
 * AVR32LA28 flash layout with BOOTSIZE fuse:
 *   BOOTSIZE defines the boot section in units of 512 bytes (256 words).
 *   BOOTSIZE=0x04 → 4 * 512 = 2048 bytes for bootloader (0x0000–0x07FF)
 *   Application starts at 0x0800.
 *   Total flash: 32KB (0x0000–0x7FFF)
 *
 * The BOOTSIZE fuse value must match in both bootloader and application
 * config_bits.c so the linker places code correctly.
 */

#define BOOT_SECTION_SIZE   2048
#define APP_START_ADDR      BOOT_SECTION_SIZE
#define FLASH_END_ADDR      0x8000
#define FLASH_PAGE_SIZE     128

uint16_t NVM_GetAppStartAddr(void)
{
    return APP_START_ADDR;
}

uint16_t NVM_GetAppEndAddr(void)
{
    return FLASH_END_ADDR;
}

bool NVM_IsAppAddress(uint16_t addr)
{
    return (addr >= APP_START_ADDR) && (addr < FLASH_END_ADDR)
        && ((addr & (FLASH_PAGE_SIZE - 1)) == 0);
}

static void nvm_wait_ready(void)
{
    while (NVMCTRL.STATUS & NVMCTRL_FLBUSY_bm)
        ;
}

static void nvm_clear_cmd(void)
{
    _PROTECTED_WRITE_SPM(NVMCTRL.CTRLA, NVMCTRL_CMD_NOCMD_gv);
}

bool NVM_EraseAppSection(void)
{
    cli();

    for (uint16_t addr = APP_START_ADDR; addr < FLASH_END_ADDR; addr += FLASH_PAGE_SIZE)
    {
        nvm_wait_ready();
        nvm_clear_cmd();

        *(volatile uint8_t *)(uint16_t)addr = 0xFF;

        _PROTECTED_WRITE_SPM(NVMCTRL.CTRLA, NVMCTRL_CMD_FLPER_gv);

        nvm_wait_ready();
    }

    sei();

    if (NVMCTRL.STATUS & NVMCTRL_ERROR_gm)
    {
        NVMCTRL.STATUS = NVMCTRL_ERROR_gm;
        return false;
    }
    return true;
}

bool NVM_WritePage(uint16_t addr, const uint8_t *data)
{
    if (!NVM_IsAppAddress(addr))
    {
        return false;
    }

    cli();

    nvm_wait_ready();
    nvm_clear_cmd();

    volatile uint8_t *flash_ptr = (volatile uint8_t *)(uint16_t)addr;
    for (uint8_t i = 0; i < FLASH_PAGE_SIZE; i++)
    {
        flash_ptr[i] = data[i];
    }

    _PROTECTED_WRITE_SPM(NVMCTRL.CTRLA, NVMCTRL_CMD_FLPW_gv);

    nvm_wait_ready();

    sei();

    if (NVMCTRL.STATUS & NVMCTRL_ERROR_gm)
    {
        NVMCTRL.STATUS = NVMCTRL_ERROR_gm;
        return false;
    }

    for (uint8_t i = 0; i < FLASH_PAGE_SIZE; i++)
    {
        if (flash_ptr[i] != data[i])
        {
            return false;
        }
    }

    return true;
}

uint16_t NVM_CalcAppCRC(uint8_t size_pages)
{
    uint16_t crc = 0xFFFF;
    uint16_t len = (uint16_t)size_pages * FLASH_PAGE_SIZE;

    if (len == 0 || (APP_START_ADDR + len) > FLASH_END_ADDR)
    {
        return 0;
    }

    for (uint16_t i = 0; i < len; i++)
    {
        uint8_t byte = *(const volatile uint8_t *)(APP_START_ADDR + i);
        crc ^= (uint16_t)byte;
        for (uint8_t bit = 0; bit < 8; bit++)
        {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc >>= 1;
        }
    }

    return crc;
}

void NVM_JumpToApp(void)
{
    cli();

    TWI0.SCTRLA = 0;

    void (*app_entry)(void) = (void (*)(void))((APP_START_ADDR / 2));
    app_entry();

    __builtin_unreachable();
}
