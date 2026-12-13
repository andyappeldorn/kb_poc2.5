---
name: add-command
description: Add a new protocol command across bridge firmware, GUI, and documentation in one operation
---

# Add Protocol Command

Scaffold a new command across all three projects. All commands use the 0x55 sync byte protocol.

## Instructions

### Step 1: Gather command details

Ask the user (using AskUserQuestion) for:
1. **Command ID** (next available: check `app.h` for existing APP_CMD_* defines)
2. **Command name** (e.g., `READ_ERROR_COUNTS`)
3. **Request format** — bytes sent from GUI to bridge (beyond [0x55, cmd_id])
4. **Response format** — bytes sent from bridge to GUI, or "none" for fire-and-forget
5. **What it does** — brief description of bridge-side behavior

### Step 2: Implement across projects

Make changes in this order:

#### Bridge — `pic32cm-le_bridge/config.mcc/src/app.h`
Add the command constant:
```c
#define APP_CMD_<NAME>    0x<ID>
```
If the command has a response, add a response size define.

#### Bridge — `pic32cm-le_bridge/config.mcc/src/app.c`
1. Add a case in `APP_ProcessCommand()`:
```c
case APP_CMD_<NAME>:
    // handle the command
    break;
```
2. If response needed: add `APP_Build<Name>Response()` function following the pattern of `APP_BuildIdentityResponse()` — fill buffer starting with `APP_CMD_SYNC_BYTE`, command ID, payload, XOR checksum.
3. If response needed: add trigger logic in `APP_STATE_READY` following the identity query pattern (flag → build → CDC write).

#### GUI — `kb_gui/keyboard_visualizer.py`
1. Add constant near line 72 (with other CMD_* defines):
```python
CMD_<NAME> = 0x<ID>
```
2. Add send method to `SerialManager`:
```python
def send_<name>_command(self, ...):
    if self.serial_conn and self.serial_conn.is_open:
        try:
            self.serial_conn.write(bytes([CMD_SYNC_BYTE, CMD_<NAME>, ...]))
        except serial.SerialException:
            pass
```
3. If response expected: add response size constant and parse case in `_process_cmd_response()`.
4. If UI control needed: add button callback and UI element in the connections area.

#### Documentation
Update the command protocol tables in:
- `pic32cm-le_bridge/README.md` — add to Command Protocol section
- `kb_gui/README.md` — add to Command Protocol table

### Step 3: Verify

Run `/cross-check` to confirm the new constant values are consistent across all projects.

### Existing commands for reference

| ID | Name | Request | Response |
|----|------|---------|----------|
| 0x01 | QUERY_AVR_STATUS | `[0x55, 0x01]` | 28 bytes (per-AVR status) |
| 0x02 | SET_STREAMING | `[0x55, 0x02, enable]` | None |

### Key files

- Bridge constants: `pic32cm-le_bridge/config.mcc/src/app.h`
- Bridge handler: `pic32cm-le_bridge/config.mcc/src/app.c` → `APP_ProcessCommand()`
- GUI constants: `kb_gui/keyboard_visualizer.py` lines 64-76
- GUI send: `kb_gui/keyboard_visualizer.py` → `SerialManager` class
- GUI parse: `kb_gui/keyboard_visualizer.py` → `_process_cmd_response()`
