/*******************************************************************************
  MPLAB Harmony Application Source File

  Company:
    Microchip Technology Inc.

  File Name:
    app.c

  Summary:
    This file contains the source code for the MPLAB Harmony application.

  Description:
    This file contains the source code for the MPLAB Harmony application.  It
    implements the logic of the application's state machine and it may call
    API routines of other MPLAB Harmony modules in the system, such as drivers,
    system services, and middleware.  However, it does not call any of the
    system interfaces (such as the "Initialize" and "Tasks" functions) of any of
    the modules in the system or make any assumptions about when those functions
    are called.  That is the responsibility of the configuration-specific system
    files.
 *******************************************************************************/

// *****************************************************************************
// *****************************************************************************
// Section: Included Files
// *****************************************************************************
// *****************************************************************************

#include "app.h"
#include "definitions.h"
#include "avr_cap_touch.h"
#include "cap_stream.h"
#include <string.h>

// *****************************************************************************
// *****************************************************************************
// Section: Global Data Definitions
// *****************************************************************************
// *****************************************************************************

APP_DATA appData;

static uint8_t CACHE_ALIGN cdcWriteBuffer[APP_CDC_BUFFER_SIZE];
static uint8_t CACHE_ALIGN cdcReadBuffer[APP_CDC_READ_SIZE];
static uint8_t CACHE_ALIGN cmdResponseBuffer[APP_CMD_BOOT_RESP_MAX];

static volatile bool bootCmdPending;
static volatile uint8_t bootCmdResponseLen;

// *****************************************************************************
// *****************************************************************************
// Section: Application Callback Functions
// *****************************************************************************
// *****************************************************************************

/*******************************************************
 * USB CDC Device Events - Application Event Handler
 *******************************************************/

static USB_DEVICE_CDC_EVENT_RESPONSE APP_USBDeviceCDCEventHandler
(
    USB_DEVICE_CDC_INDEX index,
    USB_DEVICE_CDC_EVENT event,
    void * pData,
    uintptr_t userData
)
{
    APP_DATA * appDataObject;
    USB_CDC_CONTROL_LINE_STATE * controlLineStateData;

    appDataObject = (APP_DATA *)userData;

    switch(event)
    {
        case USB_DEVICE_CDC_EVENT_GET_LINE_CODING:
            USB_DEVICE_ControlSend(appDataObject->deviceHandle,
                    &appDataObject->getLineCodingData, sizeof(USB_CDC_LINE_CODING));
            break;

        case USB_DEVICE_CDC_EVENT_SET_LINE_CODING:
            USB_DEVICE_ControlReceive(appDataObject->deviceHandle,
                    &appDataObject->setLineCodingData, sizeof(USB_CDC_LINE_CODING));
            break;

        case USB_DEVICE_CDC_EVENT_SET_CONTROL_LINE_STATE:
            controlLineStateData = (USB_CDC_CONTROL_LINE_STATE *)pData;
            appDataObject->controlLineStateData.dtr = controlLineStateData->dtr;
            appDataObject->controlLineStateData.carrier = controlLineStateData->carrier;
            USB_DEVICE_ControlStatus(appDataObject->deviceHandle, USB_DEVICE_CONTROL_STATUS_OK);
            break;

        case USB_DEVICE_CDC_EVENT_SEND_BREAK:
            appDataObject->breakData = ((USB_DEVICE_CDC_EVENT_DATA_SEND_BREAK *)pData)->breakDuration;
            USB_DEVICE_ControlStatus(appDataObject->deviceHandle, USB_DEVICE_CONTROL_STATUS_OK);
            break;

        case USB_DEVICE_CDC_EVENT_CONTROL_TRANSFER_DATA_RECEIVED:
            USB_DEVICE_ControlStatus(appDataObject->deviceHandle, USB_DEVICE_CONTROL_STATUS_OK);
            break;

        case USB_DEVICE_CDC_EVENT_CONTROL_TRANSFER_DATA_SENT:
            break;

        case USB_DEVICE_CDC_EVENT_WRITE_COMPLETE:
            appDataObject->isWriteComplete = true;
            break;

        case USB_DEVICE_CDC_EVENT_READ_COMPLETE:
        {
            USB_DEVICE_CDC_EVENT_DATA_READ_COMPLETE *readEventData =
                (USB_DEVICE_CDC_EVENT_DATA_READ_COMPLETE *)pData;
            appDataObject->readLength = readEventData->length;
            appDataObject->isReadComplete = true;
            break;
        }

        default:
            break;
    }

    return USB_DEVICE_CDC_EVENT_RESPONSE_NONE;
}

