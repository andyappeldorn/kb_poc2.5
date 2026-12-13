---
name: mcc-pin-config-update-needed
description: MCC pin_configurations.csv and component YMLs still have old pin names (AVR1/2 on SERCOM2, AVR3/4 on SERCOM4) — needs updating to match actual schematic
metadata:
  type: project
---

Resolved (2026-12-12): I2C pull-ups added to all 8 SERCOM pins in MCC. AVR8_INT (PB03) fixed to Input with pull-up. Runtime pull-up workaround removed.

**Remaining:** GPIO custom names (AVR_EN/INT) in MCC may not match schematic net names for pins 7-12 (PB08, PB09, PA04, PA05, PA06, PA07). Needs schematic verification at readable resolution.
