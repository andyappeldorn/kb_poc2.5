# Pre-commit testing rules

Before committing changes, run `/pre-commit-check` to verify the changes are safe.

## What to test per change type

### Python (kb_gui/)
* Syntax check with `py_compile` on all modified `.py` files
* Verify no stale references to removed variables, functions, or UI tags
* Import check: confirm modified modules import without error

### C firmware (avr-la_cap/, pic32cm-le_bridge/)
* Build the affected project(s) with cmake/ninja to verify compilation
  * AVR: `cmake --preset avr_la_cap_default_conf` then `cmake --build` from `avr-la_cap/cmake/avr-la_cap/default/`
  * PIC32CM: `cmake --preset pic32cmle_bridge_default_conf` then `cmake --build` from `pic32cm-le_bridge/cmake/pic32cmle_bridge/default/`
* Grep for stale references (renamed registers, removed defines)

### Protocol or cross-project changes
* Run `/cross-check` to verify shared constants are consistent across avr-la_cap, pic32cm-le_bridge, and kb_gui

### Hardware-dependent (best-effort, not blocking)
* If hardware is connected, test with `bridge_cli.py poll` or mdb scripts
* These are recommended but do not block a commit if hardware is unavailable
