/*******************************************************************************
  MPLAB Harmony Application Header File

  Company:
    Microchip Technology Inc.

  File Name:
    app.h

  Summary:
    This header file provides prototypes and definitions for the application.

  Description:
    This header file provides function prototypes and data type definitions for
    the application.  Some of these are required by the system (such as the
    "APP_Initialize" and "APP_Tasks" prototypes) and some of them are only used
    internally by the application (such as the "APP_STATES" definition).  Both
    are defined here for convenience.
*******************************************************************************/

#ifndef _APP_H
#define _APP_H

// *****************************************************************************
// *****************************************************************************
// Section: Included Files
// *****************************************************************************
// *****************************************************************************

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include "configuration.h"
#include "usb/usb_device_cdc.h"

// DOM-IGNORE-BEGIN
#ifdef __cplusplus  // Provide C++ Compatibility

extern "C" {

#endif
// DOM-IGNORE-END

// *****************************************************************************
// *****************************************************************************
// Section: Type Definitions
// *****************************************************************************
// *****************************************************************************

#define APP_CDC_BUFFER_SIZE 512
#define APP_CDC_READ_SIZE   64

#define APP_CMD_SYNC_BYTE           0x55
#define APP_CMD_QUERY_AVR_STATUS    0x01
#define APP_CMD_SET_STREAMING       0x02
#define APP_CMD_BOOT_WRITE_REG      0x03  /* Write to AVR I2C register */
#define APP_CMD_BOOT_READ_REG       0x04  /* Read from AVR I2C register */
#define APP_CMD_RESPONSE_SIZE       28  /* SYNC + CMD + 8*(connected+id+ver) + CHECKSUM */
#define APP_CMD_BOOT_RESP_MAX       140 /* SYNC + CMD + AVR_IDX + REG + LEN + 128 data + CHECKSUM */

typedef enum
{
    APP_STATE_INIT = 0,
    APP_STATE_WAIT_FOR_CONFIGURATION,
    APP_STATE_READY,
    APP_STATE_ERROR

} APP_STATES;

typedef struct
{
    USB_DEVICE_HANDLE deviceHandle;
    APP_STATES state;
    USB_CDC_LINE_CODING setLineCodingData;
    bool isConfigured;
    USB_CDC_LINE_CODING getLineCodingData;
    USB_CDC_CONTROL_LINE_STATE controlLineStateData;
    USB_DEVICE_CDC_TRANSFER_HANDLE writeTransferHandle;
    bool isWriteComplete;
    bool sofEventHasOccurred;
    uint16_t breakData;

    USB_DEVICE_CDC_TRANSFER_HANDLE readTransferHandle;
    bool isReadComplete;
    uint8_t readBuffer[APP_CDC_READ_SIZE];
    size_t readLength;
    bool identityQueryPending;
    bool identityReadInProgress;
    bool streamingEnabled;

} APP_DATA;

// *****************************************************************************
// *****************************************************************************
// Section: Application Callback Routines
// *****************************************************************************
// *****************************************************************************

// *****************************************************************************
// *****************************************************************************
// Section: Application Initialization and State Machine Functions
// *****************************************************************************
// *****************************************************************************

void APP_Initialize ( void );
void APP_Tasks( void );

//DOM-IGNORE-BEGIN
#ifdef __cplusplus
}
#endif
//DOM-IGNORE-END

#endif /* _APP_H */

/*******************************************************************************
 End of File
 */
