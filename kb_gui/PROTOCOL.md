# Capacitive Keyboard Serial Protocol Specification

**Version:** 1.0  
**Date:** January 2026

---

## Overview

This document defines the serial protocol for transmitting raw capacitive sensor data from a 104-key keyboard to a host PC. The protocol uses a byte ordering that closely mirrors USB HID Usage IDs (Usage Page 0x07) for minimal translation overhead.

---

## Physical Layer

| Parameter | Value |
|-----------|-------|
| Baud Rate | 115,200 (or 1,000,000 for high-speed) |
| Data Bits | 8 |
| Parity | None |
| Stop Bits | 1 |
| Flow Control | None |

---

## Packet Structure

Each packet contains raw capacitive sensor values for all 104 keys plus framing bytes.

```
┌──────┬────────┬─────────────────────────────────┬──────────┐
│ SYNC │ SEQ    │ CAP DATA (108 bytes)            │ CHECKSUM │
│ 0xAA │ 0-255  │ [Byte 0] [Byte 1] ... [Byte 107]│ XOR      │
└──────┴────────┴─────────────────────────────────┴──────────┘
  1B      1B              108 bytes                   1B

Total packet size: 111 bytes
```

#### Updated Packet Structure

The mapping for bytes 0-107 remains unchanged; see above tables.  
Bytes 108-116 are used for the extended palm and slider data.

```
┌──────┬────────┬───────────────────────────────────────────────┬──────────┐
│ SYNC │ SEQ    │ CAP DATA (117 bytes)                         │ CHECKSUM │
│ 0xAA │ 0-255  │ [Byte 0]...[Byte 107]...[Byte 116]           │ XOR      │
└──────┴────────┴───────────────────────────────────────────────┴──────────┘
  1B      1B             117 bytes                                 1B

Total packet size: 120 bytes
```

### Field Descriptions

| Field | Size | Description |
|-------|------|-------------|
| SYNC | 1 byte | Synchronization byte, always `0xAA` |
| SEQ | 1 byte | Sequence number (0-255, wraps around) |
| CAP DATA | 108 bytes | Raw capacitive values (0-255 each) |
| CHECKSUM | 1 byte | XOR of all CAP DATA bytes |

---

## Byte Position to HID Usage ID Mapping

The 108-byte CAP DATA section maps to HID Usage IDs as follows:

### Bytes 0-3: Reserved/Padding

| Byte | HID Code | Key | Notes |
|------|----------|-----|-------|
| 0 | — | (reserved) | Padding for alignment |
| 1 | — | (reserved) | Padding for alignment |
| 2 | — | (reserved) | Padding for alignment |
| 3 | — | (reserved) | Padding for alignment |

### Bytes 4-29: Letters (A-Z)

| Byte | HID Code | Key |
|------|----------|-----|
| 4 | 0x04 | A |
| 5 | 0x05 | B |
| 6 | 0x06 | C |
| 7 | 0x07 | D |
| 8 | 0x08 | E |
| 9 | 0x09 | F |
| 10 | 0x0A | G |
| 11 | 0x0B | H |
| 12 | 0x0C | I |
| 13 | 0x0D | J |
| 14 | 0x0E | K |
| 15 | 0x0F | L |
| 16 | 0x10 | M |
| 17 | 0x11 | N |
| 18 | 0x12 | O |
| 19 | 0x13 | P |
| 20 | 0x14 | Q |
| 21 | 0x15 | R |
| 22 | 0x16 | S |
| 23 | 0x17 | T |
| 24 | 0x18 | U |
| 25 | 0x19 | V |
| 26 | 0x1A | W |
| 27 | 0x1B | X |
| 28 | 0x1C | Y |
| 29 | 0x1D | Z |

### Bytes 30-39: Number Row (1-0)

| Byte | HID Code | Key |
|------|----------|-----|
| 30 | 0x1E | 1 |
| 31 | 0x1F | 2 |
| 32 | 0x20 | 3 |
| 33 | 0x21 | 4 |
| 34 | 0x22 | 5 |
| 35 | 0x23 | 6 |
| 36 | 0x24 | 7 |
| 37 | 0x25 | 8 |
| 38 | 0x26 | 9 |
| 39 | 0x27 | 0 |

