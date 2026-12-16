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

/* I2C client address (7-bit). Change per-unit on a shared bus. */
#define I2C_REG_ADDRESS         0x50

/* Device identification */
#define I2C_REG_DEVICE_ID_VAL   0xD1
#define I2C_REG_FW_VERSION_VAL  0x10

/*============================================================================
 * Register Map Addresses
 *============================================================================*/

#define REG_DEVICE_ID           0x00
#define REG_FW_VERSION          0x01
#define REG_NUM_CHANNELS        0x02
#define REG_STATUS              0x03

#define REG_DELTA_BASE          0x10    /* DEF_NUM_CHANNELS x int16_t LE */
#define REG_SIGNAL_BASE         0x48    /* DEF_NUM_CHANNELS x uint16_t LE */
#define REG_REFERENCE_BASE      0x80    /* DEF_NUM_CHANNELS x uint16_t LE */
#define REG_KEY_STATE_BASE      0xB8    /* DEF_NUM_CHANNELS x uint8_t */

#define REG_THRESHOLD_BASE      0xD4    /* DEF_NUM_CHANNELS x uint8_t (RW) */
#define REG_RECAL_REQUEST       0xF0    /* 4 bytes, 32-bit bitmask (RW) */
#define REG_BOOT_CMD            0xF4    /* bootloader command (RW) */

#define REG_MAP_SIZE            256

#define REG_RW_START            REG_THRESHOLD_BASE
#define REG_RW_END              0xF4

/*============================================================================
 * Boot commands (shared with bootloader project)
 *============================================================================*/

#define BOOT_CMD_SET_BOOT_FLAG  0x05
#define BOOT_CMD_STORE_META     0x06
#define BOOT_CMD_RESET          0x07

/*============================================================================
 * EEPROM layout (shared with bootloader project)
 *============================================================================*/

#define EEPROM_BOOT_VERSION     0
#define EEPROM_APP_VERSION      1
#define EEPROM_BOOT_FLAG        2
#define BOOT_FLAG_RUN_APP       0x00
#define BOOT_FLAG_STAY_BOOT     0xBB

/*============================================================================
 * Status register bits
 *============================================================================*/

#define STATUS_ANY_DETECT       0x01

/*============================================================================
 * Public API
 *============================================================================*/

/**
 * @brief Initialize I2C register map driver.
 *        Call AFTER SYSTEM_Initialize().
 * @param addr_offset  Added to I2C_REG_ADDRESS to form the slave address
 *                     (e.g. 0 for base, 1 for offset device on same bus).
 */
void I2C_REG_Initialize(uint8_t addr_offset);

/**
 * @brief Refresh register map from touch library and process host writes.
 *        Call once per measurement cycle.
 */
void I2C_REG_Update(void);

#ifdef __cplusplus
}
#endif

#endif /* I2C_REGISTERS_H */
