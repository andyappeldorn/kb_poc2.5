"""
Bridge CLI — command-line serial interface to PIC32CM bridge.
Sends 0x55 protocol commands and parses responses.
No GUI needed — designed for Claude automation.

Usage:
    python bridge_cli.py ports                                # List available COM ports
    python bridge_cli.py <PORT> info                           # Query PIC32CM bridge identity
    python bridge_cli.py <PORT> poll                          # Query all 8 AVR statuses
    python bridge_cli.py <PORT> poll <count> [interval]       # Repeat poll N times (interval in ms, default 100)
    python bridge_cli.py <PORT> stream on|off                 # Enable/disable streaming
    python bridge_cli.py <PORT> listen [sec]                  # Listen for stream packets
    python bridge_cli.py <PORT> readreg <avr> <reg> <len>     # Read AVR I2C register
    python bridge_cli.py <PORT> writereg <avr> <reg> <hex>    # Write AVR I2C register
    python bridge_cli.py <PORT> fwupdate <binary_file>        # Update AVR firmware over I2C
"""

import sys
import time
import serial
import serial.tools.list_ports

import struct

SYNC_BYTE = 0xAA
CMD_SYNC_BYTE = 0x55
CMD_QUERY_AVR_STATUS = 0x01
CMD_SET_STREAMING = 0x02
CMD_BOOT_WRITE_REG = 0x03
CMD_BOOT_READ_REG = 0x04
CMD_QUERY_BRIDGE_ID = 0x05
CMD_I2C_BUS_DIAG = 0x06
CMD_I2C_PROBE = 0x08
CMD_RESPONSE_SIZE = 28
CMD_BRIDGE_ID_RESP_SIZE = 8
CMD_BUS_DIAG_RESP_SIZE = 8
PACKET_SIZE = 120
AVR_COUNT = 8
DEFAULT_BAUD = 460800

BOOT_DEVICE_ID = 0xB1
APP_DEVICE_ID = 0xD1
BRIDGE_APP_DEVICE_ID = 0xD2
BRIDGE_BOOT_DEVICE_ID = 0xB2
BOOT_PAGE_SIZE = 128

REG_DEVICE_ID = 0x00
REG_FW_VERSION = 0x01
REG_BOOT_CMD = 0x05
REG_BOOT_STATUS = 0x06
REG_PAGE_ADDR_H = 0x07
REG_PAGE_ADDR_L = 0x08
REG_PAGE_DATA = 0x10

BOOT_CMD_ERASE_APP = 0x01
BOOT_CMD_WRITE_PAGE = 0x02
BOOT_CMD_VERIFY_CRC = 0x03
BOOT_CMD_BOOT_APP = 0x04
BOOT_CMD_SET_BOOT_FLAG = 0x05
BOOT_CMD_STORE_META = 0x06
BOOT_CMD_RESET = 0x07

BOOT_STATUS_IDLE = 0x00
BOOT_STATUS_BUSY = 0x01
BOOT_STATUS_OK = 0x02

EEPROM_APP_CRC_L = 3
EEPROM_APP_CRC_H = 4
EEPROM_APP_SIZE_PAGES = 5

APP_START_ADDR = 0x1000


def list_ports():
    ports = serial.tools.list_ports.comports()
    if not ports:
        print("No COM ports found")
        return
    for p in ports:
        print(f"  {p.device} — {p.description}")


def open_port(port, baud=DEFAULT_BAUD):
    return serial.Serial(port=port, baudrate=baud, timeout=2.0)