### Bytes 40-56: Special Keys

| Byte | HID Code | Key |
|------|----------|-----|
| 40 | 0x28 | Enter |
| 41 | 0x29 | Escape |
| 42 | 0x2A | Backspace |
| 43 | 0x2B | Tab |
| 44 | 0x2C | Space |
| 45 | 0x2D | - (Minus) |
| 46 | 0x2E | = (Equal) |
| 47 | 0x2F | [ (Left Bracket) |
| 48 | 0x30 | ] (Right Bracket) |
| 49 | 0x31 | \ (Backslash) |
| 50 | 0x32 | # (Non-US Hash) |
| 51 | 0x33 | ; (Semicolon) |
| 52 | 0x34 | ' (Quote) |
| 53 | 0x35 | ` (Grave/Tilde) |
| 54 | 0x36 | , (Comma) |
| 55 | 0x37 | . (Period) |
| 56 | 0x38 | / (Slash) |

### Bytes 57-69: Function Keys & Locks

| Byte | HID Code | Key |
|------|----------|-----|
| 57 | 0x39 | Caps Lock |
| 58 | 0x3A | F1 |
| 59 | 0x3B | F2 |
| 60 | 0x3C | F3 |
| 61 | 0x3D | F4 |
| 62 | 0x3E | F5 |
| 63 | 0x3F | F6 |
| 64 | 0x40 | F7 |
| 65 | 0x41 | F8 |
| 66 | 0x42 | F9 |
| 67 | 0x43 | F10 |
| 68 | 0x44 | F11 |
| 69 | 0x45 | F12 |

### Bytes 70-82: Print/Nav Cluster & Arrows

| Byte | HID Code | Key |
|------|----------|-----|
| 70 | 0x46 | Print Screen |
| 71 | 0x47 | Scroll Lock |
| 72 | 0x48 | Pause |
| 73 | 0x49 | Insert |
| 74 | 0x4A | Home |
| 75 | 0x4B | Page Up |
| 76 | 0x4C | Delete |
| 77 | 0x4D | End |
| 78 | 0x4E | Page Down |
| 79 | 0x4F | Right Arrow |
| 80 | 0x50 | Left Arrow |
| 81 | 0x51 | Down Arrow |
| 82 | 0x52 | Up Arrow |

### Bytes 83-99: Numpad

| Byte | HID Code | Key |
|------|----------|-----|
| 83 | 0x53 | Num Lock |
| 84 | 0x54 | Keypad / |
| 85 | 0x55 | Keypad * |
| 86 | 0x56 | Keypad - |
| 87 | 0x57 | Keypad + |
| 88 | 0x58 | Keypad Enter |
| 89 | 0x59 | Keypad 1 |
| 90 | 0x5A | Keypad 2 |
| 91 | 0x5B | Keypad 3 |
| 92 | 0x5C | Keypad 4 |
| 93 | 0x5D | Keypad 5 |
| 94 | 0x5E | Keypad 6 |
| 95 | 0x5F | Keypad 7 |
| 96 | 0x60 | Keypad 8 |
| 97 | 0x61 | Keypad 9 |
| 98 | 0x62 | Keypad 0 |
| 99 | 0x63 | Keypad . |

### Bytes 100-107: Modifier Keys

| Byte | HID Code | Key |
|------|----------|-----|
| 100 | 0xE0 | Left Control |
| 101 | 0xE1 | Left Shift |
| 102 | 0xE2 | Left Alt |
| 103 | 0xE3 | Left GUI (Win/Cmd) |
| 104 | 0xE4 | Right Control |
| 105 | 0xE5 | Right Shift |
| 106 | 0xE6 | Right Alt (AltGr) |
| 107 | 0xE7 | Right GUI (Win/Cmd) |

### Bytes 108-115: Extended Features

| Byte | Feature                        | Value Range        | Description                      |
|------|--------------------------------|--------------------|----------------------------------|
| 108  | Left Palm Presence             | 0-255              | Detected value for left palm     |
| 109  | Center Palm Presence           | 0-255              | Detected value for center palm   |
| 110  | Right Palm Presence            | 0-255              | Detected value for right palm    |
| 111  | Space Bar Scroller Delta       | 0-255              | Raw delta (change) for scroller  |
| 112  | Space Bar Scroller Position    | 0-255              | Absolute position of scroller    |
| 113  | Scroller 1 Delta               | 0-255              | Raw delta (change) for scroller 1|
| 114  | Scroller 1 Position            | 0-255              | Absolute position of scroller 1  |
| 115  | Scroller 2 Delta               | 0-255              | Raw delta (change) for scroller 2|
| 116  | Scroller 2 Position            | 0-255              | Absolute position of scroller 2  |

**Note:**  
- These additional fields extend the CAP DATA section.
- For legacy/compatible operation, older firmware/GUI may ignore these fields if packet size is not extended or not needed.

---

## Conversion Functions

### Byte Position → HID Usage ID

```c
// C/Firmware
uint8_t position_to_hid(uint8_t pos) {
    if (pos < 4) {
        return 0x00;  // Reserved/padding
    } else if (pos < 100) {
        return pos;   // Direct 1:1 mapping (0x04-0x63)
    } else if (pos < 108) {
        return 0xE0 + (pos - 100);  // Modifiers
    }
    return 0x00;  // Invalid
}
```

```python
# Python/Host
def position_to_hid(pos: int) -> int | None:
    if pos < 4:
        return None  # Reserved/padding
    elif pos < 100:
        return pos   # Direct 1:1 mapping (0x04-0x63)
    elif pos < 108:
        return 0xE0 + (pos - 100)  # Modifiers
    return None  # Invalid
