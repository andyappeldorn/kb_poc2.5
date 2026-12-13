# Local GDB Server Setup (Windows)

Run GDB server locally on your development PC for automated debugging of PIC32CM and AVR-LA targets. No Raspberry Pi required — the debug probes are already connected via USB.

## Architecture

```
[Claude / Terminal]              [Local Machine]                   [Target Board]
                                  ┌──────────────────┐
arm-none-eabi-gdb ──localhost───> │ mdb (GDB server) │──USB──> ICD 5 ──SWD──> PIC32CM
                                  │ or OpenOCD       │
                                  │                  │──USB──> PICkit 5 ──UPDI──> AVR-LA
                                  └──────────────────┘
```

## Available Tools (Already Installed)

| Tool | Path | Purpose |
|------|------|---------|
| mdb.bat | `C:\Program Files\Microchip\MPLABX\v6.30\mplab_platform\bin\mdb.bat` | Microchip Debugger CLI — native ICD 5 / PICkit 5 support |
| arm-none-eabi-gdb | `C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.3 rel1\bin\arm-none-eabi-gdb.exe` | GDB client for PIC32CM (Cortex-M23) |
| XC32 | `C:\Program Files\Microchip\xc32\v6.00\bin\` | PIC32CM compiler toolchain |
| XC8 | `C:\Program Files\Microchip\xc8\v4.00\bin\` | AVR compiler toolchain |
| CMake | System PATH | Build system |

## Option A: Microchip Debugger (mdb) — Recommended

`mdb` has native support for ICD 5 and PICkit 5 without any CMSIS-DAP mode switching. It can program, debug, and serve GDB connections.

### Setup

Add mdb to your PATH (or use full path):
```cmd
set PATH=%PATH%;C:\Program Files\Microchip\MPLABX\v6.30\mplab_platform\bin
```

### Programming via mdb

Create a script file (e.g., `mdb_program_pic32.txt`):
```
device PIC32CM2532LE00048
set communication.interface swd
set poweroptions.powerenable true
hwtool ICD5
program "pic32cm-le_bridge/out/pic32cmle_bridge/default.elf"
quit
```

Run:
```cmd
mdb mdb_program_pic32.txt
```

### GDB Server via mdb

Create a script file (`mdb_gdbserver_pic32.txt`):
```
device PIC32CM2532LE00048
set communication.interface swd
hwtool ICD5
program "pic32cm-le_bridge/out/pic32cmle_bridge/default.elf"
server gdb 3333
```

Run in a terminal (stays open as server):
```cmd
mdb mdb_gdbserver_pic32.txt
```

Then from another terminal (or from Claude):
```bash
arm-none-eabi-gdb -batch \
  -ex "target remote localhost:3333" \
  -ex "file pic32cm-le_bridge/out/pic32cmle_bridge/default.elf" \
  -ex "monitor halt" \
  -ex "print appData" \
  -ex "quit"
```

### AVR via mdb

Create `mdb_program_avr.txt`:
```
device AVR32LA32
set communication.interface updi
hwtool pkob5
program "avr-la_cap/out/avr-la_cap/default.elf"
quit
```

> **Note:** Use `hwtool pkob5` for PICkit 5, `hwtool icd5` for ICD 5. Verify the exact device name with `mdb` interactive mode: type `device list | findstr AVR`.

## Option B: OpenOCD

If you prefer OpenOCD (open-source, more scriptable), install it and configure for CMSIS-DAP.

### Install OpenOCD

**Via Chocolatey:**
```cmd
choco install openocd
```

**Or manual download:**
1. Download from https://github.com/openocd-org/openocd/releases
2. Extract to `C:\openocd\`
3. Add `C:\openocd\bin` to PATH

### PIC32CM Config (`openocd-pic32cm.cfg`)

```tcl
adapter driver cmsis-dap
adapter speed 1000
transport select swd

# PIC32CM-LE is Cortex-M23 based (SAM family)
source [find target/at91samdXX.cfg]

# Bind to localhost only
bindto 127.0.0.1
gdb_port 3333
telnet_port 4444
```

> **Note:** The ICD 5 must be in CMSIS-DAP mode for OpenOCD. This may require a firmware mode switch in MPLAB X. If OpenOCD can't find the probe, use the mdb approach instead.

### Start OpenOCD

```cmd
openocd -f openocd-pic32cm.cfg
```

Leave this terminal open. Connect GDB from another terminal:
```bash
arm-none-eabi-gdb -batch \
  -ex "target remote localhost:3333" \
  -ex "file pic32cm-le_bridge/out/pic32cmle_bridge/default.elf" \
  -ex "monitor reset halt" \
  -ex "info reg"
