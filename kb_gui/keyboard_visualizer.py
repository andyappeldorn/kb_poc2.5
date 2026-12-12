"""
Capacitive Keyboard Visualizer
A visualization tool for capacitive sensing keyboard development.
Connects to keyboard firmware via serial port using the protocol defined in PROTOCOL.md
"""

import dearpygui.dearpygui as dpg
import serial
import serial.tools.list_ports
import threading
import time
import os
import sys
import csv
import logging
from collections import deque

_dbg_log_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "debug.log")
_dbg = logging.getLogger("kbviz")
_dbg.setLevel(logging.DEBUG)
_dbg_fh = logging.FileHandler(_dbg_log_path, mode="w")
_dbg_fh.setFormatter(logging.Formatter("%(asctime)s %(message)s", datefmt="%H:%M:%S"))
_dbg.addHandler(_dbg_fh)

# Screen brightness control (Windows)
try:
    import wmi
    WMI_AVAILABLE = True
except ImportError:
    WMI_AVAILABLE = False
    print("Warning: wmi not available. Screen brightness control disabled.")

# System volume control (Windows, via pycaw)
try:
    from ctypes import cast, POINTER
    from comtypes import CLSCTX_ALL, CoInitialize, CoUninitialize
    from pycaw.pycaw import AudioUtilities, IAudioEndpointVolume
    PYCAW_AVAILABLE = True
except ImportError as e:
    PYCAW_AVAILABLE = False
    CoInitialize = CoUninitialize = None
    print("Warning: pycaw not available. System volume control disabled (pip install pycaw comtypes).")

# Keyboard input forwarding
try:
    from pynput.keyboard import Controller as KeyboardController, Key as PynputKey
    PYNPUT_AVAILABLE = True
except ImportError:
    PYNPUT_AVAILABLE = False
    print("Warning: pynput not available. Keyboard forwarding disabled.")

# =============================================================================
# PROTOCOL CONSTANTS (from PROTOCOL.md)
# =============================================================================

SYNC_BYTE = 0xAA
# SYNC(1) + SEQ(1) + DATA(117) + CHECKSUM(1)
PACKET_SIZE = 120
CAP_DATA_SIZE = 117  # bytes 0-107: keys, 108-116: palms & sliders
CAP_DATA_OFFSET = 2  # After SYNC and SEQ

# Extended features (PROTOCOL.md bytes 108-116)
PALM_BYTE_LEFT = 108
PALM_BYTE_CENTER = 109
PALM_BYTE_RIGHT = 110
# Scrollers: delta and position per scroller (bytes 111-116)
SCROLLER_SPACE_DELTA, SCROLLER_SPACE_POS = 111, 112
SCROLLER_1_DELTA, SCROLLER_1_POS = 113, 114
SCROLLER_2_DELTA, SCROLLER_2_POS = 115, 116

# Command protocol (polled requests to bridge, distinct from stream)
CMD_SYNC_BYTE = 0x55
CMD_QUERY_AVR_STATUS = 0x01
CMD_SET_STREAMING = 0x02
CMD_RESPONSE_SIZE = 28  # SYNC + CMD + 8*(connected+id+ver) + CHECKSUM
AVR_COUNT = 8

# Baud rate options
BAUD_RATES = [9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600, 1000000]
DEFAULT_BAUD = 460800

# =============================================================================
# HID MAPPING (from PROTOCOL.md)
# =============================================================================

def position_to_hid(pos: int) -> int | None:
    """Convert packet byte position to HID Usage ID."""
    if pos < 4:
        return None  # Reserved/padding
    elif pos < 100:
        return pos   # Direct 1:1 mapping (0x04-0x63)
    elif pos < 108:
        return 0xE0 + (pos - 100)  # Modifiers
    return None

def hid_to_position(hid_code: int) -> int | None:
    """Convert HID Usage ID to packet byte position."""
    if 0x04 <= hid_code <= 0x63:
        return hid_code  # Direct 1:1 mapping
    elif 0xE0 <= hid_code <= 0xE7:
        return 100 + (hid_code - 0xE0)  # Modifiers
    return None

# HID Usage ID to key label mapping
HID_TO_LABEL = {
    0x04: "A", 0x05: "B", 0x06: "C", 0x07: "D", 0x08: "E", 0x09: "F",
    0x0A: "G", 0x0B: "H", 0x0C: "I", 0x0D: "J", 0x0E: "K", 0x0F: "L",
    0x10: "M", 0x11: "N", 0x12: "O", 0x13: "P", 0x14: "Q", 0x15: "R",
    0x16: "S", 0x17: "T", 0x18: "U", 0x19: "V", 0x1A: "W", 0x1B: "X",
    0x1C: "Y", 0x1D: "Z",
    0x1E: "1", 0x1F: "2", 0x20: "3", 0x21: "4", 0x22: "5",
    0x23: "6", 0x24: "7", 0x25: "8", 0x26: "9", 0x27: "0",
    0x28: "Enter", 0x29: "Esc", 0x2A: "Back", 0x2B: "Tab", 0x2C: "Space",
    0x2D: "-", 0x2E: "=", 0x2F: "[", 0x30: "]", 0x31: "\\",
    0x32: "#", 0x33: ";", 0x34: "'", 0x35: "`", 0x36: ",", 0x37: ".", 0x38: "/",
    0x39: "Caps",
    0x3A: "F1", 0x3B: "F2", 0x3C: "F3", 0x3D: "F4", 0x3E: "F5", 0x3F: "F6",
    0x40: "F7", 0x41: "F8", 0x42: "F9", 0x43: "F10", 0x44: "F11", 0x45: "F12",
    0x46: "PrtSc", 0x47: "ScrLk", 0x48: "Pause",
    0x49: "Ins", 0x4A: "Home", 0x4B: "PgUp",
    0x4C: "Del", 0x4D: "End", 0x4E: "PgDn",
    0x4F: "→", 0x50: "←", 0x51: "↓", 0x52: "↑",
    0x53: "Num", 0x54: "K/", 0x55: "K*", 0x56: "K-", 0x57: "K+", 0x58: "KEnt",
    0x59: "K1", 0x5A: "K2", 0x5B: "K3", 0x5C: "K4", 0x5D: "K5",
    0x5E: "K6", 0x5F: "K7", 0x60: "K8", 0x61: "K9", 0x62: "K0", 0x63: "K.",
    0xE0: "LCtrl", 0xE1: "LShft", 0xE2: "LAlt", 0xE3: "LGui",
    0xE4: "RCtrl", 0xE5: "RShft", 0xE6: "RAlt", 0xE7: "RGui",
}

# =============================================================================
# HID TO PYNPUT KEY MAPPING
# =============================================================================

def _build_hid_to_pynput():
    """Build the HID code to pynput key mapping."""
    if not PYNPUT_AVAILABLE:
        return {}
    
    mapping = {
        # Letters (a-z) - pynput uses lowercase
        0x04: 'a', 0x05: 'b', 0x06: 'c', 0x07: 'd', 0x08: 'e', 0x09: 'f',
        0x0A: 'g', 0x0B: 'h', 0x0C: 'i', 0x0D: 'j', 0x0E: 'k', 0x0F: 'l',
        0x10: 'm', 0x11: 'n', 0x12: 'o', 0x13: 'p', 0x14: 'q', 0x15: 'r',
        0x16: 's', 0x17: 't', 0x18: 'u', 0x19: 'v', 0x1A: 'w', 0x1B: 'x',
        0x1C: 'y', 0x1D: 'z',
        
        # Numbers
        0x1E: '1', 0x1F: '2', 0x20: '3', 0x21: '4', 0x22: '5',
        0x23: '6', 0x24: '7', 0x25: '8', 0x26: '9', 0x27: '0',
        
        # Special keys
        0x28: PynputKey.enter,
        0x29: PynputKey.esc,
        0x2A: PynputKey.backspace,
        0x2B: PynputKey.tab,
        0x2C: PynputKey.space,
        
        # Punctuation/symbols
        0x2D: '-', 0x2E: '=', 0x2F: '[', 0x30: ']', 0x31: '\\',
        0x32: '#', 0x33: ';', 0x34: "'", 0x35: '`', 0x36: ',', 0x37: '.', 0x38: '/',
        
        # Caps Lock
        0x39: PynputKey.caps_lock,
        
        # Function keys
        0x3A: PynputKey.f1, 0x3B: PynputKey.f2, 0x3C: PynputKey.f3, 0x3D: PynputKey.f4,
        0x3E: PynputKey.f5, 0x3F: PynputKey.f6, 0x40: PynputKey.f7, 0x41: PynputKey.f8,
        0x42: PynputKey.f9, 0x43: PynputKey.f10, 0x44: PynputKey.f11, 0x45: PynputKey.f12,
        
        # Print Screen, Scroll Lock, Pause - not available in pynput
        # 0x46: print_screen (not supported)
        # 0x47: scroll_lock (not supported)
        # 0x48: pause (not supported)
        
        # Navigation keys
        # 0x49: insert (not supported in pynput)
        0x4A: PynputKey.home,
        0x4B: PynputKey.page_up,
        0x4C: PynputKey.delete,
        0x4D: PynputKey.end,
        0x4E: PynputKey.page_down,
        
        # Arrow keys
        0x4F: PynputKey.right,
        0x50: PynputKey.left,
        0x51: PynputKey.down,
        0x52: PynputKey.up,
        
        # Numpad - num_lock not available, using regular chars for numpad
        # 0x53: num_lock (not supported)
        0x54: '/',  # Numpad divide
        0x55: '*',  # Numpad multiply
        0x56: '-',  # Numpad minus
        0x57: '+',  # Numpad plus
        0x58: PynputKey.enter,  # Numpad enter
        
        # Numpad numbers (map to regular number chars)
        0x59: '1', 0x5A: '2', 0x5B: '3', 0x5C: '4', 0x5D: '5',
        0x5E: '6', 0x5F: '7', 0x60: '8', 0x61: '9', 0x62: '0', 0x63: '.',
        
        # Modifiers - pynput uses ctrl/shift/alt without _l suffix for left
        0xE0: PynputKey.ctrl,      # Left Ctrl
        0xE1: PynputKey.shift,     # Left Shift
        0xE2: PynputKey.alt,       # Left Alt
        0xE3: PynputKey.cmd,       # Left GUI/Windows/Command
        0xE4: PynputKey.ctrl_r,    # Right Ctrl
        0xE5: PynputKey.shift_r,   # Right Shift
        0xE6: PynputKey.alt_r,     # Right Alt (AltGr)
        0xE7: PynputKey.cmd_r,     # Right GUI/Windows/Command
    }
    
    return mapping

HID_TO_PYNPUT = _build_hid_to_pynput()


# =============================================================================
# SCREEN BRIGHTNESS CONTROLLER (WINDOWS VIA WMI)
# =============================================================================


