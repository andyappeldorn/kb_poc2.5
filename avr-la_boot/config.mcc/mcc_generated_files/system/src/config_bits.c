
/**
 * CONFIGURATION BITS Generated Driver Source File
 * 
 * @file config_bits.c
 * 
 * @ingroup config_bitsdriver
 * 
 * @brief This file contains the API implementation for the Device Configuration Bits driver.
 *
 * @version Driver Version 1.0.5
 *
 * @version Package Version 4.3.1
*/
/*
© [2026] Microchip Technology Inc. and its subsidiaries.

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

#include <avr/io.h>

/**
 * Configures the Fuse bits.
 */
FUSES = 
{
    .BODCFG = ACTIVE_DISABLE_gc //ACTIVE Disabled
            | LVL_BODLEVEL0_gc //LVL 1.65 V
            | SAMPFREQ_128HZ_gc //SAMPFREQ Sampling frequency is 128 Hz
            | SLEEP_DISABLE_gc //SLEEP Disabled
              ,
    .BOOTSIZE = 0x00 //BOOTSIZE 4096 bytes (bootloader section)
              ,
    .CODESIZE = 0x0 //CODESIZE 0x0
              ,
    .OSCCFG = OSCHFFRQ_20M_gc //OSCHFFRQ OSCHF running at 20 MHz
              ,
    .SYSCFG0 = CRCSEL_CRC16_gc //CRCSEL Enable CRC16
            | (0 << FUSE_EESAVE_bp) //EESAVE disabled
            | (0 << FUSE_BOOTROWSAVE_bp) //BOOTROWSAVE disabled
            | (0 << FUSE_CRCBOOT_bp) //CRCBOOT disabled
              ,
    .SYSCFG1 = SUT_64MS_gc //SUT 64 ms
              ,
    .WDTCFG = PERIOD_OFF_gc //PERIOD Off
            | WINDOW_OFF_gc //WINDOW Off
              ,
    .PDICFG = KEY_NOTACT_gc //KEY NOTACT
            | LEVEL_BASIC_gc //LEVEL BASIC
              ,
    .PINCFG = RSTPINCFG_INPUT_gc //RSTPINCFG INPUT
            | UPDIPINCFG_UPDI_gc //UPDIPINCFG UPDI
              ,

};

