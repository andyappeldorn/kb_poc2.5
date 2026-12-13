---
name: impact
description: Analyze the cross-project impact of a proposed change across avr-la_cap, pic32cm-le_bridge, and kb_gui
---

# Cross-Project Impact Analysis

Given a description of a proposed change, identify all files and code locations across the three projects that would need updating.

## Instructions

The user provides a change description as the argument, e.g.:
- `/impact adding a new command 0x03 for reading error counts`
- `/impact changing PACKET_SIZE from 120 to 128`
- `/impact adding a new I2C register at 0x04 for channel count`

### Step 1: Identify affected constants and patterns

Parse the change description to determine what keywords, constants, and code patterns are affected. For example:
- A new command → affects command defines, ProcessCommand switch, GUI send/parse methods
- A packet size change → affects PACKET_SIZE, buffer sizes, checksum offsets
- A new register → affects register defines in AVR and bridge, read functions

### Step 2: Launch parallel fork agents

Launch three fork agents in parallel, one per project:

**Agent 1: AVR (avr-la_cap)**
Search `avr-la_cap/config.mcc/` for:
- Related `#define` constants in `i2c_registers.h`
- Register map code in `i2c_registers.c`
- Any references in `main.c`

**Agent 2: Bridge (pic32cm-le_bridge)**
Search `pic32cm-le_bridge/config.mcc/src/` for:
- Protocol constants in `app.h`, `cap_stream.h`, `avr_cap_touch.h`
- Command processing in `app.c` (`APP_ProcessCommand`, `APP_Build*Response`)
- I2C read functions in `avr_cap_touch.c`
- Stream building in `cap_stream.c`

**Agent 3: GUI (kb_gui)**
Search `kb_gui/keyboard_visualizer.py` for:
- Protocol constants (top of file, lines 48-76)
- `SerialManager` methods: `send_*`, `_process_cmd_response`, `_process_buffer`
- UI callbacks: `on_*_click` functions
- `update_frame` display logic

### Step 3: Report

For each project, list:
1. **Files affected** with line numbers
2. **What to change** — specific constants, function modifications, new code needed
3. **Dependencies** — which changes must happen before others (e.g., bridge defines before GUI constants)

Format as a checklist the user can work through:

```
## AVR (avr-la_cap)
- [ ] `i2c_registers.h` — add/modify register define
- [ ] `i2c_registers.c` — update register map initialization

## Bridge (pic32cm-le_bridge)
- [ ] `app.h` — add/modify command constant
- [ ] `app.c` — add case in APP_ProcessCommand
- [ ] `avr_cap_touch.h` — add register define mirror

## GUI (kb_gui)
- [ ] `keyboard_visualizer.py:72` — add CMD constant
- [ ] `keyboard_visualizer.py` SerialManager — add send method
- [ ] `keyboard_visualizer.py` _process_cmd_response — add parse case

## Docs
- [ ] `pic32cm-le_bridge/README.md` — update protocol table
- [ ] `kb_gui/README.md` — update command table
```
