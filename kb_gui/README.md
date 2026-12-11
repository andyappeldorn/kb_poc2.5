# Capacitive Keyboard Visualizer

A PC-side development/debug/visualization tool for capacitive sensing keyboards based on Microchip AVR microcontrollers.

## Features

- **Real-time keyboard heatmap visualization** — See capacitive sensor values across all keys
- **Multiple visualization modes** — Heatmap, Threshold, and Raw Values
- **Keyboard input forwarding** — Forward detected keypresses to the system (like an on-screen keyboard)
- **Adjustable thresholds** — Configure press/hover detection with hysteresis
- **Serial communication** — Connects to keyboard firmware via USB/COM port
- **Full 104-key ANSI layout** — Visual representation of standard keyboard

---

## Quick Start

### Prerequisites

- **Python 3.10+**
- **pip** (Python package manager)

### Setup

```bash
# Clone the repository
git clone https://github.com/gmrozek-mchp/keycap.git
cd keycap

# Create virtual environment
python -m venv venv

# Activate virtual environment
# Windows:
venv\Scripts\activate
# macOS/Linux:
source venv/bin/activate

# Install dependencies
pip install -r requirements.txt

# Run the visualizer
python keyboard_visualizer.py
```

---

## Usage

1. **Connect** your keyboard's USB/serial adapter to the PC
2. **Select the COM port** from the dropdown and click "Connect"
3. **Adjust visualization mode** as needed:
   - **Heatmap** — Color gradient showing sensor values (blue=low, red=high)
   - **Threshold** — Gray/green display showing triggered vs idle keys
   - **Raw Values** — Grayscale with numeric values on each key
4. **Adjust thresholds** using the sliders to tune press/hover detection
5. **Enable keyboard forwarding** (optional) — Check "Forward Keys to System" to send detected keypresses to the active application

### Keyboard Forwarding

When enabled, the visualizer acts like an on-screen keyboard:
- Keys that cross the press threshold send a keypress to the system
- Keys that drop below the release threshold send a key release
- Works with any application that accepts keyboard input

**Warning:** The status indicator turns red when forwarding is active. Disable it when not testing to avoid unintended input.

---

## Windows Development Setup

### Prerequisites

1. **Python 3.10+** — Download from [python.org](https://www.python.org/downloads/windows/)
   - During installation, check **"Add Python to PATH"**

2. **Git** (optional) — For cloning the repository

### Setup Steps

1. **Open Command Prompt or PowerShell**

2. **Clone the project:**
   ```cmd
   cd C:\Projects
   git clone https://github.com/gmrozek-mchp/keycap.git
   cd keycap
   ```

3. **Create and activate virtual environment:**
   ```cmd
   python -m venv venv
   venv\Scripts\activate
   ```

4. **Install dependencies:**
   ```cmd
   pip install -r requirements.txt
   ```

5. **Run the visualizer:**
   ```cmd
   python keyboard_visualizer.py
   ```

---

## macOS Development Setup

1. **Install Python 3.10+** (via Homebrew or python.org)

2. **Clone and setup:**
   ```bash
   git clone https://github.com/gmrozek-mchp/keycap.git
   cd keycap
   python3 -m venv venv
   source venv/bin/activate
   pip install -r requirements.txt
   ```

3. **Run:**
   ```bash
   python keyboard_visualizer.py
   ```

4. **Keyboard forwarding permission:** When using "Forward Keys to System", macOS will prompt for Accessibility permissions. Grant access in System Preferences → Privacy & Security → Accessibility.

---

## Building a Standalone Windows Executable

To create a single `.exe` file that runs without Python installed:

### Build Command

```cmd
venv\Scripts\activate
pip install pyinstaller
pyinstaller --onefile --windowed --name "KeyboardVisualizer" keyboard_visualizer.py
```

### Output

```
keycap/
├── dist/
│   └── KeyboardVisualizer.exe    <-- Distribute this file
├── build/                         <-- Temporary (can delete)
└── KeyboardVisualizer.spec        <-- Build configuration
```

### Build Script

Use the included `build.bat` for convenience:
```cmd
build.bat
```

---

## Serial Protocol

The visualizer expects data from the keyboard firmware in the following format:

| Byte | Content |
|------|---------|
| 0 | Sync byte (0xAA) |
| 1 | Sequence number (0-255) |
| 2-109 | Capacitive data (108 bytes, HID-mapped) |
| 110 | Checksum (XOR of bytes 2-109) |

**Total packet size:** 111 bytes

See `PROTOCOL.md` for detailed protocol specification.

---

## Project Structure

```
keycap/
├── keyboard_visualizer.py    # Main application
├── requirements.txt          # Python dependencies (dearpygui, pyserial, pynput)
├── README.md                 # This file
├── PROTOCOL.md               # Serial protocol specification
├── build.bat                 # Windows build script
├── .github/workflows/        # GitHub Actions for automated builds
├── venv/                     # Virtual environment (not committed)
├── dist/                     # Built executables (not committed)
└── build/                    # Build artifacts (not committed)
```

---

## Configuration

### Serial Port Settings

- **Baud Rate:** Configurable (default 115,200)
- **Data Bits:** 8
- **Parity:** None
- **Stop Bits:** 1

### Threshold Settings

| Setting | Default | Description |
|---------|---------|-------------|
| Press Threshold | 128 | Value above which a key is considered pressed |
| Press Hysteresis | 20 | Prevents jitter on press/release boundary |
| Hover Threshold | 60 | Value above which a key shows hover state |
| Hover Hysteresis | 15 | Prevents jitter on hover boundary |

---

## Troubleshooting

### "Python not found" on Windows

Ensure Python is in your PATH:
```cmd
python --version
```
If not found, reinstall Python with "Add to PATH" checked.

### PyInstaller antivirus false positives

Some antivirus software flags PyInstaller executables. Options:
1. Add an exception for the `dist/` folder
2. Sign the executable with a code signing certificate

### Dear PyGui won't start (Windows)

Ensure you have the Visual C++ Redistributable installed:
- Download from [Microsoft](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist)

### Keyboard forwarding not working (macOS)

Grant Accessibility permissions:
1. Open System Preferences → Privacy & Security → Accessibility
2. Add and enable the terminal or Python application

### Serial port not detected

- Ensure the USB adapter is connected
- Check Device Manager (Windows) or `ls /dev/tty.*` (macOS) for the port
- Try clicking "Refresh" in the port dropdown

---

## License

Internal development tool — Microchip AVR Keyboard Project
