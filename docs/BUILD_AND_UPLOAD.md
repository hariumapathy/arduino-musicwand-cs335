# Upload code to Arduino microcontroller

## Option 1: Arduino IDE

1. This repo folder must be called `arduino-musicwand-cs335`, to match the `.ino` file.
2. Open `arduino-musicwand-cs335.ino` in Arduino IDE.
3. In the Boards Manager, install **Arduino Mbed OS Nano Boards** if it is not installed yet.
4. If not installed yet, these are the Arduino libraries needed. If dependencies are required, install all of those as well:
   - `Arduino_BMI270_BMM150`, for IMU
   - `Adafruit MCP4725`, for Adafruit Digital to Analog Converter
   - `SD`, for the microSD card library
5. Select **Arduino Nano 33 BLE** and its port, then upload to the board once plugged in.

The first compile might take some time. The wand starts playing right after the upload.

## Option 2: command line

Install arduino-cli: `winget install ArduinoSA.CLI` (Windows, then reopen PowerShell) or `brew install arduino-cli`
(macOS). Then, in the repo folder:

```
arduino-cli core update-index
arduino-cli core install arduino:mbed_nano
arduino-cli lib install Arduino_BMI270_BMM150 "Adafruit MCP4725" SD
arduino-cli board list
arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p <port> .
```

`<port>` comes from the `board list` line that says Arduino Nano 33 BLE: for example `COM6` on Windows or
`/dev/cu.usbmodem1301` on macOS.

Versions we used: arduino-cli 1.5.1, `arduino:mbed_nano` 4.6.0, Arduino_BMI270_BMM150 1.2.4, Adafruit MCP4725 2.0.2,
SD 1.3.0.

## Verify code upload via Serial Monitor

Open the Serial Monitor at 115200 baud to see output of any detected gestures along with additional information.

## Test flags (not needed for the wand)

We used these while building the wand. They are **no longer used**, but they help when something does not work.
They need the command line:

```
arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p <port> --build-property "compiler.cpp.extra_flags=-DSPEAKER_DEBUG" .
```

Put several flags inside the same quotes, separated by spaces. A normal upload afterwards goes back to the finished wand code.

| Flag | What it does |
|---|---|
| `-DSPEAKER_DEBUG` | Prints the health of the speaker, the card (valid and skipped songs) and the buttons every 5 s |
| `-DNO_KNOB` | For a wand without a volume knob: fixed normal volume |
| `-DFAKE_GESTURES` | Pretend gestures, one every 3 s |
| `-DSPEAKER_OUTPUT=1` | Sound through a laptop over USB. Run `tools/listen.py` to hear it |
| `-DSPEAKER_OUTPUT=3` | No sound. Add `-DGESTURE_DEBUG` to print how each gesture was decided |
| `-DSONG_BUILTIN` | Play only the built-in recording, ignoring the card |
| `-DSONG_MIDI` | Play a small built-in MIDI tune |
| `-DDAC_USE_LIBRARY` | Our first DAC code. Too slow for 8000 samples per second, so it sounds scratchy |
