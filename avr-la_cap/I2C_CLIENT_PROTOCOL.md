# I2C Client Register Map Protocol

## Overview

The AVR-LA capacitive touch sensor MCU operates as an I2C client (slave) device, exposing a 256-byte register map to a host controller. The host can read touch sensor data (deltas, signals, references, key states) and write configuration (thresholds, recalibration requests).

An active-low interrupt pin (`INT`) pulses after each touch measurement cycle to signal the host that fresh data is available.

## Bus Configuration

| Parameter       | Value    |
|-----------------|----------|
| I2C Address     | `0x50` (7-bit) |
| Bus Mode        | I2C Client (Slave) |
| Peripheral      | TWI0 |
| Interrupt Pin   | `IO_INT` (PF0), active-low pulse |

## Transaction Format

### Read Transaction (Host reads from client)

1. Host sends START + address byte (`0xA0`, write)
2. Host sends register pointer byte (starting register address)
3. Host sends REPEATED START + address byte (`0xA1`, read)
4. Client returns `reg_map[pointer]`, auto-incrementing the pointer on each byte
5. Host sends NACK + STOP to end the read

```
Host:   [S] [0xA0] [REG_ADDR] [Sr] [0xA1] [ACK] ... [NACK] [P]
Client:                                    [DATA] ... [DATA]
```

### Write Transaction (Host writes to client)

1. Host sends START + address byte (`0xA0`, write)
2. Host sends register pointer byte
3. Host sends data byte(s) — only registers in the RW region (`0xD4`–`0xF3`) are writable
4. Host sends STOP

```
Host:   [S] [0xA0] [REG_ADDR] [DATA] ... [DATA] [P]
```

Writes to read-only registers are silently ignored. The pointer auto-increments after each byte.

## Register Map

### Identification Registers (Read-Only)

| Address | Name             | Size    | Default | Description |
|---------|------------------|---------|---------|-------------|
| `0x00`  | `DEVICE_ID`      | 1 byte  | `0xD1`  | Device identifier |
| `0x01`  | `FW_VERSION`     | 1 byte  | `0x10`  | Firmware version (major.minor nibbles) |
| `0x02`  | `NUM_CHANNELS`   | 1 byte  | `12`    | Number of touch sensor channels |
| `0x03`  | `STATUS`         | 1 byte  | `0x00`  | Global status flags |

#### STATUS Register Bits

| Bit | Name           | Description |
|-----|----------------|-------------|
| 0   | `ANY_DETECT`   | Set if any sensor is currently detecting a touch |
| 7:1 | Reserved       | Read as 0 |

### Sensor Data Registers (Read-Only)

All multi-byte values are **little-endian** (LSB first).

#### Delta Values (`0x10`–`0x27`)

| Address Range         | Name          | Size               | Description |
|-----------------------|---------------|--------------------|-------------|
| `0x10` – `0x27`      | `DELTA[0..11]`| 12 x int16_t (24 bytes) | Signed delta per channel: `signal - reference` |

Access: `DELTA[n]` LSB at `0x10 + (n * 2)`, MSB at `0x10 + (n * 2) + 1`.

#### Signal Values (`0x48`–`0x5F`)

| Address Range         | Name            | Size                | Description |
|-----------------------|-----------------|---------------------|-------------|
| `0x48` – `0x5F`      | `SIGNAL[0..11]` | 12 x uint16_t (24 bytes) | Raw signal value per channel |

Access: `SIGNAL[n]` LSB at `0x48 + (n * 2)`, MSB at `0x48 + (n * 2) + 1`.

#### Reference Values (`0x80`–`0x97`)

| Address Range         | Name               | Size                | Description |
|-----------------------|--------------------|---------------------|-------------|
| `0x80` – `0x97`      | `REFERENCE[0..11]` | 12 x uint16_t (24 bytes) | Baseline reference value per channel |

Access: `REFERENCE[n]` LSB at `0x80 + (n * 2)`, MSB at `0x80 + (n * 2) + 1`.

#### Key State Values (`0xB8`–`0xC3`)