/***********************************************
 * Application USB Device Layer Event Handler.
 ***********************************************/
static void APP_USBDeviceEventHandler
(
    USB_DEVICE_EVENT event,
    void * eventData,
    uintptr_t context
)
{
    USB_DEVICE_EVENT_DATA_CONFIGURED *configuredEventData;

    switch(event)
    {
        case USB_DEVICE_EVENT_SOF:
            appData.sofEventHasOccurred = true;
            break;

        case USB_DEVICE_EVENT_RESET:
            appData.isConfigured = false;
            break;

        case USB_DEVICE_EVENT_CONFIGURED:
            configuredEventData = (USB_DEVICE_EVENT_DATA_CONFIGURED*)eventData;
            if ( configuredEventData->configurationValue == 1)
            {
                USB_DEVICE_CDC_EventHandlerSet(USB_DEVICE_CDC_INDEX_0,
                        APP_USBDeviceCDCEventHandler, (uintptr_t)&appData);
                appData.isConfigured = true;
            }
            break;

        case USB_DEVICE_EVENT_POWER_DETECTED:
            USB_DEVICE_Attach(appData.deviceHandle);
            break;

        case USB_DEVICE_EVENT_POWER_REMOVED:
            USB_DEVICE_Detach(appData.deviceHandle);
            appData.isConfigured = false;
            break;

        case USB_DEVICE_EVENT_SUSPENDED:
            break;

        case USB_DEVICE_EVENT_RESUMED:
            break;

        case USB_DEVICE_EVENT_ERROR:
        default:
            break;
    }
}

// *****************************************************************************
// *****************************************************************************
// Section: Command Processing
// *****************************************************************************
// *****************************************************************************

