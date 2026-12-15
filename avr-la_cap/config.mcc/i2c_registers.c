#include "i2c_registers.h"
#include "mcc_generated_files/i2c_client/twi0.h"
#include "mcc_generated_files/touch/touch.h"
#include "mcc_generated_files/system/pins.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <string.h>

static void eeprom_wait(void)
{
    while (NVMCTRL.STATUS & NVMCTRL_EEBUSY_bm)
        ;
}

static void eeprom_write_byte(uint8_t addr, uint8_t data)
{
    eeprom_wait();
    _PROTECTED_WRITE_SPM(NVMCTRL.CTRLA, NVMCTRL_CMD_NOCMD_gv);
    *(volatile uint8_t *)(EEPROM_START + addr) = data;
    _PROTECTED_WRITE_SPM(NVMCTRL.CTRLA, NVMCTRL_CMD_EEPERW_gv);
    eeprom_wait();
}

static void enter_bootloader(void)
{
    eeprom_write_byte(EEPROM_BOOT_FLAG, BOOT_FLAG_STAY_BOOT);
    cli();
    _PROTECTED_WRITE(RSTCTRL.SWRR, RSTCTRL_SWRE_bm);
}

/*============================================================================
 * External touch library structures
 *============================================================================*/

extern qtm_touch_key_config_t qtlib_key_configs_set1[];

/*============================================================================
 * Module state
 *============================================================================*/

static volatile uint8_t reg_map[REG_MAP_SIZE];
static volatile uint8_t reg_ptr;
static volatile bool ptr_received;
static volatile bool rw_dirty;

static uint8_t delta_shadow[DEF_NUM_CHANNELS * 2];
static uint8_t threshold_shadow[DEF_NUM_CHANNELS];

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
                    rw_dirty = true;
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

    reg_map[REG_DEVICE_ID]    = I2C_REG_DEVICE_ID_VAL;
    reg_map[REG_FW_VERSION]   = I2C_REG_FW_VERSION_VAL;
    reg_map[REG_NUM_CHANNELS] = DEF_NUM_CHANNELS;

    for (uint8_t i = 0; i < DEF_NUM_CHANNELS; i++)
    {
        threshold_shadow[i] = qtlib_key_configs_set1[i].channel_threshold;
        reg_map[REG_THRESHOLD_BASE + i] = threshold_shadow[i];
    }

    reg_ptr = 0;
    ptr_received = false;
    rw_dirty = false;

    TWI0_CallbackRegister(i2c_reg_callback);

    TWI0.SADDR  = ((I2C_REG_ADDRESS + addr_offset) << 1);
    TWI0.SCTRLA = TWI_DIEN_bm | TWI_APIEN_bm | TWI_PIEN_bm | TWI_ENABLE_bm;

    eeprom_write_byte(EEPROM_APP_VERSION, I2C_REG_FW_VERSION_VAL);
}

/*============================================================================
 * Main-loop update
 *============================================================================*/

void I2C_REG_Update(void)
{
    IO_INT_SetHigh();

    uint16_t signal, reference;
    int16_t  delta;
    uint8_t  state;
    uint8_t  status = 0;

    for (uint8_t i = 0; i < DEF_NUM_CHANNELS; i++)
    {
        signal    = get_sensor_node_signal(i);
        reference = get_sensor_node_reference(i);
        delta     = (int16_t)(signal - reference);
        state     = get_sensor_state(i);

        delta_shadow[i * 2]     = (uint8_t)(delta & 0xFF);
        delta_shadow[i * 2 + 1] = (uint8_t)((delta >> 8) & 0xFF);

        reg_map[REG_SIGNAL_BASE + (i * 2)]     = (uint8_t)(signal & 0xFF);
        reg_map[REG_SIGNAL_BASE + (i * 2) + 1] = (uint8_t)((signal >> 8) & 0xFF);

        reg_map[REG_REFERENCE_BASE + (i * 2)]     = (uint8_t)(reference & 0xFF);
        reg_map[REG_REFERENCE_BASE + (i * 2) + 1] = (uint8_t)((reference >> 8) & 0xFF);

        reg_map[REG_KEY_STATE_BASE + i] = state;

        if (state & 0x80)
        {
            status |= STATUS_ANY_DETECT;
        }
    }

    reg_map[REG_STATUS] = status;

    cli();
    memcpy((void *)&reg_map[REG_DELTA_BASE], delta_shadow, sizeof(delta_shadow));
    sei();

    IO_INT_SetLow();

    if (rw_dirty)
    {
        rw_dirty = false;

        for (uint8_t i = 0; i < DEF_NUM_CHANNELS; i++)
        {
            uint8_t new_thresh = reg_map[REG_THRESHOLD_BASE + i];
            if (new_thresh != threshold_shadow[i])
            {
                threshold_shadow[i] = new_thresh;
                qtlib_key_configs_set1[i].channel_threshold = new_thresh;
            }
        }

        uint32_t recal_bits = (uint32_t)reg_map[REG_RECAL_REQUEST]
                            | ((uint32_t)reg_map[REG_RECAL_REQUEST + 1] << 8)
                            | ((uint32_t)reg_map[REG_RECAL_REQUEST + 2] << 16)
                            | ((uint32_t)reg_map[REG_RECAL_REQUEST + 3] << 24);

        if (recal_bits != 0)
        {
            for (uint8_t i = 0; i < DEF_NUM_CHANNELS; i++)
            {
                if (recal_bits & ((uint32_t)1 << i))
                {
                    calibrate_node(i);
                }
            }
            reg_map[REG_RECAL_REQUEST]     = 0;
            reg_map[REG_RECAL_REQUEST + 1] = 0;
            reg_map[REG_RECAL_REQUEST + 2] = 0;
            reg_map[REG_RECAL_REQUEST + 3] = 0;
        }

        uint8_t boot_cmd = reg_map[REG_BOOT_CMD];
        if (boot_cmd == BOOT_CMD_SET_BOOT_FLAG || boot_cmd == BOOT_CMD_RESET)
        {
            reg_map[REG_BOOT_CMD] = 0;
            enter_bootloader();
        }
    }
}