```

## Claude Automation Examples

### Read Application State
```bash
arm-none-eabi-gdb -batch \
  -ex "target remote localhost:3333" \
  -ex "file pic32cm-le_bridge/out/pic32cmle_bridge/default.elf" \
  -ex "monitor halt" \
  -ex "print appData.state" \
  -ex "print appData.streamingEnabled" \
  -ex "print appData.identityQueryPending" \
  -ex "print appData.identityReadInProgress" \
  -ex "monitor resume"
```

### Dump AVR Touch Data (all 8 instances)
```bash
arm-none-eabi-gdb -batch \
  -ex "target remote localhost:3333" \
  -ex "file pic32cm-le_bridge/out/pic32cmle_bridge/default.elf" \
  -ex "monitor halt" \
  -ex "set print pretty on" \
  -ex "print touchData[0]" \
  -ex "print touchData[1]" \
  -ex "print touchData[2]" \
  -ex "print touchData[3]" \
  -ex "print touchData[4]" \
  -ex "print touchData[5]" \
  -ex "print touchData[6]" \
  -ex "print touchData[7]" \
  -ex "monitor resume"
```

### Check I2C Bus Health (SERCOM Status Registers)
```bash
arm-none-eabi-gdb -batch \
  -ex "target remote localhost:3333" \
  -ex "monitor halt" \
  -ex "echo SERCOM0 STATUS: \n" \
  -ex "monitor mdw 0x42000018 1" \
  -ex "echo SERCOM1 STATUS: \n" \
  -ex "monitor mdw 0x42000418 1" \
  -ex "echo SERCOM2 STATUS: \n" \
  -ex "monitor mdw 0x42000818 1" \
  -ex "echo SERCOM4 STATUS: \n" \
  -ex "monitor mdw 0x42001018 1" \
  -ex "monitor resume"
```

> **Note:** SERCOM base addresses for PIC32CM-LE: SERCOM0=0x42000000, SERCOM1=0x42000400, SERCOM2=0x42000800, SERCOM4=0x42001000. I2C STATUS register offset is 0x18.

### Flash and Run New Firmware
```bash
arm-none-eabi-gdb -batch \
  -ex "target remote localhost:3333" \
  -ex "monitor reset halt" \
  -ex "file pic32cm-le_bridge/out/pic32cmle_bridge/default.elf" \
  -ex "load" \
  -ex "monitor reset run"
```

### Set Breakpoint, Run, Inspect
```bash
arm-none-eabi-gdb -batch \
  -ex "target remote localhost:3333" \
  -ex "file pic32cm-le_bridge/out/pic32cmle_bridge/default.elf" \
  -ex "monitor reset halt" \
  -ex "break AVR_CAP_TOUCH_ReadIdentity" \
  -ex "continue" \
  -ex "print instance" \
  -ex "print success" \
  -ex "print rxBuf[0]" \
  -ex "print rxBuf[1]" \
  -ex "delete breakpoints" \
  -ex "continue"
```

## Build from CLI

No IDE needed — build directly with CMake:

**PIC32CM:**
```bash
cd pic32cm-le_bridge
cmake --build _build/pic32cmle_bridge/default --clean-first
# Output: out/pic32cmle_bridge/default.elf
```

**AVR:**
```bash
cd avr-la_cap
cmake --build _build/avr-la_cap/default --clean-first
# Output: out/avr-la_cap/default.elf
```

## Full Build + Flash + Verify Workflow

A complete automated cycle from Claude:
```bash
# 1. Build
cd pic32cm-le_bridge && cmake --build _build/pic32cmle_bridge/default

# 2. Flash via mdb
mdb mdb_program_pic32.txt

# 3. Verify via GDB
arm-none-eabi-gdb -batch \
  -ex "target remote localhost:3333" \
  -ex "file out/pic32cmle_bridge/default.elf" \
  -ex "monitor halt" \
  -ex "print appData.state" \
  -ex "monitor resume"
```

## Potential Claude Skill: `/build-flash`

This workflow could be wrapped into a skill that:
1. Builds the specified project via CMake
2. Programs the target via mdb
3. Verifies the firmware is running by reading a known variable
4. Reports success/failure

## Troubleshooting

| Issue | Solution |
|-------|----------|
| `mdb` not found | Add MPLAB X bin to PATH: `set PATH=%PATH%;C:\Program Files\Microchip\MPLABX\v6.30\mplab_platform\bin` |
| `Error: Could not find tool` | Check USB connection, try `mdb` interactive mode and type `hwtool list` |
| GDB `Connection refused` | mdb GDB server not running, or wrong port |
| `Cannot access memory` | Target halted in wrong state — try `monitor reset halt` |
| Build fails with CMake | Run from the project root, ensure XC32/XC8 are in PATH |
| OpenOCD can't find CMSIS-DAP | Probe may not be in CMSIS-DAP mode — use mdb instead |
| `Remote 'g' packet reply is too long` | GDB architecture mismatch — ensure using arm-none-eabi-gdb for PIC32CM |
