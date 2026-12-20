"""
Use this computer as the wand's speaker. Ctrl+C to stop running the Python script.

Setup:  python -m pip install pyserial sounddevice
Usage:  python listen.py [port]      for example: python listen.py COM5
"""
import sys

import serial
import sounddevice as sd
from serial.tools import list_ports

RATE = 8000  # must match SPEAKER_RATE in speaker.h
ARDUINO_VENDOR_ID = 0x2341


def find_port():
    for port in list_ports.comports():
        if port.vid == ARDUINO_VENDOR_ID:
            return port.device
    sys.exit("No Arduino found. Plug it in, or pass the port, e.g. COM5.")


def main():
    port = sys.argv[1] if len(sys.argv) > 1 else find_port()
    # Opening the port sets DTR, which tells the board to start sending
    with serial.Serial(port, 115200, timeout=0.1) as board, sd.RawOutputStream(
        samplerate=RATE, channels=1, dtype="int16", latency=0.1
    ) as speaker:
        print(f"Playing audio from {port}. Press Ctrl+C to stop.")
        leftover = b""
        while True:
            data = leftover + board.read(max(128, board.in_waiting))
            whole = len(data) - len(data) % 2  # samples are 2 bytes each
            speaker.write(data[:whole])
            leftover = data[whole:]


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