```

### HID Usage ID → Byte Position

```c
// C/Firmware
int8_t hid_to_position(uint8_t hid_code) {
    if (hid_code >= 0x04 && hid_code <= 0x63) {
        return hid_code;  // Direct 1:1 mapping
    } else if (hid_code >= 0xE0 && hid_code <= 0xE7) {
        return 100 + (hid_code - 0xE0);  // Modifiers
    }
    return -1;  // Invalid/unsupported
}
```

```python
# Python/Host
def hid_to_position(hid_code: int) -> int | None:
    if 0x04 <= hid_code <= 0x63:
        return hid_code  # Direct 1:1 mapping
    elif 0xE0 <= hid_code <= 0xE7:
        return 100 + (hid_code - 0xE0)  # Modifiers
    return None  # Invalid/unsupported
```

---

## Key Count Summary

| Category | Byte Range | Count |
|----------|------------|-------|
| Reserved/Padding | 0-3 | 4 |
| Letters (A-Z) | 4-29 | 26 |
| Numbers (1-0) | 30-39 | 10 |
| Special Keys | 40-56 | 17 |
| Caps + F1-F12 | 57-69 | 13 |
| Nav Cluster + Arrows | 70-82 | 13 |
| Numpad | 83-99 | 17 |
| Modifiers | 100-107 | 8 |
| **Total** | 0-107 | **108 bytes** (104 keys + 4 padding) |

---

## Example Packet

A complete packet with all keys at rest (baseline ~20) except 'A' pressed (value 220):

```
AA 00 00 00 00 00 DC 14 14 14 14 14 14 14 14 14 ...
│  │  └──────────┴──┴─ Bytes 0-3: padding (0)
│  │                 └─ Byte 4 (A): 0xDC = 220 (pressed)
│  │                    └─ Bytes 5+: ~20 (baseline)
│  └─ SEQ: 0x00
└─ SYNC: 0xAA
```

---

## Timing

At 115,200 baud with 111-byte packets:
- Bits per packet: 111 × 10 = 1,110 bits (including start/stop)
- Max packets/sec: 115,200 ÷ 1,110 ≈ **103 packets/sec**

At 1,000,000 baud (1 Mbaud):
- Max packets/sec: 1,000,000 ÷ 1,110 ≈ **900 packets/sec**

---

## Revision History

| Version | Date | Changes |
|---------|------|---------|
| 1.0 | 2026-01 | Initial specification |