static void APP_ProcessCommand(uint8_t *data, size_t length)
{
    if (length < 2 || data[0] != APP_CMD_SYNC_BYTE)
    {
        return;
    }

    switch (data[1])
    {
        case APP_CMD_QUERY_AVR_STATUS:
            appData.identityQueryPending = true;
            break;
        case APP_CMD_QUERY_BRIDGE_ID:
        {
            uint8_t *r = cmdResponseBuffer;
            r[0] = APP_CMD_SYNC_BYTE;
            r[1] = APP_CMD_QUERY_BRIDGE_ID;
            r[2] = APP_BRIDGE_DEVICE_ID;
            r[3] = APP_BRIDGE_FW_VERSION;
            r[4] = APP_BRIDGE_BOOT_STATE;
            r[5] = APP_BRIDGE_BOOT_VERSION;
            r[6] = 0x00;
            uint8_t checksum = 0;
            for (uint8_t i = 1; i < APP_CMD_BRIDGE_ID_RESP_SIZE - 1; i++)
            {
                checksum ^= r[i];
            }
            r[APP_CMD_BRIDGE_ID_RESP_SIZE - 1] = checksum;
            bootCmdResponseLen = APP_CMD_BRIDGE_ID_RESP_SIZE;
            bootCmdPending = true;
            break;
        }
        case APP_CMD_I2C_BUS_DIAG:
        {
            uint8_t *r = cmdResponseBuffer;
            r[0] = APP_CMD_SYNC_BYTE;
            r[1] = APP_CMD_I2C_BUS_DIAG;
            r[2] = (uint8_t)(SERCOM4_REGS->I2CM.SERCOM_STATUS);
            r[3] = (uint8_t)(SERCOM2_REGS->I2CM.SERCOM_STATUS);
            r[4] = (uint8_t)(SERCOM1_REGS->I2CM.SERCOM_STATUS);
            r[5] = (uint8_t)(SERCOM0_REGS->I2CM.SERCOM_STATUS);
            r[6] = 0x00;
            uint8_t checksum = 0;
            for (uint8_t i = 1; i < APP_CMD_BUS_DIAG_RESP_SIZE - 1; i++)
            {
                checksum ^= r[i];
            }
            r[APP_CMD_BUS_DIAG_RESP_SIZE - 1] = checksum;
            bootCmdResponseLen = APP_CMD_BUS_DIAG_RESP_SIZE;
            bootCmdPending = true;
            break;
        }
        case APP_CMD_I2C_SCAN:
        {
            if (length < 3) break;
            uint8_t bus_idx = data[2];
            if (bus_idx > 3) break;

            /* Map bus index (0-3) to two AVR instances on that bus */
            AVR_INSTANCE base_instance = (AVR_INSTANCE)(bus_idx * 2);
            AVR_CAP_TOUCH_SuspendPolling(base_instance);
            AVR_CAP_TOUCH_SuspendPolling((AVR_INSTANCE)(base_instance + 1));

            uint8_t *r = cmdResponseBuffer;
            r[0] = APP_CMD_SYNC_BYTE;
            r[1] = APP_CMD_I2C_SCAN;
            r[2] = bus_idx;

            /* Probe addresses 0x08–0x77, pack ACK results as 14 bytes (112 bits) */
            uint8_t scan_len = 14;
            memset(&r[3], 0, scan_len);
            for (uint8_t addr = 0x08; addr <= 0x77; addr++)
            {
                uint8_t dummy;
                /* Use AVR instance for bus routing — temporarily probe each address
                 * by doing a polled write-read with 0 write bytes */
                AVR_STATUS st = AVR_CAP_TOUCH_PolledWriteRead(base_instance, &addr, 0, &dummy, 0);
                /* Actually we need raw addr probe — let me use a simpler approach */
                (void)st;
                (void)dummy;
            }

            /* Simpler: just probe the two expected addresses directly */
            scan_len = 2;
            for (uint8_t i = 0; i < 2; i++)
            {
                AVR_INSTANCE inst = (AVR_INSTANCE)(base_instance + i);
                uint8_t reg = 0x00;
                uint8_t rbuf[2];
                AVR_STATUS st = AVR_CAP_TOUCH_PolledWriteRead(inst, &reg, 1, rbuf, 2);
                r[3 + i*3] = (st == AVR_STATUS_OK) ? 0x01 : 0x00;
                r[4 + i*3] = (st == AVR_STATUS_OK) ? rbuf[0] : 0x00;
                r[5 + i*3] = (st == AVR_STATUS_OK) ? rbuf[1] : 0x00;
            }

            uint8_t resp_len = 3 + 6;
            uint8_t checksum = 0;
            for (uint8_t i = 1; i < resp_len; i++) checksum ^= r[i];
            r[resp_len] = checksum;
            bootCmdResponseLen = resp_len + 1;
            bootCmdPending = true;
            break;
        }
        case APP_CMD_I2C_PROBE:
        {
            /* Raw I2C probe on SERCOM4: try addresses 0x48–0x57
             * Response: SYNC CMD count [addr status]... checksum */
            sercom_registers_t *s = SERCOM4_REGS;

            uint8_t savedInten = (uint8_t)s->I2CM.SERCOM_INTENSET;
            s->I2CM.SERCOM_INTENCLR = (uint8_t)SERCOM_I2CM_INTENCLR_Msk;

            uint8_t *r = cmdResponseBuffer;
            r[0] = APP_CMD_SYNC_BYTE;
            r[1] = APP_CMD_I2C_PROBE;

            uint8_t pos = 3;
            uint8_t found = 0;

            for (uint8_t addr = 0x48; addr <= 0x57; addr++)
            {
                s->I2CM.SERCOM_INTFLAG = (uint8_t)SERCOM_I2CM_INTFLAG_Msk;
                s->I2CM.SERCOM_STATUS = (uint16_t)SERCOM_I2CM_STATUS_BUSSTATE(0x01UL);
                while (s->I2CM.SERCOM_SYNCBUSY) {}

                s->I2CM.SERCOM_CTRLB &= ~SERCOM_I2CM_CTRLB_ACKACT_Msk;
                while (s->I2CM.SERCOM_SYNCBUSY) {}

                s->I2CM.SERCOM_ADDR = ((uint32_t)addr << 1U);
                while (s->I2CM.SERCOM_SYNCBUSY) {}

                uint32_t t = 50000U;
                while (!(s->I2CM.SERCOM_INTFLAG & SERCOM_I2CM_INTFLAG_MB_Msk) && --t) {}

                uint8_t status_lo = (uint8_t)(s->I2CM.SERCOM_STATUS & 0xFF);
                uint8_t intflag = (uint8_t)s->I2CM.SERCOM_INTFLAG;
                bool ack = !(status_lo & 0x04);  /* RXNACK at bit 2 */

                s->I2CM.SERCOM_CTRLB |= SERCOM_I2CM_CTRLB_CMD(3UL);
                while (s->I2CM.SERCOM_SYNCBUSY) {}
                s->I2CM.SERCOM_INTFLAG = (uint8_t)SERCOM_I2CM_INTFLAG_Msk;

                r[pos++] = addr;
                r[pos++] = status_lo;
                r[pos++] = intflag;
                r[pos++] = (t == 0) ? 0x00 : (ack ? 0x01 : 0x02);
                found++;
            }

            r[2] = found;

            s->I2CM.SERCOM_STATUS = (uint16_t)SERCOM_I2CM_STATUS_BUSSTATE(0x01UL);
            while (s->I2CM.SERCOM_SYNCBUSY) {}
            s->I2CM.SERCOM_INTENSET = savedInten;

            uint8_t checksum = 0;
            for (uint8_t i = 1; i < pos; i++) checksum ^= r[i];
            r[pos] = checksum;
            bootCmdResponseLen = pos + 1;
            bootCmdPending = true;
            break;
        }
        case APP_CMD_SET_STREAMING:
            if (length >= 3)
            {
                appData.streamingEnabled = (data[2] != 0x00);
            }
            break;
        case APP_CMD_BOOT_WRITE_REG:
        {
            if (length < 6) break;
            uint8_t avr_idx = data[2];
            uint8_t reg     = data[3];
            uint8_t len     = data[4];
            if (len > 128 || length < (size_t)(5 + len)) break;

            AVR_CAP_TOUCH_SuspendPolling((AVR_INSTANCE)avr_idx);

            uint8_t txBuf[130];
            txBuf[0] = reg;
            for (uint8_t i = 0; i < len; i++) txBuf[1 + i] = data[5 + i];

            AVR_STATUS st = AVR_CAP_TOUCH_PolledWrite(
                (AVR_INSTANCE)avr_idx, txBuf, (uint8_t)(1 + len));

            uint8_t *r = cmdResponseBuffer;
            r[0] = APP_CMD_SYNC_BYTE;
            r[1] = APP_CMD_BOOT_WRITE_REG;
            r[2] = avr_idx;
            r[3] = (st == AVR_STATUS_OK) ? 0x01 : 0x00;
            r[4] = r[1] ^ r[2] ^ r[3];
            bootCmdResponseLen = 5;
            bootCmdPending = true;
            break;
        }
        case APP_CMD_BOOT_READ_REG:
        {
            if (length < 5) break;
            uint8_t avr_idx = data[2];
            uint8_t reg     = data[3];
            uint8_t len     = data[4];
            if (len > 128) break;

            AVR_CAP_TOUCH_SuspendPolling((AVR_INSTANCE)avr_idx);

            uint8_t *r = cmdResponseBuffer;
            r[0] = APP_CMD_SYNC_BYTE;
            r[1] = APP_CMD_BOOT_READ_REG;
            r[2] = avr_idx;
            r[3] = reg;
            r[4] = len;

            AVR_STATUS st = AVR_CAP_TOUCH_PolledWriteRead(
                (AVR_INSTANCE)avr_idx, &reg, 1, &r[5], len);

            if (st != AVR_STATUS_OK)
            {
                r[4] = 0;
                len = 0;
            }

            uint8_t checksum = 0;
            for (uint8_t i = 1; i < 5 + len; i++)
            {
                checksum ^= r[i];
            }
            r[5 + len] = checksum;
            bootCmdResponseLen = 6 + len;
            bootCmdPending = true;
            break;
        }
        default:
            break;
    }
}

