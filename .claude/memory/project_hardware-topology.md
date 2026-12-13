---
name: hardware-topology
description: Verified I2C bus mapping, AVR addresses, and peripheral routing for POC2.5 board
metadata:
  type: project
---

Verified 2026-12-12 against schematic and live hardware.

**I2C Bus Mapping (PIC32CM → AVR-LA):**
- SERCOM4 (PA12/PA13) → DRV_I2C_INDEX_3 → AVR1 (0x51), AVR2 (0x50)
- SERCOM2 (PA08/PA09) → DRV_I2C_INDEX_2 → AVR3 (0x51), AVR4 (0x50)
- SERCOM1 (PA16/PA17) → DRV_I2C_INDEX_1 → AVR5 (0x51), AVR6 (0x50)
- SERCOM0 (PA22/PA23) → DRV_I2C_INDEX_0 → AVR7 (0x51), AVR8 (0x50)

**Address pattern:** Odd AVRs have ADDR1 grounded → 0x51. Even AVRs have ADDR1 floating (pull-up) → 0x50.

**AVR TWI routing:** `PORTMUX.TWIROUTEA = 0x3` → TWI0 on PA0 (SDA) / PA1 (SCL).

**AVR UART routing:** `PORTMUX.USARTROUTEA = 0x3` → USART0 on PD4 (TX) / PD5 (RX), 115200 baud.

**Pull-ups:** Internal pull-ups on both PIC32CM (MCC PORT_Initialize) and AVR (MCC pin init) sides. No external pull-ups on board.

**Why:** The project was inherited from a previous prototype (POC2) with different pin assignments. The original code had SERCOM2↔SERCOM4 swapped and addresses inverted. [[mcc-pin-config-update-needed]]