class ScreenBrightnessController:
    """Controls screen backlight brightness on Windows using WMI."""

    def __init__(self):
        self._methods = None
        if WMI_AVAILABLE:
            try:
                self._wmi = wmi.WMI(namespace=r"root\WMI")
                self._methods = self._wmi.WmiMonitorBrightnessMethods()
                if not self._methods:
                    self._methods = None
                    print("Warning: No WmiMonitorBrightnessMethods found. Screen brightness control unavailable.")
            except Exception as e:
                self._methods = None
                print(f"Warning: Failed to initialize screen brightness control: {e}")
        else:
            self._wmi = None

    def is_available(self) -> bool:
        return self._methods is not None

    def set_brightness(self, level: int) -> None:
        """Set brightness level (0-100)."""
        if not self.is_available():
            return

        level = max(0, min(100, int(level)))
        try:
            for method in self._methods:
                # Arguments: Brightness (0-100), Timeout (ms)
                method.WmiSetBrightness(level, 0)
        except Exception as e:
            print(f"Error setting screen brightness: {e}")


# =============================================================================
# SYSTEM VOLUME CONTROLLER (WINDOWS VIA PYCAW)
# =============================================================================


class SystemVolumeController:
    """Controls system master volume on Windows using pycaw (Core Audio)."""

    def __init__(self):
        self._volume_interface = None
        self._com_initialized = False

    def _ensure_interface(self) -> bool:
        """Lazy-init: get default playback device and IAudioEndpointVolume. Returns True if ready."""
        if self._volume_interface is not None:
            return True
        if not PYCAW_AVAILABLE:
            return False
        try:
            if not self._com_initialized and CoInitialize is not None:
                CoInitialize()
                self._com_initialized = True
            devices = AudioUtilities.GetSpeakers()
            if devices is None:
                return False
            interface = devices.Activate(IAudioEndpointVolume._iid_, CLSCTX_ALL, None)
            self._volume_interface = cast(interface, POINTER(IAudioEndpointVolume))
            return True
        except Exception as e:
            _dbg.debug(f"Volume control init: {e}")
            return False

    def is_available(self) -> bool:
        return PYCAW_AVAILABLE and self._ensure_interface()

    def set_volume(self, level: float) -> None:
        """Set master volume level. level is 0.0 to 1.0 (or 0-100 will be scaled)."""
        if not self._ensure_interface():
            return
        if level > 1.0:
            level = level / 100.0
        level = max(0.0, min(1.0, float(level)))
        try:
            self._volume_interface.SetMasterVolumeLevelScalar(level, None)
        except Exception as e:
            print(f"Error setting system volume: {e}")


# =============================================================================
# KEYBOARD INPUT FORWARDER
# =============================================================================


class KeyboardForwarder:
    """Forwards key press/release events to the system."""
    
    def __init__(self):
        self.enabled = False
        self.keyboard = KeyboardController() if PYNPUT_AVAILABLE else None
        self.pressed_keys = set()  # Track which keys we've pressed
        self._lock = threading.Lock()
    
    def set_enabled(self, enabled):
        """Enable or disable keyboard forwarding."""
        with self._lock:
            if not enabled and self.enabled:
                # Releasing all pressed keys when disabling
                self._release_all()
            self.enabled = enabled and PYNPUT_AVAILABLE
    
    def is_enabled(self):
        """Check if forwarding is enabled."""
        return self.enabled
    
    def on_key_press(self, hid_code):
        """Called when a key is pressed (crosses threshold)."""
        if not self.enabled or not self.keyboard:
            return
        
        pynput_key = HID_TO_PYNPUT.get(hid_code)
        if pynput_key is None:
            return
        
        with self._lock:
            if hid_code not in self.pressed_keys:
                try:
                    self.keyboard.press(pynput_key)
                    self.pressed_keys.add(hid_code)
                except Exception as e:
                    print(f"Error pressing key {hid_code}: {e}")
    
    def on_key_release(self, hid_code):
        """Called when a key is released (drops below threshold)."""
        if not self.enabled or not self.keyboard:
            return
        
        pynput_key = HID_TO_PYNPUT.get(hid_code)
        if pynput_key is None:
            return
        
        with self._lock:
            if hid_code in self.pressed_keys:
                try:
                    self.keyboard.release(pynput_key)
                    self.pressed_keys.discard(hid_code)
                except Exception as e:
                    print(f"Error releasing key {hid_code}: {e}")
    
    def _release_all(self):
        """Release all currently pressed keys."""
        if not self.keyboard:
            return
        
        for hid_code in list(self.pressed_keys):
            pynput_key = HID_TO_PYNPUT.get(hid_code)
            if pynput_key:
                try:
                    self.keyboard.release(pynput_key)
                except:
                    pass
        self.pressed_keys.clear()
    
    def cleanup(self):
        """Clean up - release all keys."""
        with self._lock:
            self._release_all()


# Global keyboard forwarder instance
key_forwarder = KeyboardForwarder()

# Global screen brightness controller instance (disabled for now)
brightness_controller = None  # ScreenBrightnessController() if WMI_AVAILABLE else None
_current_brightness_level = None

# Global system volume controller instance (disabled for now)
volume_controller = None  # SystemVolumeController() if PYCAW_AVAILABLE else None
_current_volume_level = None

# =============================================================================
# KEYBOARD LAYOUT CONFIGURATION
# =============================================================================

KEY_SIZE = 50
KEY_SPACING = 4
KEY_RADIUS = 6
KEYBOARD_X = 20
KEYBOARD_Y = 20
PALM_ROW_HEIGHT = 28  # Height of the palm-sensor bar row below the spacebar

# Standard 87-key TKL (Tenkeyless) layout - no numpad
# Each row: list of (HID_code, width_multiplier)
# HID code None = spacer (visual gap)
KEYBOARD_LAYOUT = [
    # Row 0: Escape + F-keys + Print/Scroll/Pause
    [(0x29, 1), (None, 0.5),  # Esc + gap
     (0x3A, 1), (0x3B, 1), (0x3C, 1), (0x3D, 1), (None, 0.25),  # F1-F4 + gap
     (0x3E, 1), (0x3F, 1), (0x40, 1), (0x41, 1), (None, 0.25),  # F5-F8 + gap
     (0x42, 1), (0x43, 1), (0x44, 1), (0x45, 1), (None, 0.25),  # F9-F12 + gap
     (0x46, 1), (0x47, 1), (0x48, 1)],  # PrtSc, ScrLk, Pause
    
    # Row 1: Number row
    [(0x35, 1), (0x1E, 1), (0x1F, 1), (0x20, 1), (0x21, 1), (0x22, 1), (0x23, 1),
     (0x24, 1), (0x25, 1), (0x26, 1), (0x27, 1), (0x2D, 1), (0x2E, 1), (0x2A, 2),
     (None, 0.25), (0x49, 1), (0x4A, 1), (0x4B, 1)],  # Ins, Home, PgUp
    
    # Row 2: QWERTY row
    [(0x2B, 1.5), (0x14, 1), (0x1A, 1), (0x08, 1), (0x15, 1), (0x17, 1), (0x1C, 1),
     (0x18, 1), (0x0C, 1), (0x12, 1), (0x13, 1), (0x2F, 1), (0x30, 1), (0x31, 1.5),
     (None, 0.25), (0x4C, 1), (0x4D, 1), (0x4E, 1)],  # Del, End, PgDn
    
    # Row 3: Home row
    [(0x39, 1.75), (0x04, 1), (0x16, 1), (0x07, 1), (0x09, 1), (0x0A, 1), (0x0B, 1),
     (0x0D, 1), (0x0E, 1), (0x0F, 1), (0x33, 1), (0x34, 1), (0x28, 2.25)],
    
    # Row 4: Shift row
    [(0xE1, 2.25), (0x1D, 1), (0x1B, 1), (0x06, 1), (0x19, 1), (0x05, 1), (0x11, 1),
     (0x10, 1), (0x36, 1), (0x37, 1), (0x38, 1), (0xE5, 2.75),
     (None, 1.25), (0x52, 1), (None, 1.25)],  # Gap, Up arrow, Gap
    
    # Row 5: Bottom row
    [(0xE0, 1.25), (0xE3, 1.25), (0xE2, 1.25), (0x2C, 6.25),  # Ctrl, GUI, Alt, Space
     (0xE6, 1.25), (0xE7, 1.25), (None, 1.25), (0xE4, 1.25),  # RAlt, RGui, Menu(skip), RCtrl
     (None, 0.25), (0x50, 1), (0x51, 1), (0x4F, 1)],  # Left, Down, Right arrows
]

# =============================================================================
# COLOR SCHEMES
# =============================================================================

def value_to_heatmap_color(value, min_val=0, max_val=255):
    """Convert a capacitive sensor value to a heatmap color."""
    normalized = max(0, min(1, (value - min_val) / (max_val - min_val)))
    
    if normalized < 0.25:
        t = normalized / 0.25
        r, g, b = 0, t, 1
    elif normalized < 0.5:
        t = (normalized - 0.25) / 0.25
        r, g, b = 0, 1, 1 - t
    elif normalized < 0.75:
        t = (normalized - 0.5) / 0.25
        r, g, b = t, 1, 0
    else:
        t = (normalized - 0.75) / 0.25
        r, g, b = 1, 1 - t, 0
    
    return (int(r * 255), int(g * 255), int(b * 255), 180)


def value_to_threshold_color(value, threshold=128, triggered=False):
    """Simple threshold-based coloring with hysteresis awareness."""
    if triggered:
        return (50, 200, 50, 200)  # Green - triggered
    else:
        # Gray gradient showing proximity to threshold
        if threshold > 0:
            intensity = int(50 + (value / threshold) * 100)
        else:
            intensity = 50
        return (intensity, intensity, intensity, 150)


# =============================================================================
# KEY DATA STORAGE
# =============================================================================

class KeyState:
    """Holds state for a single key."""
    def __init__(self, hid_code, label, x, y, width, height):
        self.hid_code = hid_code
        self.label = label
        self.x = x
        self.y = y
        self.width = width
        self.height = height
        self.value = 0
        self.baseline = 0
        self.hovering = False   # Finger approaching
        self.triggered = False  # Finger pressing


keys = {}  # hid_code -> KeyState


def build_key_layout():
    """Build the key layout and populate the keys dictionary."""
    global keys
    keys.clear()
    
    y = KEYBOARD_Y
    
    for row in KEYBOARD_LAYOUT:
        x = KEYBOARD_X
        
        for hid_code, width_mult in row:
            key_width = int(KEY_SIZE * width_mult + KEY_SPACING * (width_mult - 1))
            
            if hid_code is not None:
                label = HID_TO_LABEL.get(hid_code, f"0x{hid_code:02X}")
                keys[hid_code] = KeyState(
                    hid_code=hid_code,
                    label=label,
                    x=x,
                    y=y,
                    width=key_width,
                    height=KEY_SIZE
                )
            
            x += key_width + KEY_SPACING
        
        y += KEY_SIZE + KEY_SPACING


def get_keyboard_layout_bounds():
    """Return (width, height) of the 87-key keyboard + palm row drawing area in pixels."""
    w_max = 0
    y = KEYBOARD_Y
    for row in KEYBOARD_LAYOUT:
        x = KEYBOARD_X
        for hid_code, width_mult in row:
            key_width = int(KEY_SIZE * width_mult + KEY_SPACING * (width_mult - 1))
            x += key_width + KEY_SPACING
        row_right = x - KEY_SPACING
        row_width = row_right - KEYBOARD_X
        w_max = max(w_max, row_width)
        y += KEY_SIZE + KEY_SPACING
    # Keyboard height = 6 rows of keys + 5 gaps + palm row below spacebar
    kb_height = 6 * KEY_SIZE + 5 * KEY_SPACING + KEY_SPACING + PALM_ROW_HEIGHT
    return (w_max + KEYBOARD_X * 2, kb_height + KEYBOARD_Y * 2)


