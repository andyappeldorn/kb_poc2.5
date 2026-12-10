#include "avr_cap_touch.h"
#include "definitions.h"
#include "driver/i2c/drv_i2c.h"
#include "FreeRTOS.h"
#include "task.h"

/*============================================================================
 * Private Data
 *============================================================================*/

static DRV_HANDLE i2cHandle[AVR_NUM_INSTANCES];
static AVR_TOUCH_DATA touchData[AVR_NUM_INSTANCES];

/* Task handle for interrupt-driven notification */
static TaskHandle_t avrTaskHandle = NULL;

/*============================================================================
 * Public Functions
 *============================================================================*/

void AVR_CAP_TOUCH_Initialize(void)
{
    for (uint8_t i = 0; i < AVR_NUM_INSTANCES; i++)
    {
        i2cHandle[i] = DRV_I2C_Open(i, DRV_IO_INTENT_READWRITE);
        touchData[i].valid = false;
        touchData[i].readCount = 0;
        touchData[i].errorCount = 0;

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

    if (i2cHandle[instance] == DRV_HANDLE_INVALID)
    {
        return AVR_STATUS_NOT_INITIALIZED;
    }

    uint8_t regAddr = AVR_REG_DELTA_BASE;
    uint8_t rxBuf[AVR_DELTA_SIZE_BYTES];

    bool success = DRV_I2C_WriteReadTransfer(
        i2cHandle[instance],
        AVR_I2C_ADDRESS,
        &regAddr,
        1,
        rxBuf,
        AVR_DELTA_SIZE_BYTES
    );

    if (success)
    {
        for (uint8_t ch = 0; ch < AVR_NUM_CHANNELS; ch++)
        {
            uint16_t offset = ch * 2;
            touchData[instance].deltas[ch] = (int16_t)(rxBuf[offset] | (rxBuf[offset + 1] << 8));
        }
        touchData[instance].valid = true;
        touchData[instance].readCount++;
        return AVR_STATUS_OK;
    }
    else
    {
        touchData[instance].valid = false;
        touchData[instance].errorCount++;
        return AVR_STATUS_I2C_ERROR;
    }
}

AVR_STATUS AVR_CAP_TOUCH_ReadScrollers(AVR_INSTANCE instance)
{
    if (instance >= AVR_NUM_INSTANCES)
    {
        return AVR_STATUS_NOT_INITIALIZED;
    }

    if (i2cHandle[instance] == DRV_HANDLE_INVALID)
    {
        return AVR_STATUS_NOT_INITIALIZED;
    }

    uint8_t regAddr = AVR_REG_SCROLLER_BASE;
    uint8_t rxBuf[AVR_SCROLLER_SIZE_BYTES];

    bool success = DRV_I2C_WriteReadTransfer(
        i2cHandle[instance],
        AVR_I2C_ADDRESS,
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
    AVR_CAP_TOUCH_ReadDeltas(AVR_INSTANCE_U1);
    AVR_CAP_TOUCH_ReadDeltas(AVR_INSTANCE_U2);
}

const AVR_TOUCH_DATA* AVR_CAP_TOUCH_GetData(AVR_INSTANCE instance)
{
    if (instance >= AVR_NUM_INSTANCES)
    {
        return NULL;
    }
    return &touchData[instance];
}

/*============================================================================
 * EIC Initialization and ISR Handlers
 *============================================================================*/

void AVR_CAP_TOUCH_SetTaskHandle(void *handle)
{
    avrTaskHandle = (TaskHandle_t)handle;
}

void AVR_CAP_TOUCH_EIC_Initialize(void)
{
    /* Enable GCLK for EIC (GCLK_ID = 4) using GCLK0 (48 MHz) */
    GCLK_REGS->GCLK_PCHCTRL[4] = GCLK_PCHCTRL_GEN_GCLK0 | GCLK_PCHCTRL_CHEN_Msk;
    while ((GCLK_REGS->GCLK_PCHCTRL[4] & GCLK_PCHCTRL_CHEN_Msk) == 0U);

    /* Reset EIC */
    EIC_REGS->EIC_CTRLA = EIC_CTRLA_SWRST_Msk;
    while ((EIC_REGS->EIC_SYNCBUSY & EIC_SYNCBUSY_SWRST_Msk) != 0U);

    /* Configure EXTINT[1] (PA10/U1) and EXTINT[3] (PA14/U2) for falling edge
     * CONFIG0 layout: each EXTINT uses 4 bits (3 SENSE + 1 FILTEN)
     *   EXTINT1: bits [7:4]  -> SENSE=0x2 (falling), FILTEN=1
     *   EXTINT3: bits [15:12] -> SENSE=0x2 (falling), FILTEN=1
     */
    EIC_REGS->EIC_CONFIG0 = (0x2UL << 4) | (1UL << 7)
                          | (0x2UL << 12) | (1UL << 15);

    /* Enable interrupts for EXTINT[1] and EXTINT[3] */
    EIC_REGS->EIC_INTENSET = (1UL << 1) | (1UL << 3);

    /* Enable EIC */
    EIC_REGS->EIC_CTRLA = EIC_CTRLA_ENABLE_Msk;
    while ((EIC_REGS->EIC_SYNCBUSY & EIC_SYNCBUSY_ENABLE_Msk) != 0U);

    /* Enable in NVIC */
    NVIC_SetPriority(4, 3);   /* EIC_EXTINT_1_IRQn = 4 */
    NVIC_EnableIRQ(4);
    NVIC_SetPriority(6, 3);   /* EIC_EXTINT_3_IRQn = 6 */
    NVIC_EnableIRQ(6);
}

/* EIC EXTINT1 ISR — PA10 falling edge from AVR U1 */
void EIC_EXTINT_1_Handler(void)
{
    EIC_REGS->EIC_INTFLAG = (1UL << 1);

    if (avrTaskHandle != NULL)
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        vTaskNotifyGiveFromISR(avrTaskHandle, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

/* EIC EXTINT3 ISR — PA14 falling edge from AVR U2 */
void EIC_EXTINT_3_Handler(void)
{
    EIC_REGS->EIC_INTFLAG = (1UL << 3);

    if (avrTaskHandle != NULL)
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        vTaskNotifyGiveFromISR(avrTaskHandle, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

