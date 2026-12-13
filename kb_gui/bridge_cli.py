"""
Bridge CLI — command-line serial interface to PIC32CM bridge.
Sends 0x55 protocol commands and parses responses.
No GUI needed — designed for Claude automation.

Usage:
    python bridge_cli.py <COM_PORT> poll          # Query all 8 AVR statuses
    python bridge_cli.py <COM_PORT> stream on     # Enable streaming
    python bridge_cli.py <COM_PORT> stream off    # Disable streaming
    python bridge_cli.py <COM_PORT> listen [sec]  # Listen for stream packets (default 2s)
    python bridge_cli.py <COM_PORT> ports         # List available COM ports
"""

import sys
import time
import serial
import serial.tools.list_ports

SYNC_BYTE = 0xAA
CMD_SYNC_BYTE = 0x55
CMD_QUERY_AVR_STATUS = 0x01
CMD_SET_STREAMING = 0x02
CMD_RESPONSE_SIZE = 28
PACKET_SIZE = 120
AVR_COUNT = 8
DEFAULT_BAUD = 460800


def list_ports():
    ports = serial.tools.list_ports.comports()
    if not ports:
        print("No COM ports found")
        return
    for p in ports:
        print(f"  {p.device} — {p.description}")


def open_port(port, baud=DEFAULT_BAUD):
    return serial.Serial(port=port, baudrate=baud, timeout=2.0)


def send_poll(conn):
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
                print("AVR Status:")
                for i in range(AVR_COUNT):
                    offset = 2 + (i * 3)
                    conn_flag = packet[offset]
                    dev_id = packet[offset + 1]
                    fw_ver = packet[offset + 2]
                    if conn_flag == 0x01:
                        print(f"  AVR{i+1}: connected  id=0x{dev_id:02X}  ver={fw_ver >> 4}.{fw_ver & 0x0F}")
                    else:
                        print(f"  AVR{i+1}: not connected")
                return True
            else:
                del buf[0]
        time.sleep(0.01)
    print("ERROR: no response within 5s")
    return False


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
        if cmd == "poll":
            send_poll(conn)
        elif cmd == "stream":
            if len(sys.argv) < 4:
                print("Usage: bridge_cli.py <PORT> stream on|off")
                return
            enable = sys.argv[3].lower() in ("on", "1", "true")
            send_stream(conn, enable)
        elif cmd == "listen":
            duration = float(sys.argv[3]) if len(sys.argv) >= 4 else 2.0
            listen_stream(conn, duration)
        else:
            print(f"Unknown command: {cmd}")
            print(__doc__)
    finally:
        conn.close()


if __name__ == "__main__":
    main()
