# PIC32CMLE Bridge - USB CDC Cap Touch Bridge

## Project Overview
USB CDC (Communications Device Class) virtual COM port bridge firmware for PIC32CM2532LE00048 (ARM Cortex-M23, 48MHz). Reads capacitive touch sensor delta values from two AVR DA devices over I2C and streams them out the USB CDC port.

## Hardware
- **MCU:** PIC32CM2532LE00048
- **USB:** Full Speed device, VBUS sense on PA23
- **Clock:** DFLL48M at 48MHz (required for USB FS)
- **Debug:** ICD 5
- **I2C Bus 1 (Dell U1):** SERCOM1 — PA08 (SDA), PA09 (SCL), PA10 (INT), PA11 (EN)
- **I2C Bus 2 (Dell U2):** SERCOM2 — PA12 (SDA), PA13 (SCL), PA14 (INT), PA15 (EN)
- **I2C Slaves:** AVR128DA48 cap touch controllers, address 0x50, 28 channels each

## Architecture
- MPLAB Harmony v3 framework
- FreeRTOS v11.1.0 (preemptive, 1000Hz tick, 8KB heap)
- USB Device CDC class (single COM port instance)
- Endpoints: EP0 control (64B), EP1 IN interrupt (16B), EP2 IN/OUT bulk (64B)
- VID/PID: 0x04D8/0x000A
- I2C Master: DRV_I2C synchronous (blocking) mode, 100kHz, 2 instances

## FreeRTOS Tasks
| Task | Stack | Priority | Period | Purpose |
|------|-------|----------|--------|---------|
| USB_DEVICE_TASKS | 1024 | 1 | 10ms | USB device layer |
| DRV_USBFSV1_TASKS | 1024 | 1 | 10ms | USB FS driver |
| AVR_I2C_Tasks | 256 | 2 | 10ms | Read cap touch deltas from both AVRs |
| APP_Tasks | 128 | 1 | tight | USB CDC state machine |

## Progress

### 2026-07-28
- [x] Project restructured from `pic32cmle_bridge/` subdirectory to root
- [x] MCC-generated USB CDC framework committed (drivers, FreeRTOS, peripherals)
- [x] Integrated CDC application logic into app.c/app.h
  - USB device event handler (attach/detach on VBUS, configuration handling)
  - CDC event handler (line coding, control line state, read/write completion)
  - State machine: INIT → WAIT_FOR_CONFIGURATION → READ → WRITE (echo loop)
- [x] Build verified clean (XC32 v5.10, 36/36 targets, ~19KB code)
- Rollback point: commit `bbdec71`

### 2026-07-01
- [x] MCC: Added I2C drivers for SERCOM1 (DRV_I2C_INDEX_0) and SERCOM2 (DRV_I2C_INDEX_1)
- [x] MCC: Configured INT and EN GPIO pins for both AVR connections

### 2026-08-03
- [x] Created AVR cap touch I2C driver (`avr_cap_touch.c/.h`)
  - Reads 28-channel int16 delta values from each AVR DA at register 0x10
  - Uses DRV_I2C_WriteReadTransfer (blocking) with register-pointer protocol
  - Tracks read count and error count per instance
  - Provides `AVR_CAP_TOUCH_GetCdcBuffer()` for USB CDC transmission (112 bytes: 56 U1 + 56 U2)
- [x] Added FreeRTOS task `F_AVR_CAP_TOUCH_Tasks` (priority 2, 10ms period)
- [x] I2C initialization happens inside the task (after scheduler starts, required for synchronous DRV_I2C)

### TODO
- [ ] Wire `AVR_CAP_TOUCH_GetCdcBuffer()` into USB CDC write path (replace echo)
- [ ] Define CDC packet framing protocol (header, sync, checksum)
- [ ] Use INT GPIO pins to trigger reads only when data is ready (instead of polling)
- [ ] Update VID/PID and descriptor strings for production
- [ ] Increase app task stack size if needed (currently 128 words / 512 bytes)
- [ ] Add I2C error recovery / retry logic
- [ ] Test enumeration on Windows/Linux/Mac hosts
