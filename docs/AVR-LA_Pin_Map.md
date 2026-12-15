# AVR-LA Client Pin Map

**Device:** AVR-LA 28-Pin (U2 shown, all 8 AVR clients use the same pinout)

## I2C (TWI0 Client)

| Function | Pin | Port | Net Name | PINCTRL |
|----------|-----|------|----------|---------|
| SDA | 26 | PA0 | AVR_x_y_SDA | 0x08 (pull-up) |
| SCL | 27 | PA1 | AVR_x_y_SCL | 0x08 (pull-up) |

- TWI0 routed via `PORTMUX.TWIROUTEA = 0x3` (ALT3: PA0/PA1)
- I2C client address: 0x50 (base) or 0x51 (offset, set by ADDR1 pin)
- Internal pull-ups enabled on I2C pins via MCC pin init

## Touch Sensor Inputs

All touch sensor pins configured with `PINCTRL = 0x04` (input sense / pull-up for self-cap).

| Pin | Port | Net Name | Description |
|-----|------|----------|-------------|
| 1 | PA3 | Pin_INNER_13 | Touch sensor (via series resistor R13) |
| 2 | PA4 | Pin_INNER_14 | Touch sensor (via R14) |
| 3 | PA5 | Pin_INNER_15 | Touch sensor (via R15) |
| 4 | PA6 | Pin_INNER_16 | Touch sensor (via R16) |
| 5 | PA7 | Pin_INNER_17 | Touch sensor (via R17) |
| 6 | PC0 | Pin_INNER_18 | Touch sensor (via R18) |
| 7 | PC1 | Pin_INNER_19 | Touch sensor (via R19) |
| 8 | PC2 | Pin_INNER_20 | Touch sensor (via R20) |
| 9 | PC3 | Pin_INNER_21 | Touch sensor (via R21) |
| 10 | PD0 | Pin_INNER_22 | Touch sensor (via R22) |
| 11 | PD1 | Pin_INNER_23 | Touch sensor (via R23) |
| 12 | PD2 | Pin_13 | Touch sensor (via R23) |

## UART (USART0)

| Function | Pin | Port | Net Name |
|----------|-----|------|----------|
| TXD | 14 | PD4 | AVRn_TxD |
| RXD | 15 | PD5 | AVRn_RxD |

- Routed via `PORTMUX.USARTROUTEA = 0x3` (ALT3: PD4/PD5)
- 115200 baud, interrupt-driven with buffer
- printf-enabled (stdout redirected to USART0)
- Touch data streamer disabled (`DEF_TOUCH_DATA_STREAMER_ENABLE = 0`)

## Address Pins (I2C Address Select)

| Pin | Port | Net Name | PINCTRL | External Pull-Up | Description |
|-----|------|----------|---------|-------------------|-------------|
| 13 | PD3 | AVRn_ADDR1 | 0x08 (pull-up) | 10K (RA4) | Lowest bit: low = addr 0x51 |
| 16 | PD6 | AVRn_ADDR2 | 0x08 (pull-up) | 10K (RA5) | Reserved for future use |
| 17 | PD7 | AVRn_ADDR3 | 0x08 (pull-up) | 10K (RA6) | Reserved for future use |

ADDR1 (PD3) read at startup before I2C init:
- High (default, pull-up) → I2C address 0x50 (base)
- Low (grounded) → I2C address 0x51 (offset)

Internal pull-ups enabled in firmware on all three ADDR pins.

## Control Signals

| Function | Pin | Port | Net Name | Direction | PINCTRL |
|----------|-----|------|----------|-----------|---------|
| Interrupt | 20 | PF0 | AVRn_INT | Output (active low, data ready) | 0x00 |
| Enable | 21 | PF1 | AVRn_EN | Input (from PIC32CM, active high) | 0x08 (pull-up) |
| Reset | 22 | PF6 | AVRn_Reset | Input | 0x00 |
| MCU Sync | 28 | PA2 | MCU_SYNC | Input (from PIC32CM) | 0x00 |

## Debug

| Function | Pin | Port | Net Name |
|----------|-----|------|----------|
| UPDI | 23 | PF7 | AVRn_UPDI |

## PORTMUX Configuration

| Register | Value | Routing |
|----------|-------|---------|
| TWIROUTEA | 0x03 | TWI0 on PA0 (SDA) / PA1 (SCL) |
| USARTROUTEA | 0x03 | USART0 on PD4 (TX) / PD5 (RX) |

## Power

| Rail | Pins |
|------|------|
| VDD1 (3.3V) | pin 18 |
| VDD2 (3.3V) | pin 24 |
| GND1 | pin 19 |
| GND2 | pin 25 |
| PAD (exposed pad) | pin 29 (GND) |

## I2C Register Map

| Address | Name | Access | Description |
|---------|------|--------|-------------|
| 0x00 | DEVICE_ID | R | Device identifier (0xD1) |
| 0x01 | FW_VERSION | R | Firmware version (0x10 = v1.0) |
| 0x02 | NUM_CHANNELS | R | Number of touch channels |
| 0x03 | STATUS | R | Bit 0: any key detect |
| 0x10-0x47 | DELTA | R | Per-channel delta values (int16_t LE) |
| 0x48-0x7F | SIGNAL | R | Per-channel signal values (uint16_t LE) |
| 0x80-0xB7 | REFERENCE | R | Per-channel reference values (uint16_t LE) |
| 0xB8-0xD3 | KEY_STATE | R | Per-channel key state (uint8_t) |
| 0xD4-0xEF | THRESHOLD | RW | Per-channel threshold (uint8_t) |
| 0xF0-0xF3 | RECAL_REQ | RW | Recalibration request bitmask (32-bit) |
