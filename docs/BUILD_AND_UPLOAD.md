# Upload the program to the board

You only need to do this once: the board keeps the program when it is unplugged.

## Option 1: Arduino IDE

1. Get this repo. The folder must be called `arduino-musicwand-cs335`, like the `.ino` file. (A ZIP from GitHub adds
   `-main` to the name: remove it.)
2. Open `arduino-musicwand-cs335.ino` in the [Arduino IDE](https://www.arduino.cc/en/software).
3. **Tools > Board > Boards Manager:** install **Arduino Mbed OS Nano Boards**.
4. **Tools > Manage Libraries:** install these three. If it asks about dependencies, choose "Install all".

   | Library | For |
   |---|---|
   | `Arduino_BMI270_BMM150` | the motion sensor |
   | `Adafruit MCP4725` | the DAC, the chip that turns numbers into sound |
   | `SD` | the microSD card |

5. Plug the board in with a USB **data** cable. Choose **Arduino Nano 33 BLE** and its port at the top, then **Upload**.

The first compile takes a few minutes. The wand starts playing a few seconds after the upload.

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

## Check that it works

Open the Serial Monitor at 115200 baud (or run `arduino-cli monitor -p <port> -c baudrate=115200`). It prints
`flick up`, `flick down`, `shake`, the knob position and button presses. Close it before the next upload, because only
one program can use the port.

## If something goes wrong

| What you see | What to do |
|---|---|
| `Failed uploading`, `No device found`, `Access is denied` | Wrong port, or another program has it open. Close every Serial Monitor. |
| The board is not listed | Try another cable (some only charge). Then press the board's reset button twice quickly: the orange light pulses, and the port may have a new number. |
| `SD.h` or `Adafruit_MCP4725.h: No such file or directory` | A library is missing. |
| The speaker is silent | Turn the volume knob right. Check the amplifier's own small knob and its solder joints, then the wiring. |
| Maple Leaf Rag plays instead of your songs | No card or no valid song was found. Upload with `-DSPEAKER_DEBUG` (below) to see why, and check [SONGS.md](SONGS.md). |
| `sensor failed to start` | Unplug the board and plug it in again. |

## Test flags (not needed for the wand)

We used these while building the wand. They are **no longer used**, but they help when something does not work.
They need the command line:

```
arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p <port> --build-property "compiler.cpp.extra_flags=-DSPEAKER_DEBUG" .
```

Put several flags inside the same quotes, separated by spaces. A normal upload afterwards goes back to the finished wand.

| Flag | What it does |
|---|---|
| `-DSPEAKER_DEBUG` | Prints the health of the speaker, the card (valid and skipped songs) and the buttons every 5 s |
| `-DNO_KNOB` | For a wand without a volume knob: fixed normal volume |
| `-DFAKE_GESTURES` | Pretend gestures, one every 3 s |
| `-DSPEAKER_OUTPUT=1` | Sound through a laptop over USB. Run `tools/listen.py` (Windows) or `tools/listen.sh` (macOS) to hear it |
| `-DSPEAKER_OUTPUT=3` | No sound. Add `-DGESTURE_DEBUG` to print how each gesture was decided |
| `-DSONG_BUILTIN` | Play only the built-in recording, ignoring the card |
| `-DSONG_MIDI` | Play a small built-in MIDI tune |
| `-DDAC_USE_LIBRARY` | Our first DAC code. Too slow for 8000 samples per second, so it sounds scratchy |
