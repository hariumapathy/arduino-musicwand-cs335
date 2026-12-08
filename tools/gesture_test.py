"""gesture_test.py - watch and log the gestures the board detects.

Board:  upload the team sketch with gesture printing turned on (from the repo folder):
          arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p COM5 \
            --build-property "compiler.cpp.extra_flags=-DSPEAKER_OUTPUT=3 -DGESTURE_DEBUG" .
Setup:  pip install pyserial
Close the Arduino Serial Monitor first (only one program can use the port).

Two ways to run it (from the folder that contains tools/):
  python tools/gesture_test.py --person Hari            free mode: print + save everything until Ctrl+C
  python tools/gesture_test.py --person Hari --guided   guided mode: you say what you will do, it counts
                                                        what the board detected (hits / misses / wrong)

Everything is saved in logs/:
  <person>_<date>_<time>.txt         every line the board sent, with the PC time in front
  <person>_<date>_<time>_events.csv  one row per detected gesture (guided mode adds what you were doing)
"""
import argparse
import csv
import os
import sys
import time
from datetime import datetime

import serial
from serial.tools import list_ports

if not hasattr(serial, "Serial"):
    sys.exit("The wrong 'serial' package is installed. Run: pip uninstall -y serial pyserial ; pip install pyserial")

ARDUINO_VENDOR_ID = 0x2341
# The exact words the main sketch (.ino) prints for each gesture.
EVENT_NAMES = {"flick up": "flick_up", "flick down": "flick_down", "shake": "shake"}
LABELS = ["flick_up", "flick_down", "shake", "rest", "other"]
HERE = os.path.dirname(os.path.abspath(__file__))
LOG_DIR = os.path.join(os.path.dirname(HERE), "logs")


def pick_port(requested):
    """Return a port name such as COM5. Asks if it cannot tell which one."""
    if requested:
        return requested
    ports = list(list_ports.comports())
    arduinos = [p for p in ports if p.vid == ARDUINO_VENDOR_ID or "arduino" in (p.description or "").lower()]
    if len(arduinos) == 1:
        print("Using %s (%s)" % (arduinos[0].device, arduinos[0].description))
        return arduinos[0].device
    choices = arduinos or ports
    if not choices:
        sys.exit("No serial ports found. Is the board plugged in with a DATA cable?")
    print("Which port is the Arduino?")
    for i, p in enumerate(choices):
        print("  %d: %s  %s" % (i + 1, p.device, p.description))
    return choices[int(input("Number: ")) - 1].device


class Board:
    """Reads lines from the board, prints them, and writes them to the .txt log."""

    def __init__(self, port, log_file):
        self.ser = serial.Serial(port, 115200, timeout=0.1)
        self.log = log_file
        self.start = time.time()
        self.last_detail = ""  # the newest "[gesture] ..." line (has the peak numbers)

    def read_line(self):
        """Return one line of text, or None if nothing arrived within 0.1 s."""
        raw = self.ser.readline()
        if not raw:
            return None
        line = raw.decode("utf-8", errors="replace").rstrip()
        stamp = time.time() - self.start
        self.log.write("%8.3f  %s\n" % (stamp, line))
        self.log.flush()
        if "[gesture]" in line and ("FLICK" in line or "SHAKE" in line):
            self.last_detail = line.strip()
        return line

    def event_in(self, line):
        """If this line is a detected gesture, return its label (flick_up, ...), else None."""
        return EVENT_NAMES.get(line.strip()) if line is not None else None


def free_mode(board, writer, person):
    print("\nListening. Do gestures; press Ctrl+C to stop.\n")
    counts = {name: 0 for name in EVENT_NAMES.values()}
    try:
        while True:
            line = board.read_line()
            if line is None:
                continue
            event = board.event_in(line)
            if event:
                counts[event] += 1
                print(">>> %s" % event.upper().replace("_", " "))
                writer.writerow([person, "", "", "%.3f" % (time.time() - board.start), event, board.last_detail])
            else:
                print(line)
    except KeyboardInterrupt:
        pass
    print("\nTotal detected: " + ", ".join("%s %d" % (k, v) for k, v in counts.items()))