# =============================================================================
# SERIAL CONNECTION MANAGER
# =============================================================================

class SerialManager:
    """Manages serial port connection and data reception."""
    
    def __init__(self):
        self.port = None
        self.serial_conn = None
        self.baud_rate = DEFAULT_BAUD
        self.running = False
        self.thread = None
        self.lock = threading.Lock()
        
        # Receive buffer
        self.buffer = bytearray()
        
        # Statistics
        self.packets_received = 0
        self.packets_errors = 0
        self.last_seq = -1
        self.last_packet_time = 0
        self.packet_rate = 0
        self.rate_history = deque(maxlen=30)
        
        # Latest cap data (108 bytes)
        self.cap_data = [0] * CAP_DATA_SIZE

        # AVR status (polled via command protocol)
        self.avr_status = [{"connected": False, "device_id": 0, "fw_version": 0} for _ in range(AVR_COUNT)]
        self.avr_status_valid = False
    
    @staticmethod
    def list_ports():
        """Return list of available serial ports."""
        ports = serial.tools.list_ports.comports()
        return [(p.device, f"{p.device} - {p.description}") for p in ports]
    
    def connect(self, port, baud_rate):
        """Connect to the specified serial port."""
        if self.serial_conn and self.serial_conn.is_open:
            self.disconnect()
        
        try:
            self.serial_conn = serial.Serial(
                port=port,
                baudrate=baud_rate,
                bytesize=serial.EIGHTBITS,
                parity=serial.PARITY_NONE,
                stopbits=serial.STOPBITS_ONE,
                timeout=0.1
            )
            self.port = port
            self.baud_rate = baud_rate
            self.running = True
            self.buffer.clear()
            self.packets_received = 0
            self.packets_errors = 0
            self.last_seq = -1
            
            # Start receiver thread
            self.thread = threading.Thread(target=self._receive_loop, daemon=True)
            self.thread.start()
            
            return True, "Connected"
        except serial.SerialException as e:
            return False, str(e)
    
    def disconnect(self):
        """Disconnect from the serial port."""
        self.running = False
        
        if self.thread:
            self.thread.join(timeout=1.0)
            self.thread = None
        
        if self.serial_conn:
            try:
                self.serial_conn.close()
            except:
                pass
            self.serial_conn = None
        
        self.port = None
        self.cap_data = [0] * CAP_DATA_SIZE
        self.avr_status = [{"connected": False, "device_id": 0, "fw_version": 0} for _ in range(AVR_COUNT)]
        self.avr_status_valid = False
    
    def is_connected(self):
        """Check if connected."""
        return self.serial_conn is not None and self.serial_conn.is_open
    
    def _receive_loop(self):
        """Background thread for receiving serial data."""
        while self.running and self.serial_conn and self.serial_conn.is_open:
            try:
                # Read available data
                if self.serial_conn.in_waiting > 0:
                    data = self.serial_conn.read(self.serial_conn.in_waiting)
                    self.buffer.extend(data)
                    self._process_buffer()
                else:
                    time.sleep(0.001)
            except serial.SerialException:
                self.running = False
                break
            except Exception as e:
                print(f"Serial error: {e}")
                time.sleep(0.01)
        
        # Update packet rate
        now = time.time()
        self.rate_history.append((now, self.packets_received))
    
    def _process_buffer(self):
        """Process received data buffer, extracting valid stream and command response packets."""
        while len(self.buffer) >= 2:
            # Find the next sync byte (stream 0xAA or command response 0x55)
            found_idx = -1
            for i in range(len(self.buffer)):
                if self.buffer[i] in (SYNC_BYTE, CMD_SYNC_BYTE):
                    found_idx = i
                    break
            if found_idx < 0:
                self.buffer.clear()
                return
            if found_idx > 0:
                del self.buffer[:found_idx]

            if self.buffer[0] == CMD_SYNC_BYTE:
                _dbg.debug(f"RX: found 0x55 at buf[0], buf len={len(self.buffer)}, need {CMD_RESPONSE_SIZE}")
                if len(self.buffer) < CMD_RESPONSE_SIZE:
                    return
                _dbg.debug(f"RX: raw resp [{' '.join(f'{b:02X}' for b in self.buffer[:CMD_RESPONSE_SIZE])}]")
                self._process_cmd_response()
                continue

            # Stream packet (0xAA)
            if len(self.buffer) < PACKET_SIZE:
                return

            packet = bytes(self.buffer[:PACKET_SIZE])

            cap_data = packet[CAP_DATA_OFFSET:CAP_DATA_OFFSET + CAP_DATA_SIZE]
            checksum = 0
            for b in cap_data:
                checksum ^= b

            if checksum == packet[-1]:
                seq = packet[1]

                if self.last_seq >= 0:
                    expected = (self.last_seq + 1) & 0xFF
                    if seq != expected:
                        missed = (seq - expected) & 0xFF
                        self.packets_errors += missed

                self.last_seq = seq
                self.packets_received += 1

                with self.lock:
                    self.cap_data = list(cap_data)

                now = time.time()
                self.rate_history.append((now, self.packets_received))

                if len(self.rate_history) >= 2:
                    oldest = self.rate_history[0]
                    newest = self.rate_history[-1]
                    dt = newest[0] - oldest[0]
                    if dt > 0:
                        self.packet_rate = (newest[1] - oldest[1]) / dt

                del self.buffer[:PACKET_SIZE]
            else:
                self.packets_errors += 1
                del self.buffer[0]

    def _process_cmd_response(self):
        """Parse a command response packet (0x55 sync) from the buffer."""
        packet = bytes(self.buffer[:CMD_RESPONSE_SIZE])

        checksum = 0
        for b in packet[1:CMD_RESPONSE_SIZE - 1]:
            checksum ^= b

        if checksum != packet[-1]:
            _dbg.debug(f"RX: checksum FAIL calc=0x{checksum:02X} got=0x{packet[-1]:02X}")
            del self.buffer[0]
            return

        cmd = packet[1]
        _dbg.debug(f"RX: checksum OK, cmd=0x{cmd:02X}")
        if cmd == CMD_QUERY_AVR_STATUS:
            self._avr_query_sent_time = 0
            with self.lock:
                for i in range(AVR_COUNT):
                    offset = 2 + (i * 3)
                    self.avr_status[i] = {
                        "connected": packet[offset] == 0x01,
                        "device_id": packet[offset + 1],
                        "fw_version": packet[offset + 2],
                    }
                    _dbg.debug(f"  AVR{i+1}: conn={packet[offset]:02X} id={packet[offset+1]:02X} ver={packet[offset+2]:02X}")
                self.avr_status_valid = True

        del self.buffer[:CMD_RESPONSE_SIZE]
    
    def send_avr_status_query(self):
        """Send a command to the bridge requesting AVR connection status."""
        if self.serial_conn and self.serial_conn.is_open:
            try:
                self.serial_conn.write(bytes([CMD_SYNC_BYTE, CMD_QUERY_AVR_STATUS]))
                self._avr_query_sent_time = time.time()
                _dbg.debug("TX cmd: [0x55, 0x01] AVR status query sent")
            except serial.SerialException as e:
                _dbg.debug(f"TX cmd FAILED: {e}")

    def check_avr_query_timeout(self):
        """Log if AVR status response hasn't arrived within 1 second."""
        t = getattr(self, '_avr_query_sent_time', 0)
        if t > 0 and time.time() - t > 1.0:
            _dbg.debug("RX TIMEOUT: no AVR status response within 1s")
            self._avr_query_sent_time = 0

    def send_streaming_command(self, enable):
        """Send a command to enable or disable cap touch data streaming."""
        if self.serial_conn and self.serial_conn.is_open:
            try:
                val = 0x01 if enable else 0x00
                self.serial_conn.write(bytes([CMD_SYNC_BYTE, CMD_SET_STREAMING, val]))
                _dbg.debug(f"TX cmd: [0x55, 0x02, 0x{val:02X}] streaming={'on' if enable else 'off'}")
            except serial.SerialException:
                pass

    def get_avr_status(self):
        """Get the latest AVR status data (thread-safe)."""
        with self.lock:
            return [s.copy() for s in self.avr_status], self.avr_status_valid

    def get_cap_data(self):
        """Get the latest capacitive data (thread-safe)."""
        with self.lock:
            return self.cap_data.copy()

    def get_key_value(self, hid_code):
        """Get the capacitive value for a specific key by HID code."""
        pos = hid_to_position(hid_code)
        if pos is not None and 0 <= pos < CAP_DATA_SIZE:
            with self.lock:
                return self.cap_data[pos]
        return 0


# =============================================================================
# MULTI-PORT DATA MERGING
# =============================================================================

def get_merged_key_value(hid_code):
    """
    Get the capacitive value for a key by merging data from both MCUs.
    According to protocol: non-0 values are sent for keys the MCU supports,
    non-supported keys are sent as 0s. We take the maximum (non-zero) value.
    When bridge mode is active, the PIC32CMLE has already merged the streams.
    """
    if bridge_active:
        return serial_manager_bridge.get_key_value(hid_code)

    u1_value = serial_manager_u1.get_key_value(hid_code)
    u2_value = serial_manager_u2.get_key_value(hid_code)

    # Take the maximum non-zero value (or 0 if both are 0)
    # This handles the case where one MCU sends 0 for unsupported keys
    if u1_value > 0 and u2_value > 0:
        # Both have values - take the maximum (shouldn't normally happen, but handle it)
        return max(u1_value, u2_value)
    elif u1_value > 0:
        return u1_value
    elif u2_value > 0:
        return u2_value
    else:
        return 0


def get_merged_palm_values():
    """
    Get Left, Center, Right palm presence values (PROTOCOL.md bytes 108-110)
    by merging cap data from both MCUs (U2 supplies palm data; U1 sends 0).
    Returns (left, center, right) each 0-255.
    """
    if bridge_active:
        data = serial_manager_bridge.get_cap_data()
        left = data[PALM_BYTE_LEFT] if len(data) > PALM_BYTE_LEFT else 0
        center = data[PALM_BYTE_CENTER] if len(data) > PALM_BYTE_CENTER else 0
        right = data[PALM_BYTE_RIGHT] if len(data) > PALM_BYTE_RIGHT else 0
        return (left, center, right)

    u1_data = serial_manager_u1.get_cap_data()
    u2_data = serial_manager_u2.get_cap_data()
    left = max(u1_data[PALM_BYTE_LEFT] if len(u1_data) > PALM_BYTE_LEFT else 0,
               u2_data[PALM_BYTE_LEFT] if len(u2_data) > PALM_BYTE_LEFT else 0)
    center = max(u1_data[PALM_BYTE_CENTER] if len(u1_data) > PALM_BYTE_CENTER else 0,
                 u2_data[PALM_BYTE_CENTER] if len(u2_data) > PALM_BYTE_CENTER else 0)
    right = max(u1_data[PALM_BYTE_RIGHT] if len(u1_data) > PALM_BYTE_RIGHT else 0,
                u2_data[PALM_BYTE_RIGHT] if len(u2_data) > PALM_BYTE_RIGHT else 0)
    return (left, center, right)


