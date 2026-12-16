#include "avr_cap_touch.h"
#include "definitions.h"
#include "driver/i2c/drv_i2c.h"
#include "FreeRTOS.h"
#include "task.h"

/*============================================================================
 * Per-instance configuration table
 *
 * Each AVR maps to a DRV_I2C index (which SERCOM bus) and an I2C slave
 * address (base or offset position on that bus).
 *============================================================================*/

typedef struct {
    uint8_t  drvI2cIndex;
    uint16_t i2cAddress;
} AVR_PORT_CONFIG;

static const AVR_PORT_CONFIG avrConfig[AVR_NUM_INSTANCES] = {
    /* Port 0: SERCOM4 (PA12/PA13) — DRV_I2C_INDEX_3 */
    { DRV_I2C_INDEX_3, AVR_I2C_ADDR_OFFSET },  /* AVR1 (ADDR1 grounded → 0x51) */
    { DRV_I2C_INDEX_3, AVR_I2C_ADDR_BASE   },  /* AVR2 (ADDR1 floating → 0x50) */
    /* Port 1: SERCOM2 (PA08/PA09) — DRV_I2C_INDEX_2 */
    { DRV_I2C_INDEX_2, AVR_I2C_ADDR_OFFSET },  /* AVR3 (ADDR1 grounded → 0x51) */
    { DRV_I2C_INDEX_2, AVR_I2C_ADDR_BASE   },  /* AVR4 (ADDR1 floating → 0x50) */
    /* Port 2: SERCOM1 (PA16/PA17) — DRV_I2C_INDEX_1 */
    { DRV_I2C_INDEX_1, AVR_I2C_ADDR_OFFSET },  /* AVR5 (ADDR1 grounded → 0x51) */
    { DRV_I2C_INDEX_1, AVR_I2C_ADDR_BASE   },  /* AVR6 (ADDR1 floating → 0x50) */
    /* Port 3: SERCOM0 (PA22/PA23) — DRV_I2C_INDEX_0 */
    { DRV_I2C_INDEX_0, AVR_I2C_ADDR_OFFSET },  /* AVR7 (ADDR1 grounded → 0x51) */
    { DRV_I2C_INDEX_0, AVR_I2C_ADDR_BASE   },  /* AVR8 (ADDR1 floating → 0x50) */
};

/*============================================================================
 * Private Data
 *============================================================================*/

static DRV_HANDLE i2cHandle[DRV_I2C_INSTANCES_NUMBER];
static AVR_TOUCH_DATA touchData[AVR_NUM_INSTANCES];

static TaskHandle_t avrTaskHandle = NULL;
static volatile bool identityReadRequested = false;
static volatile bool identityReadDone = false;
static volatile bool pollingSuspended[AVR_NUM_INSTANCES];
static uint8_t consecutiveErrors[AVR_NUM_INSTANCES];
#define AVR_AUTO_SUSPEND_THRESHOLD  3

/*============================================================================
 * Private helpers
 *============================================================================*/

static DRV_HANDLE AVR_GetBusHandle(AVR_INSTANCE instance)
{
    return i2cHandle[avrConfig[instance].drvI2cIndex];
}

static uint16_t AVR_GetAddress(AVR_INSTANCE instance)
{
    return avrConfig[instance].i2cAddress;
}

/*============================================================================
 * GPIO helpers — INT pin read per AVR
 *============================================================================*/

bool AVR_CAP_TOUCH_IntPinLow(AVR_INSTANCE instance)
{
    switch (instance)
    {
        case AVR_INSTANCE_AVR1: return (GPIO_AVR1_INT_Get() == 0U);
        case AVR_INSTANCE_AVR2: return (GPIO_AVR2_INT_Get() == 0U);
        case AVR_INSTANCE_AVR3: return (GPIO_AVR3_INT_Get() == 0U);
        case AVR_INSTANCE_AVR4: return (GPIO_AVR4_INT_Get() == 0U);
        case AVR_INSTANCE_AVR5: return (GPIO_AVR5_INT_Get() == 0U);
        case AVR_INSTANCE_AVR6: return (GPIO_AVR6_INT_Get() == 0U);
        case AVR_INSTANCE_AVR7: return (GPIO_AVR7_INT_Get() == 0U);
        case AVR_INSTANCE_AVR8: return (GPIO_AVR8_INT_Get() == 0U);
        default:                return false;
    }
}

/*============================================================================
 * Public Functions
 *============================================================================*/

