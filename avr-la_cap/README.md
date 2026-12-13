# AVR-LA Capacitive Touch Client

Capacitive touch sensing firmware for AVR-LA MCUs. Measures self-capacitance sensors and exposes data via I2C client interface to the PIC32CM bridge.

**MCU:** AVR32LA32 (28-pin)  
**IDE:** MPLAB X / VS Code with MCC  
**Touch Library:** Microchip MCC QTouch (PTC peripheral)

## Overview

All 8 AVR-LA MCUs on the POC2.5 board run identical firmware. Each measures 10-12 self-capacitance touch sensor channels connected to keyboard keys. Sensor data is exposed to the PIC32CM bridge via a 256-byte I2C register map.

The I2C client address is determined at startup by reading the ADDR1 strapping pin:
- ADDR1 high (pull-up, default): address **0x50**
- ADDR1 low (grounded): address **0x51**

## I2C Register Map

TWI0 client on PA0 (SDA) / PA1 (SCL), routed via `PORTMUX.TWIROUTEA = 0x3`.

### Read-Only Registers

| Address | Name | Size | Description |
|---------|------|------|-------------|
| 0x00 | DEVICE_ID | 1 | Device identifier (0xD1) |
| 0x01 | FW_VERSION | 1 | Firmware version (0x10 = v1.0) |
| 0x02 | NUM_CHANNELS | 1 | Number of touch channels |
| 0x03 | STATUS | 1 | Bit 0: any key detect |
| 0x10-0x47 | DELTA | 56 | Per-channel delta values (int16_t, little-endian) |
| 0x48-0x7F | SIGNAL | 56 | Per-channel raw signal values (uint16_t LE) |
| 0x80-0xB7 | REFERENCE | 56 | Per-channel reference values (uint16_t LE) |
| 0xB8-0xD3 | KEY_STATE | 28 | Per-channel key state (uint8_t) |

### Read-Write Registers

| Address | Name | Size | Description |
|---------|------|------|-------------|
| 0xD4-0xEF | THRESHOLD | 28 | Per-channel detect threshold (uint8_t) |
| 0xF0-0xF3 | RECAL_REQ | 4 | Recalibration request bitmask (32-bit LE) |

### I2C Transaction Format

**Register read** (WriteRead transfer):
1. Master writes 1-byte register address
2. Master reads N bytes starting from that address (auto-incrementing)

**Register write** (for threshold/recal registers only):
1. Master writes 1-byte register address
2. Master writes N data bytes (auto-incrementing within RW range 0xD4-0xF3)

### Interrupt Handshake

The INT pin (PF0) is driven low after each measurement cycle to signal the bridge that new data is available. The bridge reads deltas when it sees INT asserted, then INT returns high at the start of the next register update.

## UART Debug Output

USART0 on PD4 (TX) / PD5 (RX) at 115200 baud. Printf-enabled with interrupt-driven TX buffer.

On boot, prints I2C diagnostic info:
```
AVR-LA I2C diag started
  I2C addr: 0x51
  TWIROUTEA: 0x03
  TWI0.SCTRLA: 0xE1
  TWI0.SADDR: 0xA2
  TWI0.SSTATUS: 0x00
  PC2 PINCTRL: 0x0C
  PC3 PINCTRL: 0x0C
  PORTC.IN: 0x0F
```

## Address Pins

| Pin | Port | External Pull-Up | Description |
|-----|------|-------------------|-------------|
| PD3 | ADDR1 | 10K (RA4) | I2C address offset (low = +1) |
| PD6 | ADDR2 | 10K (RA5) | Reserved |
| PD7 | ADDR3 | 10K (RA6) | Reserved |

## Pin Reference

See [docs/AVR-LA_Pin_Map.md](../docs/AVR-LA_Pin_Map.md) for complete pin assignments.

## Source Files

| File | Description |
|------|-------------|
| `main.c` | Startup, address pin reading, I2C init, main touch loop |
| `i2c_registers.c / .h` | I2C register map driver (TWI0 client callback, register refresh) |
| `mcc_generated_files/touch/` | MCC QTouch library (PTC acquisition) |
| `mcc_generated_files/uart/` | USART0 driver (printf support) |
| `mcc_generated_files/i2c_client/` | TWI0 client driver |

## Project Structure

| Path | Purpose |
|------|---------|
| config.mcc | Application and MCC source files |
| _build | CMake build tree (can be deleted) |
| cmake | Generated CMake files |
| out | Final build artifacts |
| .vscode | VS Code and MPLAB project settings |
