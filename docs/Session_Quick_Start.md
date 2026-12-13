# Session Quick Start Guide

How to get everything running for a development session on the POC2.5 capacitive keyboard project.

## Prerequisites

- POC2.5 board powered via USB-C
- ICD 5 connected via USB to PC (for PIC32CM debugging)
- PICkit 5 connected via USB to PC (for AVR programming)

## 1. Build Firmware

### PIC32CM Bridge
```bash
cd pic32cm-le_bridge
cmake --build _build/pic32cmle_bridge/default
# Output: out/pic32cmle_bridge/default.elf
```

### AVR-LA (all 8 AVRs share this firmware)
```bash
cd avr-la_cap
cmake --build _build/avr-la_cap/default
# Output: out/avr-la_cap/default.elf
```

Or use VS Code: **Ctrl+Shift+B** in the respective project workspace.

## 2. Flash Firmware

### PIC32CM via mdb (from Claude or terminal)
```bash
cd pic32cm-le_bridge
"C:/Program Files/Microchip/MPLABX/v6.30/mplab_platform/bin/mdb.bat" mdb_program.txt
```

### AVR via IDE
Flash each AVR using MPLAB X / VS Code debug launch (PICkit 5, UPDI interface). All 8 AVRs get the same `avr-la_cap` firmware.

### AVR via mdb (if configured)
```bash
cd avr-la_cap
"C:/Program Files/Microchip/MPLABX/v6.30/mplab_platform/bin/mdb.bat" mdb_program.txt
```

## 3. Start the GUI

```bash
cd kb_gui
venv\Scripts\activate
python keyboard_visualizer.py
```

### GUI Controls
1. **Bridge Port** — select the PIC32CM USB CDC COM port, click Connect
2. **Poll AVR Status** — query all 8 AVR device IDs (should show `0xD1 v1.0`)
3. **Stop/Start Stream** — toggle cap touch data streaming
4. **Heatmap** — touch keys to see sensor response

## 4. Debug Monitoring

### GUI Debug Log (from Claude)
Ask Claude to start the debug monitor:
```
start monitor
```
Or manually:
```bash
tail -f kb_gui/debug.log | grep -v "UI: avr_valid"
```

### AVR UART Diagnostic
Connect a terminal (PuTTY, TeraTerm) to the AVR's USART0 TX pin at **115200 baud**. On boot, it prints I2C configuration:
```
AVR-LA I2C diag started
  I2C addr: 0x51
  TWIROUTEA: 0x03
  TWI0.SCTRLA: 0xE1
  ...
```

### PIC32CM Live Debug via mdb (from Claude)
Claude can read live firmware state directly — no IDE needed:
```bash
cd pic32cm-le_bridge
"C:/Program Files/Microchip/MPLABX/v6.30/mplab_platform/bin/mdb.bat" mdb_diagnose.txt
```

This halts the target for ~1 second, reads app state, AVR touch data, and I2C register status, then resumes. Output includes:
- `appData.state` — 2 = READY
- `touchData[n].valid` — 1 = AVR responding
- `touchData[n].deviceId` — 209 (0xD1)
- `touchData[n].readCount` / `errorCount` — I2C health
- SERCOM status registers — I2C bus state

## 5. Claude Skills

| Skill | Usage | Purpose |
|-------|-------|---------|
| `/cross-check` | Type in chat | Verify shared constants across all 3 projects |
| `/impact` | `/impact <change description>` | Analyze cross-project effects of a change |
| `/add-command` | Type in chat | Scaffold a new 0x55 protocol command across all projects |
| `/schematic-to-pinmap` | `/schematic-to-pinmap <file>` | Convert schematic to pin map markdown |
| `/verify-pinmap` | Type in chat | Verify pin maps match code |
| `/monitor-debug` | Type in chat | Start GUI and/or AVR UART debug monitors |

## Hardware Reference

| Document | Location |
|----------|----------|
| PIC32CM pin map | `docs/PIC32CM-LE_Pin_Map.md` |
| AVR-LA pin map | `docs/AVR-LA_Pin_Map.md` |
| Full schematic | `docs/poc2p5_main_board_sch.png` |
| Pi GDB setup (future) | `docs/Raspberry_Pi_GDB_Server_Setup.md` |
| Local GDB/mdb setup | `docs/Local_GDB_Server_Setup.md` |

## I2C Bus Quick Reference

| AVR Pair | SERCOM | Pins | Addresses |
|----------|--------|------|-----------|
| AVR 1, 2 | SERCOM4 | PA12/PA13 | 0x51, 0x50 |
| AVR 3, 4 | SERCOM2 | PA08/PA09 | 0x51, 0x50 |
| AVR 5, 6 | SERCOM1 | PA16/PA17 | 0x51, 0x50 |
| AVR 7, 8 | SERCOM0 | PA22/PA23 | 0x51, 0x50 |

Odd AVRs = 0x51 (ADDR1 grounded), Even AVRs = 0x50 (ADDR1 floating).

## USB CDC Protocol Quick Reference

| Sync | Protocol | Description |
|------|----------|-------------|
| 0xAA | Data stream | 120-byte packets, continuous when streaming enabled |
| 0x55 | Commands | Polled: `[0x55, 0x01]` = AVR status, `[0x55, 0x02, 0/1]` = stream control |

## Typical Debug Workflow

1. Build → Flash via mdb → Start GUI → Connect
2. Click **Poll AVR Status** to verify all 8 AVRs respond
3. Click **Start Stream** to see heatmap data
4. If issues: ask Claude to run `mdb_diagnose.txt` for live state inspection
5. Check `debug.log` for serial protocol issues
6. Run `/cross-check` after any protocol constant changes
