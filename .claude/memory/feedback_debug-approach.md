---
name: debug-approach
description: Preferred debugging methods — printf on AVR UART, file logging with Monitor for GUI
metadata:
  type: feedback
---

Use printf-based debugging on the AVR UART (USART0, 115200 baud, PD4 TX) for firmware diagnostics.
Use Python logging to `kb_gui/debug.log` with the Monitor tool for GUI/serial diagnostics.

**Why:** Breakpoints in I2C ISR context halt the processor and cause bus timeouts. Printf and file logging are non-invasive. The Monitor tail + grep pattern gives real-time visibility without flooding context.

**How to apply:** For firmware I2C issues, add printf in the AVR main loop (not ISR). For GUI serial issues, use `_dbg.debug()` and filter the Monitor to exclude per-frame noise (e.g., `grep -v "UI: avr_valid"`).
