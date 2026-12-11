# PIC32CMLE Bridge - USB CDC Cap Touch Bridge

## Project Overview
USB CDC (Communications Device Class) virtual COM port bridge firmware for PIC32CM2532LE00048 (ARM Cortex-M23, 48MHz). Reads capacitive touch sensor delta values from eight AVR-LA devices over four I2C buses and streams them out the USB CDC port.

## Hardware
- **MCU:** PIC32CM2532LE00048
- **USB:** Full Speed device, VBUS sense on PA23
- **Clock:** DFLL48M at 48MHz (required for USB FS)
- **Debug:** ICD 5


## Architecture
- MPLAB Harmony v3 framework
- FreeRTOS v11.1.0 (preemptive, 1000Hz tick, 8KB heap)
- USB Device CDC class (single COM port instance)
- Endpoints: EP0 control (64B), EP1 IN interrupt (16B), EP2 IN/OUT bulk (64B)
- VID/PID: 0x04D8/0x000A
- I2C Master: DRV_I2C synchronous (blocking) mode, 100kHz, 4 instances

## I2C Bus Mapping
| DRV_I2C | SERCOM | Base AVR (0x50) | Offset AVR (0x51) |
|---------|--------|-----------------|---------------------|
| INDEX_2 | SERCOM2 (alt) | AVR1 | AVR2 |
| INDEX_3 | SERCOM4 (alt) | AVR3 | AVR4 |
| INDEX_1 | SERCOM1 | AVR5 | AVR6 |
| INDEX_0 | SERCOM0 | AVR7 | AVR8 |

## FreeRTOS Tasks
| Task | Stack | Priority | Period | Purpose |
|------|-------|----------|--------|---------|
| USB_DEVICE_TASKS | 1024 | 1 | 10ms | USB device layer |
| DRV_USBFSV1_TASKS | 1024 | 1 | 10ms | USB FS driver |
| AVR_I2C_Tasks | 512 | 2 | 100ms | Read cap touch deltas from 8 AVRs (4 buses × 2 clients) |
| APP_Tasks | 128 | 1 | tight | USB CDC state machine |