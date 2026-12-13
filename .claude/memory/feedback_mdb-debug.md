---
name: mdb-debug-access
description: Claude can run mdb batch scripts to read PIC32CM firmware state directly — no IDE or GDB server needed
metadata:
  type: feedback
---

mdb (Microchip Debugger CLI) works from Claude via Bash tool for live target inspection.

**Why:** Eliminates the debug-paste-analyze loop. Claude can self-iterate on firmware diagnostics.

**How to apply:**
- Run: `"C:/Program Files/Microchip/MPLABX/v6.30/mplab_platform/bin/mdb.bat" <script.txt>`
- Scripts must include `program "...elf"` before `run` for symbols to resolve
- Filter mdb log noise: `2>&1 | grep -v "^Dec\|^INFO:\|^SLF4J\|^WARNING"`
- Key scripts in `pic32cm-le_bridge/`: `mdb_diagnose.txt`, `mdb_program.txt`
- `print` reads C variables, `x /mw <addr>` reads peripheral registers
- Board is externally powered: `set poweroptions.powerenable false`
- ICD 5 serial: 020054102RYN000111