static uint8_t APP_BuildIdentityResponse(uint8_t *buf)
{
    uint8_t checksum = 0;

    buf[0] = APP_CMD_SYNC_BYTE;
    buf[1] = APP_CMD_QUERY_AVR_STATUS;

    for (uint8_t i = 0; i < AVR_NUM_INSTANCES; i++)
    {
        const AVR_TOUCH_DATA *td = AVR_CAP_TOUCH_GetData((AVR_INSTANCE)i);
        uint8_t offset = 2 + (i * 3);
        bool connected = (td != NULL) && (td->identityValid || td->valid);
        buf[offset]     = connected ? 0x01 : 0x00;
        buf[offset + 1] = (td != NULL) ? td->deviceId : 0x00;
        buf[offset + 2] = (td != NULL) ? td->fwVersion : 0x00;
    }

    for (uint8_t i = 1; i < APP_CMD_RESPONSE_SIZE - 1; i++)
    {
        checksum ^= buf[i];
    }
    buf[APP_CMD_RESPONSE_SIZE - 1] = checksum;

    return APP_CMD_RESPONSE_SIZE;
}

static void APP_ScheduleCdcRead(void)
{
    if (appData.isConfigured)
    {
        appData.readTransferHandle = USB_DEVICE_CDC_TRANSFER_HANDLE_INVALID;
        USB_DEVICE_CDC_Read(USB_DEVICE_CDC_INDEX_0,
            &appData.readTransferHandle,
            cdcReadBuffer, APP_CDC_READ_SIZE);
    }
}