def send_poll(conn, quiet=False):
    """Returns list of 8 bools (connected per AVR), or None on timeout."""
    conn.reset_input_buffer()
    conn.write(bytes([CMD_SYNC_BYTE, CMD_QUERY_AVR_STATUS]))
    deadline = time.time() + 5.0
    buf = bytearray()
    while time.time() < deadline:
        if conn.in_waiting > 0:
            buf.extend(conn.read(conn.in_waiting))
        while len(buf) >= 2:
            try:
                idx = buf.index(CMD_SYNC_BYTE)
            except ValueError:
                buf.clear()
                break
            if idx > 0:
                del buf[:idx]
            if len(buf) < CMD_RESPONSE_SIZE:
                break
            packet = bytes(buf[:CMD_RESPONSE_SIZE])
            checksum = 0
            for b in packet[1:CMD_RESPONSE_SIZE - 1]:
                checksum ^= b
            if checksum == packet[-1] and packet[1] == CMD_QUERY_AVR_STATUS:
                connected = []
                if not quiet:
                    print("AVR Status:")
                for i in range(AVR_COUNT):
                    offset = 2 + (i * 3)
                    conn_flag = packet[offset]
                    dev_id = packet[offset + 1]
                    fw_ver = packet[offset + 2]
                    connected.append(conn_flag == 0x01)
                    if not quiet:
                        if conn_flag == 0x01:
                            print(f"  AVR{i+1}: connected  id=0x{dev_id:02X}  ver={fw_ver >> 4}.{fw_ver & 0x0F}")
                        else:
                            print(f"  AVR{i+1}: not connected")
                return connected
            else:
                del buf[0]
        time.sleep(0.01)
    if not quiet:
        print("ERROR: no response within 5s")
    return None


def send_bridge_id(conn):
    """Query PIC32CM bridge identity. Returns dict or None on timeout."""
    conn.reset_input_buffer()
    conn.write(bytes([CMD_SYNC_BYTE, CMD_QUERY_BRIDGE_ID]))
    deadline = time.time() + 2.0
    buf = bytearray()
    while time.time() < deadline:
        if conn.in_waiting > 0:
            buf.extend(conn.read(conn.in_waiting))
        while len(buf) >= 2:
            try:
                idx = buf.index(CMD_SYNC_BYTE)
            except ValueError:
                buf.clear()
                break
            if idx > 0:
                del buf[:idx]
            if len(buf) < CMD_BRIDGE_ID_RESP_SIZE:
                break
            packet = bytes(buf[:CMD_BRIDGE_ID_RESP_SIZE])
            checksum = 0
            for b in packet[1:CMD_BRIDGE_ID_RESP_SIZE - 1]:
                checksum ^= b
            if checksum == packet[-1] and packet[1] == CMD_QUERY_BRIDGE_ID:
                device_id = packet[2]
                fw_ver = packet[3]
                boot_state = packet[4]
                boot_ver = packet[5]
                state_str = "application" if boot_state == 0x01 else "bootloader"
                id_str = "0x{:02X}".format(device_id)
                if device_id == BRIDGE_APP_DEVICE_ID:
                    id_str += " (app)"
                elif device_id == BRIDGE_BOOT_DEVICE_ID:
                    id_str += " (bootloader)"
                print("PIC32CM Bridge:")
                print(f"  Device ID:    {id_str}")
                print(f"  FW Version:   {fw_ver >> 4}.{fw_ver & 0x0F}")
                print(f"  Boot State:   0x{boot_state:02X} ({state_str})")
                print(f"  Boot Version: {boot_ver >> 4}.{boot_ver & 0x0F}" if boot_ver else "  Boot Version: none")
                return {
                    "device_id": device_id,
                    "fw_version": fw_ver,
                    "boot_state": boot_state,
                    "boot_version": boot_ver,
                }
            else:
                del buf[0]
        time.sleep(0.01)
    print("ERROR: no response")
    return None