| Address Range         | Name              | Size              | Description |
|-----------------------|-------------------|-------------------|-------------|
| `0xB8` – `0xC3`      | `KEY_STATE[0..11]`| 12 x uint8_t (12 bytes) | Key state per channel |

The touch library sets bit 7 (`0x80`) when a key is in the "touched" (detect) state.

| Bit | Description |
|-----|-------------|
| 7   | Touch detected (`1` = touched, `0` = not touched) |
| 6:0 | Touch library internal state |

### Configuration Registers (Read/Write)

The writable region spans addresses `0xD4`–`0xF3`.

#### Threshold Values (`0xD4`–`0xDF`)

| Address Range         | Name                | Size              | Description |
|-----------------------|---------------------|-------------------|-------------|
| `0xD4` – `0xDF`      | `THRESHOLD[0..11]`  | 12 x uint8_t (12 bytes) | Touch detection threshold per channel |

Writing a new threshold value takes effect on the next measurement cycle. The initial values are populated from the MCC touch configuration (default: 40 per channel).

#### Recalibration Request (`0xF0`–`0xF3`)

| Address Range         | Name            | Size    | Description |
|-----------------------|-----------------|---------|-------------|
| `0xF0` – `0xF3`      | `RECAL_REQUEST` | 4 bytes | 32-bit little-endian bitmask |

Write a `1` to bit position `n` to request recalibration of channel `n`. The firmware processes the request on the next measurement cycle and clears all bits to `0` after processing.

| Byte     | Address | Channels Covered |
|----------|---------|------------------|
| Byte 0   | `0xF0`  | Channels 0–7     |
| Byte 1   | `0xF1`  | Channels 8–11 (bits 0–3 used) |
| Byte 2   | `0xF2`  | Reserved (write 0) |
| Byte 3   | `0xF3`  | Reserved (write 0) |

## Register Map Summary

```
Address   Region                     Access   Size
--------  -------------------------  ------   --------
0x00      Device ID                  RO       1 byte
0x01      Firmware Version           RO       1 byte
0x02      Number of Channels         RO       1 byte
0x03      Status                     RO       1 byte
0x04-0x0F (unused)                   --       12 bytes
0x10-0x27 Delta[0..11]               RO       24 bytes
0x28-0x47 (unused)                   --       32 bytes
0x48-0x5F Signal[0..11]              RO       24 bytes
0x60-0x7F (unused)                   --       32 bytes
0x80-0x97 Reference[0..11]           RO       24 bytes
0x98-0xB7 (unused)                   --       32 bytes
0xB8-0xC3 Key State[0..11]           RO       12 bytes
0xC4-0xD3 (unused)                   --       16 bytes
0xD4-0xDF Threshold[0..11]           RW       12 bytes
0xE0-0xEF (unused)                   --       16 bytes
0xF0-0xF3 Recalibration Request      RW       4 bytes
0xF4-0xFF (unused)                   --       12 bytes
```

## Interrupt Pin Behavior

The `INT` pin (active-low, directly driven GPIO) signals the host after each touch measurement cycle:

1. At the start of `I2C_REG_Update()`, `INT` is driven **high** (deasserted)
2. Register map data is refreshed from the touch library
3. `INT` is driven **low** (asserted) to notify the host that fresh data is ready
4. `INT` remains low until the next call to `I2C_REG_Update()`

The host should use a falling edge or low-level interrupt to detect new data availability.

## Example Host Usage

### Read all key states (12 bytes starting at 0xB8)

```
START → 0xA0 → 0xB8 → REPEATED START → 0xA1 → read 12 bytes → NACK → STOP
```

### Read delta for channel 3

```
START → 0xA0 → 0x16 → REPEATED START → 0xA1 → read 2 bytes → NACK → STOP
```

Delta address = `0x10 + (3 * 2)` = `0x16`. Result is int16_t little-endian.

### Set threshold for channel 0 to 50

```
START → 0xA0 → 0xD4 → 0x32 → STOP
```

### Recalibrate channels 0 and 5

Bitmask = `(1 << 0) | (1 << 5)` = `0x21`

```
START → 0xA0 → 0xF0 → 0x21 → 0x00 → 0x00 → 0x00 → STOP
```
