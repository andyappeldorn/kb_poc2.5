# POC2.5 Capacitive Keyboard Project

## Purpose

Advanced keyboard using capacitive sensing sensors for key interaction with press activation and hover detection.

## Hardware Overview

Development hardware: POC2.5 (Proof of Concept v2.5)

| Component | Part | Qty | Role |
|-----------|------|-----|------|
| AVR-LA | AVR32LA32 (28-pin) | 8 | Capacitive touch sensor acquisition |
| PIC32CM-LE | PIC32CM2532LE00048 | 1 | I2C bridge to USB CDC |
| PC GUI | Python / Dear PyGui | 1 | Visualization, tuning, keyboard emulation |

### System Topology

```
[8x AVR-LA] --I2C--> [PIC32CM-LE Bridge] --USB CDC--> [KB GUI on PC]
```

- 4 I2C buses, 2 AVR-LA clients per bus (8 total, 85 keys)
- AVR-LA address set by ADDR1 strapping pin (0x50 or 0x51)
- USB CDC streams 120-byte packets with 8-bit scaled delta values
- Command protocol (0x55 sync) for AVR status polling and stream control

## Sub-Projects

| Project | Directory | Description |
|---------|-----------|-------------|
| [avr-la_cap](avr-la_cap/) | `avr-la_cap/` | Touch sensor firmware for all 8 AVR-LA MCUs |
| [pic32cm-le_bridge](pic32cm-le_bridge/) | `pic32cm-le_bridge/` | I2C-to-USB bridge firmware |
| [kb_gui](kb_gui/) | `kb_gui/` | PC visualization and tuning tool |
| avr-la_dv | `avr-la_dv/` | Data Visualizer project (cap test/verification) |
| avr-la_cnano | `avr-la_cnano/` | Curiosity Nano evaluation project |

## Documentation

| File | Description |
|------|-------------|
| [docs/PIC32CM-LE_Pin_Map.md](docs/PIC32CM-LE_Pin_Map.md) | PIC32CM pin assignments from schematic |
| [docs/AVR-LA_Pin_Map.md](docs/AVR-LA_Pin_Map.md) | AVR-LA pin assignments from schematic |
| [docs/poc2p5_main_board_sch.png](docs/poc2p5_main_board_sch.png) | Full board schematic |

## Hover and Press Methodology

Self-capacitance sensing detects both finger proximity (hover) and key activation (press).

- **Delta** = signal - reference
- **Idle** → delta below hover threshold
- **Hover** → delta exceeds hover threshold (finger near key)
- **Pressed** → delta exceeds press threshold (key activated)
- **Hysteresis** applied to each threshold to prevent state jitter
- State transitions can go directly between any state based on delta value

## Communication

### Data Stream (0xAA sync)

120-byte packets: SYNC + SEQ + 117 data bytes + CHECKSUM. Keys mapped to HID Usage ID byte positions. Streamed continuously at ~100 pkt/s when enabled.

### Command Protocol (0x55 sync)

Polled requests from GUI to bridge:
- **AVR Status Query** `[0x55, 0x01]` — returns device ID and firmware version for all 8 AVRs
- **Stream Control** `[0x55, 0x02, 0x01/0x00]` — enable/disable data streaming

See individual project READMEs for detailed protocol specifications.

## Development Status

### Completed
- AVR-LA touch sensor acquisition with I2C client register map
- I2C address offset via ADDR1 strapping pin
- PIC32CM bridge with 4 I2C buses, 8 AVR clients verified
- USB CDC streaming with sensor-to-HID key mapping
- Bidirectional command protocol (AVR status query, stream control)
- GUI with bridge connection, heatmap visualization, per-key tuning
- AVR UART debug output (printf at 115200 baud)
- I2C bus mapping verified against POC2.5 schematic

### In Progress
- Sensor tuning and calibration optimization
- Full 85-key layout validation

### Future
- Driven shield noise characterization
- Analog gain optimization for proximity range
- Measurement speed improvements
- Host-side modification of AVR acquisition parameters
- Palm sensor and scroller integration