def send_bus_diag(conn):
    """Read I2C SERCOM bus states. Returns dict or None on timeout."""
    conn.reset_input_buffer()
    conn.write(bytes([CMD_SYNC_BYTE, CMD_I2C_BUS_DIAG]))
    deadline = time.time() + 2.0
    buf = bytearray()
    bus_names = [
        ("SERCOM4 (AVR1,2)", "PA12/PA13"),
        ("SERCOM2 (AVR3,4)", "PA08/PA09"),
        ("SERCOM1 (AVR5,6)", "PA16/PA17"),
        ("SERCOM0 (AVR7,8)", "PA22/PA23"),
    ]
    busstate_map = {0: "UNKNOWN", 1: "IDLE", 2: "OWNER", 3: "BUSY"}
    while time.time() < deadline:
        if conn.in_waiting > 0:
            buf.extend(conn.read(conn.in_waiting))
        while len(buf) >= 2:
            try:
                idx = buf.index(CMD_SYNC_BYTE)
            except ValueError:
                buf.clear()
                break
            if idx > 0:
                del buf[:idx]
            if len(buf) < CMD_BUS_DIAG_RESP_SIZE:
                break
            packet = bytes(buf[:CMD_BUS_DIAG_RESP_SIZE])
            checksum = 0
            for b in packet[1:CMD_BUS_DIAG_RESP_SIZE - 1]:
                checksum ^= b
            if checksum == packet[-1] and packet[1] == CMD_I2C_BUS_DIAG:
                print("I2C Bus Diagnostics:")
                for i in range(4):
                    status = packet[2 + i]
                    busstate = busstate_map.get((status >> 4) & 0x03, f"0x{(status >> 4) & 0x03:02X}")
                    flags = []
                    if status & 0x01: flags.append("BUSERR")
                    if status & 0x02: flags.append("ARBLOST")
                    if status & 0x04: flags.append("RXNACK")
                    if status & 0x40: flags.append("LOWTOUT")
                    flag_str = f" [{','.join(flags)}]" if flags else ""
                    print(f"  {bus_names[i][0]:20s}  bus={busstate:7s}  status=0x{status:02X}{flag_str}")
                return True
            else:
                del buf[0]
        time.sleep(0.01)
    print("ERROR: no response")
    return None


def repeat_poll(conn, count, interval_ms):
    """Poll N times at given interval, print per-AVR reliability stats."""
    interval_s = interval_ms / 1000.0
    success_count = [0] * AVR_COUNT
    timeout_count = 0
    response_times = []

    print(f"Running {count} polls at {interval_ms}ms interval...\n")

    for i in range(count):
        t0 = time.time()
        result = send_poll(conn, quiet=True)
        elapsed_ms = (time.time() - t0) * 1000

        if result is None:
            timeout_count += 1
            status = "TIMEOUT"
        else:
            response_times.append(elapsed_ms)
            for j in range(AVR_COUNT):
                if result[j]:
                    success_count[j] += 1
            up = sum(1 for r in result if r)
            status = f"{up}/8 AVRs"

        sys.stdout.write(f"\r  [{i+1}/{count}] {status}  ({elapsed_ms:.0f}ms)")
        sys.stdout.flush()

        if i < count - 1:
            remaining = interval_s - (time.time() - t0)
            if remaining > 0:
                time.sleep(remaining)

    valid = count - timeout_count
    print(f"\n\n{'='*50}")
    print(f"Results: {count} polls, {timeout_count} timeouts")
    if response_times:
        avg = sum(response_times) / len(response_times)
        mn = min(response_times)
        mx = max(response_times)
        print(f"Response time: avg={avg:.0f}ms  min={mn:.0f}ms  max={mx:.0f}ms")
    print(f"\nPer-AVR connectivity ({valid} valid responses):")
    for j in range(AVR_COUNT):
        pct = (success_count[j] / valid * 100) if valid > 0 else 0
        bar = "#" * int(pct / 2) + "." * (50 - int(pct / 2))
        print(f"  AVR{j+1}: {success_count[j]:>4}/{valid}  ({pct:5.1f}%)  |{bar}|")
    print(f"{'='*50}")


def send_stream(conn, enable):
    val = 0x01 if enable else 0x00
    conn.write(bytes([CMD_SYNC_BYTE, CMD_SET_STREAMING, val]))
    state = "on" if enable else "off"
    print(f"Streaming: {state}")


