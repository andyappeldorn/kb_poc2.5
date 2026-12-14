
# System Communication Test

Build, flash, and verify the full communication chain: PC → PIC32CM bridge → 8x AVR-LA devices.

## Usage

- `/system-comm-test` — interactive (prompts for COM port and hardware status)
- `/system-comm-test <COM_PORT>` — use specified COM port (e.g., `/system-comm-test COM3`)
- `/system-comm-test <COM_PORT> build-only` — build and validate without flashing or verifying hardware

## Instructions

Execute each phase in order. Stop and report on failure. Track results for the final summary table.

---

### Phase 0: Pre-Flight Checks

1. **Verify MDB is available:**
   ```bash
   test -f "C:/Program Files/Microchip/MPLABX/v6.30/mplab_platform/bin/mdb.bat" && echo "MDB: OK" || echo "MDB: NOT FOUND"
   ```
   If not found, stop with: "Install MPLAB X IDE v6.30 or update MDB path."

2. **List COM ports:**
   ```bash
   "kb_gui/venv/Scripts/python.exe" -I "kb_gui/bridge_cli.py" ports
   ```

3. **Determine COM port:**
   - If passed as argument, use it directly.
   - If only one COM port is listed, use it automatically.
   - Otherwise, ask the user which COM port to use with `AskUserQuestion`.

4. **Check hardware debugger status** (skip if `build-only` mode):
   Ask the user with `AskUserQuestion`:
   - "Are the ICD 5 (PIC32CM) and PICkit 5 (AVR-LA) debuggers connected?"
   - Options: "Yes, both connected" / "Skip flashing (firmware already on devices)" / "Build only"
   - If the user skips flashing, jump to Phase 3 after builds complete.

---

### Phase 1: Parallel Builds

Launch three parallel fork agents:

**Agent 1 — AVR-LA Build:**
```bash
cd "avr-la_cap/cmake/avr-la_cap/default/"
cmake --preset avr_la_cap_default_conf 2>&1
cmake --build . 2>&1
```
Report PASS/FAIL, warning count, and check ELF timestamp:
```bash
ls -la "avr-la_cap/out/avr-la_cap/default.elf"
```

**Agent 2 — PIC32CM Build:**
```bash
cd "pic32cm-le_bridge/cmake/pic32cmle_bridge/default/"
cmake --preset pic32cmle_bridge_default_conf 2>&1
cmake --build . 2>&1
```
Report PASS/FAIL, warning count, and check ELF timestamp:
```bash
ls -la "pic32cm-le_bridge/out/pic32cmle_bridge/default.elf"
```

**Agent 3 — Python Validation:**
```bash
"kb_gui/venv/Scripts/python.exe" -I -c "import py_compile; py_compile.compile('kb_gui/keyboard_visualizer.py', doraise=True)"
"kb_gui/venv/Scripts/python.exe" -I -c "import py_compile; py_compile.compile('kb_gui/bridge_cli.py', doraise=True)"
```
Report PASS/FAIL.

**Gate:** If any build fails, stop and report errors. Do not proceed to flash.

Display build results:
```
Phase 1: Build Results
======================
Component       Status    Warnings    ELF Timestamp
---------       ------    --------    -------------
AVR-LA          PASS      0           2026-12-12 14:30
PIC32CM         PASS      0           2026-12-12 14:31
Python          PASS      —           —
```

If `build-only` mode, skip to Phase 5 (Report).

---

### Phase 2: Flash Firmware (Sequential)

Flashing is sequential — only one mdb session at a time.

**Step 2a — Flash AVR-LA (PICkit 5 / UPDI):**
```bash
cd "avr-la_cap"
"C:/Program Files/Microchip/MPLABX/v6.30/mplab_platform/bin/mdb.bat" mdb_program.txt 2>&1 | grep -v "^Dec\|^INFO:\|^SLF4J\|^WARNING"
```
Check output for "Program Succeeded" or errors. Report PASS/FAIL.

Note: The PICkit 5 programs whichever AVR is connected to the UPDI line. All 8 AVRs run identical firmware. Ask the user if they need to flash additional AVRs (cable swap required) or if one is sufficient.

**Step 2b — Flash PIC32CM bridge (ICD 5 / SWD):**
```bash
cd "pic32cm-le_bridge"
"C:/Program Files/Microchip/MPLABX/v6.30/mplab_platform/bin/mdb.bat" mdb_program.txt 2>&1 | grep -v "^Dec\|^INFO:\|^SLF4J\|^WARNING"
```
Check output for "Program Succeeded" or errors. Report PASS/FAIL.

**Step 2c — Post-flash boot delay:**
Wait 3 seconds for the PIC32CM to boot, initialize USB CDC, and start its I2C tasks.

**Gate:** If either flash fails, stop and report. Common failures:
- "No tool found" → debugger not connected or not recognized
- "Could not connect" → check SWD/UPDI wiring, board power
- "Verification failed" → possible hardware issue

---

### Phase 3: CLI Communication Verification

**Step 3a — Poll AVR status:**
```bash
"kb_gui/venv/Scripts/python.exe" -I "kb_gui/bridge_cli.py" <COM_PORT> poll
```

Parse the output. Count how many AVRs report "connected":

- **8/8 connected** → PASS. Proceed to stream test.
- **1-7 connected** → PARTIAL. Report which AVRs are missing. Suggest checking:
  - AVR enable pins (GPIO_AVRn_EN) for missing devices
  - I2C bus pull-ups on the corresponding SERCOM
  - Physical connections on the specific bus:
    - AVR1-2: SERCOM4 (PA12/PA13)
    - AVR3-4: SERCOM2 (PA08/PA09)
    - AVR5-6: SERCOM1 (PA16/PA17)
    - AVR7-8: SERCOM0 (PA22/PA23)
