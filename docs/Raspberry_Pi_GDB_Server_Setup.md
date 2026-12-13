# Raspberry Pi Remote GDB Server Setup

Remote debugging setup for PIC32CM-LE and AVR-LA targets using a Raspberry Pi as a GDB server host. Allows Claude (or any GDB client) to connect over TCP for automated debugging, programming, and diagnostics.

## Architecture

```
[Dev PC / Claude]                    [Raspberry Pi]                [Target Board]
                                      ┌──────────────┐
arm-none-eabi-gdb ──TCP:3333──────>  │ OpenOCD (1)  │──USB──> ICD 5 ──SWD──> PIC32CM
                                      │              │
avr-gdb ───────────TCP:3334──────>   │ OpenOCD (2)  │──USB──> PICkit 5 ──UPDI──> AVR-LA
                                      └──────────────┘
```

## Prerequisites

### Hardware
- Raspberry Pi 4 (or 3B+/5) with Raspberry Pi OS
- Microchip ICD 5 — for PIC32CM debugging (SWD/CMSIS-DAP)
- Microchip PICkit 5 — for AVR-LA debugging (UPDI/CMSIS-DAP)
- USB cables for both probes
- Network connection between Dev PC and Pi (Ethernet or WiFi)

### Probe Firmware Mode

Both probes must be in **CMSIS-DAP mode** for OpenOCD compatibility.

**ICD 5:**
1. Open MPLAB X IDE
2. Go to Tools → Options → Embedded → Generic Settings
3. Select the ICD 5
4. Set firmware mode to "CMSIS-DAP" if available
5. Alternatively, the ICD 5 may auto-present as CMSIS-DAP on Linux

**PICkit 5:**
1. Open MPLAB X IDE
2. Connect the PICkit 5
3. Go to the tool properties
4. Enable CMSIS-DAP mode
5. The PICkit 5 supports AVR UPDI targets in this mode

> **Note:** If the probes don't support CMSIS-DAP mode directly, you may need to use Microchip's `mdb` (Microchip Debugger) server instead of OpenOCD. See the Alternative section at the bottom.

## Raspberry Pi Setup

### 1. Install OS and Updates

```bash
sudo apt update && sudo apt upgrade -y
```

### 2. Install OpenOCD

```bash
sudo apt install openocd -y
openocd --version
```

If the apt version is too old (needs 0.12+ for good CMSIS-DAP support):
```bash
# Build from source
sudo apt install git automake autoconf libtool pkg-config libusb-1.0-0-dev libhidapi-dev -y
git clone https://github.com/openocd-org/openocd.git
cd openocd
git checkout v0.12.0
./bootstrap
./configure --enable-cmsis-dap
make -j$(nproc)
sudo make install
```

### 3. USB Permissions

Create udev rules so OpenOCD can access the probes without root:

```bash
sudo tee /etc/udev/rules.d/99-microchip-probes.rules << 'EOF'
# Microchip ICD 5 (CMSIS-DAP)
SUBSYSTEM=="usb", ATTR{idVendor}=="04d8", MODE="0666", GROUP="plugdev"
# Microchip PICkit 5 (CMSIS-DAP)
SUBSYSTEM=="usb", ATTR{idVendor}=="04d8", MODE="0666", GROUP="plugdev"
# Generic CMSIS-DAP
SUBSYSTEM=="usb", ATTR{idProduct}=="0204", MODE="0666", GROUP="plugdev"
EOF

sudo udevadm control --reload-rules
sudo udevadm trigger
```

Add your user to plugdev:
```bash
sudo usermod -aG plugdev $USER
```

### 4. Identify Probe Serial Numbers

Connect both probes and find their serial numbers:

```bash
lsusb -v 2>/dev/null | grep -A5 "Microchip\|CMSIS-DAP" | grep -E "idVendor|idProduct|iSerial|iProduct"
```

Or:
```bash
openocd -f interface/cmsis-dap.cfg -c "adapter list; shutdown"
```

