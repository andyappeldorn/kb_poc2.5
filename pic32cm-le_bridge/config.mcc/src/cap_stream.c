#include "cap_stream.h"
#include "avr_cap_touch.h"
#include <string.h>

/*============================================================================
 * Per-AVR channel-to-position mapping tables (POC2.5 key assignments)
 *
 * Each AVR-LA has 12 PTC channels (Y3-Y7, Y48-Y51, Y16-Y18).
 * Table value = data byte position in the stream packet:
 *   Regular keys (HID 0x04-0x63): position = HID code
 *   Modifier keys (HID 0xE0-0xE7): position = 100 + (HID - 0xE0)
 *   0xFF = unused channel
 *
 * Source: pic32cm-le_bridge/README.md "Key Mappings" section
 *============================================================================*/

#define MAP_UNUSED  0xFF

static const uint8_t avr_to_position[AVR_NUM_INSTANCES][AVR_NUM_CHANNELS] = {
    /* AVR1: Down, Up, RShift, Right, Enter, \|, Backspace, Delete, Insert */
    { 0x51, 0x52,  105, 0x4F, 0x28, 0x31, 0x2A, 0x4C, 0x49,
      MAP_UNUSED, MAP_UNUSED, MAP_UNUSED },

    /* AVR2: /?, Left, P, 0, F11, ', [{, -_, F12, +=, ]} */
    { 0x38, 0x50, 0x13, 0x27, 0x44, 0x34, 0x2F, 0x2D, 0x45,
      0x2E, 0x30, MAP_UNUSED },

    /* AVR3: F8, .>, [Copilot], L, I, 8, F9, O, 7, F10, ;: */
    { 0x41, 0x37, MAP_UNUSED, 0x0F, 0x0C, 0x25, 0x42, 0x12, 0x24,
      0x43, 0x33, MAP_UNUSED },

    /* AVR4: N, H, Y, M, RAlt, J, K, ,<, U, 9 */
    { 0x11, 0x0B, 0x1C, 0x10,  106, 0x0D, 0x0E, 0x36, 0x18,
      0x26, MAP_UNUSED, MAP_UNUSED },

    /* AVR5: `~, Tab, Caps, LCtrl, LShift, Esc, F1, 1, [FN], F2 */
    { 0x35, 0x2B, 0x39,  100,  101, 0x29, 0x3A, 0x1E, MAP_UNUSED,
      0x3B, MAP_UNUSED, MAP_UNUSED },

    /* AVR6: Q, 2, F3, A, W, Z, 3, F4, Win, S, E */
    { 0x14, 0x1F, 0x3C, 0x04, 0x1A, 0x1D, 0x20, 0x3D,  103,
      0x16, 0x08, MAP_UNUSED },

    /* AVR7: 4, F5, X, D, R, 5, F6, LAlt, C, F, T */
    { 0x21, 0x3E, 0x1B, 0x07, 0x15, 0x22, 0x3F,  102, 0x06,
      0x09, 0x17, MAP_UNUSED },

    /* AVR8: 6, F7, V, G, B, SB1-SB5 (spacebar segments all map to Space) */
    { 0x23, 0x40, 0x19, 0x0A, 0x05, 0x2C, 0x2C, 0x2C, 0x2C,
      0x2C, MAP_UNUSED, MAP_UNUSED },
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
    uint8_t i, ch;

    memset(data, 0, CAP_STREAM_DATA_SIZE);

    for (i = 0; i < AVR_NUM_INSTANCES; i++)
    {
        const AVR_TOUCH_DATA *avr = AVR_CAP_TOUCH_GetData((AVR_INSTANCE)i);
        if (avr == NULL || !avr->valid)
        {
            continue;
        }

        for (ch = 0; ch < AVR_NUM_CHANNELS; ch++)
        {
            uint8_t pos = avr_to_position[i][ch];
            if (pos != MAP_UNUSED && pos < CAP_STREAM_DATA_SIZE)
            {
                uint8_t val = scale_delta(avr->deltas[ch]);
                if (val > data[pos])
                {
                    data[pos] = val;
                }
            }
        }
    }

    for (i = 0; i < CAP_STREAM_DATA_SIZE; i++)
    {
        checksum ^= data[i];
    }

    pktBuf[0] = CAP_STREAM_SYNC_BYTE;
    pktBuf[1] = sequence_number++;
    memcpy(&pktBuf[2], data, CAP_STREAM_DATA_SIZE);
    pktBuf[2 + CAP_STREAM_DATA_SIZE] = checksum;

    return CAP_STREAM_PACKET_SIZE;
}
