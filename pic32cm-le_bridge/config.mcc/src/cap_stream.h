#ifndef CAP_STREAM_H
#define CAP_STREAM_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * Protocol Constants (matches Dell_U1/U2 PROTOCOL.md)
 *============================================================================*/

#define CAP_STREAM_SYNC_BYTE     0xAA
#define CAP_STREAM_PACKET_SIZE   120   /* SYNC + SEQ + 117 data + CHECKSUM */
#define CAP_STREAM_DATA_SIZE     117
#define CAP_STREAM_MAX_DELTA     512   /* Full-scale delta for 8-bit scaling */

/*============================================================================
 * Public API
 *============================================================================*/

/**
 * @brief Build a stream packet from all 8 AVR-LA I2C delta readings.
 *
 * @param pktBuf  Output buffer, must be at least CAP_STREAM_PACKET_SIZE bytes
 * @return Number of bytes written (always CAP_STREAM_PACKET_SIZE on success)
 */
uint8_t CAP_STREAM_BuildPacket(uint8_t *pktBuf);

#ifdef __cplusplus
}
#endif

#endif /* CAP_STREAM_H */
