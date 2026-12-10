# PIC32CMLE Bridge I2C Register Map Protocol

**Version:** 1.0  
**Date:** August 2026

---

## Overview

The PIC32CM2532LE00048 bridge reads capacitive touch data from two AVR128DA48 devices (Dell U1 and Dell U2) over I2C, merges the data into a single CAP stream packet, and sends it to the host PC over USB CDC. This document defines the I2C register map on each AVR-DA and the interrupt handshake protocol.

---

## I2C Physical Layer

| Parameter | Value |
|-----------|-------|
| Bus Speed | 400 kHz (Fast Mode) |
| Client Address | 0x50 (both U1 and U2, on separate buses) |
| Bus Topology | PIC32CMLE master, one AVR-DA client per SERCOM |

| Instance | SERCOM | AVR Device | Interrupt Pin |
|----------|--------|------------|---------------|
| U1 | SERCOM1 | AVR128DA48 (letter keys) | PA10 → EIC EXTINT[1] |
| U2 | SERCOM2 | AVR128DA48 (number keys + sliders) | PA14 → EIC EXTINT[3] |

---

## Interrupt Handshake

The AVR-DA asserts an active-low interrupt line to signal fresh data is available. The PIC32CMLE detects the falling edge via EIC and reads the register map.

```
AVR-DA main loop:
  touch_process() completes (measurement_done)
  → I2C_REG_Update() called:
      1. INT line → HIGH (de-assert from previous cycle)
      2. Compute new deltas, scrollers, etc.
      3. cli(); memcpy delta_shadow → reg_map; sei();
      4. INT line → LOW (assert: new data ready)

PIC32CMLE:
  EIC falling edge detected
  → ISR fires → vTaskNotifyGiveFromISR()
  → I2C task wakes
  → Reads delta registers (and scroller registers for U2)
  → INT stays LOW until next I2C_REG_Update() cycle
```

**Key design point**: INT is de-asserted at the *start* of the next update cycle, not on I2C STOP. This allows the bridge to perform multiple I2C read transactions without the interrupt line toggling between them.

---

## AVR-DA Register Map (256 bytes)

### Common Registers (U1 and U2)

| Address | Size | Access | Name | Description |
|---------|------|--------|------|-------------|
| 0x00 | 1 | RO | DEVICE_ID | 0xD1 (U1) or 0xD2 (U2) |
| 0x01 | 1 | RO | FW_VERSION | Firmware version (0x10) |
| 0x02 | 1 | RO | NUM_CHANNELS | Number of sensors (28) |
| 0x03 | 1 | RO | STATUS | Bit 0: any key in detect |
| 0x04-0x0F | 12 | — | (reserved) | Unused on U1; scroller data on U2 (see below) |
| 0x10-0x47 | 56 | RO | DELTA | 28 × int16_t LE (signal − reference) |
| 0x48-0x7F | 56 | RO | SIGNAL | 28 × uint16_t LE (raw signal) |
| 0x80-0xB7 | 56 | RO | REFERENCE | 28 × uint16_t LE (baseline reference) |
| 0xB8-0xD3 | 28 | RO | KEY_STATE | 28 × uint8_t (bit 7 = in detect) |
| 0xD4-0xEF | 28 | RW | THRESHOLD | 28 × uint8_t (per-key detect threshold) |
| 0xF0-0xF3 | 4 | RW | RECAL_REQUEST | 32-bit bitmask (write 1 to recalibrate) |
| 0xF4-0xFF | 12 | RO | SCROLLER | 3 scrollers × 4 bytes (U2 only) |

### Scroller Registers (U2 only, 0xF4-0xFF)

Each scroller occupies 4 bytes:

| Offset | Size | Name | Description |
|--------|------|------|-------------|
| +0 | 2 | CONTACT_SIZE | uint16_t LE — touch contact size (sum of deltas) |
| +2 | 1 | POSITION | uint8_t — centroid position (0-255, 8-bit resolution) |
| +3 | 1 | STATE | uint8_t — bit 0: touch active, bit 1: position changed |

| Address Range | Scroller | Sensors | Function |
|---------------|----------|---------|----------|
| 0xF4-0xF7 | Scroller 0 | 13-17 | Space bar slider |
| 0xF8-0xFB | Scroller 1 | 18-22 | Vertical slider |
| 0xFC-0xFF | Scroller 2 | 23-27 | Horizontal slider |

