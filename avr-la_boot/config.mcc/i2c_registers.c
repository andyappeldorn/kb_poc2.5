#include "i2c_registers.h"
#include "nvm_write.h"
#include "eeprom.h"
#include "mcc_generated_files/i2c_client/twi0.h"
#include "mcc_generated_files/system/pins.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <string.h>

/*============================================================================
 * Module state
 *============================================================================*/

static volatile uint8_t reg_map[REG_MAP_SIZE];
static volatile uint8_t reg_ptr;
static volatile bool ptr_received;
static volatile bool cmd_pending;

/*============================================================================
 * I2C Callback (ISR context)
 *============================================================================*/

static bool i2c_reg_callback(i2c_client_transfer_event_t event)
{
    switch (event)
    {
        case I2C_CLIENT_TRANSFER_EVENT_ADDR_MATCH:
            ptr_received = false;
            return true;

        case I2C_CLIENT_TRANSFER_EVENT_RX_READY:
        {
            uint8_t rx_byte = TWI0_ReadByte();
            if (!ptr_received)
            {
                reg_ptr = rx_byte;
                ptr_received = true;
            }
            else
            {
                if (reg_ptr >= REG_RW_START && reg_ptr <= REG_RW_END)
                {
                    reg_map[reg_ptr] = rx_byte;
                    if (reg_ptr == REG_BOOT_CMD && rx_byte != BOOT_CMD_NONE)
                    {
                        cmd_pending = true;
                    }
                }
                reg_ptr++;
            }
            return true;
        }

        case I2C_CLIENT_TRANSFER_EVENT_TX_READY:
            TWI0_WriteByte(reg_map[reg_ptr]);
            reg_ptr++;
            return true;

        case I2C_CLIENT_TRANSFER_EVENT_STOP_BIT_RECEIVED:
            return true;

        case I2C_CLIENT_TRANSFER_EVENT_ERROR:
            ptr_received = false;
            return true;

        default:
            return true;
    }
}

/*============================================================================
 * Initialization
 *============================================================================*/

void I2C_REG_Initialize(uint8_t addr_offset)
{
    IO_INT_SetHigh();
    IO_INT_SetDigitalOutput();

    memset((void *)reg_map, 0, REG_MAP_SIZE);

    reg_map[REG_DEVICE_ID]     = BOOT_DEVICE_ID_VAL;
    reg_map[REG_FW_VERSION]    = BOOT_VERSION_VAL;
    reg_map[REG_BOOT_STATE]    = 0x00;
    reg_map[REG_BOOT_VERSION]  = BOOT_VERSION_VAL;
    reg_map[REG_APP_VERSION]   = EEPROM_Read(EEPROM_APP_VERSION);
    reg_map[REG_BOOT_STATUS]   = BOOT_STATUS_IDLE;

    reg_ptr = 0;
    ptr_received = false;
    cmd_pending = false;

    TWI0_CallbackRegister(i2c_reg_callback);

    TWI0.SADDR  = ((I2C_REG_ADDRESS + addr_offset) << 1);
    TWI0.SCTRLA = TWI_DIEN_bm | TWI_APIEN_bm | TWI_PIEN_bm | TWI_ENABLE_bm;
}

/*============================================================================
 * Command Processing (called from main loop)
 *============================================================================*/

void BOOT_REG_Process(void)
{
    if (!cmd_pending)
    {
        return;
    }

    uint8_t cmd = reg_map[REG_BOOT_CMD];
    reg_map[REG_BOOT_CMD] = BOOT_CMD_NONE;
    cmd_pending = false;
    reg_map[REG_BOOT_STATUS] = BOOT_STATUS_BUSY;

    switch (cmd)
    {
        case BOOT_CMD_ERASE_APP:
        {
            bool ok = NVM_EraseAppSection();
            reg_map[REG_BOOT_STATUS] = ok ? BOOT_STATUS_OK : BOOT_STATUS_ERR_ERASE;
            break;
        }

        case BOOT_CMD_WRITE_PAGE:
        {
            uint16_t addr = ((uint16_t)reg_map[REG_PAGE_ADDR_H] << 8)
                          | reg_map[REG_PAGE_ADDR_L];

            if (!NVM_IsAppAddress(addr))
            {
                reg_map[REG_BOOT_STATUS] = BOOT_STATUS_ERR_ADDR;
                break;
            }

            uint8_t page_buf[BOOT_PAGE_SIZE];
            cli();
            memcpy(page_buf, (const void *)&reg_map[REG_PAGE_DATA], BOOT_PAGE_SIZE);
            sei();

            bool ok = NVM_WritePage(addr, page_buf);
            reg_map[REG_BOOT_STATUS] = ok ? BOOT_STATUS_OK : BOOT_STATUS_ERR_WRITE;
            break;
        }

        case BOOT_CMD_VERIFY_CRC:
        {
            uint8_t size_pages = EEPROM_Read(EEPROM_APP_SIZE_PAGES);
            uint16_t stored_crc = (uint16_t)EEPROM_Read(EEPROM_APP_CRC_L)
                                | ((uint16_t)EEPROM_Read(EEPROM_APP_CRC_H) << 8);
            uint16_t calc_crc = NVM_CalcAppCRC(size_pages);

            if (calc_crc == stored_crc && size_pages > 0)
            {
                reg_map[REG_BOOT_STATUS] = BOOT_STATUS_OK;
            }
            else
            {
                reg_map[REG_BOOT_STATUS] = BOOT_STATUS_ERR_CRC;
            }
            break;
        }

        case BOOT_CMD_SET_BOOT_FLAG:
        {
            EEPROM_Write(EEPROM_BOOT_FLAG, BOOT_FLAG_STAY_BOOT);
            reg_map[REG_BOOT_STATUS] = BOOT_STATUS_OK;
            break;
        }

        case BOOT_CMD_STORE_META:
        {
            uint16_t crc = ((uint16_t)reg_map[REG_PAGE_ADDR_H] << 8)
                         | reg_map[REG_PAGE_ADDR_L];
            uint8_t pages = reg_map[REG_PAGE_DATA];

            EEPROM_Write(EEPROM_APP_CRC_H, (uint8_t)(crc >> 8));
            EEPROM_Write(EEPROM_APP_CRC_L, (uint8_t)(crc & 0xFF));
            EEPROM_Write(EEPROM_APP_SIZE_PAGES, pages);

            reg_map[REG_BOOT_STATUS] = BOOT_STATUS_OK;
            break;
        }

        case BOOT_CMD_BOOT_APP:
        {
            uint8_t size_pages = EEPROM_Read(EEPROM_APP_SIZE_PAGES);
            uint16_t stored_crc = (uint16_t)EEPROM_Read(EEPROM_APP_CRC_L)
                                | ((uint16_t)EEPROM_Read(EEPROM_APP_CRC_H) << 8);
            uint16_t calc_crc = NVM_CalcAppCRC(size_pages);

            if (calc_crc == stored_crc && size_pages > 0)
            {
                EEPROM_Write(EEPROM_BOOT_FLAG, BOOT_FLAG_RUN_APP);
                reg_map[REG_BOOT_STATUS] = BOOT_STATUS_OK;
                NVM_JumpToApp();
            }
            else
            {
                reg_map[REG_BOOT_STATUS] = BOOT_STATUS_ERR_CRC;
            }
            break;
        }

        default:
            reg_map[REG_BOOT_STATUS] = BOOT_STATUS_IDLE;
            break;
    }
}
