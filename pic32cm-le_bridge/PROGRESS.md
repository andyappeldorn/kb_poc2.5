## Progress of POC2

### 2026-07-28
- [x] Project restructured from `pic32cmle_bridge/` subdirectory to root
- [x] MCC-generated USB CDC framework committed (drivers, FreeRTOS, peripherals)
- [x] Integrated CDC application logic into app.c/app.h
  - USB device event handler (attach/detach on VBUS, configuration handling)
  - CDC event handler (line coding, control line state, read/write completion)
  - State machine: INIT → WAIT_FOR_CONFIGURATION → READ → WRITE (echo loop)
- [x] Build verified clean (XC32 v5.10, 36/36 targets, ~19KB code)
- Rollback point: commit `bbdec71`

### 2026-07-01
- [x] MCC: Added I2C drivers for SERCOM1 (DRV_I2C_INDEX_0) and SERCOM2 (DRV_I2C_INDEX_1)
- [x] MCC: Configured INT and EN GPIO pins for both AVR connections

### 2026-08-03
- [x] Created AVR cap touch I2C driver (`avr_cap_touch.c/.h`)
  - Reads 28-channel int16 delta values from each AVR DA at register 0x10
  - Uses DRV_I2C_WriteReadTransfer (blocking) with register-pointer protocol
  - Tracks read count and error count per instance
  - Provides `AVR_CAP_TOUCH_GetCdcBuffer()` for USB CDC transmission (112 bytes: 56 U1 + 56 U2)
- [x] Added FreeRTOS task `F_AVR_CAP_TOUCH_Tasks` (priority 2, 10ms period)
- [x] I2C initialization happens inside the task (after scheduler starts, required for synchronous DRV_I2C)

@agent - purge above once features ported to POC2.5

### 2026-12-11
- [x] Expanded I2C host ports from 2 to 4 buses with 2 clients each (8 AVR-LA instances)
  - MCC: Added SERCOM0 and SERCOM4 I2C master peripherals (DRV_I2C_INDEX_0..3)
  - MCC: Configured GPIO INT/EN pins for all 8 AVRs
  - Rewrote `avr_cap_touch.c/.h` with data-driven config table mapping AVR1-8 to bus+address
  - 4 DRV_HANDLE (one per bus), shared by base/offset AVRs via per-instance I2C address
  - Task loop polls all 8 INT pins on 100ms fallback timer
  - EIC interrupt support deferred: PA19 (AVR6) and PB03 (AVR8) both map to EXTINT3
  - Legacy `AVR_INSTANCE_U1`/`U2` aliases kept for `cap_stream.c` compatibility

### TODO
- [ ] Update key mappings and cap_stream for 8 AVR-LA controllers (from POC2 2-AVR-DA layout)
- [ ] Verify AVR_NUM_CHANNELS for AVR-LA (currently 28, inherited from AVR-DA)
- [ ] Verify AVR_I2C_ADDR_BASE (0x50) and AVR_I2C_ADDR_OFFSET (0x51) match AVR-LA config
- [ ] Resolve EIC EXTINT3 conflict (PA19/AVR6 vs PB03/AVR8) for interrupt-driven reads
- [ ] Implement MCU cap measurement sync
- [ ] Wire cap_stream into USB CDC write path
- [ ] Define CDC packet framing protocol (header, sync, checksum)
- [ ] Update VID/PID and descriptor strings for production
- [ ] Add I2C error recovery / retry logic