Note the serial numbers — you'll need them to distinguish the two probes in config files.

### 5. Create OpenOCD Config Files

**PIC32CM config (`/home/pi/openocd-pic32cm.cfg`):**

```tcl
# Interface: CMSIS-DAP (ICD 5)
adapter driver cmsis-dap
# Uncomment and set to your ICD 5 serial number to distinguish from PICkit 5:
# cmsis_dap_serial "SERIALNUMBER"
adapter speed 1000

# Target: PIC32CM (Cortex-M23)
transport select swd
set CHIPNAME pic32cm
source [find target/at91samdXX.cfg]
# Or if that doesn't work:
# set CHIPNAME pic32cm
# set CPUTAPID 0x0bc11477
# source [find target/swj-dp.tcl]
# set _TARGETNAME $CHIPNAME.cpu
# target create $_TARGETNAME cortex_m -chain-position $_TARGETNAME

# Network binding
bindto 0.0.0.0
gdb_port 3333
telnet_port 4444
```

> **Note:** PIC32CM-LE is a Cortex-M23 based on the SAM architecture. The OpenOCD target config may need tuning. Try `target/at91samdXX.cfg` first. If that doesn't work, you may need a custom target config — Microchip's PIC32CM is relatively new for OpenOCD.

**AVR-LA config (`/home/pi/openocd-avr.cfg`):**

```tcl
# Interface: CMSIS-DAP (PICkit 5)
adapter driver cmsis-dap
# Uncomment and set to your PICkit 5 serial number:
# cmsis_dap_serial "SERIALNUMBER"
adapter speed 500

# Target: AVR-LA (UPDI)
# Note: OpenOCD AVR support varies. If UPDI is not supported,
# see the Alternative section for pymcuprog/avrdude options.
transport select swd
set CHIPNAME avr_la

# AVR UPDI via CMSIS-DAP may require a custom target script.
# This is a starting point — adjust for your specific AVR part.

# Network binding
bindto 0.0.0.0
gdb_port 3334
telnet_port 4445
```

> **Important:** OpenOCD's AVR UPDI support is limited. The PICkit 5 in CMSIS-DAP mode may not support UPDI through OpenOCD. See Alternatives below.

### 6. Create Systemd Services

For automatic startup:

**PIC32CM service (`/etc/systemd/system/openocd-pic32cm.service`):**

```ini
[Unit]
Description=OpenOCD GDB Server for PIC32CM
After=network.target

[Service]
Type=simple
User=pi
ExecStart=/usr/local/bin/openocd -f /home/pi/openocd-pic32cm.cfg
Restart=on-failure
RestartSec=5

[Install]
WantedBy=multi-user.target
```

**AVR service (`/etc/systemd/system/openocd-avr.service`):**

```ini
[Unit]
Description=OpenOCD GDB Server for AVR-LA
After=network.target

[Service]
Type=simple
User=pi
ExecStart=/usr/local/bin/openocd -f /home/pi/openocd-avr.cfg
Restart=on-failure
RestartSec=5

[Install]
WantedBy=multi-user.target
```

Enable and start:
```bash
sudo systemctl enable openocd-pic32cm openocd-avr
sudo systemctl start openocd-pic32cm openocd-avr
sudo systemctl status openocd-pic32cm openocd-avr
```

### 7. Test from the Pi

```bash
# Test PIC32CM connection
openocd -f /home/pi/openocd-pic32cm.cfg &
arm-none-eabi-gdb -batch \
  -ex "target remote localhost:3333" \
  -ex "monitor reset halt" \
  -ex "info reg" \
  -ex "quit"
```

## Dev PC (Windows) Setup

### 1. Test TCP Connectivity

```bash
# From Git Bash on the dev PC
ping <pi_ip_address>
nc -zv <pi_ip_address> 3333
```

### 2. Connect GDB to Remote Target

