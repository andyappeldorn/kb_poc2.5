---
name: pre-commit-check
description: Run automated checks on uncommitted changes before committing — syntax, build, stale references, and cross-project consistency
---

# Pre-Commit Check

Analyze uncommitted changes and run appropriate verification checks.

## Instructions

### Step 1: Identify what changed

Run `git diff --name-only` and `git diff --cached --name-only` to get the list of modified files. Classify each file into:
- **python**: files under `kb_gui/` ending in `.py`
- **avr**: files under `avr-la_cap/` (C source, headers, MCC config)
- **bridge**: files under `pic32cm-le_bridge/` (C source, headers, MCC config)
- **docs**: files under `docs/`
- **other**: anything else

Report the file list grouped by category.

### Step 2: Run checks per category

Run all applicable checks in parallel where possible. Track pass/fail for each.

#### Python checks (if python files changed)
1. **Syntax check**: Run `python -I -c "import py_compile; py_compile.compile('<file>', doraise=True)"` for each modified `.py` file
2. **Import check**: Run `python -I -c "import importlib.util; spec = importlib.util.spec_from_file_location('m', '<file>'); mod = importlib.util.module_from_spec(spec)"` to verify the module structure is valid
3. **Stale reference scan**: For each modified file, check `git diff <file>` for removed function/variable definitions and grep the rest of the file to confirm no stale references remain

#### AVR firmware checks (if avr files changed)
1. **Build**: From `avr-la_cap/cmake/avr-la_cap/default/`, run:
   ```
   cmake --preset avr_la_cap_default_conf
   cmake --build .
   ```
   Report success/failure and any warnings.
2. **Stale reference scan**: If defines or functions were renamed/removed, grep the project for leftover references

#### Bridge firmware checks (if bridge files changed)
1. **Build**: From `pic32cm-le_bridge/cmake/pic32cmle_bridge/default/`, run:
   ```
   cmake --preset pic32cmle_bridge_default_conf
   cmake --build .
   ```
   Report success/failure and any warnings.
2. **Stale reference scan**: If defines or functions were renamed/removed, grep the project for leftover references

#### Cross-project checks (if avr OR bridge OR protocol-related python changed)
1. Run `/cross-check` to verify shared constants are consistent

### Step 3: Report results

Print a summary table:

```
Pre-Commit Check Results
========================
Category        Check                   Status
--------        -----                   ------
Python          Syntax                  PASS / FAIL
Python          Import                  PASS / FAIL
Python          Stale references        PASS / FAIL
AVR             Build                   PASS / FAIL / SKIP (no changes)
Bridge          Build                   PASS / FAIL / SKIP (no changes)
Cross-project   Constant consistency    PASS / FAIL / SKIP (no cross-project changes)
```

If all checks pass, report: **All checks passed — safe to commit.**

If any check fails, report failures with details and do NOT proceed with a commit.