- **0 connected / timeout** → FAIL. Check:
  - Is the COM port correct?
  - Is the bridge powered and USB connected?
  - Try re-running: `bridge_cli.py ports` to verify port is still available
  - Run MDB diagnostics (Step 3c)

**Step 3b — Stream test (on poll success):**
```bash
"kb_gui/venv/Scripts/python.exe" -I "kb_gui/bridge_cli.py" <COM_PORT> stream on
"kb_gui/venv/Scripts/python.exe" -I "kb_gui/bridge_cli.py" <COM_PORT> listen 3
"kb_gui/venv/Scripts/python.exe" -I "kb_gui/bridge_cli.py" <COM_PORT> stream off
```
Expected: >0 packets received, 0 checksum errors, ~100 pkt/s rate. Report results.

**Step 3c — MDB diagnostics (on poll failure):**

If poll fails or returns partial results, run the bridge diagnostic script to inspect I2C bus state:
```bash
cd "pic32cm-le_bridge"
"C:/Program Files/Microchip/MPLABX/v6.30/mplab_platform/bin/mdb.bat" mdb_diagnose.txt 2>&1 | grep -v "^Dec\|^INFO:\|^SLF4J\|^WARNING"
```
This reads `appData.state`, `touchData[].valid`, `readCount`, `errorCount`, and SERCOM status registers. Report findings to help identify which I2C bus or AVR is failing.

---

### Phase 4: GUI Launch and Visual Verification

After CLI verification passes, offer to launch the GUI for visual confirmation.

Ask the user: "Launch the GUI for visual verification?" (Yes / Skip)

If yes:

1. **Close the CLI serial connection** (it should already be closed from Phase 3).

2. **Launch the GUI:**
   ```bash
   start "" "kb_gui/venv/Scripts/python.exe" "kb_gui/keyboard_visualizer.py"
   ```

3. **Start the debug log monitor:**
   ```
   Monitor({
     command: 'until [ -f "kb_gui/debug.log" ]; do sleep 0.5; done; tail -f "kb_gui/debug.log" | grep -E --line-buffered "TX cmd:|RX:|AVR\\[|FAILED|TIMEOUT|ERROR|checksum"',
     description: "system-comm-test: GUI debug log",
     timeout_ms: 600000
   })
   ```

4. **Instruct the user:**
   - Select the COM port and click Connect
   - Click "Poll AVR Status" — verify all 8 AVRs show green with id=0xD1
   - Enable streaming — verify live touch data appears
   - Confirm the system is working

---

### Phase 5: Summary Report

Print the final summary:

```
System Communication Test — Summary
=====================================
Step                        Status      Details
----                        ------      -------
MDB available               PASS/FAIL   v6.30
COM port                    PASS/FAIL   <port>
AVR-LA build                PASS/FAIL   N warnings
PIC32CM build               PASS/FAIL   N warnings
Python validation           PASS/FAIL   2/2 files
AVR-LA flash (PICkit 5)     PASS/FAIL/SKIP
PIC32CM flash (ICD 5)       PASS/FAIL/SKIP
AVR poll                    PASS/PARTIAL/FAIL   X/8 connected
Stream test                 PASS/FAIL/SKIP      N pkts, N errors
GUI verification            PASS/SKIP
=====================================
Result: ALL PASS / PARTIAL / FAIL
```

## Key Paths

| Item | Path |
|------|------|
| MDB | `C:/Program Files/Microchip/MPLABX/v6.30/mplab_platform/bin/mdb.bat` |
| AVR build dir | `avr-la_cap/cmake/avr-la_cap/default/` |
| PIC32CM build dir | `pic32cm-le_bridge/cmake/pic32cmle_bridge/default/` |
| AVR ELF | `avr-la_cap/out/avr-la_cap/default.elf` |
| PIC32CM ELF | `pic32cm-le_bridge/out/pic32cmle_bridge/default.elf` |
| AVR flash script | `avr-la_cap/mdb_program.txt` |
| PIC32CM flash script | `pic32cm-le_bridge/mdb_program.txt` |
| PIC32CM diagnose | `pic32cm-le_bridge/mdb_diagnose.txt` |
| Bridge CLI | `kb_gui/bridge_cli.py` |
| Python venv | `kb_gui/venv/Scripts/python.exe` |
| GUI | `kb_gui/keyboard_visualizer.py` |
| Debug log | `kb_gui/debug.log` |

## Hardware Requirements

- PICkit 5 connected via USB (AVR-LA programming, UPDI interface)
- ICD 5 connected via USB (PIC32CM programming, SWD interface)
- POC2.5 board powered externally (`poweroptions.powerenable = false` in mdb scripts)
- USB cable from PIC32CM board to PC (provides COM port via USB CDC)

## I2C Bus Reference (for diagnosing partial failures)

| AVR Devices | I2C Bus | SERCOM | Pins | Addresses |
|-------------|---------|--------|------|-----------|
| AVR1, AVR2 | Bus 0 | SERCOM4 | PA12/PA13 | 0x51, 0x50 |
| AVR3, AVR4 | Bus 1 | SERCOM2 | PA08/PA09 | 0x51, 0x50 |
| AVR5, AVR6 | Bus 2 | SERCOM1 | PA16/PA17 | 0x51, 0x50 |
| AVR7, AVR8 | Bus 3 | SERCOM0 | PA22/PA23 | 0x51, 0x50 |
