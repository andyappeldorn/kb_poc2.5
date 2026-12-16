"""
Bridge CLI — command-line serial interface to PIC32CM bridge.
Sends 0x55 protocol commands and parses responses.
No GUI needed — designed for Claude automation.

Usage:
    python bridge_cli.py <COM_PORT> poll                    # Query all 8 AVR statuses
    python bridge_cli.py <COM_PORT> poll <count> [interval] # Repeat poll N times (interval in ms, default 100)
    python bridge_cli.py <COM_PORT> stream on               # Enable streaming
    python bridge_cli.py <COM_PORT> stream off              # Disable streaming
    python bridge_cli.py <COM_PORT> listen [sec]            # Listen for stream packets (default 2s)
    python bridge_cli.py <COM_PORT> ports                   # List available COM ports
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
        else:
            print(f"Unknown command: {cmd}")
            print(__doc__)
    finally:
        conn.close()


if __name__ == "__main__":
    main()