void AVR_CAP_TOUCH_Initialize(void)
{
    /* Open one handle per I2C bus */
    for (uint8_t port = 0; port < DRV_I2C_INSTANCES_NUMBER; port++)
    {
        i2cHandle[port] = DRV_I2C_Open(port, DRV_IO_INTENT_READWRITE);
    }

    /* Zero-init all instance data */
    for (uint8_t i = 0; i < AVR_NUM_INSTANCES; i++)
    {
        touchData[i].valid = false;
        touchData[i].readCount = 0;
        touchData[i].errorCount = 0;
        touchData[i].deviceId = 0;
        touchData[i].fwVersion = 0;
        touchData[i].identityValid = false;
        pollingSuspended[i] = false;
        consecutiveErrors[i] = 0;

        for (uint8_t ch = 0; ch < AVR_NUM_CHANNELS; ch++)
        {
            touchData[i].deltas[ch] = 0;
        }
    }
}

AVR_STATUS AVR_CAP_TOUCH_ReadDeltas(AVR_INSTANCE instance)
{
    if (instance >= AVR_NUM_INSTANCES)
    {
        return AVR_STATUS_NOT_INITIALIZED;
    }

    DRV_HANDLE handle = AVR_GetBusHandle(instance);
    if (handle == DRV_HANDLE_INVALID)
    {
        return AVR_STATUS_NOT_INITIALIZED;
    }

    uint8_t regAddr = AVR_REG_DELTA_BASE;
    uint8_t rxBuf[AVR_DELTA_SIZE_BYTES];

    bool success = DRV_I2C_WriteReadTransfer(
        handle,
        AVR_GetAddress(instance),
        &regAddr,
        1,
        rxBuf,
        AVR_DELTA_SIZE_BYTES
    );

    if (success)
    {
        consecutiveErrors[instance] = 0;
        for (uint8_t ch = 0; ch < AVR_NUM_CHANNELS; ch++)
        {
            uint16_t offset = ch * 2;
            touchData[instance].deltas[ch] = (int16_t)(rxBuf[offset] | (rxBuf[offset + 1] << 8));
        }
        touchData[instance].valid = true;
        touchData[instance].readCount++;

        if (!touchData[instance].identityValid)
        {
            AVR_CAP_TOUCH_ReadIdentity(instance);
        }

        return AVR_STATUS_OK;
    }
    else
    {
        touchData[instance].valid = false;
        touchData[instance].errorCount++;
        if (++consecutiveErrors[instance] >= AVR_AUTO_SUSPEND_THRESHOLD)
        {
            pollingSuspended[instance] = true;
        }
        return AVR_STATUS_I2C_ERROR;
    }
}

AVR_STATUS AVR_CAP_TOUCH_ReadScrollers(AVR_INSTANCE instance)
{
    if (instance >= AVR_NUM_INSTANCES)
    {
        return AVR_STATUS_NOT_INITIALIZED;
    }

    DRV_HANDLE handle = AVR_GetBusHandle(instance);
    if (handle == DRV_HANDLE_INVALID)
    {
        return AVR_STATUS_NOT_INITIALIZED;
    }

    uint8_t regAddr = AVR_REG_SCROLLER_BASE;
    uint8_t rxBuf[AVR_SCROLLER_SIZE_BYTES];

    bool success = DRV_I2C_WriteReadTransfer(
        handle,
        AVR_GetAddress(instance),
        &regAddr,
        1,
        rxBuf,
        AVR_SCROLLER_SIZE_BYTES
    );

    if (success)
    {
        for (uint8_t s = 0; s < AVR_NUM_SCROLLERS; s++)
        {
            uint8_t offset = s * AVR_SCROLLER_ENTRY_SIZE;
            touchData[instance].scrollerDelta[s] = (uint16_t)(rxBuf[offset] | (rxBuf[offset + 1] << 8));
            touchData[instance].scrollerPosition[s] = rxBuf[offset + 2];
            touchData[instance].scrollerState[s] = rxBuf[offset + 3];
        }
        return AVR_STATUS_OK;
    }
    else
    {
        return AVR_STATUS_I2C_ERROR;
    }
}

void AVR_CAP_TOUCH_ReadAll(void)
{
    for (uint8_t i = 0; i < AVR_NUM_INSTANCES; i++)
    {
        AVR_CAP_TOUCH_ReadDeltas((AVR_INSTANCE)i);
    }
}

const AVR_TOUCH_DATA* AVR_CAP_TOUCH_GetData(AVR_INSTANCE instance)
{
    if (instance >= AVR_NUM_INSTANCES)
    {
        return NULL;
    }
    return &touchData[instance];
}