def guided_mode(board, writer, person, seconds):
    print("\nGuided test. For each trial: type what you will do and how many times,")
    print("then do it after GO until STOP. Type q to finish.\n")
    summary = []
    trial = 0
    while True:
        label = input("Label (%s) or q: " % ", ".join(LABELS)).strip()
        if label.lower() == "q":
            break
        if label not in LABELS:
            print("  Please type one of: " + ", ".join(LABELS))
            continue
        count_text = input("How many times will you do it? (Enter for none/continuous): ").strip()
        expected = int(count_text) if count_text.isdigit() else None
        trial += 1

        for n in (3, 2, 1):
            print("  %d..." % n)
            time.sleep(1)
        board.ser.reset_input_buffer()  # forget anything from before GO
        print("  GO (%d s)" % seconds)
        got = {name: 0 for name in EVENT_NAMES.values()}
        end = time.time() + seconds
        while time.time() < end:
            line = board.read_line()
            event = board.event_in(line)
            if event:
                got[event] += 1
                print("    >>> %s" % event.upper().replace("_", " "))
                writer.writerow([person, trial, label, expected if expected is not None else "",
                                 "%.3f" % (time.time() - board.start), event, board.last_detail])
        print("  STOP")

        right = got.get(label, 0)
        wrong = sum(v for k, v in got.items() if k != label)
        if label in got:  # a gesture trial
            text = "  detected %d of %s %s, wrong gestures: %d" % (
                right, expected if expected is not None else "?", label, wrong)
        else:  # rest / other: everything detected is a false trigger
            text = "  false triggers: %d" % wrong
        print(text + "   (" + ", ".join("%s %d" % (k, v) for k, v in got.items()) + ")\n")
        summary.append((trial, label, expected, got))

    if summary:
        print("\nSummary")
        print("%-6s %-11s %-9s %-9s %-11s %-6s" % ("trial", "label", "expected", "flick_up", "flick_down", "shake"))
        for trial, label, expected, got in summary:
            print("%-6d %-11s %-9s %-9d %-11d %-6d" % (trial, label, expected if expected is not None else "-",
                                                     got["flick_up"], got["flick_down"], got["shake"]))


def main():
    parser = argparse.ArgumentParser(description="Watch and log the gestures the board detects.")
    parser.add_argument("--person", default="Hari", help="who is holding the wand (goes in the file names)")
    parser.add_argument("--port", help="serial port, e.g. COM5 (found automatically if left out)")
    parser.add_argument("--guided", action="store_true", help="guided trials with hit/miss counts")
    parser.add_argument("--seconds", type=int, default=10, help="length of each guided trial (default 10)")
    args = parser.parse_args()

    os.makedirs(LOG_DIR, exist_ok=True)
    stem = "%s_%s" % (args.person, datetime.now().strftime("%Y%m%d_%H%M%S"))
    txt_path = os.path.join(LOG_DIR, stem + ".txt")
    csv_path = os.path.join(LOG_DIR, stem + "_events.csv")
    port = pick_port(args.port)

    with open(txt_path, "w", encoding="utf-8") as log, open(csv_path, "w", newline="", encoding="utf-8") as f:
        class FlushingWriter:
            """Writes each CSV row to disk at once, so nothing is lost if the window is closed."""
            def writerow(self, row):
                csv.writer(f).writerow(row)
                f.flush()
        writer = FlushingWriter()
        writer.writerow(["person", "trial", "doing", "declared_count", "pc_time_s", "detected", "detail"])
        try:
            board = Board(port, log)
        except serial.SerialException as e:
            sys.exit("Could not open %s: %s\nClose the Arduino Serial Monitor / other programs and try again." % (port, e))
        time.sleep(0.5)  # give the board a moment to notice the connection (it prints its settings)
        if args.guided:
            # show the settings banner first
            t_end = time.time() + 1.0
            while time.time() < t_end:
                line = board.read_line()
                if line:
                    print(line)
            guided_mode(board, writer, args.person, args.seconds)
        else:
            free_mode(board, writer, args.person)
        board.ser.close()
    print("\nSaved:\n  %s\n  %s" % (txt_path, csv_path))


if __name__ == "__main__":
    main()
