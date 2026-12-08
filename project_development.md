# Development Plan and Status
## Phase 1 - Prove POC2.5 Hardware Validation - In Progress
Goal: Verify hardware operates as expected.
- AVR Validation
  - Create AVR-LA Data Visualizer Project
  - Test all 8 AVRs independently for cap touch operation of all connected sensors, sensors only, no slider decode needed.
- PIC32CM-LE Validation
 - Port POC2 project
 - Port KB_GUI project
 - Verify USB CDC enumerates, send test data to GUI

## Phase 2 - I2C Client Connection
Goal: Keyboard operation similar to POC2.
- Create AVR-LA I2C client project
  - 12 capacitive sensor inputs
  - No UART
  - I2C reads only
  - Cap acquisition data to container
  - I2C client address offset using strap resistors
- Port PIC32CM-LE project from POC2
  - Expand to 4 i2c client ports, 2 AVRs per port
  - Implement sensor to key mapping
  - Store in data array
  - Transport to PC, UART stream
- GUI modifications for updates

## Phase 3 - Sensor Tuning and Acquisition Improvements
Goal: Tune sensor acquisition for optimal performance.  Attempt to improve driven shield operation.  Determine limits of analog gain for proximity.
- Add data visualizer stream to PIC32CM-LE
  - Create DV protocol files: send signal, reference, delta
- Driven Shield Noise Test
  - No driven shield, test, log noise
  - Add driven shield, test, log noise
  - Implement AVR acqusition syncronization from PIC32, test, log noise
- Analog gain test - proximity
  - Increase analog gain, test, log noise
  - Where does analog gain become unusable?

## Phase 4 - Measurmenet Speed Evaluation and Improvements
Goal: Measure sensor acquisition performance and improve speed.
- Measure acquisition performance
- Remove key decode library to determine improvement
  - Create reference tracking algorithm
  - Detect sensor calibration needs
- AVR I2C IRQ to PIC32CM
- AVR sync individual or group sensors to prevent drift
- Enable frequency hopping, test, and evaluate

## Phase 5 - Modify AVR Acquisition Parameters From Host
Goal: Capability of GUI to modify AVR capacitive acquisition parameters.
- Add I2C write capability to AVR
  - Modify sensor acquisition setting 