def listen_stream(conn, duration):
    print(f"Listening for {duration}s...")
    conn.reset_input_buffer()
    buf = bytearray()
    start = time.time()
    count = 0
    errors = 0
    while time.time() - start < duration:
        if conn.in_waiting > 0:
            buf.extend(conn.read(conn.in_waiting))
        while len(buf) >= PACKET_SIZE:
            try:
                idx = buf.index(SYNC_BYTE)
            except ValueError:
                buf.clear()
                break
            if idx > 0:
                del buf[:idx]
            if len(buf) < PACKET_SIZE:
                break
            packet = bytes(buf[:PACKET_SIZE])
            data = packet[2:119]
            checksum = 0
            for b in data:
                checksum ^= b
            if checksum == packet[-1]:
                count += 1
                if count == 1:
                    nonzero = sum(1 for b in data if b > 0)
                    print(f"  First packet: seq={packet[1]}, {nonzero} non-zero bytes")
            else:
                errors += 1
            del buf[:PACKET_SIZE]
        time.sleep(0.001)
    elapsed = time.time() - start
    rate = count / elapsed if elapsed > 0 else 0
    print(f"  Received: {count} packets, {errors} errors, {rate:.1f} pkt/s")


def boot_write_reg(conn, avr_idx, reg, data):
    cmd = bytes([CMD_SYNC_BYTE, CMD_BOOT_WRITE_REG, avr_idx, reg, len(data)]) + bytes(data)
    conn.reset_input_buffer()
    conn.write(cmd)
    deadline = time.time() + 2.0
    buf = bytearray()
    while time.time() < deadline:
        if conn.in_waiting > 0:
            buf.extend(conn.read(conn.in_waiting))
        for i in range(len(buf) - 1):
            if buf[i] == CMD_SYNC_BYTE and buf[i + 1] == CMD_BOOT_WRITE_REG and i + 5 <= len(buf):
                return buf[i + 3] == 0x01
        time.sleep(0.01)
    return False


def boot_read_reg(conn, avr_idx, reg, length):
    """Returns (data_bytes, actual_len) or None on timeout. data_bytes may be empty on I2C error."""
    cmd = bytes([CMD_SYNC_BYTE, CMD_BOOT_READ_REG, avr_idx, reg, length])
    conn.reset_input_buffer()
    conn.write(cmd)
    deadline = time.time() + 2.0
    buf = bytearray()
    while time.time() < deadline:
        if conn.in_waiting > 0:
            buf.extend(conn.read(conn.in_waiting))
        for i in range(len(buf) - 1):
            if buf[i] == CMD_SYNC_BYTE and buf[i + 1] == CMD_BOOT_READ_REG and i + 5 <= len(buf):
                dlen = buf[i + 4]
                if i + 6 + dlen <= len(buf):
                    return (bytes(buf[i + 5:i + 5 + dlen]), dlen)
        time.sleep(0.01)
    return None


def boot_send_cmd(conn, avr_idx, boot_cmd):
    return boot_write_reg(conn, avr_idx, REG_BOOT_CMD, [boot_cmd])


def boot_wait_status(conn, avr_idx, timeout=10.0):
    deadline = time.time() + timeout
    while time.time() < deadline:
        result = boot_read_reg(conn, avr_idx, REG_BOOT_STATUS, 1)
        if result is not None and result[1] > 0 and result[0][0] != BOOT_STATUS_BUSY:
            return result[0][0]
        time.sleep(0.1)
    return None


def crc16(data):
    crc = 0xFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xA001
            else:
                crc >>= 1
    return crc


