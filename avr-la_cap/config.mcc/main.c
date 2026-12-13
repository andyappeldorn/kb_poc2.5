 /*
 * MAIN Generated Driver File
 * 
 * @file main.c
 * 
 * @defgroup main MAIN
 * 
 * @brief This is the generated driver implementation file for the MAIN driver.
 *
 * @version MAIN Driver Version 1.0.2
 *
 * @version Package Version: 3.1.2
*/

/*
� [2026] Microchip Technology Inc. and its subsidiaries.

    Subject to your compliance with these terms, you may use Microchip 
    software and any derivatives exclusively with Microchip products. 
    You are responsible for complying with 3rd party license terms  
    applicable to your use of 3rd party software (including open source  
    software) that may accompany Microchip software. SOFTWARE IS ?AS IS.? 
    NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS 
    SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF NON-INFRINGEMENT,  
    MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT 
    WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE, 
    INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY 
    KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF 
    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE 
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP?S 
    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT 
    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR 
    THIS SOFTWARE.
*/
#include "i2c_registers.h"
#include "mcc_generated_files/system/system.h"
#include "mcc_generated_files/system/pins.h"
#include "mcc_generated_files/i2c_client/twi0.h"
#include <stdio.h>

extern volatile uint8_t measurement_done_touch;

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

    I2C_REG_Initialize(addr_offset);

    printf("AVR-LA I2C diag started\r\n");
    printf("  I2C addr: 0x%02X\r\n", I2C_REG_ADDRESS + addr_offset);
    printf("  TWIROUTEA: 0x%02X\r\n", PORTMUX.TWIROUTEA);
    printf("  TWI0.SCTRLA: 0x%02X\r\n", TWI0.SCTRLA);
    printf("  TWI0.SADDR: 0x%02X\r\n", TWI0.SADDR);
    printf("  TWI0.SSTATUS: 0x%02X\r\n", TWI0.SSTATUS);
    printf("  PC2 PINCTRL: 0x%02X\r\n", PORTC.PIN2CTRL);
    printf("  PC3 PINCTRL: 0x%02X\r\n", PORTC.PIN3CTRL);
    printf("  PORTC.IN: 0x%02X\r\n", VPORTC.IN);

    while (1)
    {
        touch_process();

        if (measurement_done_touch == 1)
        {
            measurement_done_touch = 0;
            I2C_REG_Update();
        }
    }
}