def get_merged_scroller_values():
    """
    Get delta and position for the 3 scrollers (PROTOCOL.md bytes 111-116)
    by merging cap data from both MCUs. U2 supplies scroller data; U1 sends 0.
    Returns list of (delta, position) for Space bar, Scroller 1, Scroller 2;
    each value 0-255.
    """
    def byte_at(data, idx):
        return data[idx] if len(data) > idx else 0

    if bridge_active:
        data = serial_manager_bridge.get_cap_data()
        return [
            (byte_at(data, SCROLLER_SPACE_DELTA), byte_at(data, SCROLLER_SPACE_POS)),
            (byte_at(data, SCROLLER_1_DELTA), byte_at(data, SCROLLER_1_POS)),
            (byte_at(data, SCROLLER_2_DELTA), byte_at(data, SCROLLER_2_POS)),
        ]

    u1_data = serial_manager_u1.get_cap_data()
    u2_data = serial_manager_u2.get_cap_data()
    return [
        (max(byte_at(u1_data, SCROLLER_SPACE_DELTA), byte_at(u2_data, SCROLLER_SPACE_DELTA)),
         max(byte_at(u1_data, SCROLLER_SPACE_POS), byte_at(u2_data, SCROLLER_SPACE_POS))),
        (max(byte_at(u1_data, SCROLLER_1_DELTA), byte_at(u2_data, SCROLLER_1_DELTA)),
         max(byte_at(u1_data, SCROLLER_1_POS), byte_at(u2_data, SCROLLER_1_POS))),
        (max(byte_at(u1_data, SCROLLER_2_DELTA), byte_at(u2_data, SCROLLER_2_DELTA)),
         max(byte_at(u1_data, SCROLLER_2_POS), byte_at(u2_data, SCROLLER_2_POS))),
    ]


# Two serial managers for the two AVR-DA MCUs
serial_manager_u1 = SerialManager()  # AVR-DA_U1: A-Z keys
serial_manager_u2 = SerialManager()  # AVR-DA_U2: numerical and miscellaneous keys

# Bridge serial manager: PIC32CMLE merges both U1/U2 streams into one port
serial_manager_bridge = SerialManager()
bridge_active = False  # When True, bridge is connected and U1/U2 are disabled


# =============================================================================
# VISUALIZATION MODES
# =============================================================================

# Available visualization modes for the main keyboard view:
# - Heatmap: color by sensor value
# - Threshold: grayscale vs press threshold
# - Raw Values: numeric raw values on each key
# - Key Tuning: per-key hover/press thresholds overlaid as numbers
VISUALIZATION_MODES = ["Heatmap", "Threshold", "Raw Values", "Key Tuning"]
current_viz_mode = "Heatmap"

# =============================================================================
# THRESHOLD SETTINGS
# =============================================================================

# Global threshold for key press detection
press_threshold = 54
press_hysteresis = 5

# Hover detection (lower threshold, finger approaching but not pressing)
hover_threshold = 20
hover_hysteresis = 5

# Per-key sensor configuration (overrides global when set)
# Key: hid_code (int), Value: dict with hover_threshold, hover_hysteresis, touch_threshold, touch_hysteresis, baseline
sensor_config = {}

# Configuration file path
# - When running from source: same directory as this script
# - When bundled as an .exe: directory of the executable (writable location)
if getattr(sys, "frozen", False):
    CONFIG_DIR = os.path.dirname(sys.executable)
else:
    CONFIG_DIR = os.path.dirname(os.path.abspath(__file__))
CONFIGURATION_CSV = os.path.join(CONFIG_DIR, "configuration.csv")

# Auto-tuning scale percentages (user-adjustable in tuning window; shared across keys for this run)
AUTO_HOVER_PERCENT = 60    # hover threshold = 60% of measured delta
AUTO_PRESS_PERCENT = 140   # press threshold = 140% of measured delta


def load_sensor_config():
    """Load per-key sensor configuration from configuration.csv. Call at startup."""
    global sensor_config
    sensor_config.clear()
    if not os.path.isfile(CONFIGURATION_CSV):
        return
    try:
        with open(CONFIGURATION_CSV, newline="", encoding="utf-8") as f:
            reader = csv.DictReader(f)
            for row in reader:
                try:
                    hid = int(row["hid_code"])
                    sensor_config[hid] = {
                        "hover_threshold": int(row.get("hover_threshold", hover_threshold)),
                        "hover_hysteresis": int(row.get("hover_hysteresis", hover_hysteresis)),
                        "touch_threshold": int(row.get("touch_threshold", press_threshold)),
                        "touch_hysteresis": int(row.get("touch_hysteresis", press_hysteresis)),
                        "baseline": int(row.get("baseline", 0)),
                    }
                except (ValueError, KeyError):
                    continue
    except Exception as e:
        print(f"Could not load configuration.csv: {e}")


def save_sensor_config():
    """Save sensor_config to configuration.csv. Returns True on success."""
    try:
        with open(CONFIGURATION_CSV, "w", newline="", encoding="utf-8") as f:
            writer = csv.DictWriter(f, fieldnames=[
                "hid_code", "hover_threshold", "hover_hysteresis",
                "touch_threshold", "touch_hysteresis", "baseline"
            ])
            writer.writeheader()
            for hid in sorted(sensor_config.keys()):
                c = sensor_config[hid]
                writer.writerow({
                    "hid_code": hid,
                    "hover_threshold": c["hover_threshold"],
                    "hover_hysteresis": c["hover_hysteresis"],
                    "touch_threshold": c["touch_threshold"],
                    "touch_hysteresis": c["touch_hysteresis"],
                    "baseline": c.get("baseline", 0),
                })
        return True
    except Exception as e:
        print(f"Could not save configuration.csv: {e}")
        return False


def get_key_sensor_config(hid_code):
    """Return config dict for a key; ensure default keys exist."""
    if hid_code not in sensor_config:
        sensor_config[hid_code] = {
            "hover_threshold": hover_threshold,
            "hover_hysteresis": hover_hysteresis,
            "touch_threshold": press_threshold,
            "touch_hysteresis": press_hysteresis,
            "baseline": 0,
        }
    return sensor_config[hid_code]


# =============================================================================
# DEAR PYGUI APPLICATION
# =============================================================================

def draw_keyboard(drawlist):
    """Draw the keyboard with current sensor values."""
    dpg.delete_item(drawlist, children_only=True)
    
    for hid_code, key in keys.items():
        # Get value from merged serial data (both U1 and U2)
        key.value = get_merged_key_value(hid_code)
        cfg = get_key_sensor_config(hid_code)
        baseline = cfg.get("baseline", 0)
        delta = key.value - baseline
        key.baseline = baseline

        # Per-key thresholds (from config or global defaults)
        key_press_threshold = cfg["touch_threshold"]
        key_press_hysteresis = cfg["touch_hysteresis"]
        key_hover_threshold = cfg["hover_threshold"]
        key_hover_hysteresis = cfg["hover_hysteresis"]

        # Store previous state for edge detection
        was_triggered = key.triggered

        # Press detection with hysteresis (using delta)
        if key.triggered:
            # Currently pressed - check for release
            press_release = key_press_threshold - key_press_hysteresis
            if delta < press_release:
                key.triggered = False
        else:
            # Currently not pressed - check for press
            if delta > key_press_threshold:
                key.triggered = True

        # Keyboard forwarding on state change
        if key.triggered and not was_triggered:
            # Key just pressed
            key_forwarder.on_key_press(hid_code)
        elif not key.triggered and was_triggered:
            # Key just released
            key_forwarder.on_key_release(hid_code)

        # Hover detection with hysteresis (only if not pressed, using delta)
        if not key.triggered:
            if key.hovering:
                # Currently hovering - check for exit
                hover_release = key_hover_threshold - key_hover_hysteresis
                if delta < hover_release:
                    key.hovering = False
            else:
                # Not hovering - check for hover entry
                if delta > key_hover_threshold:
                    key.hovering = True
        else:
            # If pressed, not in hover state
            key.hovering = False

        # Determine fill color based on visualization mode (use delta for threshold color)
        if current_viz_mode == "Heatmap":
            fill_color = value_to_heatmap_color(key.value)
        elif current_viz_mode == "Threshold":
            fill_color = value_to_threshold_color(delta, key_press_threshold, key.triggered)
        elif current_viz_mode == "Key Tuning":
            # Neutral fill; focus is on numeric hover/press thresholds overlaid on the key
            fill_color = (80, 80, 80, 200)
        else:
            # Raw Values or any other mode: grayscale by raw value
            gray = int(key.value)
            fill_color = (gray, gray, gray, 200)
        
        x1, y1 = key.x, key.y
        x2, y2 = key.x + key.width, key.y + key.height
        
        # Draw filled rectangle
        dpg.draw_rectangle(
            pmin=(x1, y1),
            pmax=(x2, y2),
            color=(80, 80, 80, 255),
            fill=fill_color,
            rounding=KEY_RADIUS,
            parent=drawlist
        )
        
        # Draw key border - different colors for hover vs pressed
        if key.triggered:
            border_color = (255, 255, 100, 255)  # Yellow - pressed
            border_thickness = 3
        elif key.hovering:
            border_color = (100, 180, 255, 255)  # Cyan/blue - hovering
            border_thickness = 2
        else:
            border_color = (60, 60, 60, 255)     # Gray - idle
            border_thickness = 1
        
        dpg.draw_rectangle(
            pmin=(x1, y1),
            pmax=(x2, y2),
            color=border_color,
            thickness=border_thickness,
            rounding=KEY_RADIUS,
            parent=drawlist
        )
        
        if current_viz_mode == "Key Tuning":
            # In Key Tuning mode, overlay per-key thresholds as numbers:
            # press threshold on the top half, hover threshold on the bottom half.
            press_text = f"{int(key_press_threshold)}"
            hover_text = f"{int(key_hover_threshold)}"

            # Press (top half)
            press_x = x1 + key.width / 2 - len(press_text) * 3
            press_y = y1 + key.height * 0.25 - 6
            dpg.draw_text(
                pos=(press_x, press_y),
                text=press_text,
                color=(255, 220, 150, 255),
                size=13,
                parent=drawlist
            )

            # Hover (bottom half)
            hover_x = x1 + key.width / 2 - len(hover_text) * 3
            hover_y = y1 + key.height * 0.75 - 8
            dpg.draw_text(
                pos=(hover_x, hover_y),
                text=hover_text,
                color=(150, 220, 255, 255),
                size=12,
                parent=drawlist
            )
        else:
            # Draw key label
            label = key.label
            if len(label) > 5:
                label = label[:4] + "."
            
            text_x = x1 + key.width / 2 - len(label) * 3.5
            text_y = y1 + key.height / 2 - 12
            
            dpg.draw_text(
                pos=(text_x, text_y),
                text=label,
                color=(255, 255, 255, 255),
                size=14,
                parent=drawlist
            )
            
            # Draw value if in debug mode
            if current_viz_mode == "Raw Values":
                value_text = f"{int(key.value)}"
                val_x = x1 + key.width / 2 - len(value_text) * 3
                val_y = y1 + key.height / 2 + 4
                dpg.draw_text(
                    pos=(val_x, val_y),
                    text=value_text,
                    color=(200, 200, 200, 255),
                    size=11,
                    parent=drawlist
                )

    # -------------------------------------------------------------------------
    # Palm sensors (PROTOCOL.md bytes 108-110): Left, Center, Right
    # Drawn under the spacebar, three bars using merged U1/U2 cap data.
    # -------------------------------------------------------------------------
    spacebar_hid = 0x2C
    if spacebar_hid in keys:
        sb = keys[spacebar_hid]
        palm_y = sb.y + sb.height + KEY_SPACING
        palm_h = PALM_ROW_HEIGHT
        gap = 3
        total_w = sb.width - 2 * gap
        bar_w = int(total_w / 3)
        left_val, center_val, right_val = get_merged_palm_values()
        labels = ("L", "C", "R")
        for idx, (val, label) in enumerate(zip((left_val, center_val, right_val), labels)):
            bx = sb.x + idx * (bar_w + gap)
            fill_color = value_to_heatmap_color(val)
            dpg.draw_rectangle(
                pmin=(bx, palm_y),
                pmax=(bx + bar_w, palm_y + palm_h),
                color=(80, 80, 80, 255),
                fill=fill_color,
                rounding=4,
                parent=drawlist
            )
            dpg.draw_text(
                pos=(bx + bar_w / 2 - 4, palm_y + palm_h / 2 - 7),
                text=label,
                color=(255, 255, 255, 255),
                size=12,
                parent=drawlist
            )
            if current_viz_mode == "Raw Values":
                dpg.draw_text(
                    pos=(bx + bar_w / 2 - 6, palm_y + palm_h / 2 + 4),
                    text=f"{int(val)}",
                    color=(200, 200, 200, 255),
                    size=10,
                    parent=drawlist
                )


