---
name: mcc-pin-config-update-needed
description: MCC pin_configurations.csv and component YMLs still have old pin names (AVR1/2 on SERCOM2, AVR3/4 on SERCOM4) — needs updating to match actual schematic
metadata:
  type: project
---

The MCC configuration files for the PIC32CM bridge still reflect the inherited prototype's pin assignments. The firmware code (avrConfig table in avr_cap_touch.c) has been corrected, but the MCC project files have not.

**Why:** The pin custom names in MCC (e.g., GPIO_AVR3_EN on PA04) may not match the actual schematic net names. The I2C bus-to-SERCOM mapping in the MCC component YMLs may also be stale. Keeping MCC in sync prevents confusion if the project is regenerated.

**How to apply:** When ready, update:
- `pin_configurations.csv` — swap custom names for AVR1/2 and AVR3/4 GPIO pins (EN, INT)
- Verify SERCOM component YMLs match the corrected mapping (SERCOM4=AVR1/2, SERCOM2=AVR3/4)
- Also fix AVR8_INT (PB03) pin config — currently no pull-up, may need one if AVR8 is unpopulated
