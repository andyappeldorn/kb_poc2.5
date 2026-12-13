# Hardware verification rules
* Always reference schematic documentation in `docs/` when modifying peripheral configurations (I2C, UART, GPIO pin assignments)
* Verify pin mappings against `docs/PIC32CM-LE_Pin_Map.md` and `docs/AVR-LA_Pin_Map.md` before changing I2C bus assignments, SERCOM routing, or GPIO names
* Check ELF build timestamps (`ls -la out/*/default.elf`) before debugging firmware behavior to confirm the latest code is actually running on the target
* All 8 AVR-LA MCUs run the same firmware from `avr-la_cap/` — changes affect all devices
