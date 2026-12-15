# AVR-LA Bootloader — Implementation Status

**Date:** 2026-12-15

## What was built

### avr-la_boot/ (new project)
- I2C client bootloader for AVR32LA28
- Same I2C address scheme as application (0x50/0x51 based on ADDR1 pin)
- Device ID: 0xB1 (vs 0xD1 for application)
- Boot flow: check EEPROM flag → validate app CRC16 → jump to app or stay in bootloader
- Commands over I2C: ERASE_APP, WRITE_PAGE, VERIFY_CRC, BOOT_APP, SET_BOOT_FLAG
- 128-byte page buffer at register 0x10–0x8F for firmware transfer
- EEPROM shared state: boot version, app version, boot flag, CRC16, app size in pages
- NVM write: page erase, page write with verify, CRC16 calculation, app jump
- Optimized: 2.9KB with -Os, no UART/printf (stripped per dev plan)
- BOOTSIZE fuse = 0x08 (4096-byte boot section, app starts at 0x1000)

### avr-la_cap/ (modified)
- Added `REG_BOOT_CMD` (0xF4) — write SET_BOOT_FLAG or RESET to enter bootloader
- Writes app version to EEPROM on init
- `user.cmake` prepared for linker relocation (commented out for standalone use)
- BOOTSIZE fuse reverted to 0x0 for standalone operation

### pic32cm-le_bridge/ (modified)
- Added `BOOT_WRITE_REG` (0x03): write to AVR I2C register via bridge
- Added `BOOT_READ_REG` (0x04): read from AVR I2C register via bridge
- Protocol: `[0x55, cmd, avr_idx, reg, len, data..., checksum]`

### kb_gui/bridge_cli.py (modified)
- `readreg <avr> <reg_hex> <len>` — read AVR register through bridge
- `writereg <avr> <reg_hex> <data_hex>` — write AVR register through bridge
- `fwupdate <binary_file>` — full firmware update flow (not yet end-to-end tested)

## Hardware verification results (2026-12-14)

| Test | Result |
|------|--------|
| Flash bootloader standalone to AVR1 | PASS — id=0xB1 on poll |
| Flash updated app back to AVR1 | PASS — id=0xD1, streaming 298 pkts/0 errors |
| Combined hex (boot + app) flash | PASS — correct address ranges programmed |
| Bridge BOOT_READ_REG pass-through | PASS — read AVR registers through bridge |
| Bridge BOOT_WRITE_REG pass-through | PASS — write + read-back verified |
| readreg / writereg CLI commands | PASS |

## Known issues

### 1. Bridge poll hangs when AVR is in bootloader mode
When any AVR runs the bootloader (not the touch app), the bridge's identity read cycle blocks. The bridge tries I2C reads to all 8 AVRs and times out on unresponsive ones, preventing the poll response from being sent. The bridge AVR task needs a timeout mechanism or the poll flow needs to bypass the full identity read when an AVR is in bootloader mode.

### 2. EEPROM metadata not written during firmware update
The bootloader's VERIFY_CRC and BOOT_APP commands read CRC and page count from EEPROM. The GUI firmware update flow writes pages to flash but doesn't yet write the EEPROM metadata (CRC, size_pages) through the bootloader. Need to either:
- Add an EEPROM write command to the bootloader register interface, or
- Have the bootloader auto-compute and store CRC after all pages are written

### 3. Dual-image not yet end-to-end tested
The combined hex flash works, but the boot flow (bootloader validates CRC → jumps to app) hasn't been verified because of issues #1 and #2 above.

### 4. AVR4 consistently not responding
I2C Bus 1 (SERCOM2, PA08/PA09) has intermittent failures due to weak internal pull-ups only. AVR4 was consistently missing across all test sessions. External 4.7kΩ pull-ups recommended for the next board revision.

## Remaining work

### To complete bootloader (requires these issues fixed)
1. **Add EEPROM write command** to bootloader — new boot command that writes CRC and size to EEPROM
2. **Fix bridge poll timeout** — add timeout or bypass for identity reads when AVR is in boot mode
3. **Enable BOOTSIZE + linker relocation** in avr-la_cap (uncomment user.cmake, set BOOTSIZE fuse)
4. **End-to-end test**: flash combined image → boot into app → send reset-to-bootloader from GUI → update firmware → verify new app runs

### Nice to have
5. GUI firmware update panel in keyboard_visualizer.py
6. Progress reporting during page writes
7. Per-AVR firmware version comparison (skip if already up to date)

## File reference

| Item | Path |
|------|------|
| Bootloader project | `avr-la_boot/` |
| Bootloader main | `avr-la_boot/config.mcc/main.c` |
| Bootloader registers | `avr-la_boot/config.mcc/i2c_registers.{c,h}` |
| NVM write/CRC | `avr-la_boot/config.mcc/nvm_write.{c,h}` |
| EEPROM helpers | `avr-la_boot/config.mcc/eeprom.{c,h}` |
| Bootloader fuses | `avr-la_boot/config.mcc/mcc_generated_files/system/src/config_bits.c` |
| Bootloader cmake | `avr-la_boot/cmake/avr-la_boot/default/` |
| Bootloader build | `cmake --preset avr_la_boot_default_conf && cmake --build .` |
| Bootloader MDB flash | `avr-la_boot/mdb_program.txt` |
| Combined hex flash | `avr-la_boot/mdb_program_combined.txt` |
| App boot command reg | `avr-la_cap/config.mcc/i2c_registers.{c,h}` (REG_BOOT_CMD at 0xF4) |
| App linker relocation | `avr-la_cap/cmake/avr-la_cap/default/user.cmake` (commented out) |
| Bridge pass-through | `pic32cm-le_bridge/config.mcc/src/app.{c,h}`, `avr_cap_touch.{c,h}` |
| CLI firmware update | `kb_gui/bridge_cli.py` (fwupdate command) |
| Development plan | `docs/avr-la_bootloader_development` |
