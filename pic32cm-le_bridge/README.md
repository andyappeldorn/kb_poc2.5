# PIC32CM-LE Bridge

Smart bridge between 8 AVR-LA capacitive touch sensor MCUs and the host PC.

**MCU:** PIC32CM2532LE00048  
**RTOS:** FreeRTOS  
**IDE:** MPLAB X / VS Code with MCC Harmony

## Architecture

The bridge reads capacitive sensor data from 8 AVR-LA clients over 4 I2C buses and streams it to the PC as a USB CDC virtual COM port. It also accepts commands from the PC for AVR status polling and stream control.

### FreeRTOS Tasks

| Task | Priority | Stack | Description |
|------|----------|-------|-------------|
| AVR_I2C_Tasks | 2 | 512 | I2C delta reads, identity reads, INT pin polling |
| APP_Tasks | 1 | 512 | USB CDC stream output, command processing |
| USB_DEVICE_Tasks | 1 | 1024 | USB device layer |
| DRV_USBFSV1_Tasks | 1 | 1024 | USB driver |

## I2C Bus Topology

4 I2C host buses, 2 AVR-LA clients per bus. Internal pull-ups enabled on all buses (no external pull-ups on board).

| AVR Pair | SERCOM | DRV_I2C_INDEX | Pins | Addresses |
|----------|--------|---------------|------|-----------|
| AVR 1, 2 | SERCOM4 | 3 | PA12/PA13 | AVR1=0x51, AVR2=0x50 |
| AVR 3, 4 | SERCOM2 | 2 | PA08/PA09 | AVR3=0x51, AVR4=0x50 |
| AVR 5, 6 | SERCOM1 | 1 | PA16/PA17 | AVR5=0x51, AVR6=0x50 |
| AVR 7, 8 | SERCOM0 | 0 | PA22/PA23 | AVR7=0x51, AVR8=0x50 |

Odd-numbered AVRs have ADDR1 grounded (address 0x51). Even-numbered AVRs have ADDR1 floating with pull-up (address 0x50).

## USB CDC Protocol

### Data Stream (0xAA)

Continuous 120-byte packets at ~100 pkt/s when streaming is enabled.

| Offset | Size | Description |
|--------|------|-------------|
| 0 | 1 | Sync byte (0xAA) |
| 1 | 1 | Sequence number (0-255, wrapping) |
| 2-118 | 117 | Sensor data (HID-mapped, 8-bit scaled deltas) |
| 119 | 1 | Checksum (XOR of 117 data bytes) |

Byte positions 4-107 map 1:1 to HID Usage IDs (0x04-0x6B). Modifiers at positions 100-107 map to HID 0xE0-0xE7. Positions 108-110 are palm sensors (left, center, right). Positions 111-116 are scroller data (delta + position pairs).

### Command Protocol (0x55)

Polled request/response protocol using sync byte 0x55, distinct from the data stream.

**AVR Status Query:**

Request: `[0x55, 0x01]` (2 bytes)

Response (28 bytes):

| Offset | Size | Description |
|--------|------|-------------|
| 0 | 1 | Sync byte (0x55) |
| 1 | 1 | Command (0x01) |
| 2-25 | 24 | 8 x AVR status: [connected, device_id, fw_version] |
| 26 | 1 | Reserved |
| 27 | 1 | Checksum (XOR of bytes 1-26) |

Connected: 0x01 = responding, 0x00 = not responding. Device ID from AVR register 0x00. FW version from register 0x01.

**Stream Control:**

Command: `[0x55, 0x02, enable]` (3 bytes)

- enable = 0x01: start streaming
- enable = 0x00: stop streaming

Streaming defaults to enabled on power-up. Resets to enabled on USB disconnect.

## Key Mappings

Source: `2026-12-08-POC2p5_Mainboard_Key_Mappings.xlsx`

85 keys across 8 AVRs (10-11 keys per AVR). Each AVR uses PTC pins XY3-XY7, XY48-XY51, XY16, and XY17.

| AVR | Keys |
|-----|------|
| AVR1 | Down, Up, R-Shift 1/2, Right, Enter, \\|, Backspace, Delete, Insert |
| AVR2 | /?, Left, P, 0, F11, ", [{, -\_, F12, +=, ]} |
| AVR3 | F8, .>, Copilot, L, I, 8, F9, O, 7, F10, ;: |
| AVR4 | N, H, Y, M, R-Alt, J, K, ,<, U, 7 |
| AVR5 | \`~, Tab, Caps, L-Ctrl, L-Shift 1/2, ESC, F1, 1, FN, F2 |
| AVR6 | Q, 2, F3, A, W, Z, 3, F4, Win, S, E |
| AVR7 | 4, 5, X, D, R, 5, F6, L-Alt, C, F, T |
| AVR8 | 6, F7, V, G, B, SB1-SB5 (spacebar segments) |

## Pin Reference

See [docs/PIC32CM-LE_Pin_Map.md](../docs/PIC32CM-LE_Pin_Map.md) for complete pin assignments.

## Source Files

| File | Description |
|------|-------------|
| `app.c / app.h` | Application state machine, USB CDC read/write, command processing |
| `avr_cap_touch.c / .h` | I2C communication with AVR-LA clients, delta and identity reads |
| `cap_stream.c / .h` | Builds 120-byte USB stream packets from sensor data |
| `config/default/tasks.c` | FreeRTOS task definitions, I2C pull-up init |

## Project Structure

| Path | Purpose |
|------|---------|
| config.mcc/src | Application source files |
| config.mcc/mcc | MCC Harmony configuration |
| _build | CMake build tree (can be deleted) |
| cmake | Generated CMake files |
| out | Final build artifacts (.elf, .hex) |
| .vscode | VS Code and MPLAB project settings |
