---
name: monitor-debug
description: Start parallel debug monitors for GUI log and/or AVR UART to correlate firmware and GUI behavior in real time
---

# Debug Monitor

Start one or more debug monitors to watch system activity in real time.

## Instructions

Usage:
- `/monitor-debug` — start GUI debug log monitor (default)
- `/monitor-debug gui` — start GUI debug log monitor only
- `/monitor-debug all` — start both GUI and AVR UART monitors

### GUI Debug Log Monitor

Watch `kb_gui/debug.log` for serial command/response activity. Filter out per-frame noise.

```
Monitor({
  command: 'until [ -f "kb_gui/debug.log" ]; do sleep 0.5; done; tail -f "kb_gui/debug.log" | grep --line-buffered -v "^.*UI: avr_valid"',
  description: "KB GUI debug log",
  timeout_ms: 1800000
})
```

Key events to watch for:
- `TX cmd:` — command sent to bridge
- `RX:` — response received from bridge
- `checksum` — packet validation results
- `AVR[1-8]:` — per-AVR status data
- `FAILED` / `TIMEOUT` — errors

### AVR UART Monitor

Watch a serial terminal log file for AVR diagnostic printf output. The user must redirect their terminal's output to a file first (e.g., PuTTY session log, or `cat /dev/ttyUSBx > avr_uart.log`).

Ask the user for the log file path, then:

```
Monitor({
  command: 'tail -f "<path_to_avr_uart_log>"',
  description: "AVR UART diagnostics",
  timeout_ms: 1800000
})
```

Key events to watch for:
- `I2C diag started` — AVR boot message
- `I2C addr:` — which address this AVR is using
- `TWI0.SSTATUS` — I2C bus activity
- `PORTC.IN` — I2C line levels (bits 2-3 for SDA/SCL if on PC2/PC3)

### Parallel Mode (all)

Start both monitors simultaneously in a single response so events from both are interleaved in the conversation. This lets you correlate:
- GUI sends command → bridge processes → AVR sees I2C activity
- AVR asserts INT → bridge reads deltas → GUI displays data

### Stopping

Use `TaskStop` with the monitor task ID when done, or monitors auto-expire after 30 minutes. Re-arm by running the skill again.

### Tips

- Start the GUI **before** starting the monitor (debug.log is created fresh on launch)
- For the AVR UART, redirect terminal output to a file — the Monitor can only tail files, not serial ports directly
- If the GUI monitor is too noisy, add more grep filters: `grep -v "pattern1\|pattern2"`
- When debugging I2C issues, watch for the gap between TX and RX timestamps — long gaps indicate I2C timeouts on the bridge
