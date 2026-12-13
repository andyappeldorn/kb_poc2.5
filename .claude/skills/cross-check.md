---
name: cross-check
description: Verify shared protocol constants and register definitions are consistent across avr-la_cap, pic32cm-le_bridge, and kb_gui
---

# Cross-Project Consistency Check

Scan all three projects for shared constants and report mismatches.

## Instructions

Launch three parallel fork agents to extract constants from each project, then compare results and report a table.

### Agent 1: AVR (avr-la_cap)
Grep `avr-la_cap/config.mcc/i2c_registers.h` for:
- `I2C_REG_ADDRESS` (expected: 0x50)
- `I2C_REG_DEVICE_ID_VAL` (expected: 0xD1)
- `I2C_REG_FW_VERSION_VAL` (expected: 0x10)
- `REG_DEVICE_ID` (expected: 0x00)
- `REG_FW_VERSION` (expected: 0x01)
- `REG_DELTA_BASE` (expected: 0x10)

Also grep `avr-la_cap/config.mcc/mcc_generated_files/touch/touch.h` for:
- `DEF_NUM_CHANNELS` (expected: matches AVR_NUM_CHANNELS in bridge)

### Agent 2: Bridge (pic32cm-le_bridge)
Grep these files in `pic32cm-le_bridge/config.mcc/src/`:
- `app.h`: `APP_CMD_SYNC_BYTE`, `APP_CMD_QUERY_AVR_STATUS`, `APP_CMD_SET_STREAMING`, `APP_CMD_RESPONSE_SIZE`
- `avr_cap_touch.h`: `AVR_I2C_ADDR_BASE`, `AVR_I2C_ADDR_OFFSET`, `AVR_REG_DEVICE_ID`, `AVR_REG_FW_VERSION`, `AVR_REG_DELTA_BASE`, `AVR_NUM_INSTANCES`, `AVR_NUM_CHANNELS`, `AVR_DELTA_SIZE_BYTES`, `AVR_NUM_SCROLLERS`, `AVR_SCROLLER_ENTRY_SIZE`, `AVR_SCROLLER_SIZE_BYTES`
- `cap_stream.h`: `CAP_STREAM_SYNC_BYTE`, `CAP_STREAM_PACKET_SIZE`, `CAP_STREAM_DATA_SIZE`, `CAP_STREAM_MAX_DELTA`

### Agent 3: GUI (kb_gui)
Grep `kb_gui/keyboard_visualizer.py` for:
- `SYNC_BYTE`, `CMD_SYNC_BYTE`, `PACKET_SIZE`, `CAP_DATA_SIZE`, `CAP_DATA_OFFSET`
- `CMD_QUERY_AVR_STATUS`, `CMD_SET_STREAMING`, `CMD_RESPONSE_SIZE`, `AVR_COUNT`
- Scroller constants: `SCROLLER_SPACE_DELTA`, `SCROLLER_SPACE_POS`, etc.
- Palm byte positions: `PALM_BYTE_LEFT`, `PALM_BYTE_CENTER`, `PALM_BYTE_RIGHT`

### Comparison

After all agents return, build a comparison table. For constants that exist in multiple projects, verify values match:

| Constant | AVR | Bridge | GUI | Status |
|----------|-----|--------|-----|--------|
| Stream sync byte | — | 0xAA | 0xAA | ✓ or MISMATCH |
| Command sync byte | — | 0x55 | 0x55 | ... |
| Packet size | — | 120 | 120 | ... |
| Data size | — | 117 | 117 | ... |
| Cmd response size | — | 28 | 28 | ... |
| Query AVR cmd | — | 0x01 | 0x01 | ... |
| Stream cmd | — | 0x02 | 0x02 | ... |
| AVR count | — | 8 | 8 | ... |
| I2C base addr | 0x50 | 0x50 | — | ... |
| I2C offset addr | — | 0x51 | — | ... |
| Device ID reg | 0x00 | 0x00 | — | ... |
| FW version reg | 0x01 | 0x01 | — | ... |
| Delta base reg | 0x10 | 0x10 | — | ... |

### Data Structure Verification

Also verify these implicit data structure agreements by checking code patterns:

| Structure | AVR | Bridge | GUI | Check |
|-----------|-----|--------|-----|-------|
| Delta format | int16_t LE (2 bytes/ch) | `rxBuf[offset] \| (rxBuf[offset+1] << 8)` | — | Types match |
| Channel count | DEF_NUM_CHANNELS | AVR_NUM_CHANNELS (28) | — | Values match |
| Delta payload | NUM_CHANNELS × 2 bytes | AVR_DELTA_SIZE_BYTES (56) | — | 28×2 = 56 |
| Scroller entry | — | AVR_SCROLLER_ENTRY_SIZE (4) | 2 bytes delta + 1 pos per scroller | Struct sizes match |
| AVR status entry | — | 3 bytes (conn + id + ver) per AVR | `offset = 2 + (i * 3)` | Entry size = 3 |
| Response total | — | APP_CMD_RESPONSE_SIZE (28) | CMD_RESPONSE_SIZE (28) | 2 + 8×3 + 2 = 28 |
| Stream checksum | — | XOR of 117 data bytes | XOR of data bytes | Algorithm matches |

Report the table, flag any MISMATCH lines, and suggest fixes.