def draw_legend(drawlist, x, y):
    """Draw a color legend for the heatmap."""
    dpg.draw_text(
        pos=(x, y - 25),
        text="Capacitive Value",
        color=(200, 200, 200, 255),
        size=14,
        parent=drawlist
    )
    
    legend_width = 200
    legend_height = 20
    
    for i in range(legend_width):
        val = int(255 * i / legend_width)
        color = value_to_heatmap_color(val)
        dpg.draw_line(
            p1=(x + i, y),
            p2=(x + i, y + legend_height),
            color=color,
            parent=drawlist
        )
    
    dpg.draw_rectangle(
        pmin=(x, y),
        pmax=(x + legend_width, y + legend_height),
        color=(100, 100, 100, 255),
        parent=drawlist
    )
    
    dpg.draw_text(pos=(x, y + legend_height + 5), text="0", 
                  color=(150, 150, 150, 255), size=12, parent=drawlist)
    dpg.draw_text(pos=(x + legend_width - 20, y + legend_height + 5), text="255",
                  color=(150, 150, 150, 255), size=12, parent=drawlist)


def get_key_at_canvas_pos(canvas_x, canvas_y):
    """Return hid_code of the key at the given canvas (drawlist) coordinates, or None."""
    for hid_code, key in keys.items():
        if (key.x <= canvas_x < key.x + key.width and
                key.y <= canvas_y < key.y + key.height):
            return hid_code
    return None


# =============================================================================
# TUNING WINDOW STATE
# =============================================================================

# When non-None, tuning window is open for this key
tuning_window_hid_code = None
# Max delta seen since tuning window opened (sets vertical bar range)
tuning_max_delta = 0
# Rolling delta values (still used for calibration averaging)
tuning_delta_history = deque(maxlen=300)
# Calibration state machine
calibration_state = None   # None | "hover" (only step)
calibration_step = None    # "prompt" | "settle" | "measure"
calibration_start_time = 0.0
calibration_samples = []
# Calibration results (actual and scaled) for display
calibration_results = {}   # e.g. {"hover": (actual, scaled), "center": (actual, scaled), ...}


def _calibration_order():
    """Single-step calibration: hover only; hover threshold = 60% of delta, press = 140% of delta."""
    return ["hover"]


# Vertical bar layout (pixels); fixed scale 0-255
TUNE_BAR_WIDTH = 80
TUNE_BAR_HEIGHT = 220
TUNE_BAR_LEFT = 12
TUNE_BAR_RIGHT = 68
TUNE_BAR_SCALE_MAX = 255


def draw_tuning_bar(container_tag, drawlist_tag, delta, hover_thresh, press_thresh, peak):
    """Draw vertical signal bar: fixed 0-255 range. Recreates drawlist each frame under stable container to avoid stale parent after repeated open/close."""
    if not dpg.does_item_exist(container_tag):
        return
    if dpg.does_item_exist(drawlist_tag):
        dpg.delete_item(drawlist_tag)
    max_val = TUNE_BAR_SCALE_MAX
    H = TUNE_BAR_HEIGHT
    left, right = int(TUNE_BAR_LEFT), int(TUNE_BAR_RIGHT)

    with dpg.drawlist(width=TUNE_BAR_WIDTH, height=TUNE_BAR_HEIGHT, parent=container_tag, tag=drawlist_tag):
        # Bar background (full range 0 to 255)
        dpg.draw_rectangle(
            pmin=(left, 0),
            pmax=(right, H),
            color=(60, 60, 60, 255),
            fill=(40, 40, 45, 255),
        )

        # Filled portion: current delta (from bottom up); skip if delta is 0 to avoid zero-height rect
        delta_clamp = max(0, min(float(delta), max_val))
        y_fill = H - (delta_clamp / max_val) * H
        y_fill_int = int(round(y_fill))
        if delta_clamp > 0 and y_fill_int < H:
            dpg.draw_rectangle(
                pmin=(left, y_fill_int),
                pmax=(right, H),
                color=(80, 120, 200, 255),
                fill=(80, 120, 200, 180),
            )

        # Peak marker (highest delta since window opened or last reset)
        if peak > 0 and peak <= max_val:
            y_peak = H - (peak / max_val) * H
            dpg.draw_line(p1=(left, y_peak), p2=(right, y_peak), color=(255, 200, 80, 255), thickness=2)
            dpg.draw_text(pos=(right + 2, y_peak - 6), text="pk", color=(255, 200, 80, 255), size=10)

        # Hover threshold line (horizontal)
        if 0 <= hover_thresh <= max_val:
            y_h = H - (hover_thresh / max_val) * H
            dpg.draw_line(p1=(left, y_h), p2=(right, y_h), color=(100, 220, 100, 255), thickness=2)
            dpg.draw_text(pos=(right + 2, y_h - 6), text="H", color=(100, 220, 100, 255), size=11)

        # Press threshold line (horizontal)
        if 0 <= press_thresh <= max_val:
            y_p = H - (press_thresh / max_val) * H
            dpg.draw_line(p1=(left, y_p), p2=(right, y_p), color=(220, 100, 100, 255), thickness=2)
            dpg.draw_text(pos=(right + 2, y_p - 6), text="P", color=(220, 100, 100, 255), size=11)

        # Labels: 0 at bottom, 255 at top
        dpg.draw_text(pos=(right + 2, H - 10), text="0", color=(150, 150, 150, 255), size=10)
        dpg.draw_text(pos=(right + 2, 0), text="255", color=(150, 150, 150, 255), size=10)


def create_tuning_window(hid_code):
    """Open the sensor tuning window for the given key."""
    global tuning_window_hid_code, tuning_max_delta, tuning_delta_history, calibration_state, calibration_step
    global calibration_samples, calibration_results

    if dpg.does_item_exist("tuning_window"):
        dpg.delete_item("tuning_window")

    tuning_window_hid_code = hid_code
    tuning_max_delta = 0
    tuning_delta_history.clear()
    calibration_state = None
    calibration_step = None
    calibration_samples = []
    calibration_results = {}

    cfg = get_key_sensor_config(hid_code)
    label = HID_TO_LABEL.get(hid_code, f"0x{hid_code:02X}")

    with dpg.window(
        label=f"Tune: {label}",
        tag="tuning_window",
        width=520,
        height=720,
        modal=False,
        on_close=lambda: _on_tuning_window_close()
    ):
        dpg.add_text(f"Key: {label}  (HID 0x{hid_code:02X})", color=(100, 200, 255))
        dpg.add_spacer(height=5)
        dpg.add_text("Delta signal (0-255). Bar = current; pk = peak; H = hover; P = press")
        with dpg.group(horizontal=True):
            # Stable container; drawlist is recreated each frame to avoid "Parent could not be deduced" after many open/close cycles
            dpg.add_group(tag="tune_bar_container")
            dpg.add_spacer(width=10)
            dpg.add_button(label="Reset peak", tag="tune_btn_reset_peak", callback=lambda: _reset_tuning_peak())
        dpg.add_spacer(height=5)
        dpg.add_text("Current delta: 0", tag="tune_current_value", color=(180, 180, 180))
        dpg.add_spacer(height=5)
        dpg.add_separator()
        dpg.add_text("Active thresholds (edit and use Save to write to file):", color=(200, 200, 100))
        with dpg.group(horizontal=True):
            dpg.add_text("Hover thresh:")
            dpg.add_input_int(default_value=cfg["hover_threshold"], tag="tune_hover_threshold", width=80,
                             min_value=0, max_value=255, min_clamped=True, max_clamped=True)
            dpg.add_text("Hyst:")
            dpg.add_input_int(default_value=cfg["hover_hysteresis"], tag="tune_hover_hysteresis", width=60,
                             min_value=0, max_value=100, min_clamped=True, max_clamped=True)
        with dpg.group(horizontal=True):
            dpg.add_text("Touch thresh:")
            dpg.add_input_int(default_value=cfg["touch_threshold"], tag="tune_touch_threshold", width=80,
                             min_value=0, max_value=255, min_clamped=True, max_clamped=True)
            dpg.add_text("Hyst:")
            dpg.add_input_int(default_value=cfg["touch_hysteresis"], tag="tune_touch_hysteresis", width=60,
                             min_value=0, max_value=100, min_clamped=True, max_clamped=True)
        with dpg.group(horizontal=True):
            dpg.add_text("Baseline:")
            dpg.add_input_int(default_value=cfg.get("baseline", 0), tag="tune_baseline", width=80,
                             min_value=0, max_value=255, min_clamped=True, max_clamped=True)
            dpg.add_button(label="Set baseline now (no touch)", tag="tune_btn_baseline",
                           callback=lambda: _set_baseline_now())
        dpg.add_spacer(height=5)
        dpg.add_separator()
        dpg.add_text("Calibration percentages (of measured delta):", color=(150, 255, 150))
        with dpg.group(horizontal=True):
            dpg.add_text("Hover %:")
            dpg.add_input_int(
                default_value=AUTO_HOVER_PERCENT,
                tag="tune_auto_hover_percent",
                width=80,
                min_value=0,
                max_value=500,
                min_clamped=True,
                max_clamped=True,
                callback=lambda s, a: _on_auto_percent_change("hover", a)
            )
            dpg.add_spacer(width=15)
            dpg.add_text("Press %:")
            dpg.add_input_int(
                default_value=AUTO_PRESS_PERCENT,
                tag="tune_auto_press_percent",
                width=80,
                min_value=0,
                max_value=500,
                min_clamped=True,
                max_clamped=True,
                callback=lambda s, a: _on_auto_percent_change("press", a)
            )
        dpg.add_spacer(height=3)
        dpg.add_text("Calibration: hover delta -> Hover X%, Press Y%", tag="tune_cal_caption", color=(150, 255, 150))
        dpg.add_text("Delta (avg): —  ->  Hover: —  Press: —", tag="tune_cal_results", color=(200, 200, 200))
        dpg.add_spacer(height=5)
        dpg.add_text("", tag="tune_cal_prompt", color=(255, 220, 100))
        dpg.add_spacer(height=3)
        with dpg.group(horizontal=True):
            dpg.add_button(label="Start Automated Tuning", tag="tune_btn_start_cal", callback=lambda: _start_calibration())
            dpg.add_button(label="Next", tag="tune_btn_next", callback=lambda: _calibration_next(), show=False)
        dpg.add_spacer(height=5)
        dpg.add_button(label="Save values to configuration.csv", tag="tune_btn_save",
                       callback=lambda: _save_tuning_to_config())

        # Force percentage inputs and caption to show current values when window opens
        dpg.set_value("tune_auto_hover_percent", AUTO_HOVER_PERCENT)
        dpg.set_value("tune_auto_press_percent", AUTO_PRESS_PERCENT)
        dpg.set_value(
            "tune_cal_caption",
            f"Calibration: hover delta -> Hover {AUTO_HOVER_PERCENT}%, Press {AUTO_PRESS_PERCENT}%"
        )