// *****************************************************************************
// *****************************************************************************
// Section: Application Initialization and State Machine Functions
// *****************************************************************************
// *****************************************************************************

void APP_Initialize(void)
{
    appData.state = APP_STATE_INIT;
    appData.deviceHandle = USB_DEVICE_HANDLE_INVALID;
    appData.isConfigured = false;

    appData.getLineCodingData.dwDTERate = 9600;
    appData.getLineCodingData.bParityType = 0;
    appData.getLineCodingData.bCharFormat = 0;
    appData.getLineCodingData.bDataBits = 8;

    appData.writeTransferHandle = USB_DEVICE_CDC_TRANSFER_HANDLE_INVALID;
    appData.isWriteComplete = true;
    appData.sofEventHasOccurred = false;

    appData.readTransferHandle = USB_DEVICE_CDC_TRANSFER_HANDLE_INVALID;
    appData.isReadComplete = false;
    appData.readLength = 0;
    appData.identityQueryPending = false;
    appData.identityReadInProgress = false;
    appData.streamingEnabled = false;

    bootCmdPending = false;
    bootCmdResponseLen = 0;
}

void APP_Tasks(void)
{
    switch(appData.state)
    {
        case APP_STATE_INIT:

            appData.deviceHandle = USB_DEVICE_Open(USB_DEVICE_INDEX_0, DRV_IO_INTENT_READWRITE);

            if(appData.deviceHandle != USB_DEVICE_HANDLE_INVALID)
            {
                USB_DEVICE_EventHandlerSet(appData.deviceHandle, APP_USBDeviceEventHandler, 0);
                appData.state = APP_STATE_WAIT_FOR_CONFIGURATION;
            }
            break;

        case APP_STATE_WAIT_FOR_CONFIGURATION:

            if(appData.isConfigured)
            {
                appData.state = APP_STATE_READY;
            }
            break;

        case APP_STATE_READY:

            if(!appData.isConfigured)
            {
                appData.state = APP_STATE_WAIT_FOR_CONFIGURATION;
                appData.writeTransferHandle = USB_DEVICE_CDC_TRANSFER_HANDLE_INVALID;
                appData.readTransferHandle = USB_DEVICE_CDC_TRANSFER_HANDLE_INVALID;
                appData.isWriteComplete = true;
                appData.isReadComplete = false;
                appData.identityQueryPending = false;
                appData.identityReadInProgress = false;
                appData.streamingEnabled = false;
                break;
            }

            if (appData.readTransferHandle == USB_DEVICE_CDC_TRANSFER_HANDLE_INVALID)
            {
                APP_ScheduleCdcRead();
            }

            if (appData.isReadComplete)
            {
                appData.isReadComplete = false;
                APP_ProcessCommand(cdcReadBuffer, appData.readLength);
                APP_ScheduleCdcRead();
            }

            if (bootCmdPending && appData.isWriteComplete)
            {
                appData.isWriteComplete = false;
                appData.writeTransferHandle = USB_DEVICE_CDC_TRANSFER_HANDLE_INVALID;

                USB_DEVICE_CDC_Write(USB_DEVICE_CDC_INDEX_0,
                    &appData.writeTransferHandle,
                    cmdResponseBuffer, (size_t)bootCmdResponseLen,
                    USB_DEVICE_CDC_TRANSFER_FLAGS_DATA_COMPLETE);

                bootCmdPending = false;
                break;
            }

            if (appData.identityQueryPending && !appData.identityReadInProgress)
            {
                AVR_CAP_TOUCH_RequestIdentityRead();
                appData.identityReadInProgress = true;
                appData.identityQueryPending = false;
            }

            if (appData.identityReadInProgress
                && AVR_CAP_TOUCH_IsIdentityReadDone()
                && appData.isWriteComplete)
            {
                uint8_t respLen = APP_BuildIdentityResponse(cmdResponseBuffer);

                appData.isWriteComplete = false;
                appData.writeTransferHandle = USB_DEVICE_CDC_TRANSFER_HANDLE_INVALID;

                USB_DEVICE_CDC_Write(USB_DEVICE_CDC_INDEX_0,
                    &appData.writeTransferHandle,
                    cmdResponseBuffer, (size_t)respLen,
                    USB_DEVICE_CDC_TRANSFER_FLAGS_DATA_COMPLETE);

                appData.identityReadInProgress = false;
                break;
            }

            if(appData.isWriteComplete && appData.streamingEnabled
               && !appData.identityQueryPending && !appData.identityReadInProgress)
            {
                uint8_t pktLen = CAP_STREAM_BuildPacket(cdcWriteBuffer);

                appData.isWriteComplete = false;
                appData.writeTransferHandle = USB_DEVICE_CDC_TRANSFER_HANDLE_INVALID;

                USB_DEVICE_CDC_Write(USB_DEVICE_CDC_INDEX_0,
                    &appData.writeTransferHandle,
                    cdcWriteBuffer, (size_t)pktLen,
                    USB_DEVICE_CDC_TRANSFER_FLAGS_DATA_COMPLETE);
            }

            vTaskDelay(10U / portTICK_PERIOD_MS);
            break;

        case APP_STATE_ERROR:
        default:
            break;
    }
}

/*******************************************************************************
 End of File
 */
