---
name: verify-pinmap
description: Verify that pin map documentation matches the actual code — SERCOM mapping, GPIO names, addresses, PORTMUX values
---

# Verify Pin Map Against Code

Compare the pin map markdown files in `docs/` against the codebase to catch configuration drift.

## Instructions

Run with no arguments to check all pin maps, or specify one:
- `/verify-pinmap` — check all
- `/verify-pinmap PIC32CM` — check only PIC32CM
- `/verify-pinmap AVR` — check only AVR-LA

### Launch parallel fork agents

**Agent 1: PIC32CM Pin Map vs Bridge Code**

Read `docs/PIC32CM-LE_Pin_Map.md` and verify against:

1. **I2C bus mapping** — compare the SERCOM/DRV_I2C_INDEX/AVR pair table against:
   - `pic32cm-le_bridge/config.mcc/src/avr_cap_touch.c` → `avrConfig[]` table
   - `pic32cm-le_bridge/config.mcc/src/config/default/initialization.c` → DRV_I2C instance PLIB assignments

2. **I2C addresses** — compare addresses in pin map against:
   - `avr_cap_touch.h` → `AVR_I2C_ADDR_BASE`, `AVR_I2C_ADDR_OFFSET`
   - `avrConfig[]` entries for each AVR

3. **GPIO pin assignments** — compare EN/INT pin names against:
   - `pin_configurations.csv` → Custom Name column
   - `avr_cap_touch.c` → `AVR_CAP_TOUCH_IntPinLow()` switch cases (which GPIO_AVRx_INT_Get is used for each instance)

4. **PMUX values** — compare pin map PMUX column against:
   - `plib_port.c` → `PORT_PMUX[]` array values

5. **Pull-up config** — compare pin map pull-up column against:
   - `plib_port.c` → `PORT_PINCFG[]` values (bit 2 = PULLEN)
   - `pin_configurations.csv` → Pull Up column

**Agent 2: AVR Pin Map vs AVR Code**

Read `docs/AVR-LA_Pin_Map.md` and verify against:

1. **TWI routing** — compare PORTMUX.TWIROUTEA value against:
   - `avr-la_cap/config.mcc/mcc_generated_files/system/src/pins.c` → PORTMUX initialization

2. **UART routing** — compare PORTMUX.USARTROUTEA against pins.c

3. **I2C address** — compare base address against:
   - `avr-la_cap/config.mcc/i2c_registers.h` → `I2C_REG_ADDRESS`

4. **Pull-ups** — compare pin map PINCTRL values against:
   - `pins.c` → PINxCTRL register initialization

5. **Register map** — compare register addresses/sizes against:
   - `i2c_registers.h` → all REG_* defines

### Report format

```
## PIC32CM-LE Pin Map Verification
✓ I2C bus mapping: 4 buses verified
✓ I2C addresses: all 8 AVR addresses match
✓ GPIO EN pins: 8 pins verified
⚠ GPIO INT pins: PB03 (AVR8_INT) — pin map says pull-up, code says no pull-up
✓ PMUX values: all SERCOM functions match
✓ Pull-ups: 8 I2C pins have PULLEN set

## AVR-LA Pin Map Verification
✓ TWI routing: TWIROUTEA=0x03 matches
✓ UART routing: USARTROUTEA=0x03 matches
✓ I2C address: 0x50 matches
✓ Register map: 10 registers verified

## Summary: 1 warning, 0 errors
```

Flag mismatches as errors, questionable items as warnings.