def poll_avr_ids(conn):
    conn.reset_input_buffer()
    conn.write(bytes([CMD_SYNC_BYTE, CMD_QUERY_AVR_STATUS]))
    deadline = time.time() + 5.0
    buf = bytearray()
    while time.time() < deadline:
        if conn.in_waiting > 0:
            buf.extend(conn.read(conn.in_waiting))
        while len(buf) >= 2:
            try:
                idx = buf.index(CMD_SYNC_BYTE)
            except ValueError:
                buf.clear()
                break
            if idx > 0:
                del buf[:idx]
            if len(buf) < CMD_RESPONSE_SIZE:
                break
            packet = bytes(buf[:CMD_RESPONSE_SIZE])
            checksum = 0
            for b in packet[1:CMD_RESPONSE_SIZE - 1]:
                checksum ^= b
            if checksum == packet[-1] and packet[1] == CMD_QUERY_AVR_STATUS:
                result = []
                for i in range(AVR_COUNT):
                    offset = 2 + (i * 3)
                    result.append({
                        "connected": packet[offset] == 0x01,
                        "id": packet[offset + 1],
                        "ver": packet[offset + 2],
                    })
                return result
            else:
                del buf[0]
        time.sleep(0.01)
    return None


def fwupdate(conn, bin_path):
    with open(bin_path, "rb") as f:
        firmware = f.read()

    fw_size = len(firmware)
    num_pages = (fw_size + BOOT_PAGE_SIZE - 1) // BOOT_PAGE_SIZE
    fw_padded = firmware + b'\xff' * (num_pages * BOOT_PAGE_SIZE - fw_size)
    fw_crc = crc16(fw_padded)

    print(f"Firmware: {bin_path}")
    print(f"  Size: {fw_size} bytes, {num_pages} pages")
    print(f"  CRC16: 0x{fw_crc:04X}")

    send_stream(conn, False)
    time.sleep(0.5)
    conn.reset_input_buffer()

    print("\nPolling AVR status...")
    avrs = poll_avr_ids(conn)
    if avrs is None:
        print("ERROR: could not poll AVR status")
        return False

    for i, a in enumerate(avrs):
        status = "connected" if a["connected"] else "not connected"
        id_str = f"id=0x{a['id']:02X}" if a["connected"] else ""
        print(f"  AVR{i+1}: {status} {id_str}")

    connected = [i for i, a in enumerate(avrs) if a["connected"]]
    if not connected:
        print("ERROR: no AVRs connected")
        return False

    success_count = 0
    fail_count = 0

    for avr_idx in connected:
        avr_name = f"AVR{avr_idx + 1}"
        current_id = avrs[avr_idx]["id"]
        print(f"\n{'='*50}")
        print(f"Updating {avr_name} (current id=0x{current_id:02X})...")

        if current_id == APP_DEVICE_ID:
            print(f"  Sending reset-to-bootloader command...")
            boot_write_reg(conn, avr_idx, 0xF4, [BOOT_CMD_SET_BOOT_FLAG])
            time.sleep(2)

            print(f"  Checking bootloader mode...")
            result = boot_read_reg(conn, avr_idx, REG_DEVICE_ID, 2)
            data = result[0] if result and result[1] > 0 else None
            if data is None or data[0] != BOOT_DEVICE_ID:
                print(f"  FAIL: {avr_name} did not enter bootloader (got {data})")
                fail_count += 1
                continue
            print(f"  OK: bootloader mode (id=0x{data[0]:02X})")
        elif current_id == BOOT_DEVICE_ID:
            print(f"  Already in bootloader mode")
        else:
            print(f"  SKIP: unknown device id 0x{current_id:02X}")
            fail_count += 1
            continue

        print(f"  Erasing application flash...")
        boot_send_cmd(conn, avr_idx, BOOT_CMD_ERASE_APP)
        status = boot_wait_status(conn, avr_idx, timeout=30.0)
        if status != BOOT_STATUS_OK:
            print(f"  FAIL: erase returned status 0x{status:02X}" if status else "  FAIL: erase timeout")
            fail_count += 1
            continue
        print(f"  OK: erase complete")

        print(f"  Writing {num_pages} pages...")
        write_ok = True
        for page in range(num_pages):
            addr = APP_START_ADDR + page * BOOT_PAGE_SIZE
            page_data = fw_padded[page * BOOT_PAGE_SIZE:(page + 1) * BOOT_PAGE_SIZE]

            addr_data = [addr >> 8, addr & 0xFF]
            boot_write_reg(conn, avr_idx, REG_PAGE_ADDR_H, addr_data)

            boot_write_reg(conn, avr_idx, REG_PAGE_DATA, list(page_data))

            boot_send_cmd(conn, avr_idx, BOOT_CMD_WRITE_PAGE)
            status = boot_wait_status(conn, avr_idx, timeout=5.0)
            if status != BOOT_STATUS_OK:
                print(f"  FAIL: write page {page} (addr=0x{addr:04X}) status=0x{status:02X}" if status else f"  FAIL: write page {page} timeout")
                write_ok = False
                break

            if (page + 1) % 10 == 0 or page == num_pages - 1:
                print(f"    page {page + 1}/{num_pages} (0x{addr:04X})")

        if not write_ok:
            fail_count += 1
            continue

        print(f"  Storing EEPROM metadata (CRC=0x{fw_crc:04X}, pages={num_pages})...")
        boot_write_reg(conn, avr_idx, REG_PAGE_ADDR_H, [fw_crc >> 8, fw_crc & 0xFF])
        boot_write_reg(conn, avr_idx, REG_PAGE_DATA, [num_pages])
        boot_send_cmd(conn, avr_idx, BOOT_CMD_STORE_META)
        status = boot_wait_status(conn, avr_idx, timeout=5.0)
        if status != BOOT_STATUS_OK:
            print(f"  FAIL: store metadata status=0x{status:02X}" if status else "  FAIL: store metadata timeout")
            fail_count += 1
            continue
        print(f"  OK: metadata stored")

        print(f"  Verifying CRC...")
        boot_send_cmd(conn, avr_idx, BOOT_CMD_VERIFY_CRC)
        status = boot_wait_status(conn, avr_idx, timeout=10.0)
        if status != BOOT_STATUS_OK:
            print(f"  FAIL: CRC verify status=0x{status:02X}" if status else "  FAIL: CRC verify timeout")
            fail_count += 1
            continue
        print(f"  OK: CRC verified")

        print(f"  Booting application...")
        boot_send_cmd(conn, avr_idx, BOOT_CMD_BOOT_APP)
        time.sleep(2)

        result = boot_read_reg(conn, avr_idx, REG_DEVICE_ID, 2)
        data = result[0] if result and result[1] > 0 else None
        if data and data[0] == APP_DEVICE_ID:
            print(f"  OK: {avr_name} running application (id=0x{data[0]:02X} ver=0x{data[1]:02X})")
            success_count += 1
        elif data and data[0] == BOOT_DEVICE_ID:
            print(f"  NOTE: {avr_name} still in bootloader (CRC not stored yet)")
            success_count += 1
        else:
            print(f"  WARN: {avr_name} response: {data}")
            fail_count += 1

    print(f"\n{'='*50}")
    print(f"Firmware update complete: {success_count} OK, {fail_count} FAIL")
    return fail_count == 0


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return

    if sys.argv[1] == "ports" or (len(sys.argv) >= 3 and sys.argv[2] == "ports"):
        list_ports()
        return

    if len(sys.argv) < 3:
        print(__doc__)
        return

    port = sys.argv[1]
    cmd = sys.argv[2].lower()

    conn = open_port(port)
    try:
        if cmd == "info":
            send_bridge_id(conn)
        elif cmd == "busdiag":
            send_bus_diag(conn)
        elif cmd == "poll":
            if len(sys.argv) >= 4 and sys.argv[3].isdigit():
                count = int(sys.argv[3])
                interval = int(sys.argv[4]) if len(sys.argv) >= 5 else 100
                repeat_poll(conn, count, interval)
            else:
                result = send_poll(conn)
                if result is None:
                    sys.exit(1)
        elif cmd == "stream":
            if len(sys.argv) < 4:
                print("Usage: bridge_cli.py <PORT> stream on|off")
                return
            enable = sys.argv[3].lower() in ("on", "1", "true")
            send_stream(conn, enable)
        elif cmd == "listen":
            duration = float(sys.argv[3]) if len(sys.argv) >= 4 else 2.0
            listen_stream(conn, duration)
        elif cmd == "probe":
            conn.reset_input_buffer()
            conn.write(bytes([CMD_SYNC_BYTE, CMD_I2C_PROBE]))
            deadline = time.time() + 5.0
            buf = bytearray()
            while time.time() < deadline:
                if conn.in_waiting > 0:
                    buf.extend(conn.read(conn.in_waiting))
                for i in range(len(buf) - 1):
                    if buf[i] == CMD_SYNC_BYTE and buf[i + 1] == CMD_I2C_PROBE and i + 3 <= len(buf):
                        count = buf[i + 2]
                        need = 3 + count * 4 + 1
                        if i + need <= len(buf):
                            print(f"I2C Probe on SERCOM4 ({count} addresses):")
                            for j in range(count):
                                off = i + 3 + j * 4
                                addr = buf[off]
                                status = buf[off + 1]
                                intflag = buf[off + 2]
                                result = buf[off + 3]
                                busstate = (status >> 4) & 0x03
                                bs_names = {0: "UNK", 1: "IDLE", 2: "OWN", 3: "BUSY"}
                                flags = []
                                if status & 0x01: flags.append("BUSERR")
                                if status & 0x02: flags.append("ARBLOST")
                                if status & 0x04: flags.append("RXNACK")
                                result_str = {0: "TIMEOUT", 1: "ACK", 2: "NACK"}.get(result, f"0x{result:02X}")
                                flag_str = f" [{','.join(flags)}]" if flags else ""
                                print(f"  0x{addr:02X}: {result_str:7s}  status=0x{status:02X} bus={bs_names.get(busstate,'?')}{flag_str}  intflag=0x{intflag:02X}")
                            break
                    break
                time.sleep(0.01)
            else:
                print("ERROR: no response (timeout)")
        elif cmd == "readreg":
            if len(sys.argv) < 6:
                print("Usage: bridge_cli.py <PORT> readreg <avr_idx> <reg_hex> <len>")
                return
            avr_idx = int(sys.argv[3])
            reg = int(sys.argv[4], 16)
            length = int(sys.argv[5])
            send_stream(conn, False)
            time.sleep(0.3)
            conn.reset_input_buffer()
            result = boot_read_reg(conn, avr_idx, reg, length)
            if result is None:
                print("ERROR: no response (timeout)")
            elif result[1] == 0:
                print(f"AVR{avr_idx+1}: I2C error (NACK or bus error)")
            else:
                print(f"AVR{avr_idx+1} reg 0x{reg:02X} [{result[1]}]: {result[0].hex()}")
        elif cmd == "writereg":
            if len(sys.argv) < 6:
                print("Usage: bridge_cli.py <PORT> writereg <avr_idx> <reg_hex> <data_hex>")
                return
            avr_idx = int(sys.argv[3])
            reg = int(sys.argv[4], 16)
            data = bytes.fromhex(sys.argv[5])
            send_stream(conn, False)
            time.sleep(0.3)
            conn.reset_input_buffer()
            ok = boot_write_reg(conn, avr_idx, reg, list(data))
            print(f"Write {'OK' if ok else 'FAIL'}")
        elif cmd == "fwupdate":
            if len(sys.argv) < 4:
                print("Usage: bridge_cli.py <PORT> fwupdate <binary_file>")
                return
            fwupdate(conn, sys.argv[3])
        else:
            print(f"Unknown command: {cmd}")
            print(__doc__)
    finally:
        conn.close()


if __name__ == "__main__":
    main()