AVR_STATUS AVR_CAP_TOUCH_ReadIdentity(AVR_INSTANCE instance)
{
    if (instance >= AVR_NUM_INSTANCES)
    {
        return AVR_STATUS_NOT_INITIALIZED;
    }

    DRV_HANDLE handle = AVR_GetBusHandle(instance);
    if (handle == DRV_HANDLE_INVALID)
    {
        return AVR_STATUS_NOT_INITIALIZED;
    }

    uint8_t regAddr = AVR_REG_DEVICE_ID;
    uint8_t rxBuf[4];

    bool success = DRV_I2C_WriteReadTransfer(
        handle,
        AVR_GetAddress(instance),
        &regAddr,
        1,
        rxBuf,
        4
    );

    if (success)
    {
        touchData[instance].deviceId = rxBuf[0];
        touchData[instance].fwVersion = rxBuf[1];
        touchData[instance].identityValid = true;
        return AVR_STATUS_OK;
    }
    else
    {
        touchData[instance].identityValid = false;
        return AVR_STATUS_I2C_ERROR;
    }
}

void AVR_CAP_TOUCH_ReadAllIdentity(void)
{
    for (uint8_t i = 0; i < AVR_NUM_INSTANCES; i++)
    {
        if (pollingSuspended[i]) continue;
        if (touchData[i].valid || AVR_CAP_TOUCH_IntPinLow((AVR_INSTANCE)i))
        {
            AVR_CAP_TOUCH_ReadIdentity((AVR_INSTANCE)i);
        }
    }
}

void AVR_CAP_TOUCH_RequestIdentityRead(void)
{
    identityReadDone = false;
    identityReadRequested = true;
}

bool AVR_CAP_TOUCH_IsIdentityReadDone(void)
{
    return identityReadDone;
}

void AVR_CAP_TOUCH_ServiceIdentityRead(void)
{
    if (identityReadRequested)
    {
        AVR_CAP_TOUCH_ReadAllIdentity();
        identityReadRequested = false;
        identityReadDone = true;
    }
}

/*============================================================================
 * EIC Initialization and ISR Handlers
 *
 * TODO: expand EIC for all 8 AVR INT pins.  PA19 (AVR6) and PB03 (AVR8)
 * both map to EXTINT3, so full EIC coverage needs a workaround (mux
 * switching or GPIO polling for one of the two).  For now, use polling
 * fallback in the task loop — the 100ms timeout ensures reads happen
 * even without EIC.
 *============================================================================*/

void AVR_CAP_TOUCH_SetTaskHandle(void *handle)
{
    avrTaskHandle = (TaskHandle_t)handle;
}

void AVR_CAP_TOUCH_EIC_Initialize(void)
{
    /* Placeholder — EIC rework deferred until EXTINT conflict resolved */
}

AVR_STATUS AVR_CAP_TOUCH_WriteRegister(AVR_INSTANCE instance, uint8_t reg, const uint8_t *data, uint8_t len)
{
    if (instance >= AVR_NUM_INSTANCES || len > 128)
    {
        return AVR_STATUS_NOT_INITIALIZED;
    }

    DRV_HANDLE handle = AVR_GetBusHandle(instance);
    if (handle == DRV_HANDLE_INVALID)
    {
        return AVR_STATUS_NOT_INITIALIZED;
    }

    uint8_t txBuf[130];
    txBuf[0] = reg;
    for (uint8_t i = 0; i < len; i++)
    {
        txBuf[1 + i] = data[i];
    }

    bool success = DRV_I2C_WriteTransfer(
        handle,
        AVR_GetAddress(instance),
        txBuf,
        (size_t)(1 + len)
    );

    return success ? AVR_STATUS_OK : AVR_STATUS_I2C_ERROR;
}

AVR_STATUS AVR_CAP_TOUCH_ReadRegister(AVR_INSTANCE instance, uint8_t reg, uint8_t *data, uint8_t len)
{
    if (instance >= AVR_NUM_INSTANCES || len > 128)
    {
        return AVR_STATUS_NOT_INITIALIZED;
    }

    DRV_HANDLE handle = AVR_GetBusHandle(instance);
    if (handle == DRV_HANDLE_INVALID)
    {
        return AVR_STATUS_NOT_INITIALIZED;
    }

    bool success = DRV_I2C_WriteReadTransfer(
        handle,
        AVR_GetAddress(instance),
        &reg,
        1,
        data,
        len
    );

    return success ? AVR_STATUS_OK : AVR_STATUS_I2C_ERROR;
}

void AVR_CAP_TOUCH_SuspendPolling(AVR_INSTANCE instance)
{
    if (instance < AVR_NUM_INSTANCES)
    {
        pollingSuspended[instance] = true;
        touchData[instance].valid = false;
        touchData[instance].identityValid = false;
    }
}

void AVR_CAP_TOUCH_ResumePolling(AVR_INSTANCE instance)
{
    if (instance < AVR_NUM_INSTANCES)
    {
        pollingSuspended[instance] = false;
        consecutiveErrors[instance] = 0;
    }
}

bool AVR_CAP_TOUCH_IsPollingSuspended(AVR_INSTANCE instance)
{
    if (instance < AVR_NUM_INSTANCES)
    {
        return pollingSuspended[instance];
    }
    return false;
}