def _on_tuning_window_close():
    global tuning_window_hid_code
    tuning_window_hid_code = None


def _reset_tuning_peak():
    """Reset the peak marker to 0 so peak will track the new maximum from the next sample."""
    global tuning_max_delta
    tuning_max_delta = 0


def _start_calibration():
    global calibration_state, calibration_step, calibration_samples
    if tuning_window_hid_code is None or not dpg.does_item_exist("tuning_window"):
        return
    calibration_state = "hover"
    calibration_step = "prompt"
    calibration_samples = []
    _update_calibration_prompt()
    dpg.configure_item("tune_btn_next", show=True)


def _update_calibration_prompt():
    if calibration_state and dpg.does_item_exist("tune_cal_prompt"):
        dpg.set_value("tune_cal_prompt", "Hover over the key. Click Next when ready.")
    dpg.configure_item("tune_btn_next", show=(calibration_step == "prompt"))


def _on_auto_percent_change(kind, value):
    """Update global auto-tuning percentages for hover/press based on tuning window inputs."""
    global AUTO_HOVER_PERCENT, AUTO_PRESS_PERCENT
    try:
        v = int(value)
    except Exception:
        return
    v = max(0, min(500, v))
    if kind == "hover":
        AUTO_HOVER_PERCENT = v
    elif kind == "press":
        AUTO_PRESS_PERCENT = v
    # Update caption text if it exists
    if dpg.does_item_exist("tune_cal_caption"):
        dpg.set_value(
            "tune_cal_caption",
            f"Calibration: hover delta -> Hover {AUTO_HOVER_PERCENT}%, Press {AUTO_PRESS_PERCENT}%"
        )


def _calibration_next():
    global calibration_step, calibration_start_time
    if calibration_state is None or calibration_step != "prompt":
        return
    calibration_step = "settle"
    calibration_start_time = time.time()
    dpg.configure_item("tune_btn_next", show=False)
    if dpg.does_item_exist("tune_cal_prompt"):
        dpg.set_value("tune_cal_prompt", "Settling (1 s)... Keep position.")


