#include "cap_stream.h"
#include "avr_cap_touch.h"
#include <string.h>

/*============================================================================
 * Sensor-to-position mapping tables (from Dell_U1/U2 cap_stream.c)
 *
 * U1: 28 letter/special key sensors -> HID byte positions 4-42
 * U2: sensors 0-9 are number keys, 10-12 are palm, 13-27 are slider segments
 *============================================================================*/

static const uint8_t u1_sensor_to_position[AVR_NUM_CHANNELS] = {
    42, 40, 19, 18, 12, 24, 28, 23, 21,  8, 25,  6, 27, 29,  4, 22,
     7,  9, 10, 15, 14, 13, 11, 16, 17,  5, 20, 26
};

/* U2: sensors 0-9 map to number keys, 10-12 to palm bytes, rest unused (0xFF) */
static const uint8_t u2_sensor_to_position[AVR_NUM_CHANNELS] = {
    0x27,  /* sensor 0:  '0' key (byte 39) */
    0x1E,  /* sensor 1:  '1' key (byte 30) */
    0x1F,  /* sensor 2:  '2' */
    0x20,  /* sensor 3:  '3' */
    0x21,  /* sensor 4:  '4' */
    0x22,  /* sensor 5:  '5' */
    0x23,  /* sensor 6:  '6' */
    0x24,  /* sensor 7:  '7' */
    0x25,  /* sensor 8:  '8' */
    0x26,  /* sensor 9:  '9' */
    108,   /* sensor 10: left palm */
    109,   /* sensor 11: center palm */
    110,   /* sensor 12: right palm */
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF,  /* sensors 13-17: slider segments */
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF,  /* sensors 18-22 */
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF   /* sensors 23-27 */
};

/*============================================================================
 * Private state
 *============================================================================*/

static uint8_t sequence_number;

/*============================================================================
 * Private helpers
 *============================================================================*/

static uint8_t scale_delta(int16_t delta)
{
    if (delta <= 0)
    {
        return 0;
    }
    if (delta >= CAP_STREAM_MAX_DELTA)
    {
        return 255;
    }
    return (uint8_t)((delta * 255) / CAP_STREAM_MAX_DELTA);
}

/*============================================================================
 * Public API
 *============================================================================*/

uint8_t CAP_STREAM_BuildPacket(uint8_t *pktBuf)
{
    uint8_t data[CAP_STREAM_DATA_SIZE];
    uint8_t checksum = 0;
    uint8_t i;

    const AVR_TOUCH_DATA *u1 = AVR_CAP_TOUCH_GetData(AVR_INSTANCE_U1);
    const AVR_TOUCH_DATA *u2 = AVR_CAP_TOUCH_GetData(AVR_INSTANCE_U2);

    memset(data, 0, CAP_STREAM_DATA_SIZE);

    /* Map U1 sensor deltas to protocol byte positions */
    if (u1 != NULL && u1->valid)
    {
        for (i = 0; i < AVR_NUM_CHANNELS; i++)
        {
            uint8_t pos = u1_sensor_to_position[i];
            if (pos < CAP_STREAM_DATA_SIZE)
            {
                uint8_t val = scale_delta(u1->deltas[i]);
                if (val > data[pos])
                {
                    data[pos] = val;
                }
            }
        }
    }

    /* Map U2 sensor deltas to protocol byte positions */
    if (u2 != NULL && u2->valid)
    {
        for (i = 0; i < AVR_NUM_CHANNELS; i++)
        {
            uint8_t pos = u2_sensor_to_position[i];
            if (pos < CAP_STREAM_DATA_SIZE)
            {
                uint8_t val = scale_delta(u2->deltas[i]);
                if (val > data[pos])
                {
                    data[pos] = val;
                }
            }
        }

        /* Scroller data from QTM touch library (read via I2C scroller registers) */
        data[111] = (u2->scrollerDelta[0] > 255) ? 255 : (uint8_t)u2->scrollerDelta[0];
        data[112] = u2->scrollerPosition[0];
        data[113] = (u2->scrollerDelta[1] > 255) ? 255 : (uint8_t)u2->scrollerDelta[1];
        data[114] = u2->scrollerPosition[1];
        data[115] = (u2->scrollerDelta[2] > 255) ? 255 : (uint8_t)u2->scrollerDelta[2];
        data[116] = u2->scrollerPosition[2];

        /* Spacebar key (byte 44, HID 0x2C) from scroller 0 delta */
        {
            uint8_t val = (u2->scrollerDelta[0] > 255) ? 127 : (uint8_t)(u2->scrollerDelta[0] / 2);
            if (val > data[44])
            {
                data[44] = val;
            }
        }
    }

    /* Compute checksum (XOR of all 117 data bytes) */
    for (i = 0; i < CAP_STREAM_DATA_SIZE; i++)
    {
        checksum ^= data[i];
    }

    /* Assemble packet: SYNC + SEQ + DATA + CHECKSUM */
    pktBuf[0] = CAP_STREAM_SYNC_BYTE;
    pktBuf[1] = sequence_number++;
    memcpy(&pktBuf[2], data, CAP_STREAM_DATA_SIZE);
    pktBuf[2 + CAP_STREAM_DATA_SIZE] = checksum;

    return CAP_STREAM_PACKET_SIZE;
}
