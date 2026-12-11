/**
 * USART0 Generated Driver API Header File
 * 
 * @file usart0.h
 * 
 * @defgroup usart0 USART0
 * 
 * @brief This file contains API prototypes and other data types for the USART0 module.
 *
 * @version USART0 Driver Version 1.0.0
 *
 * @version Package Version 1.0.0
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

#ifndef USART0_H
#define USART0_H

/**
  Section: Included Files
 */

#include <stdbool.h>
#include <stdint.h>
#include "../system/system.h"
#include "uart_drv_interface.h"

#ifdef __cplusplus  // Provide C++ Compatibility

    extern "C" {

#endif

/* Normal Mode, Baud register value */
#define USART0_BAUD_RATE(BAUD_RATE) ((20000000UL * 64UL / (16UL * (BAUD_RATE))) + 0.5)

#define TouchUART_interface TouchUART


#define TouchUART_Initialize     USART0_Initialize
#define TouchUART_Deinitialize   USART0_Deinitialize
#define TouchUART_Write          USART0_Write
#define TouchUART_Read           USART0_Read
#define TouchUART_IsRxReady      USART0_IsRxReady
#define TouchUART_IsTxReady      USART0_IsTxReady
#define TouchUART_IsTxDone       USART0_IsTxDone

#define TouchUART_TransmitEnable       USART0_TransmitEnable
#define TouchUART_TransmitDisable      USART0_TransmitDisable
#define TouchUART_TxCollisionDetectionEnable       USART0_TxCollisionDetectionEnable
#define TouchUART_TxCollisionDetectionDisable      USART0_TxCollisionDetectionDisable
#define TouchUART_AutoBaudSet          USART0_AutoBaudSet
#define TouchUART_AutoBaudQuery        USART0_AutoBaudQuery
#define TouchUART_IsAutoBaudDetectError        USART0_IsAutoBaudDetectError
#define TouchUART_AutoBaudDetectErrorReset     USART0_AutoBaudDetectErrorReset
#define TouchUART_BRGCountSet               (NULL)
#define TouchUART_BRGCountGet               (NULL)
#define TouchUART_BaudRateSet               (NULL)
#define TouchUART_BaudRateGet               (NULL)
#define TouchUART_AutoBaudEventEnableGet    (NULL)
#define TouchUART_ErrorGet             USART0_ErrorGet

#define TouchUART_TxCompleteCallbackRegister     (NULL)
#define TouchUART_RxCompleteCallbackRegister      (NULL)
#define TouchUART_FramingErrorCallbackRegister USART0_FramingErrorCallbackRegister
#define TouchUART_OverrunErrorCallbackRegister USART0_OverrunErrorCallbackRegister
#define TouchUART_ParityErrorCallbackRegister  USART0_ParityErrorCallbackRegister
#define TouchUART_TxCollisionCallbackRegister  USART0_TxCollisionCallbackRegister
#define TouchUART_EventCallbackRegister        (NULL)


/**
 @ingroup usart0
 @struct usart0_status_t
 @breif This is an instance of USART0_STATUS for the USART0 module
 */
 /**
 * @misradeviation{@advisory,19.2}
 * The UART error status needs checking the bitfield and accessing the status within the group byte, therefore the use of a union is essential.
 */
 /* cppcheck-suppress misra-c2012-19.2 */
typedef union {
    struct {
        uint8_t perr : 1;     /**<This is a bitfield for the Parity Error status.*/
        uint8_t ferr : 1;     /**<This is a bitfield for the Framing Error status.*/
        uint8_t oerr : 1;     /**<This is a bitfield for the Overrun Error status.*/
        uint8_t reserved : 5; /**<Reserved*/
    };
    size_t status;            /**<Group byte for status errors*/
}usart0_status_t;



/**
 Section: Data Type Definitions
 */

/**
 * @ingroup usart0
 * @brief External object for usart0_interface.
 */
extern const uart_drv_interface_t TouchUART;

/**
 * @ingroup usart0
 * @brief Initializes the USART0 module.
 *        This routine is called only once during system initialization, before calling other APIs.
 * @param None.
 * @return None.
 */
void USART0_Initialize(void);

/**
 * @ingroup usart0
 * @brief Deinitializes the USART0 module.
 * @param None.
 * @return None.
 */
void USART0_Deinitialize(void);

/**
 * @ingroup usart0
 * @brief Enables the USART0 module.     
 * @param None.
 * @return None.
 */
void USART0_Enable(void);

/**
 * @ingroup usart0
 * @brief Disables the USART0 module.
 * @param None.
 * @return None.
 */
void USART0_Disable(void);

/**
 * @ingroup usart0
 * @brief Enables the USART0 transmitter. The module needs to be enabled to send bytes over the TX pin.
 * @param None.
 * @return None.
 */
void USART0_TransmitEnable(void);

/**
 * @ingroup usart0
 * @brief Disables the USART0 transmitter.
 * @param None.
 * @return None.
 */
void USART0_TransmitDisable(void);

/**
 * @ingroup usart0
 * @brief Enables the USART0 receiver. The module needs to be enabled to receive the bytes sent by the RX pin.
 * @param None.
 * @return None.
 */
void USART0_ReceiveEnable(void);

/**
 * @ingroup usart0
 * @brief Disables the USART0 receiver.
 * @param None.
 * @return None.
 */
void USART0_ReceiveDisable(void);

/**
 * @ingroup usart0
 * @brief Enables the USART0 collision detection.
 * @param None.
 * @return None.
 */
void USART0_TxCollisionDetectionEnable(void);

/**
 * @ingroup usart0
 * @brief Disables the USART0 collision detection.
 * @param None.
 * @return None.
 */
void USART0_TxCollisionDetectionDisable(void);




/**
 * @ingroup usart0
 * @brief Enables the USART0 auto-baud detection.
 * @param bool enable
 * @return None.
 */
void USART0_AutoBaudSet(bool enable);

/**
 * @ingroup usart0
 * @brief Reads the USART0 auto-baud detection complete bit.
 * @param None.
 * @return None.
 */
bool USART0_AutoBaudQuery(void);

/**
 * @ingroup usart0
 * @brief Reads the USART0 auto-baud detection error bit.
 * @param None.
 * @return None.
 */
bool USART0_IsAutoBaudDetectError(void);

/**
 * @ingroup usart0
 * @brief Resets the USART0 auto-baud detection error bit.
 * @param None.
 * @return None.
 */
void USART0_AutoBaudDetectErrorReset(void);

/**
 * @ingroup usart0
 * @brief Checks if the USART0 receiver has received data and is ready to be read.
 * @param None.
 * @retval True - USART0 receiver FIFO has a datum
 * @retval False - USART0 receiver FIFO is empty
 */
bool USART0_IsRxReady(void);

/**
 * @ingroup usart0
 * @brief Checks if the USART0 transmitter is ready to accept a Data byte.
 * @param None.
 * @retval True - USART0 transmitter FIFO has at least one byte space
 * @retval False - USART0 transmitter FIFO is full
 */
bool USART0_IsTxReady(void);

/**
 * @ingroup usart0
 * @brief Returns the status of the Transmit Shift (TSR) register.
 * @param None.
 * @retval True - Data completely shifted out from TSR
 * @retval False - Data present in Transmit FIFO and/or in TSR
 */
bool USART0_IsTxDone(void);

/**
 * @ingroup usart0
 * @brief Gets the Error status of the last read byte. This routine needs be called before USART0_Read().
 * @param None.
 * @return Status of the last read byte. See usart0_status_t struct for more details.
 */
size_t USART0_ErrorGet(void);

/**
 * @ingroup usart0
 * @brief Reads the eight bits from the receiver FIFO register.
 * @pre Check the transfer status to see if the receiver is not empty before calling this function. Check USART0_IsRxReady() in if() before calling this API.
 * @param None.
 * @return 8-bit data from the RX FIFO register
 */
uint8_t USART0_Read(void);

/**
 * @ingroup usart0
 * @brief Writes a byte of data to the transmitter FIFO register.
 * @pre Check the transfer status to see if the transmitter is ready to accept a byte before calling this function. Check USART0_IsTxReady() in if() before calling this API.
 * @param txData  - Data byte to write to the TX FIFO
 * @return None.
 */
void USART0_Write(uint8_t txData);

/**
 * @ingroup usart0
 * @brief Registers the function to be called upon the USART0 framing error.
 * @param callbackHandler - Function pointer to be called upon the framing error condition
 * @return None.
 */
void USART0_FramingErrorCallbackRegister(void (* callbackHandler)(void));

/**
 * @ingroup usart0
 * @brief Registers the function to be called upon the USART0 overrun error.
 * @param callbackHandler - Function pointer to be called upon the overrun error condition
 * @return None.
 */
void USART0_OverrunErrorCallbackRegister(void (* callbackHandler)(void));

/**
 * @ingroup usart0
 * @brief Registers the function to be called upon the USART0 parity error.
 * @param callbackHandler - Function pointer to be called upon the parity error condition
 * @return None.
 */
void USART0_ParityErrorCallbackRegister(void (* callbackHandler)(void));

/**
 * @ingroup usart0
 * @brief Registers the function to be called upon the USART0 collision error.
 * @param callbackHandler - Function pointer to be called upon the collision error condition
 * @return None.
 */
void USART0_TxCollisionCallbackRegister(void (* callbackHandler)(void));






#ifdef __cplusplus  // Provide C++ Compatibility

    }

#endif

#endif  // USART0_H
