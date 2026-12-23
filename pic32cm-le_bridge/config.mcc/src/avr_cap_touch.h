#ifndef AVR_CAP_TOUCH_H
#define AVR_CAP_TOUCH_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * Configuration
 *============================================================================*/

/* I2C slave addresses — base and offset devices on each bus */
#define AVR_I2C_ADDR_BASE           0x50
#define AVR_I2C_ADDR_OFFSET         0x51

#define AVR_NUM_CHANNELS            12
#define AVR_DELTA_SIZE_BYTES        (AVR_NUM_CHANNELS * 2)  /* int16_t per channel */

/* AVR register map addresses (read only from bridge perspective) */
#define AVR_REG_DEVICE_ID           0x00
#define AVR_REG_FW_VERSION          0x01
#define AVR_REG_DELTA_BASE          0x10
#define AVR_REG_SCROLLER_BASE       0xF4
#define AVR_NUM_SCROLLERS           3
#define AVR_SCROLLER_ENTRY_SIZE     4
#define AVR_SCROLLER_SIZE_BYTES     (AVR_NUM_SCROLLERS * AVR_SCROLLER_ENTRY_SIZE)

/* I2C port topology: 4 buses, 2 AVR-LA devices per bus */
#define AVR_NUM_I2C_PORTS           4
#define AVR_CLIENTS_PER_PORT        2
#define AVR_NUM_INSTANCES           (AVR_NUM_I2C_PORTS * AVR_CLIENTS_PER_PORT) /* 8 */

/*============================================================================
 * Data Types
 *============================================================================*/

/*
 * Hardware mapping (from POC2.5 schematic):
 *
 *   DRV_I2C_INDEX  SERCOM   Pins        Base AVR   Offset AVR
 *   ─────────────  ───────  ──────────  ─────────  ──────────
 *   3              SERCOM4  PA12/PA13   AVR1       AVR2
 *   2              SERCOM2  PA08/PA09   AVR3       AVR4
 *   1              SERCOM1  PA16/PA17   AVR5       AVR6
 *   0              SERCOM0  PA22/PA23   AVR7       AVR8
 */
typedef enum {
    AVR_INSTANCE_AVR1 = 0,  /* SERCOM4, base addr  */
    AVR_INSTANCE_AVR2 = 1,  /* SERCOM4, offset addr */
    AVR_INSTANCE_AVR3 = 2,  /* SERCOM2, base addr  */
    AVR_INSTANCE_AVR4 = 3,  /* SERCOM2, offset addr */
    AVR_INSTANCE_AVR5 = 4,  /* SERCOM1, base addr  */
    AVR_INSTANCE_AVR6 = 5,  /* SERCOM1, offset addr */
    AVR_INSTANCE_AVR7 = 6,  /* SERCOM0, base addr  */
    AVR_INSTANCE_AVR8 = 7   /* SERCOM0, offset addr */
} AVR_INSTANCE;

typedef enum {
    AVR_STATUS_OK = 0,
    AVR_STATUS_I2C_ERROR,
    AVR_STATUS_NOT_INITIALIZED
} AVR_STATUS;

typedef struct {
    int16_t  deltas[AVR_NUM_CHANNELS];
    uint16_t scrollerDelta[AVR_NUM_SCROLLERS];
    uint8_t  scrollerPosition[AVR_NUM_SCROLLERS];
    uint8_t  scrollerState[AVR_NUM_SCROLLERS];
    bool     valid;
    uint32_t readCount;
    uint32_t errorCount;
    uint8_t  deviceId;
    uint8_t  fwVersion;
    bool     identityValid;
} AVR_TOUCH_DATA;

/*============================================================================
 * Public API
 *============================================================================*/

void AVR_CAP_TOUCH_Initialize(void);

AVR_STATUS AVR_CAP_TOUCH_ReadDeltas(AVR_INSTANCE instance);

AVR_STATUS AVR_CAP_TOUCH_ReadScrollers(AVR_INSTANCE instance);

void AVR_CAP_TOUCH_ReadAll(void);

const AVR_TOUCH_DATA* AVR_CAP_TOUCH_GetData(AVR_INSTANCE instance);

AVR_STATUS AVR_CAP_TOUCH_ReadIdentity(AVR_INSTANCE instance);

void AVR_CAP_TOUCH_ReadAllIdentity(void);

void AVR_CAP_TOUCH_RequestIdentityRead(void);

bool AVR_CAP_TOUCH_IsIdentityReadDone(void);

void AVR_CAP_TOUCH_ServiceIdentityRead(void);

bool AVR_CAP_TOUCH_IntPinLow(AVR_INSTANCE instance);

void AVR_CAP_TOUCH_SetTaskHandle(void *handle);

void AVR_CAP_TOUCH_EIC_Initialize(void);

AVR_STATUS AVR_CAP_TOUCH_WriteRegister(AVR_INSTANCE instance, uint8_t reg, const uint8_t *data, uint8_t len);
AVR_STATUS AVR_CAP_TOUCH_ReadRegister(AVR_INSTANCE instance, uint8_t reg, uint8_t *data, uint8_t len);

void AVR_CAP_TOUCH_SuspendPolling(AVR_INSTANCE instance);
void AVR_CAP_TOUCH_ResumePolling(AVR_INSTANCE instance);
bool AVR_CAP_TOUCH_IsPollingSuspended(AVR_INSTANCE instance);

AVR_STATUS AVR_CAP_TOUCH_PolledWriteRead(AVR_INSTANCE instance, const uint8_t *wdata, uint8_t wlen, uint8_t *rdata, uint8_t rlen);
AVR_STATUS AVR_CAP_TOUCH_PolledWrite(AVR_INSTANCE instance, const uint8_t *wdata, uint8_t wlen);

#ifdef __cplusplus
}
#endif

#endif /* AVR_CAP_TOUCH_H */
