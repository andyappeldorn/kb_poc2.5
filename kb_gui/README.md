# Capacitive Keyboard Visualizer

A PC-side development/debug/visualization tool for capacitive sensing keyboards based on Microchip AVR-LA microcontrollers.

**Framework:** Python 3.10+ / Dear PyGui  
**Dependencies:** dearpygui, pyserial, pynput

## Features

- **Real-time keyboard heatmap visualization** with multiple modes (Heatmap, Threshold, Raw Values, Key Tuning)
- **Bridge connection** to PIC32CM-LE (single USB CDC port for all 8 AVRs)
- **AVR client status** polling — reports device ID and firmware version for each connected AVR
- **Stream control** — start/stop cap touch data streaming from the bridge
- **Per-key tuning** — click any key for threshold calibration with auto-tune
- **Keyboard input forwarding** — forward detected keypresses to the system
- **Configuration persistence** — per-key thresholds saved to `sensor_config.csv`
- **Debug logging** to `debug.log` for I2C/serial diagnostics

## Quick Start

```bash
cd kb_gui
python -m venv venv
venv\Scripts\activate        # Windows
# source venv/bin/activate   # macOS/Linux
pip install -r requirements.txt
python keyboard_visualizer.py
```

## Connection Modes

### Bridge Mode (Primary)

Single USB CDC connection to the PIC32CM-LE bridge, which merges all 8 AVR I2C streams.

1. Select the bridge COM port and click **Connect**
2. Streaming starts automatically
3. Use **Poll AVR Status** to query all 8 AVR device IDs
4. Use **Stop Stream** / **Start Stream** to toggle data flow

When bridge is connected, direct U1/U2 ports are disabled.

### Direct AVR Mode (Legacy)

Separate serial connections to individual AVRs (U1 for A-Z keys, U2 for numeric/misc). Used when no bridge is available.

## Controls

### Connection Row

| Control | Description |
|---------|-------------|
| Bridge Port | COM port selector and Connect/Disconnect for PIC32CM bridge |
| U1 Port | Direct serial to AVR U1 (disabled when bridge active) |
| U2 Port | Direct serial to AVR U2 (disabled when bridge active) |
| Refresh Ports | Rescan available COM ports |
| Poll AVR Status | Send one-shot query to report all 8 AVR connection states |
| Stop/Start Stream | Toggle cap touch data streaming on the bridge |

### AVR Client Status Row

Displays connection status for AVR1-AVR8. After polling:
- **Green** `0xD1 v1.0` — AVR connected, showing device ID and firmware version
- **Red** `N/C` — AVR not responding
- **Gray** `--` — Not yet polled

### Visualization Modes

| Mode | Description |
|------|-------------|
| Heatmap | Color gradient (blue=low, red=high) |
| Threshold | Green/gray based on press threshold |
| Raw Values | Grayscale with numeric delta values |
| Key Tuning | Hover/press thresholds overlaid as numbers |

### Key Tuning

Click any key to open the tuning window:
- Vertical bar shows real-time delta vs hover/press thresholds
- **Auto-calibrate** measures baseline noise floor
- Save applies thresholds to `sensor_config.csv`

## Serial Protocol

### Data Stream (Sync 0xAA)

120-byte packets from bridge, continuous when streaming enabled.

| Offset | Size | Description |
|--------|------|-------------|
| 0 | 1 | Sync byte (0xAA) |
| 1 | 1 | Sequence number |
| 2-118 | 117 | Sensor data (HID-mapped, 8-bit scaled deltas) |
| 119 | 1 | Checksum (XOR of data bytes) |

Byte positions map to HID Usage IDs: positions 4-99 are keys (0x04-0x63), 100-107 are modifiers (0xE0-0xE7), 108-110 are palm sensors, 111-116 are scroller data.

### Command Protocol (Sync 0x55)

Polled commands sent from GUI to bridge. Distinct sync byte avoids collision with stream.

| Command | Bytes Sent | Response |
|---------|-----------|----------|
| AVR Status Query | `[0x55, 0x01]` | 28-byte response with per-AVR status |
| Stream Enable | `[0x55, 0x02, 0x01]` | None |
| Stream Disable | `[0x55, 0x02, 0x00]` | None |

## Configuration

### Serial Port Settings

- **Baud Rate:** Configurable (default 460800)
- **Data Bits:** 8, **Parity:** None, **Stop Bits:** 1

### Threshold Defaults

| Setting | Default | Description |
|---------|---------|-------------|
| Press Threshold | 128 | Delta value for key activation |
| Press Hysteresis | 20 | Release margin below press threshold |
| Hover Threshold | 60 | Delta value for hover detection |
| Hover Hysteresis | 15 | Release margin below hover threshold |

Per-key overrides stored in `sensor_config.csv`.

## Building Standalone Executable

```cmd
venv\Scripts\activate
pip install pyinstaller
pyinstaller --onefile --windowed --name "KeyboardVisualizer" keyboard_visualizer.py
```

Output: `dist/KeyboardVisualizer.exe`

## Debug Logging

Debug output writes to `kb_gui/debug.log` (recreated each launch). Logs:
- TX/RX commands and responses
- AVR status query results with raw hex
- Serial errors and timeouts

## Project Structure

```
kb_gui/
├── keyboard_visualizer.py    # Main application (single file)
├── requirements.txt          # Python dependencies
├── sensor_config.csv         # Per-key threshold configuration
├── debug.log                 # Debug output (generated at runtime)
├── README.md                 # This file
└── venv/                     # Virtual environment (not committed)
```

## Troubleshooting

| Issue | Solution |
|-------|----------|
| Python not found | Reinstall with "Add to PATH" checked |
| Dear PyGui won't start | Install Visual C++ Redistributable |
| Serial port not detected | Check Device Manager, click Refresh Ports |
| Keyboard forwarding not working (macOS) | Grant Accessibility permissions |
| PyInstaller antivirus false positive | Add exception for dist/ folder |
