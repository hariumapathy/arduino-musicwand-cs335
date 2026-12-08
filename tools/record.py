"""record.py - capture motion data from the Arduino and save it as CSV files.

Setup (once):   pip install pyserial matplotlib
Board:          upload tools/sketches/imu_logger/imu_logger.ino first.
Before running: CLOSE the Arduino Serial Monitor and Serial Plotter (only one program can use the port).
Run:            python tools/record.py
                python tools/record.py --person Hari --seconds 8 --port COM5

For each recording it asks for a label (like flick_up), a countdown starts, and you do the
gesture over and over until it says STOP. It then saves:
    data/<person>_<label>_<date>_<time>.csv   (the numbers)
    data/<person>_<label>_<date>_<time>.png   (a plot of the numbers)
"""
import argparse
import os
import re
import sys
import time
from datetime import datetime

import serial
from serial.tools import list_ports

import wandplot

if not hasattr(serial, "Serial"):
    sys.exit("The wrong 'serial' package is installed (it clashes with pyserial). Run these two lines, then try again:\n"
             "  pip uninstall -y serial pyserial\n"
             "  pip install pyserial")

COLUMNS = ["person", "label", "count", "t_ms", "ax", "ay", "az", "gx", "gy", "gz"]
ARDUINO_VENDOR_ID = 0x2341
LABELS = ["flick_up", "flick_down", "shake", "rest", "other"]


def clean(text):
    """Make text safe for a file name."""
    return re.sub(r"[^A-Za-z0-9_-]+", "_", text.strip()) or "x"


def pick_port(requested):
    """Return a port name such as COM5. Asks the user if it cannot tell which one."""
    if requested:
        return requested
    ports = list(list_ports.comports())
    if not ports:
        sys.exit("No serial ports found. Is the board plugged in with a DATA cable?")
    arduinos = [p for p in ports
                if p.vid == ARDUINO_VENDOR_ID or "arduino" in (p.description or "").lower()]
    if len(arduinos) == 1:
        print("Using %s (%s)" % (arduinos[0].device, arduinos[0].description))
        return arduinos[0].device
    choices = arduinos or ports
    print("Which port is the Arduino?")
    for i, p in enumerate(choices):
        print("  %d: %s  %s" % (i + 1, p.device, p.description))
    return choices[int(input("Number: ")) - 1].device


def read_rows(ser, seconds):
    """Read lines from the board for `seconds` seconds. Returns a list of 7-number rows."""
    ser.reset_input_buffer()
    rows = []
    end = time.time() + seconds
    while time.time() < end:
        line = ser.readline().decode("ascii", errors="ignore").strip()
        parts = line.split(",")
        if len(parts) != 7:
            continue                      # blank line, message, or a half-received line
        try:
            rows.append([float(x) for x in parts])
        except ValueError:
            continue                      # the column-name line, or garbled text
    return rows


def save_csv(path, person, label, count, rows):
    with open(path, "w", newline="") as f:
        f.write(",".join(COLUMNS) + "\n")
        for r in rows:
            f.write("%s,%s,%s,%d,%s\n" % (person, label, count, int(r[0]),
                                          ",".join("%g" % v for v in r[1:])))


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", help="serial port, for example COM5 (auto-detected if left out)")
    ap.add_argument("--person", help="whose motions these are")
    ap.add_argument("--seconds", type=float, default=8.0, help="length of each recording")
    ap.add_argument("--out", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data"))
    ap.add_argument("--show", action="store_true", help="also open each plot in a zoomable window")
    args = ap.parse_args(argv)

    os.makedirs(args.out, exist_ok=True)
    person = clean(args.person or input("Whose motions are these? (your name) "))
    port = pick_port(args.port)
    ser = serial.Serial(port, 115200, timeout=1)
    time.sleep(0.5)


    while True:
        print("Labels: " + ", ".join(LABELS))
        print("  (rest = held still in your grip, other = non-gesture motion like waving or walking)")
        label = input("Label for this recording (q to quit): ").strip()
        if label.lower() == "q":
            break
        label = clean(label)
        count = input("How many gestures will you do? (a number, or Enter to skip): ").strip()
        input("Press Enter, then pick up the board. Recording starts after a 3 second countdown. ")
        for n in (3, 2, 1):
            print("  %d..." % n)
            time.sleep(1)
        print("  GO - do your gestures now!")
        rows = read_rows(ser, args.seconds)
        print("  STOP.")

        if len(rows) < 10:
            print("No data received. Check: the imu_logger sketch is uploaded, the Serial Monitor "
                  "and Plotter are closed, and the right port is used.\n")
            continue

        stamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        path = os.path.join(args.out, "%s_%s_%s.csv" % (person, label, stamp))
        save_csv(path, person, label, count, rows)
        info, data = wandplot.load(path)
        for line in wandplot.summary(data):
            print(line)
        png = wandplot.plot_file(path, show=args.show)
        print("Saved %s\nSaved %s\n" % (os.path.basename(path), os.path.basename(png)))

    ser.close()


if __name__ == "__main__":
    main()
