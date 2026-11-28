import re
import sys
import time
import pyautogui
import serial
import serial.tools.list_ports

pyautogui.FAILSAFE = True

BAUD_RATE = 9600
# Set to 0.0 for immediate typing on every reading, or e.g. 1.0 to avoid flooding text fields
AUTOGUI_INTERVAL_SEC = 1.0
ENABLE_AUTOGUI = True

BPM_PATTERN = re.compile(r"BPM:(\d+)", re.IGNORECASE)


def find_arduino_port() -> str | None:
    ports = list(serial.tools.list_ports.comports())
    if not ports:
        return None

    keywords = ("arduino", "ch340", "usb serial", "cp210", "ftdi", "usbmodem", "usbserial")
    for p in ports:
        desc = f"{p.description} {p.manufacturer or ''}".lower()
        if any(k in desc for k in keywords):
            return p.device

    return ports[0].device


def run_realtime_bridge():
    last_typed_time = 0.0
    print("Scanning for COM port... Press Ctrl+C to stop.")

    while True:
        port = find_arduino_port()
        if not port:
            time.sleep(0.05)
            continue

        print(f"Auto-connected to {port} at {BAUD_RATE} baud.")
        try:
            # Very short timeout (0.001s = 1ms) for fast real-time polling
            with serial.Serial(port, BAUD_RATE, timeout=0.001, write_timeout=0.01) as ser:
                ser.reset_input_buffer()
                buffer = bytearray()

                while True:
                    # Read all available bytes immediately
                    chunk = ser.read(ser.in_waiting or 1)
                    if not chunk:
                        continue

                    buffer.extend(chunk)
                    while b"\n" in buffer:
                        line_bytes, _, rest = buffer.partition(b"\n")
                        buffer = bytearray(rest)
                        line = line_bytes.decode("utf-8", errors="ignore").strip()
                        if not line:
                            continue

                        match = BPM_PATTERN.search(line)
                        bpm = int(match.group(1)) if match else 0
                        ts_ms = time.perf_counter() * 1000.0

                        # Print every single reading in real time, including 0
                        print(f"[{ts_ms:12.2f} ms] BPM: {bpm}", flush=True)

                        now = time.monotonic()
                        if ENABLE_AUTOGUI and (now - last_typed_time >= AUTOGUI_INTERVAL_SEC):
                            last_typed_time = now
                            pyautogui.write(f"BPM: {bpm}\n", interval=0.0)

        except (serial.SerialException, OSError) as exc:
            print(f"Disconnected ({exc}). Reconnecting...", flush=True)
            time.sleep(0.2)


if __name__ == "__main__":
    try:
        run_realtime_bridge()
    except KeyboardInterrupt:
        print("\nStopped.")
        sys.exit(0)
