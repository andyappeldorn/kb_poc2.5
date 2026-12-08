# POC2.5 PROJECT SPECIFICATIONS
## Purpose:
The POC2.5 keyboard project is a design creating an advanced keyboard using capacitive sensing sensors for key interation.
Features include: press activation and hover detection.

## Overview:
- Development hardware is called POC2.5 (Proof of Concept v2.5).
- Hardware consists of
  - 8x AVR-LA family microcontrollers that are connected to self capacitance sensors on the keyboard PCB in the arrangement of an 87 key keyboard.
    - UART connection to PC for data visualizer operation
    - I2C client connection to PIC32CM-LE for normal operation
  - 1x PIC32CM-LE family microcontroller that functions as a smart bridge to the PC.
    - I2C host connection to AVR-LA devices
    - USB-CDC virtual comm port connection to PC
- PC GUI to receive data from hardware system to demonstrate hardware as a keyboard.
  - USB CDC stream
  - Also performs visualization and tuning functions

# Hardware Component Details
## avr-la_dv:
Connects to Data Visualizer bidirectional touch utility to display capacitive sensing data. This project is for capacitive test and verification.
- MCU part number: AVR32LA32
- Language: embedded C
- Libraries: Provided by VS Code / MCC, generated and included in base project.
- Capacitive touch sensor inputs measured by Microchip MCC touch library
- BAUD: 115200

## avr-la_cap:
Measure capacitive sensors and send to PIC32CM I2C bridge.
- MCU part number: AVR32LA32
- Language: embedded C
- Libraries: Provided by Microchip MCC, generated and included in base project.
- Capacitive touch sensor inputs measured by PTC peripheral using Microchip MCC touch library
- I2C client connection to PIC32CM host
  - Pull-up/pull-down strapping resistor array to set I2C address offset for the device.
- All AVR-LA MCUs run the same firmware; strapping resistors determine which I2C address each MCU responds to.
  - The PIC32CM host has 4 I2C ports, each connected to 2 AVR-LA clients (8 total).

## pic32cm-le_bridge:
Read I2C connected capacitive sensor measurement MCUs and send data to PC GUI for visualization
- MCU part number: PIC32CM2532LE00048
- Language: embedded C
- Libraries: Provided by Microchip MCC, generated and included in base project.
- 4 - I2C host ports, 2 AVR-LA clients per port
- Read client sensor data
- Map sensor data into keyboard array
- Transport data to kb_gui for visualization
  - USB CDC virtual comm port to PC. Baud rate is dynamic, configured by CDC port instantiation. Maximum baud rate is unknown at this time.

# IGNORE PAST THIS POINT - IN DEFINITION
# Dev Stages and Status
## Phase 1 - Completed
- Create Python GUI to display capacitive sensing performance of keyboard
- GUI directly communicates with each AVR-LA device via UART
- GUI will decode key map and mesh communication interfaces from each device
- The PIC32CM-LE will not be used in this phase

## Phase 2 - In progress
- Migrate communication scheme to PIC32CM-LE Bridge
- PIC32CM polls each AVR-LA using I2C. The PIC32CM has 4 I2C ports, each connected to 2 AVR-LA clients.
- PIC32CM-LE will decode keymap and mesh into a single stream to send the GUI
- The GUI will be modified to use a single communication interface which will not require the data stream merging.
- This stage is to minimally impact the AVR-LA projects and GUI projects

# GUI Operation:
- Graphical representation of an 87 key keyboard.
- GUI will use serial COM port
  - Phase 1 - multiple connections for connecting to each of the AVR-LA sensing MCUs.  GUI will mesh serial interfaces.  Key mapping to follow specification.
  - Phase 2 - single connection for connecting to PIC32CM bridge. PIC32CM will mesh serial interfaces.  Key mapping to follow specification.
- Each key displays the touch status of the key: unpressed, hovered, and touched; depending on the capacitive sensor delta value.
- Indication is provided by graphically changing key color.  Idle = no color change, Hover = highlight border blue, Touched = highlight border red.
- Sensor thresholds and hysteresis values are adjustable using the GUI.
- Clicking each key brings up a tuning visualization form which contains a method to auto tune each sensor's thresholds for hover and touch.
- Option to send keystrokes to PC to emulate keyboard operation - IGNORE/TBD

## Hover and press methodology:
- The keys use self cap capacitive sensing technology which provides the ability to detect the user's finger presence as well as when a key is pressed activated.
- Sensor delta is calculated using signal - reference = delta.
- When a user hovers on the key without activation, the capacitive delta value rises to a specific level which is detected by a hover threshold.
- When a user presses/activates the key, the capacitive signal value rises greater than the hover threshold value to exceed a pressed threshold.
- To enact release of either state, a hysteresis value is used with the corresponding threshold.
- Initial sensor state is idle, followed by hover, then pressed.  It is possible to transition to any state based on delta value.

## Features - IGNORE/TBD:
- Palm sensors (left, center, right) - TBD, may be handled by host software
- Scrollers (space bar, scroller 1, scroller 2) - TBD, may be handled by host software
- Brightness/volume control via scrollers - TBD, may be handled by host software
- Gesture detection (hover swiping across keys) - TBD

## Communication Meshing:
- All AVR-LA processors will be sending the stream of data with the same protocol.
- In this stream, non 0 values will be sent for keys the MCU supports.  Non supported keys will be sent as 0s.
- In Phase 1, the GUI will mesh these communication streams
- In Phase 2, the PIC32CM will mesh these communication streams
- Refer to protocol.md for the serial protocol.