---

## Bridge Read Sequence

For each AVR that asserts its interrupt:

**U1 (letter keys):**
1. Read 56 bytes from register 0x10 (deltas only)

**U2 (number keys + scrollers):**
1. Read 56 bytes from register 0x10 (deltas)
2. Read 12 bytes from register 0xF4 (scroller data)

---

## Delta Shadow Buffer

To prevent torn reads during I2C transactions, each AVR-DA uses a shadow buffer:

1. Deltas are computed into a local `delta_shadow[]` array
2. Interrupts are disabled (`cli()`)
3. Shadow is copied to `reg_map` via `memcpy`
4. Interrupts are re-enabled (`sei()`)
5. INT line asserted LOW

This ensures the I2C client callback always reads a consistent snapshot from `reg_map`.

---

## USB CDC Output (CAP Stream)

The bridge merges data from both AVRs into the standard CAP stream protocol (see `KB_GUI/PROTOCOL.md`):

| Parameter | Value |
|-----------|-------|
| Packet Size | 120 bytes |
| Format | 0xAA + SEQ + 117 data bytes + XOR checksum |
| Rate | ~10 ms (interrupt-driven from AVR measurement rate) |

### Data Mapping

| CAP Stream Bytes | Source | Content |
|------------------|--------|---------|
| 4-29 | U1 sensors 0-27 | Letter keys (A-Z + specials) |
| 30-39 | U2 sensors 0-9 | Number row (1-0) |
| 44 | U2 scroller 0 | Space bar (contact_size / 2) |
| 108-110 | U2 sensors 10-12 | Palm presence (left, center, right) |
| 111-112 | U2 scroller 0 | Space bar delta + position |
| 113-114 | U2 scroller 1 | Slider 1 delta + position |
| 115-116 | U2 scroller 2 | Slider 2 delta + position |

### Delta Scaling

Raw int16_t deltas from AVR are scaled to uint8_t (0-255):
- Negative deltas → 0
- Deltas ≥ 512 → 255
- Linear scale: `(delta * 255) / 512`

### Merge Strategy

When both U1 and U2 map to the same byte position, the maximum value is used.

---

## Sensor-to-Position Mapping

### U1 (28 letter/special key sensors)

| Sensor | CAP Byte | Key |
|--------|----------|-----|
| 0 | 42 | Backspace |
| 1 | 40 | Enter |
| 2 | 19 | P |
| 3 | 18 | O |
| 4 | 12 | I |
| 5 | 24 | U |
| 6 | 28 | Y |
| 7 | 23 | T |
| 8 | 21 | R |
| 9 | 8 | E |
| 10 | 25 | V |
| 11 | 6 | C |
| 12 | 27 | X |
| 13 | 29 | Z |
| 14 | 4 | A |
| 15 | 22 | S |
| 16 | 7 | D |
| 17 | 9 | F |
| 18 | 10 | G |
| 19 | 15 | L |
| 20 | 14 | K |
| 21 | 13 | J |
| 22 | 11 | H |
| 23 | 16 | M |
| 24 | 17 | N |
| 25 | 5 | B |
| 26 | 20 | Q |
| 27 | 26 | W |

### U2 (28 sensors: 10 number keys + 3 palm + 15 slider segments)

| Sensor | CAP Byte | Function |
|--------|----------|----------|
| 0 | 39 | '0' key |
| 1 | 30 | '1' key |
| 2 | 31 | '2' key |
| 3 | 32 | '3' key |
| 4 | 33 | '4' key |
| 5 | 34 | '5' key |
| 6 | 35 | '6' key |
| 7 | 36 | '7' key |
| 8 | 37 | '8' key |
| 9 | 38 | '9' key |
| 10 | 108 | Left palm |
| 11 | 109 | Center palm |
| 12 | 110 | Right palm |
| 13-17 | — | Space bar slider segments (scroller 0) |
| 18-22 | — | Vertical slider segments (scroller 1) |
| 23-27 | — | Horizontal slider segments (scroller 2) |

---

## Revision History

| Version | Date | Changes |
|---------|------|---------|
| 1.0 | 2026-08 | Initial specification |
