#include "avr_cap_touch.h"
#include "definitions.h"
#include "driver/i2c/drv_i2c.h"
#include "FreeRTOS.h"
#include "task.h"

static void AVR_ForceAllBusIdle(void)
{
    sercom_registers_t *sercoms[] = { SERCOM0_REGS, SERCOM1_REGS, SERCOM2_REGS, SERCOM4_REGS };
    for (uint8_t i = 0; i < 4; i++)
    {
        sercom_registers_t *s = sercoms[i];

        /* Force bus state to IDLE so we can issue a transaction */
        s->I2CM.SERCOM_STATUS = SERCOM_I2CM_STATUS_BUSSTATE(0x01UL);
        while ((s->I2CM.SERCOM_SYNCBUSY) != 0U) {}

        /* Disable interrupts for this SERCOM — we'll poll the flag */
        uint8_t savedInten = (uint8_t)s->I2CM.SERCOM_INTENSET;
        s->I2CM.SERCOM_INTENCLR = (uint8_t)SERCOM_I2CM_INTENCLR_Msk;

        /* Clear flags */
        s->I2CM.SERCOM_INTFLAG = (uint8_t)SERCOM_I2CM_INTFLAG_Msk;

        /* Send address 0x00 (general call, will NACK) to force bus state machine */
        s->I2CM.SERCOM_ADDR = 0x00UL;
        while ((s->I2CM.SERCOM_SYNCBUSY) != 0U) {}

        /* Wait for MB flag (address sent, NACK received) */
        uint32_t timeout = 10000U;
        while (((s->I2CM.SERCOM_INTFLAG & SERCOM_I2CM_INTFLAG_MB_Msk) == 0U) && (timeout > 0U))
        {
            timeout--;
        }

        /* Issue STOP to release the bus */
        s->I2CM.SERCOM_CTRLB |= SERCOM_I2CM_CTRLB_CMD(3UL);
        while ((s->I2CM.SERCOM_SYNCBUSY) != 0U) {}

        /* Clear all flags */
        s->I2CM.SERCOM_INTFLAG = (uint8_t)SERCOM_I2CM_INTFLAG_Msk;

        /* Restore interrupts */
        s->I2CM.SERCOM_INTENSET = savedInten;
    }
}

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

    /* BUSSTATE reverts from IDLE to UNKNOWN after PLIB init if the
     * physical bus lines are not yet stable.  Force IDLE so the DRV_I2C
     * IsBusy() check doesn't block indefinitely. */
    AVR_ForceAllBusIdle();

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

    uint8_t regAddr = AVR_REG_DEVICE_ID;
    uint8_t rxBuf[4];

    AVR_STATUS st = AVR_CAP_TOUCH_PolledWriteRead(
        instance, &regAddr, 1, rxBuf, 4);

    if (st == AVR_STATUS_OK)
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
        AVR_CAP_TOUCH_ReadIdentity((AVR_INSTANCE)i);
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

/*============================================================================
 * Polled I2C — bypasses DRV_I2C to avoid OSAL_WAIT_FOREVER blocking.
 * Used for boot register operations where a stuck AVR must not hang
 * the entire bridge.
 *============================================================================*/

static sercom_registers_t* AVR_GetSercom(AVR_INSTANCE instance)
{
    static sercom_registers_t *sercomByDrv[] = {
        SERCOM0_REGS, SERCOM1_REGS, SERCOM2_REGS, NULL, SERCOM4_REGS
    };
    uint8_t idx = avrConfig[instance].drvI2cIndex;
    if (idx == 3) return SERCOM4_REGS;
    if (idx < 3) return sercomByDrv[idx];
    return NULL;
}

#define POLLED_TIMEOUT 50000U

static bool polled_wait_mb(sercom_registers_t *s)
{
    uint32_t t = POLLED_TIMEOUT;
    while (!(s->I2CM.SERCOM_INTFLAG & SERCOM_I2CM_INTFLAG_MB_Msk) && --t) {}
    return t > 0;
}

static bool polled_wait_sb(sercom_registers_t *s)
{
    uint32_t t = POLLED_TIMEOUT;
    while (!(s->I2CM.SERCOM_INTFLAG & SERCOM_I2CM_INTFLAG_SB_Msk) && --t) {}
    return t > 0;
}

static void polled_stop(sercom_registers_t *s)
{
    s->I2CM.SERCOM_CTRLB |= SERCOM_I2CM_CTRLB_CMD(3UL);
    while (s->I2CM.SERCOM_SYNCBUSY) {}
}