def _finish_calibration_step():
    """Single hover calibration: average delta -> hover/press from user-selected percentages."""
    global calibration_state, calibration_step, calibration_samples, calibration_results
    if not calibration_samples or tuning_window_hid_code is None:
        return
    actual = sum(calibration_samples) / len(calibration_samples)
    hover_ratio = AUTO_HOVER_PERCENT / 100.0
    press_ratio = AUTO_PRESS_PERCENT / 100.0
    hover_thresh = int(round(actual * hover_ratio))
    press_thresh = int(round(actual * press_ratio))
    calibration_results = {
        "delta_avg": actual,
        "hover_threshold": hover_thresh,
        "press_threshold": press_thresh,
    }
    cfg = get_key_sensor_config(tuning_window_hid_code)
    cfg["hover_threshold"] = hover_thresh
    cfg["hover_hysteresis"] = max(1, hover_thresh // 5)
    cfg["touch_threshold"] = press_thresh
    cfg["touch_hysteresis"] = max(1, press_thresh // 10)
    if dpg.does_item_exist("tune_hover_threshold"):
        dpg.set_value("tune_hover_threshold", cfg["hover_threshold"])
    if dpg.does_item_exist("tune_hover_hysteresis"):
        dpg.set_value("tune_hover_hysteresis", cfg["hover_hysteresis"])
    if dpg.does_item_exist("tune_touch_threshold"):
        dpg.set_value("tune_touch_threshold", cfg["touch_threshold"])
    if dpg.does_item_exist("tune_touch_hysteresis"):
        dpg.set_value("tune_touch_hysteresis", cfg["touch_hysteresis"])
    calibration_state = None
    calibration_step = None
    if dpg.does_item_exist("tune_cal_prompt"):
        dpg.set_value("tune_cal_prompt", "Calibration complete. Review values and Save to file.")
    dpg.configure_item("tune_btn_next", show=False)
    _refresh_calibration_results_text()


def _refresh_calibration_results_text():
    if not dpg.does_item_exist("tune_cal_results"):
        return
    if "delta_avg" in calibration_results:
        a = calibration_results["delta_avg"]
        h = calibration_results.get("hover_threshold", 0)
        p = calibration_results.get("press_threshold", 0)
        dpg.set_value(
            "tune_cal_results",
            f"Delta (avg): {a:.1f}  ->  Hover: {h} ({AUTO_HOVER_PERCENT}%)  Press: {p} ({AUTO_PRESS_PERCENT}%)"
        )
    else:
        dpg.set_value("tune_cal_results", "Delta (avg): —  ->  Hover: —  Press: —")


def _save_tuning_to_config():
    global tuning_window_hid_code  # set to None when we close after save
    if tuning_window_hid_code is None or not dpg.does_item_exist("tuning_window"):
        return
    cfg = get_key_sensor_config(tuning_window_hid_code)
    cfg["hover_threshold"] = dpg.get_value("tune_hover_threshold")
    cfg["hover_hysteresis"] = dpg.get_value("tune_hover_hysteresis")
    cfg["touch_threshold"] = dpg.get_value("tune_touch_threshold")
    cfg["touch_hysteresis"] = dpg.get_value("tune_touch_hysteresis")
    cfg["baseline"] = dpg.get_value("tune_baseline")
    if save_sensor_config():
        # Save and close tuning window
        if dpg.does_item_exist("tuning_window"):
            dpg.delete_item("tuning_window")
        tuning_window_hid_code = None
    else:
        if dpg.does_item_exist("tune_cal_prompt"):
            dpg.set_value("tune_cal_prompt", "Error saving to configuration.csv")


def _set_baseline_now():
    """Set baseline to current raw value (call when no finger on key)."""
    if tuning_window_hid_code is None or not dpg.does_item_exist("tuning_window"):
        return
    raw = get_merged_key_value(tuning_window_hid_code)
    cfg = get_key_sensor_config(tuning_window_hid_code)
    cfg["baseline"] = raw
    if dpg.does_item_exist("tune_baseline"):
        dpg.set_value("tune_baseline", raw)
    if dpg.does_item_exist("tune_cal_prompt"):
        dpg.set_value("tune_cal_prompt", f"Baseline set to {raw}. Use Save to write to file.")


def on_keyboard_canvas_click(sender, app_data):
    """Map viewport mouse position to canvas-local coordinates for correct key hit-testing."""
    try:
        # local=True can be wrong for drawlists in windows with title bars; use screen rect instead
        mouse_viewport = dpg.get_mouse_pos(local=False)
        rect_min = dpg.get_item_rect_min("keyboard_canvas")
        if rect_min is None:
            return
        canvas_x = mouse_viewport[0] - rect_min[0]
        canvas_y = mouse_viewport[1] - rect_min[1]
        # Only hit-test if click is inside the canvas
        canvas_w, canvas_h = get_keyboard_layout_bounds()
        if canvas_x < 0 or canvas_x >= canvas_w or canvas_y < 0 or canvas_y >= canvas_h:
            return
    except Exception:
        return
    hid_code = get_key_at_canvas_pos(canvas_x, canvas_y)
    if hid_code is not None:
        create_tuning_window(hid_code)


def update_frame():
    """Called every frame to update visualization."""
    global _current_brightness_level, _current_volume_level
    global calibration_step, calibration_start_time, calibration_samples
    global tuning_max_delta
    # Redraw keyboard
    draw_keyboard("keyboard_canvas")

    # Tuning window: update vertical bar and current value
    if tuning_window_hid_code is not None and dpg.does_item_exist("tuning_window"):
        raw = get_merged_key_value(tuning_window_hid_code)
        cfg = get_key_sensor_config(tuning_window_hid_code)
        baseline = cfg.get("baseline", 0)
        delta = raw - baseline
        tuning_delta_history.append(delta)
        tuning_max_delta = max(tuning_max_delta, delta)
        if dpg.does_item_exist("tune_current_value"):
            dpg.set_value("tune_current_value", f"Current delta: {delta}")
        if dpg.does_item_exist("tune_bar_container"):
            # Use form values for bar so it updates when calibration completes or user edits (not only on Save)
            hover_val = dpg.get_value("tune_hover_threshold") if dpg.does_item_exist("tune_hover_threshold") else cfg["hover_threshold"]
            touch_val = dpg.get_value("tune_touch_threshold") if dpg.does_item_exist("tune_touch_threshold") else cfg["touch_threshold"]
            draw_tuning_bar(
                "tune_bar_container",
                "tune_bar_canvas",
                delta,
                hover_val,
                touch_val,
                tuning_max_delta,
            )

        # Calibration state machine: settle then measure
        if calibration_step == "settle":
            if time.time() - calibration_start_time >= 1.0:
                calibration_step = "measure"
                calibration_samples = []
                if dpg.does_item_exist("tune_cal_prompt"):
                    dpg.set_value("tune_cal_prompt", "Measuring (10 samples)...")
        elif calibration_step == "measure":
            calibration_samples.append(delta)
            if len(calibration_samples) >= 10:
                _finish_calibration_step()

    # Update stats
    if dpg.does_item_exist("stats_text"):
        pressed_count = sum(1 for k in keys.values() if k.triggered)
        hover_count = sum(1 for k in keys.values() if k.hovering)
        avg_value = sum(k.value for k in keys.values()) / len(keys) if keys else 0
        max_value = max(k.value for k in keys.values()) if keys else 0
        
        # Build stats string
        if bridge_active:
            total_packets = serial_manager_bridge.packets_received
            total_errors = serial_manager_bridge.packets_errors
            total_rate = serial_manager_bridge.packet_rate
            pkt_detail = f"Pkts: {total_packets} (Bridge)"
        else:
            total_packets = serial_manager_u1.packets_received + serial_manager_u2.packets_received
            total_errors = serial_manager_u1.packets_errors + serial_manager_u2.packets_errors
            total_rate = serial_manager_u1.packet_rate + serial_manager_u2.packet_rate
            pkt_detail = f"Pkts: {total_packets} (U1:{serial_manager_u1.packets_received} U2:{serial_manager_u2.packets_received})"

        stats = (
            f"Pressed: {pressed_count}  |  "
            f"Hovering: {hover_count}  |  "
            f"Avg: {avg_value:.1f}  |  "
            f"Max: {max_value:.1f}  |  "
            f"{pkt_detail}  |  "
            f"Err: {total_errors}  |  "
            f"Rate: {total_rate:.1f}/s"
        )
        
        # Add forwarding indicator if active
        if key_forwarder.is_enabled():
            fwd_count = len(key_forwarder.pressed_keys)
            stats += f"  |  FWD: {fwd_count}"
        
        dpg.set_value("stats_text", stats)

    # Update scroller output (delta and position for Space, S1, S2)
    if dpg.does_item_exist("scroller_text"):
        scroller_data = get_merged_scroller_values()
        labels = ("Space", "S1", "S2")
        parts = [f"{labels[i]} Δ:{scroller_data[i][0]:3d} Pos:{scroller_data[i][1]:3d}" for i in range(3)]
        dpg.set_value("scroller_text", "  |  ".join(parts))

        # When forwarding to system is enabled, map Scroller 2 position to screen brightness.
        # Scroller 2 position is PROTOCOL byte SCROLLER_2_POS (index 2, element 1 from get_merged_scroller_values()).
        if (
            brightness_controller is not None
            and brightness_controller.is_available()
            and dpg.does_item_exist("forward_checkbox")
            and dpg.get_value("forward_checkbox")
        ):
            s2_pos = scroller_data[2][1]  # S2 position: 0-255
            brightness = int((s2_pos / 255.0) * 100)
            brightness = max(0, min(100, brightness))

            if _current_brightness_level != brightness:
                brightness_controller.set_brightness(brightness)
                _current_brightness_level = brightness

        # When forwarding to system is enabled, map Scroller 1 position to system volume.
        # Scroller 1 position is PROTOCOL byte SCROLLER_1_POS (index 1, element 1 from get_merged_scroller_values()).
        if (
            volume_controller is not None
            and volume_controller.is_available()
            and dpg.does_item_exist("forward_checkbox")
            and dpg.get_value("forward_checkbox")
        ):
            s1_pos = scroller_data[1][1]  # S1 position: 0-255
            volume_scalar = (s1_pos / 255.0)  # 0.0 to 1.0

            if _current_volume_level is None or abs(_current_volume_level - volume_scalar) > 0.01:
                volume_controller.set_volume(volume_scalar)
                _current_volume_level = volume_scalar
    
    # Update connection status for bridge
    if dpg.does_item_exist("connection_status_bridge"):
        if serial_manager_bridge.is_connected():
            dpg.set_value("connection_status_bridge", f"Bridge: {serial_manager_bridge.port}")
            dpg.configure_item("connection_status_bridge", color=(100, 255, 100))
            dpg.configure_item("connect_btn_bridge", label="Disconnect")
        else:
            dpg.set_value("connection_status_bridge", "Bridge: Disconnected")
            dpg.configure_item("connection_status_bridge", color=(255, 100, 100))
            dpg.configure_item("connect_btn_bridge", label="Connect")

    # Update connection status for both ports
    if dpg.does_item_exist("connection_status_u1"):
        if serial_manager_u1.is_connected():
            dpg.set_value("connection_status_u1", f"U1: {serial_manager_u1.port}")
            dpg.configure_item("connection_status_u1", color=(100, 255, 100))
            dpg.configure_item("connect_btn_u1", label="Disconnect")
        else:
            dpg.set_value("connection_status_u1", "U1: Disconnected")
            dpg.configure_item("connection_status_u1", color=(255, 100, 100))
            dpg.configure_item("connect_btn_u1", label="Connect")

    if dpg.does_item_exist("connection_status_u2"):
        if serial_manager_u2.is_connected():
            dpg.set_value("connection_status_u2", f"U2: {serial_manager_u2.port}")
            dpg.configure_item("connection_status_u2", color=(100, 255, 100))
            dpg.configure_item("connect_btn_u2", label="Disconnect")
        else:
            dpg.set_value("connection_status_u2", "U2: Disconnected")
            dpg.configure_item("connection_status_u2", color=(255, 100, 100))
            dpg.configure_item("connect_btn_u2", label="Connect")

    # Update AVR status display (data populated by manual poll button)
    if serial_manager_bridge.is_connected():
        avr_list, avr_valid = serial_manager_bridge.get_avr_status()
        for i in range(AVR_COUNT):
            tag = f"avr_status_{i}"
            if not dpg.does_item_exist(tag):
                continue
            if not avr_valid:
                dpg.set_value(tag, f"AVR{i+1}: --")
                dpg.configure_item(tag, color=(128, 128, 128))
            elif avr_list[i]["connected"]:
                did = avr_list[i]["device_id"]
                fwv = avr_list[i]["fw_version"]
                dpg.set_value(tag, f"AVR{i+1}: 0x{did:02X} v{fwv >> 4}.{fwv & 0x0F}")
                dpg.configure_item(tag, color=(100, 255, 100))
            else:
                dpg.set_value(tag, f"AVR{i+1}: N/C")
                dpg.configure_item(tag, color=(255, 100, 100))
    else:
        for i in range(AVR_COUNT):
            tag = f"avr_status_{i}"
            if dpg.does_item_exist(tag):
                dpg.set_value(tag, f"AVR{i+1}: --")
                dpg.configure_item(tag, color=(128, 128, 128))


# Global storage for port mapping (DearPyGui value registry doesn't handle lists well)
_port_mapping = []


def refresh_ports():
    """Refresh the list of available serial ports for Bridge, U1, and U2."""
    global _port_mapping
    ports = SerialManager.list_ports()
    _port_mapping = [p[0] for p in ports]
    port_descriptions = [p[1] for p in ports]

    if dpg.does_item_exist("port_combo_bridge"):
        dpg.configure_item("port_combo_bridge", items=port_descriptions)
        if port_descriptions:
            dpg.set_value("port_combo_bridge", port_descriptions[0])

    if dpg.does_item_exist("port_combo_u1"):
        dpg.configure_item("port_combo_u1", items=port_descriptions)
        if port_descriptions:
            dpg.set_value("port_combo_u1", port_descriptions[0])

    if dpg.does_item_exist("port_combo_u2"):
        dpg.configure_item("port_combo_u2", items=port_descriptions)
        if port_descriptions and len(port_descriptions) > 1:
            dpg.set_value("port_combo_u2", port_descriptions[1])


def _set_u1_u2_controls_enabled(enabled):
    """Enable or disable the U1/U2 serial port controls."""
    for tag in ("port_combo_u1", "baud_combo_u1", "connect_btn_u1",
                "port_combo_u2", "baud_combo_u2", "connect_btn_u2"):
        if dpg.does_item_exist(tag):
            dpg.configure_item(tag, enabled=enabled)


def on_connect_click_bridge(sender, app_data):
    """Handle connect/disconnect for the PIC32CMLE bridge port."""
    global bridge_active, streaming_enabled, _port_mapping

    if serial_manager_bridge.is_connected():
        serial_manager_bridge.disconnect()
        bridge_active = False
        streaming_enabled = True
        if dpg.does_item_exist("stream_toggle_btn"):
            dpg.configure_item("stream_toggle_btn", label="Stop Stream")
        _set_u1_u2_controls_enabled(True)
    else:
        port_desc = dpg.get_value("port_combo_bridge")
        ports = SerialManager.list_ports()
        port_descs = [p[1] for p in ports]

        if port_desc in port_descs:
            idx = port_descs.index(port_desc)
            port = _port_mapping[idx] if idx < len(_port_mapping) else None
        else:
            port = None

        if not port:
            dpg.set_value("connection_status_bridge", "Bridge: No port selected")
            return

        baud = int(dpg.get_value("baud_combo_bridge"))

        success, msg = serial_manager_bridge.connect(port, baud)
        if success:
            bridge_active = True
            # Force disconnect U1 and U2
            if serial_manager_u1.is_connected():
                serial_manager_u1.disconnect()
            if serial_manager_u2.is_connected():
                serial_manager_u2.disconnect()
            _set_u1_u2_controls_enabled(False)
        else:
            dpg.set_value("connection_status_bridge", f"Bridge: Error: {msg}")


def on_connect_click_u1(sender, app_data):
    """Handle connect/disconnect button click for U1 (AVR-DA_U1: A-Z keys)."""
    global _port_mapping
    if serial_manager_u1.is_connected():
        serial_manager_u1.disconnect()
    else:
        # Get selected port
        port_desc = dpg.get_value("port_combo_u1")
        ports = SerialManager.list_ports()
        port_descs = [p[1] for p in ports]
        
        if port_desc in port_descs:
            idx = port_descs.index(port_desc)
            port = _port_mapping[idx] if idx < len(_port_mapping) else None
        else:
            port = None
        
        if not port:
            dpg.set_value("connection_status_u1", "U1: No port selected")
            return
        
        # Get baud rate
        baud = int(dpg.get_value("baud_combo_u1"))
        
        success, msg = serial_manager_u1.connect(port, baud)
        if not success:
            dpg.set_value("connection_status_u1", f"U1: Error: {msg}")


def on_connect_click_u2(sender, app_data):
    """Handle connect/disconnect button click for U2 (AVR-DA_U2: numerical and miscellaneous keys)."""
    global _port_mapping
    if serial_manager_u2.is_connected():
        serial_manager_u2.disconnect()
    else:
        # Get selected port
        port_desc = dpg.get_value("port_combo_u2")
        ports = SerialManager.list_ports()
        port_descs = [p[1] for p in ports]
        
        if port_desc in port_descs:
            idx = port_descs.index(port_desc)
            port = _port_mapping[idx] if idx < len(_port_mapping) else None
        else:
            port = None
        
        if not port:
            dpg.set_value("connection_status_u2", "U2: No port selected")
            return
        
        # Get baud rate
        baud = int(dpg.get_value("baud_combo_u2"))
        
        success, msg = serial_manager_u2.connect(port, baud)
        if not success:
            dpg.set_value("connection_status_u2", f"U2: Error: {msg}")


streaming_enabled = True


def on_poll_avr_click(sender, app_data):
    """Send a one-shot AVR status query to the bridge."""
    if serial_manager_bridge.is_connected():
        serial_manager_bridge.send_avr_status_query()


def on_stream_toggle_click(sender, app_data):
    """Toggle cap touch data streaming on the bridge."""
    global streaming_enabled
    if serial_manager_bridge.is_connected():
        streaming_enabled = not streaming_enabled
        serial_manager_bridge.send_streaming_command(streaming_enabled)
        label = "Stop Stream" if streaming_enabled else "Start Stream"
        if dpg.does_item_exist("stream_toggle_btn"):
            dpg.configure_item("stream_toggle_btn", label=label)


def on_viz_mode_change(sender, app_data):
    """Handle visualization mode change."""
    global current_viz_mode
    current_viz_mode = app_data


def on_press_threshold_change(sender, app_data):
    """Handle press threshold slider change."""
    global press_threshold
    press_threshold = int(app_data)


def on_press_hysteresis_change(sender, app_data):
    """Handle press hysteresis slider change."""
    global press_hysteresis
    press_hysteresis = int(app_data)


def on_hover_threshold_change(sender, app_data):
    """Handle hover threshold slider change."""
    global hover_threshold
    hover_threshold = int(app_data)


def on_hover_hysteresis_change(sender, app_data):
    """Handle hover hysteresis slider change."""
    global hover_hysteresis
    hover_hysteresis = int(app_data)


def on_apply_sliders_to_all_keys(sender, app_data):
    """Apply current global slider thresholds to all per-key sensor configs and save to configuration.csv."""
    global press_threshold, press_hysteresis, hover_threshold, hover_hysteresis
    for hid_code in keys.keys():
        cfg = get_key_sensor_config(hid_code)
        cfg["touch_threshold"] = press_threshold
        cfg["touch_hysteresis"] = press_hysteresis
        cfg["hover_threshold"] = hover_threshold
        cfg["hover_hysteresis"] = hover_hysteresis
    save_sensor_config()


def on_forward_toggle(sender, app_data):
    """Handle keyboard forwarding toggle."""
    key_forwarder.set_enabled(app_data)
    
    # Update status text
    if dpg.does_item_exist("forward_status"):
        if app_data:
            if PYNPUT_AVAILABLE:
                dpg.set_value("forward_status", "ACTIVE - Keys sent to system")
                dpg.configure_item("forward_status", color=(255, 100, 100))
            else:
                dpg.set_value("forward_status", "pynput not installed")
                dpg.configure_item("forward_status", color=(255, 200, 100))
        else:
            dpg.set_value("forward_status", "Disabled")
            dpg.configure_item("forward_status", color=(150, 150, 150))


def create_ui():
    """Create the Dear PyGui UI."""
    dpg.create_context()
    
    # Set up theme
    with dpg.theme() as global_theme:
        with dpg.theme_component(dpg.mvAll):
            dpg.add_theme_color(dpg.mvThemeCol_WindowBg, (30, 30, 35, 255))
            dpg.add_theme_color(dpg.mvThemeCol_TitleBg, (40, 40, 50, 255))
            dpg.add_theme_color(dpg.mvThemeCol_TitleBgActive, (50, 50, 70, 255))
            dpg.add_theme_style(dpg.mvStyleVar_WindowRounding, 8)
            dpg.add_theme_style(dpg.mvStyleVar_FrameRounding, 4)
    
    dpg.bind_theme(global_theme)
    
    
    # Main window
    with dpg.window(label="Capacitive Keyboard Visualizer", tag="main_window"):
        
        # Header
        dpg.add_text("Capacitive Keyboard Sensor Visualizer", color=(100, 180, 255))
        dpg.add_separator()
        dpg.add_spacer(height=5)
        
        # Bridge connection (PIC32CMLE merges U1+U2 into single stream)
        with dpg.group(horizontal=True):
            dpg.add_text("Bridge Port:", color=(100, 255, 150))
            dpg.add_combo(
                items=[],
                tag="port_combo_bridge",
                width=250
            )
            dpg.add_spacer(width=10)
            dpg.add_text("Baud:")
            dpg.add_combo(
                items=[str(b) for b in BAUD_RATES],
                default_value=str(DEFAULT_BAUD),
                tag="baud_combo_bridge",
                width=100
            )
            dpg.add_spacer(width=10)
            dpg.add_button(label="Connect", tag="connect_btn_bridge", callback=on_connect_click_bridge, width=100)
            dpg.add_spacer(width=20)
            dpg.add_text("Bridge: Disconnected", tag="connection_status_bridge", color=(255, 100, 100))

        dpg.add_spacer(height=3)

        # Serial port controls - U1 (AVR-DA_U1: A-Z keys)
        with dpg.group(horizontal=True):
            dpg.add_text("U1 Port (A-Z):", color=(100, 200, 255))
            dpg.add_combo(
                items=[],
                tag="port_combo_u1",
                width=250
            )
            dpg.add_spacer(width=10)
            dpg.add_text("Baud:")
            dpg.add_combo(
                items=[str(b) for b in BAUD_RATES],
                default_value=str(DEFAULT_BAUD),
                tag="baud_combo_u1",
                width=100
            )
            dpg.add_spacer(width=10)
            dpg.add_button(label="Connect", tag="connect_btn_u1", callback=on_connect_click_u1, width=100)
            dpg.add_spacer(width=20)
            dpg.add_text("U1: Disconnected", tag="connection_status_u1", color=(255, 100, 100))
        
        dpg.add_spacer(height=3)
        
        # Serial port controls - U2 (AVR-DA_U2: numerical and miscellaneous keys)
        with dpg.group(horizontal=True):
            dpg.add_text("U2 Port (Num/Misc):", color=(255, 200, 100))
            dpg.add_combo(
                items=[],
                tag="port_combo_u2",
                width=250
            )
            dpg.add_spacer(width=10)
            dpg.add_text("Baud:")
            dpg.add_combo(
                items=[str(b) for b in BAUD_RATES],
                default_value=str(DEFAULT_BAUD),
                tag="baud_combo_u2",
                width=100
            )
            dpg.add_spacer(width=10)
            dpg.add_button(label="Connect", tag="connect_btn_u2", callback=on_connect_click_u2, width=100)
            dpg.add_spacer(width=20)
            dpg.add_text("U2: Disconnected", tag="connection_status_u2", color=(255, 100, 100))
        
        dpg.add_spacer(height=3)

        # Control buttons row
        with dpg.group(horizontal=True):
            dpg.add_button(label="Refresh Ports", callback=lambda: refresh_ports(), width=120)
            dpg.add_spacer(width=10)
            dpg.add_button(label="Poll AVR Status", tag="poll_avr_btn", callback=on_poll_avr_click, width=120)
            dpg.add_spacer(width=10)
            dpg.add_button(label="Stop Stream", tag="stream_toggle_btn", callback=on_stream_toggle_click, width=120)

        dpg.add_spacer(height=3)

        # AVR Client Status row
        with dpg.group(horizontal=True):
            dpg.add_text("AVR Clients:", color=(200, 200, 200))
            dpg.add_spacer(width=5)
            for i in range(AVR_COUNT):
                dpg.add_text(f"AVR{i+1}: --", tag=f"avr_status_{i}", color=(128, 128, 128))
                if i < AVR_COUNT - 1:
                    dpg.add_spacer(width=8)

        dpg.add_spacer(height=5)
        dpg.add_separator()
        dpg.add_spacer(height=5)
        
        # Visualization controls row
        with dpg.group(horizontal=True):
            dpg.add_text("Visualization:")
            dpg.add_combo(
                items=VISUALIZATION_MODES,
                default_value=current_viz_mode,
                callback=on_viz_mode_change,
                width=120
            )
            dpg.add_spacer(width=40)
            
            # Keyboard forwarding toggle
            dpg.add_checkbox(
                label="Forward Keys to System",
                default_value=False,
                callback=on_forward_toggle,
                tag="forward_checkbox"
            )
            dpg.add_spacer(width=10)
            dpg.add_text("Disabled", tag="forward_status", color=(150, 150, 150))
            
            if not PYNPUT_AVAILABLE:
                dpg.configure_item("forward_checkbox", enabled=False)
                dpg.set_value("forward_status", "pynput not installed")
                dpg.configure_item("forward_status", color=(255, 200, 100))
        
        dpg.add_spacer(height=5)
        
        # Stats display
        dpg.add_text("Triggered: 0  |  Avg: 0.0  |  Max: 0.0  |  Packets: 0  |  Errors: 0  |  Rate: 0.0/s",
                     tag="stats_text", color=(180, 180, 180))
        # Scroller output: delta and position for Space bar, S1, S2 (PROTOCOL.md bytes 111-116)
        dpg.add_text("Space Δ:  0 Pos:  0  |  S1 Δ:  0 Pos:  0  |  S2 Δ:  0 Pos:  0",
                     tag="scroller_text", color=(180, 200, 220))
        
        dpg.add_spacer(height=10)

        dpg.add_text("Click a key to open sensor tuning for that button.", color=(150, 200, 150))

        # Keyboard visualization canvas - size to match 87-key layout bounds
        canvas_w, canvas_h = get_keyboard_layout_bounds()
        with dpg.drawlist(width=canvas_w, height=canvas_h, tag="keyboard_canvas"):
            pass

        # Click on a key opens tuning window
        with dpg.item_handler_registry(tag="keyboard_canvas_handlers"):
            dpg.add_item_clicked_handler(callback=on_keyboard_canvas_click, button=dpg.mvMouseButton_Left)
        dpg.bind_item_handler_registry("keyboard_canvas", "keyboard_canvas_handlers")
        
        dpg.add_spacer(height=8)

        # Global tuning sliders under keymap
        with dpg.group(horizontal=True):
            dpg.add_text("Global tuning from sliders:", color=(200, 200, 200))
            dpg.add_spacer(width=15)
            dpg.add_text("Press", color=(255, 255, 100))
            dpg.add_text("Thresh")
            dpg.add_slider_int(
                default_value=press_threshold,
                min_value=10,
                max_value=250,
                width=120,
                callback=on_press_threshold_change
            )
            dpg.add_spacer(width=10)
            dpg.add_text("Hyst")
            dpg.add_slider_int(
                default_value=press_hysteresis,
                min_value=0,
                max_value=100,
                width=100,
                callback=on_press_hysteresis_change
            )
            dpg.add_spacer(width=25)
            dpg.add_text("Hover", color=(100, 180, 255))
            dpg.add_text("Thresh")
            dpg.add_slider_int(
                default_value=hover_threshold,
                min_value=5,
                max_value=200,
                width=120,
                callback=on_hover_threshold_change
            )
            dpg.add_spacer(width=10)
            dpg.add_text("Hyst")
            dpg.add_slider_int(
                default_value=hover_hysteresis,
                min_value=0,
                max_value=50,
                width=100,
                callback=on_hover_hysteresis_change
            )

        dpg.add_spacer(height=3)
        dpg.add_button(
            label="Set all keys from sliders",
            callback=on_apply_sliders_to_all_keys
        )

        dpg.add_spacer(height=10)

        # Legend
        with dpg.drawlist(width=300, height=60, tag="legend_canvas"):
            draw_legend("legend_canvas", 10, 25)
    
    # Build keyboard layout
    build_key_layout()

    # Load per-key sensor configuration from configuration.csv
    load_sensor_config()

    # Initial port refresh
    refresh_ports()
    
    # Viewport setup - window size to fit 87-key keyboard canvas + all controls
    canvas_w, canvas_h = get_keyboard_layout_bounds()
    # Add extra margin for side controls and tuning sliders under the keymap
    viewport_w = canvas_w + 80
    viewport_h = canvas_h + 380
    dpg.create_viewport(
        title="Capacitive Keyboard Visualizer",
        width=viewport_w,
        height=viewport_h,
        resizable=True
    )
    dpg.setup_dearpygui()
    dpg.show_viewport()
    dpg.set_primary_window("main_window", True)
    
    # Main loop
    while dpg.is_dearpygui_running():
        update_frame()
        dpg.render_dearpygui_frame()
    
    # Cleanup
    key_forwarder.cleanup()
    serial_manager_bridge.disconnect()
    serial_manager_u1.disconnect()
    serial_manager_u2.disconnect()
    dpg.destroy_context()


# =============================================================================
# ENTRY POINT
# =============================================================================

if __name__ == "__main__":
    print("Starting Capacitive Keyboard Visualizer...")
    print("Connect to a serial port to begin receiving data.")
    create_ui()
