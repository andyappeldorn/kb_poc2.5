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

#define AVR_I2C_ADDRESS             0x50
#define AVR_NUM_CHANNELS            28
#define AVR_DELTA_SIZE_BYTES        (AVR_NUM_CHANNELS * 2)  /* int16_t per channel */

/* AVR DA register map addresses (read only from bridge perspective) */
#define AVR_REG_DELTA_BASE          0x10
#define AVR_REG_SCROLLER_BASE       0xF4
#define AVR_NUM_SCROLLERS           3
#define AVR_SCROLLER_ENTRY_SIZE     4
#define AVR_SCROLLER_SIZE_BYTES     (AVR_NUM_SCROLLERS * AVR_SCROLLER_ENTRY_SIZE)

/* Number of AVR DA instances on this bridge */
#define AVR_NUM_INSTANCES           2

/*============================================================================
 * Data Types
 *============================================================================*/

typedef enum {
    AVR_INSTANCE_U1 = 0,   /* DRV_I2C_INDEX_0, SERCOM1 */
    AVR_INSTANCE_U2 = 1    /* DRV_I2C_INDEX_1, SERCOM2 */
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
} AVR_TOUCH_DATA;

/*============================================================================
 * Public API
 *============================================================================*/

/**
 * @brief Initialize the AVR cap touch driver.
 *        Opens I2C driver handles for both instances.
 *        Call from APP_Initialize() or system init.
 */
void AVR_CAP_TOUCH_Initialize(void);

/**
 * @brief Read delta values from a single AVR instance.
 *        Blocking call - uses DRV_I2C_WriteReadTransfer.
 * @param instance Which AVR (U1 or U2)
 * @return AVR_STATUS_OK on success, AVR_STATUS_I2C_ERROR on failure
 */
AVR_STATUS AVR_CAP_TOUCH_ReadDeltas(AVR_INSTANCE instance);

/**
 * @brief Read scroller data (delta, position, state) from a single AVR instance.
 *        Only meaningful for U2 which has scrollers configured.
 * @param instance Which AVR (U1 or U2)
 * @return AVR_STATUS_OK on success, AVR_STATUS_I2C_ERROR on failure
 */
AVR_STATUS AVR_CAP_TOUCH_ReadScrollers(AVR_INSTANCE instance);

/**
 * @brief Read deltas from both instances.
 */
void AVR_CAP_TOUCH_ReadAll(void);

/**
 * @brief Get pointer to the touch data for a given instance.
 * @param instance Which AVR (U1 or U2)
 * @return Pointer to AVR_TOUCH_DATA (valid for lifetime of program)
 */
const AVR_TOUCH_DATA* AVR_CAP_TOUCH_GetData(AVR_INSTANCE instance);

/**
 * @brief Store the FreeRTOS task handle used for EIC notifications.
 */
void AVR_CAP_TOUCH_SetTaskHandle(void *handle);

/**
 * @brief Initialize EIC for falling-edge detection on PA10 (U1) and PA14 (U2).
 *        Call after AVR_CAP_TOUCH_Initialize and AVR_CAP_TOUCH_SetTaskHandle.
 */
void AVR_CAP_TOUCH_EIC_Initialize(void);

#ifdef __cplusplus
}
#endif

#endif /* AVR_CAP_TOUCH_H */
