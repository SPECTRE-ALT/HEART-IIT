# Heart Rate Monitor

An Arduino pulse-sensor project that displays a heart on an 8x8 LED matrix and sends BPM readings over serial. The accompanying Python script reads those readings and types them into the currently focused text field.

## Hardware

- Arduino-compatible board
- Pulse sensor connected to analog pin `A0`
- MAX7219-compatible 8x8 LED matrix (FC-16), connected to pins 11 (DIN), 13 (CLK), and 10 (CS)

## Arduino setup

1. Install the **MD_MAX72XX** library using the Arduino IDE Library Manager.
2. Open `heart.ino` in the Arduino IDE and select your board and port.
3. Upload the sketch. With a finger on the pulse sensor, it sends `BPM:<value>` readings at 9600 baud and animates the heart.

## Python setup

From this project folder, create a virtual environment and install the dependencies:

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
```

The script scans serial ports and reconnects when a device is disconnected. Close the Arduino IDE Serial Monitor before running it, since only one program can use the port at a time.

Run:

```powershell
.\.venv\Scripts\python.exe .\heart.py
```

The script prints incoming readings and types them into the focused text field once per second by default. To change or disable typing, edit `AUTOGUI_INTERVAL_SEC` or `ENABLE_AUTOGUI` in `heart.py`. Press `Ctrl+C` in the terminal to stop. PyAutoGUI's corner fail-safe is enabled; moving the mouse to the top-left corner also triggers it.

## Notes

- The BPM threshold in `heart.ino` may need adjustment for your sensor and setup.
- This hobby project is not a medical device and should not be used for diagnosis or treatment.

