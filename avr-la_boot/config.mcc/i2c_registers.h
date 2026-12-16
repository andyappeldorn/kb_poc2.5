#ifndef I2C_REGISTERS_H
#define I2C_REGISTERS_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * Configuration
 *============================================================================*/

#define I2C_REG_ADDRESS         0x50

#define BOOT_DEVICE_ID_VAL      0xB1
#define BOOT_VERSION_VAL        0x10    /* v1.0 */

/*============================================================================
 * Register Map
 *============================================================================*/

#define REG_DEVICE_ID           0x00
#define REG_FW_VERSION          0x01
#define REG_BOOT_STATE          0x02    /* 0x00=bootloader, 0x01=application */
#define REG_BOOT_VERSION        0x03
#define REG_APP_VERSION         0x04
#define REG_BOOT_CMD            0x05    /* write command register */
#define REG_BOOT_STATUS         0x06    /* status of last operation */
#define REG_PAGE_ADDR_H         0x07
#define REG_PAGE_ADDR_L         0x08

#define REG_PAGE_DATA           0x10    /* 128-byte page buffer: 0x10..0x8F */
#define REG_PAGE_DATA_END       0x8F
#define BOOT_PAGE_SIZE          128

#define REG_MAP_SIZE            256

#define REG_RW_START            REG_BOOT_CMD
#define REG_RW_END              REG_PAGE_DATA_END

/*============================================================================
 * Boot Commands (written to REG_BOOT_CMD)
 *============================================================================*/

#define BOOT_CMD_NONE           0x00
#define BOOT_CMD_ERASE_APP      0x01
#define BOOT_CMD_WRITE_PAGE     0x02
#define BOOT_CMD_VERIFY_CRC     0x03
#define BOOT_CMD_BOOT_APP       0x04
#define BOOT_CMD_SET_BOOT_FLAG  0x05
#define BOOT_CMD_STORE_META     0x06    /* write CRC + page count to EEPROM from REG_PAGE_ADDR_H/L (CRC) and REG_PAGE_DATA (count) */

/*============================================================================
 * Boot Status (read from REG_BOOT_STATUS)
 *============================================================================*/

#define BOOT_STATUS_IDLE        0x00
#define BOOT_STATUS_BUSY        0x01
#define BOOT_STATUS_OK          0x02
#define BOOT_STATUS_ERR_ERASE   0x10
#define BOOT_STATUS_ERR_WRITE   0x11
#define BOOT_STATUS_ERR_CRC     0x12
#define BOOT_STATUS_ERR_ADDR    0x13

/*============================================================================
 * EEPROM Layout (shared between bootloader and application)
 *============================================================================*/

#define EEPROM_BOOT_VERSION     0
#define EEPROM_APP_VERSION      1
#define EEPROM_BOOT_FLAG        2   /* 0x00=run app, 0xBB=stay in boot */
#define EEPROM_APP_CRC_L        3
#define EEPROM_APP_CRC_H        4
#define EEPROM_APP_SIZE_PAGES   5

#define BOOT_FLAG_RUN_APP       0x00
#define BOOT_FLAG_STAY_BOOT     0xBB

/*============================================================================
 * Public API
 *============================================================================*/

void I2C_REG_Initialize(uint8_t addr_offset);
void BOOT_REG_Process(void);

#ifdef __cplusplus
}
#endif

#endif /* I2C_REGISTERS_H */
