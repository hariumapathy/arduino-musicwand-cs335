# tools/

Helpers for building and testing the wand. None of this is part of the wand program.
Python tools need `pip install pyserial matplotlib`. Close the Serial Monitor before running one:
only one program can use the board's port at a time.

## Python tools (run on the laptop)

| File | What it does | Board must be running |
|---|---|---|
| `record.py` | Records raw motion data and saves it as a CSV in `data/` | `sketches/imu_logger` |
| `view.py` | Opens a recording in a zoomable plot window | nothing (works on saved files) |
| `wandplot.py` | Shared plotting code used by `record.py` and `view.py`; not run directly | - |
| `gesture_test.py` | Shows and logs the gestures the board detects; `--guided` counts hits and misses | the wand program built with `-DSPEAKER_OUTPUT=3 -DGESTURE_DEBUG` |
| `check_wav.py` | Checks a WAV file is ready for the microSD card (8000 Hz, mono, 16-bit, short name) | nothing |
| `simulate_detector.py` | Early Python version of the detector (12/8). Kept for the report; replaced by `host_test/` | nothing |

Examples (PowerShell, from the repo folder):

    python tools/record.py --person Hari
    python tools/view.py data/Hari_flick_up_20261207_101500.csv
    python tools/gesture_test.py --person Hari --guided

## host_test/ (PC test of the real detector)

Compiles the real `gesture.cpp` on the PC and replays every recording in `data/` through it, so detector changes
can be checked without the board. `stubs/` holds tiny fake versions of the Arduino and IMU libraries.
Needs `g++` (WSL, macOS or Linux):

    sh tools/host_test/run_host_test.sh src/gesture data          # macOS / Linux
    wsl sh tools/host_test/run_host_test.sh src/gesture data      # Windows PowerShell, from the repo folder

Expected last line: `files with a wrong result: 0`.

## effect_preview.py (hear effects on the laptop first)
Makes 16 s WAV clips of candidate effects (underwater, warble, both) from a song in the wand's format, using the same
math as the firmware: the song plays normally, the effect comes in, then goes away. Output goes to `effect_previews/`
(not in git: clips are made from the songs). Needs numpy (Anaconda has it).

    python tools/effect_preview.py sd_card/SONG1.WAV --start 2

## sketches/ (small separate Arduino programs)

Each folder is its own program: upload it on its own, then upload the wand program again afterwards.

| Sketch | What it is for |
|---|---|
| `imu_viewer` | Step 1: watch the motion data live in the Serial Plotter |
| `imu_logger` | Step 2: streams motion data for `record.py` |
| `imu_check` | One-off check that the fast gyro read in `gesture.cpp` matches the library |
| `dac_test` | Sound-path wiring check: finds the DAC, then beeps 440 Hz (2 s on, 1 s off) |
| `dac_sine_test` | Clean 440 Hz sine tone with fades (2 s on, 1 s off); compare with `dac_test`. Math: `docs/hardware/SINE_TEST_MATH.md` |
| `sd_test` | microSD wiring check: finds the card, lists files, times reads (waits for the Serial Monitor) |
| `dac_timing` | Measures how long one DAC write takes (must be under 125 us for 8 kHz audio) |

Upload one (replace the folder name and port):

    arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p COM6 tools/sketches/dac_test
