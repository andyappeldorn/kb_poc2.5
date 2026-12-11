# Capacitive Keyboard Visualizer — Features and Operation

This document describes the GUI features and how to operate the tool. The application connects to capacitive keyboard firmware over serial (two ports: U1 and U2) and visualizes/tunes sensor data per key.

---

## Overview

- **Purpose:** Visualize capacitive key data, tune per-key hover/press thresholds, run automated calibration, and optionally forward key events to the system.
- **Protocol:** Serial packets per PROTOCOL.md (sync, 117-byte cap data, checksum). Two MCUs (U1: A–Z keys; U2: numeric/misc keys) are supported via two serial connections.
- **Config persistence:** Per-key tuning is stored in `configuration.csv` and loaded at startup.

---

## Main Window

### Serial connection (U1 and U2)

- **U1 Port (A–Z):** Dropdown for port, baud combo (default 460800), **Connect** / **Disconnect** button, status text.
- **U2 Port (Num/Misc):** Same for the second MCU.
- **Refresh Ports:** Reloads the list of available COM ports.
- Status shows green when connected and the port name; red when disconnected.

### Visualization and forwarding

- **Visualization** dropdown:
  - **Heatmap** — Key color reflects raw sensor value (gradient).
  - **Threshold** — Gray below threshold, green when above press threshold (with hysteresis).
  - **Raw Values** — Numeric raw value drawn on each key.
  - **Key Tuning** — Per-key hover threshold (bottom half) and press threshold (top half) overlaid as numbers on each key.
- **Forward Keys to System** — When enabled (and pynput available), key press/release events are sent to the OS as keyboard input. Status text shows “ACTIVE” or “Disabled”.

### Stats and scroller line

- **Stats line:** Pressed count, hovering count, average/max value, packet count (U1/U2), errors, packet rate; when forwarding is on, forwarded key count.
- **Scroller line:** Delta and position for Space bar, Scroller 1, and Scroller 2 (protocol bytes 111–116). When forwarding is enabled, Scroller 2 position can drive screen brightness (Windows, wmi) and Scroller 1 position can drive system volume (pycaw).

### Keyboard graphic

- 87-key TKL layout; keys show state (idle / hover / pressed) and color or numbers depending on visualization mode.
- **Palm sensors** — Three bars under the spacebar (Left, Center, Right) from protocol bytes 108–110.
- **Click a key** — Opens the per-key tuning window for that key.

### Global tuning sliders (under the keymap)

- **Global tuning from sliders:** One row with:
  - **Press:** Threshold and Hysteresis sliders.
  - **Hover:** Threshold and Hysteresis sliders.
- **Set all keys from sliders** — Applies the current slider values to every key’s tuning config and **saves** to `configuration.csv`. Use this to set a global default and persist it.

### Legend

- Color scale for the Heatmap mode (0–255) appears below the tuning controls.

---

## Configuration file (`configuration.csv`)

- **Location:**
  - When run from source: same directory as `keyboard_visualizer.py`.
  - When run as a bundled .exe: same directory as the executable.
- **Contents:** One row per key: `hid_code`, `hover_threshold`, `hover_hysteresis`, `touch_threshold`, `touch_hysteresis`, `baseline`.
- **Load:** At startup, the GUI loads `configuration.csv` if present and applies values to per-key config. Missing keys use global default thresholds.
- **Save:**
  - From **main form:** “Set all keys from sliders” writes the full per-key config to `configuration.csv`.
  - From **tuning window:** “Save values to configuration.csv” writes the current key’s values (and all other keys already in config) to `configuration.csv`, then closes the tuning window.

---

## Per-key tuning window

Opened by **clicking a key** on the keyboard graphic.

### Delta bar

- Vertical bar, scale 0–255.
- **Blue fill** — Current delta (value − baseline).
- **pk** — Peak delta since the window was opened (or since last “Reset peak”).
- **H** — Hover threshold (green line).
- **P** — Press threshold (red line).
- **Reset peak** — Clears the peak marker so a new maximum is tracked.

### Current value

- **Current delta:** Single numeric line (no raw/baseline in UI).

### Active thresholds (editable)

- **Hover:** Threshold and hysteresis (integer inputs).
- **Touch (press):** Threshold and hysteresis.
- **Baseline** — Offset subtracted from raw value to get delta; **Set baseline now (no touch)** sets baseline to the current raw reading.

### Calibration percentages

- **Hover %** and **Press %** — Used by automated tuning (defaults 60% and 140%). Values are global for the session and persist when opening the tuning window for other keys.
- Caption line shows: “Calibration: hover delta → Hover X%, Press Y%”.

### Automated calibration

- **Start Automated Tuning** — Prompts: “Hover over the key” → **Next** → 1 s settle → 10 samples averaged.
- Result: hover threshold = average × (Hover % / 100), press threshold = average × (Press % / 100); hysteresis derived from those. Values appear in the result line and in the threshold inputs.
- **Next** — Shown only during the prompt phase; after that, settling and measuring run automatically.

### Save and close

- **Save values to configuration.csv** — Writes the current window’s threshold/baseline values (and the rest of `sensor_config`) to the CSV and **closes the tuning window**.

---

## Optional dependencies

- **pynput** — Keyboard forwarding (send key events to the OS).
- **pycaw / comtypes** — System volume control when forwarding is on (Scroller 1).
- **wmi** (Windows) — Screen brightness control when forwarding is on (Scroller 2).

If a dependency is missing, the GUI runs but the related feature is disabled and a warning may be printed at startup.

---

## Summary


| Feature             | Description                                                                          |
| ------------------- | ------------------------------------------------------------------------------------ |
| Dual serial (U1/U2) | Connect two MCUs; key data merged by HID position.                                   |
| Visualization modes | Heatmap, Threshold, Raw Values, Key Tuning.                                          |
| Forward keys        | Optional OS keyboard input from key press/release.                                   |
| Global sliders      | Press/hover threshold and hysteresis; “Set all keys from sliders” applies and saves. |
| Per-key tuning      | Click key → tune thresholds, baseline, run calibration, save to CSV.                 |
| configuration.csv   | Load at startup; save from main form or from tuning window.                          |
| Scrollers / palm    | Space, S1, S2 delta/position; optional brightness/volume; palm bars under spacebar.  |