**PIC32CM:**
```bash
arm-none-eabi-gdb \
  -ex "target remote <pi_ip>:3333" \
  -ex "monitor reset halt" \
  -ex "file out/pic32cmle_bridge/default.elf" \
  -ex "load" \
  -ex "monitor reset run"
```

**AVR (if OpenOCD supports it):**
```bash
avr-gdb \
  -ex "target remote <pi_ip>:3334" \
  -ex "file out/avr-la_cap/default.elf" \
  -ex "load"
```

### 3. Claude Automation Examples

**Read PIC32CM app state:**
```bash
arm-none-eabi-gdb -batch \
  -ex "target remote pi:3333" \
  -ex "file pic32cm-le_bridge/out/pic32cmle_bridge/default.elf" \
  -ex "print appData.state" \
  -ex "print appData.streamingEnabled" \
  -ex "print appData.identityQueryPending"
```

**Dump all AVR touch data:**
```bash
arm-none-eabi-gdb -batch \
  -ex "target remote pi:3333" \
  -ex "file pic32cm-le_bridge/out/pic32cmle_bridge/default.elf" \
  -ex "print touchData[0]" \
  -ex "print touchData[1]"
```

**Read SERCOM2 I2C status register directly:**
```bash
arm-none-eabi-gdb -batch \
  -ex "target remote pi:3333" \
  -ex "monitor halt" \
  -ex "monitor mdw 0x42000C18 1" \
  -ex "monitor resume"
```

**Flash new firmware:**
```bash
arm-none-eabi-gdb -batch \
  -ex "target remote pi:3333" \
  -ex "monitor reset halt" \
  -ex "file pic32cm-le_bridge/out/pic32cmle_bridge/default.elf" \
  -ex "load" \
  -ex "monitor verify" \
  -ex "monitor reset run"
```

## Alternatives

### If OpenOCD doesn't support your probes/targets

**Microchip Debugger (mdb) server:**

Microchip's `mdb` CLI tool can act as a GDB server. Available in MPLAB X:
```
/opt/microchip/mplabx/vX.XX/mplab_platform/bin/mdb.sh
```

Usage:
```bash
mdb.sh << 'EOF'
device PIC32CM2532LE00048
hwtool ICD5
set communication.interface swd
program "default.elf"
run
server gdb 3333
EOF
```

**pymcuprog (AVR programming only, no debug):**
```bash
pip install pymcuprog
pymcuprog ping -t uart -u /dev/ttyUSB0 -d avr32la32
pymcuprog write -t uart -u /dev/ttyUSB0 -d avr32la32 -f firmware.hex
```

**avrdude (AVR programming only):**
```bash
sudo apt install avrdude
avrdude -c pkobn_updi -p avr32la32 -U flash:w:firmware.hex
```

### If running on the dev PC instead of Pi

You can run OpenOCD locally on Windows:
1. Download OpenOCD for Windows from https://github.com/openocd-org/openocd/releases
2. Run with the same config files
3. Connect GDB to `localhost:3333`

This avoids the Pi but loses the "always-on remote server" benefit.

## Firewall Notes

On the Pi, ensure ports are accessible:
```bash
sudo ufw allow 3333/tcp   # PIC32CM GDB
sudo ufw allow 3334/tcp   # AVR GDB
sudo ufw allow 4444/tcp   # PIC32CM telnet (OpenOCD console)
sudo ufw allow 4445/tcp   # AVR telnet
```

## Troubleshooting

| Issue | Solution |
|-------|----------|
| `Error: unable to find CMSIS-DAP device` | Check USB connection, verify udev rules, try `lsusb` |
| `Error: failed to open adapter` | Another OpenOCD instance may be using the probe — check with `ps aux \| grep openocd` |
| `Remote connection closed` | Target may have lost power, probe disconnected, or OpenOCD crashed — check `systemctl status` |
| GDB hangs on `target remote` | Firewall blocking port, wrong IP, or OpenOCD not running |
| `Cannot read register` | Target may be running — try `monitor halt` first |
| Wrong probe selected | Set `cmsis_dap_serial` in config to the specific probe's serial number |
