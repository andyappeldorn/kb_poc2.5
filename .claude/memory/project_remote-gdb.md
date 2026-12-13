---
name: remote-gdb-server
description: Planned Raspberry Pi GDB server setup for remote debugging PIC32CM and AVR targets from Claude
metadata:
  type: project
---

Plan to set up a Raspberry Pi as a remote GDB server for automated debugging.

**Setup:** Pi runs two OpenOCD instances — ICD 5 on port 3333 (PIC32CM) and PICkit 5 on port 3334 (AVR-LA). Claude connects via `arm-none-eabi-gdb -batch` over TCP.

**Why:** Enables Claude to directly read registers, set breakpoints, flash firmware, and run automated I2C diagnostics without manual IDE interaction. Would have caught the SERCOM mapping issue instantly by reading touchData[].valid and SERCOM status registers.

**How to apply:** Setup guide at `docs/Raspberry_Pi_GDB_Server_Setup.md`. Key unknowns: OpenOCD support for PIC32CM-LE (Cortex-M23) and AVR UPDI via CMSIS-DAP — may need Microchip's mdb server as fallback. Both probes must be in CMSIS-DAP mode.

**Status:** Documentation created, not yet implemented. User has Pi, ICD 5, and PICkit 5 available. [[debug-approach]]