static void polled_force_idle(sercom_registers_t *s)
{
    s->I2CM.SERCOM_STATUS = (uint16_t)SERCOM_I2CM_STATUS_BUSSTATE(0x01UL);
    while (s->I2CM.SERCOM_SYNCBUSY) {}
}

AVR_STATUS AVR_CAP_TOUCH_PolledWriteRead(AVR_INSTANCE instance,
    const uint8_t *wdata, uint8_t wlen, uint8_t *rdata, uint8_t rlen)
{
    if (instance >= AVR_NUM_INSTANCES) return AVR_STATUS_NOT_INITIALIZED;

    sercom_registers_t *s = AVR_GetSercom(instance);
    if (!s) return AVR_STATUS_NOT_INITIALIZED;

    uint16_t addr = AVR_GetAddress(instance);

    uint8_t savedInten = (uint8_t)s->I2CM.SERCOM_INTENSET;
    s->I2CM.SERCOM_INTENCLR = (uint8_t)SERCOM_I2CM_INTENCLR_Msk;

    s->I2CM.SERCOM_INTFLAG = (uint8_t)SERCOM_I2CM_INTFLAG_Msk;

    uint8_t busstate = (uint8_t)((s->I2CM.SERCOM_STATUS >> 4) & 0x03);
    if (busstate != 1) polled_force_idle(s);

    s->I2CM.SERCOM_CTRLB &= ~SERCOM_I2CM_CTRLB_ACKACT_Msk;
    while (s->I2CM.SERCOM_SYNCBUSY) {}

    /* Write phase: START + addr(W) + data */
    s->I2CM.SERCOM_ADDR = ((uint32_t)addr << 1U);
    while (s->I2CM.SERCOM_SYNCBUSY) {}

    if (!polled_wait_mb(s))                     goto fail;
    if (s->I2CM.SERCOM_STATUS & (SERCOM_I2CM_STATUS_BUSERR_Msk | SERCOM_I2CM_STATUS_ARBLOST_Msk))
                                                goto fail;
    if (s->I2CM.SERCOM_STATUS & SERCOM_I2CM_STATUS_RXNACK_Msk)
                                                goto fail_nack;

    for (uint8_t i = 0; i < wlen; i++)
    {
        s->I2CM.SERCOM_DATA = wdata[i];
        while (s->I2CM.SERCOM_SYNCBUSY) {}
        if (!polled_wait_mb(s))                 goto fail;
        if (s->I2CM.SERCOM_STATUS & SERCOM_I2CM_STATUS_RXNACK_Msk)
                                                goto fail_nack;
    }

    if (rlen == 0) { polled_stop(s); goto done; }

    /* Read phase: repeated START + addr(R) */
    s->I2CM.SERCOM_ADDR = ((uint32_t)addr << 1U) | 1UL;
    while (s->I2CM.SERCOM_SYNCBUSY) {}

    for (uint8_t i = 0; i < rlen; i++)
    {
        if (!polled_wait_sb(s))                 goto fail;
        if (s->I2CM.SERCOM_STATUS & (SERCOM_I2CM_STATUS_BUSERR_Msk | SERCOM_I2CM_STATUS_ARBLOST_Msk))
                                                goto fail;

        if (i == rlen - 1)
        {
            s->I2CM.SERCOM_CTRLB |= SERCOM_I2CM_CTRLB_ACKACT_Msk | SERCOM_I2CM_CTRLB_CMD(3UL);
        }
        else
        {
            s->I2CM.SERCOM_CTRLB = (s->I2CM.SERCOM_CTRLB & ~SERCOM_I2CM_CTRLB_ACKACT_Msk) | SERCOM_I2CM_CTRLB_CMD(2UL);
        }
        while (s->I2CM.SERCOM_SYNCBUSY) {}
        rdata[i] = (uint8_t)s->I2CM.SERCOM_DATA;
    }

done:
    s->I2CM.SERCOM_INTFLAG = (uint8_t)SERCOM_I2CM_INTFLAG_Msk;
    s->I2CM.SERCOM_INTENSET = savedInten;
    return AVR_STATUS_OK;

fail_nack:
fail:
    polled_stop(s);
    s->I2CM.SERCOM_INTFLAG = (uint8_t)SERCOM_I2CM_INTFLAG_Msk;
    polled_force_idle(s);
    s->I2CM.SERCOM_INTENSET = savedInten;
    return AVR_STATUS_I2C_ERROR;
}

AVR_STATUS AVR_CAP_TOUCH_PolledWrite(AVR_INSTANCE instance,
    const uint8_t *wdata, uint8_t wlen)
{
    return AVR_CAP_TOUCH_PolledWriteRead(instance, wdata, wlen, NULL, 0);
}
