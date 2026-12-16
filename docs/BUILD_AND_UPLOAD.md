# Build the wand program and put it on the board

**Compile** = turn the code into a program the board can run. **Upload** (also "flash") = copy that program to the
board over USB. The board keeps it when unplugged, so you only upload again after a code change.

## Quick version (demo build)

Run from the repo folder (`arduino-musicwand-cs335`), after the [one-time setup](#1-one-time-setup).

Windows (PowerShell):

```powershell
arduino-cli board list
```

```powershell
arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p COM6 --build-property "compiler.cpp.extra_flags=-DSPEAKER_OUTPUT=2 -DSONG_SD" .
```

macOS (use the port that `board list` shows):

```bash
arduino-cli board list
arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p /dev/cu.usbmodem1301 --build-property "compiler.cpp.extra_flags=-DSPEAKER_OUTPUT=2 -DSONG_SD" .
```

**Do not use the Upload button of the Arduino IDE.** It does not pass our flags, so you get the laptop-audio build
and the wand's speaker stays silent.

## 1. One-time setup

**Install arduino-cli** (the command-line version of the Arduino IDE).

- macOS: `brew install arduino-cli`
- Windows: `winget install ArduinoSA.CLI`, then reopen PowerShell.
- Hari's PC: it is already there, inside the Arduino IDE, but PowerShell does not know the name. Run this once in each
  new PowerShell window, and the commands in this guide work as written:

```powershell
Set-Alias arduino-cli "$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
```

**Install the board support and the libraries** (same commands on Windows and macOS):

```
arduino-cli core update-index
arduino-cli core install arduino:mbed_nano
arduino-cli lib install Arduino_BMI270_BMM150
arduino-cli lib install "Adafruit MCP4725"
arduino-cli lib install SD
```

| Library | Needed for |
|---|---|
| `Arduino_BMI270_BMM150` | the motion sensor (gestures) |
| `Adafruit MCP4725` | the DAC, the chip that turns numbers into sound (`-DSPEAKER_OUTPUT=2`) |
| `SD` | songs from the microSD card (`-DSONG_SD`) |

Versions known to work (Hari's PC, 12/16): arduino-cli 1.5.1, `arduino:mbed_nano` 4.6.0, BMI270_BMM150 1.2.4,
MCP4725 2.0.2, SD 1.3.0.

## 2. Find the port

The port is the name your computer gives the USB connection. Plug the board in and run `arduino-cli board list`.
Use the line that says **Arduino Nano 33 BLE**:

```
Port Protocol Type              Board Name          FQBN                        Core
COM3 serial   Serial Port       Unknown                                                            <- not the board
COM6 serial   Serial Port (USB) Arduino Nano 33 BLE arduino:mbed_nano:nano33ble arduino:mbed_nano  <- this one
```

It is usually `COM6` on Hari's PC and looks like `/dev/cu.usbmodem1301` on Dylan's Mac. It can change.

## 3. What the command means

| Part | Meaning |
|---|---|
| `compile` | build the program |
| `--upload` | then copy it to the board (leave it out to only check that the code compiles; `-p` is not needed then) |
| `-b arduino:mbed_nano:nano33ble` | the kind of board |
| `-p COM6` | the port from step 2 |
| `--build-property "compiler.cpp.extra_flags=..."` | our build flags, see below |
| `.` | the sketch is in this folder |

## 4. Build flags

A flag is a switch that is set when compiling. All flags go inside the **same** quotes, separated by spaces, each
starting with `-D`. They are not remembered: every upload uses only the flags in that command.

**Where the sound goes** (pick one):

| Flag | Sound | Text in the Serial Monitor |
|---|---|---|
| none, or `-DSPEAKER_OUTPUT=1` | laptop, over USB (play it with `tools/listen`) | no, USB carries the sound |
| `-DSPEAKER_OUTPUT=2` | **the wand's own speaker** | yes |
| `-DSPEAKER_OUTPUT=3` | none | yes |

**What plays** (pick one):

| Flag | Song |
|---|---|
| none | the recording built into the program |
| `-DSONG_SD` | **`SONG1.WAV` ... `SONG20.WAV` from the microSD card**; the built-in recording if there is no card or valid song |
| `-DSONG_MIDI` | a small built-in MIDI tune (do not combine with `-DSONG_SD`) |

**Extras** (add any):

| Flag | What it does |
|---|---|
| `-DSPEAKER_DEBUG` | with `=2`: every 5 s, print speaker, SD card and button health |
| `-DGESTURE_DEBUG` | only with `=3`: print how the gesture detector decides |
| `-DFAKE_GESTURES` | pretend gestures: flick up, flick down, shake start, shake end, one every 3 s |
| `-DNO_KNOB` | no volume knob connected: fixed normal volume (an unconnected A0 pin makes the volume jump) |
| `-DDAC_USE_LIBRARY` | with `=2`: old DAC code, sounds scratchy; only for comparing |

### Ready-made combinations

Put one of these between the quotes, after `compiler.cpp.extra_flags=`:

| For | Flags |
|---|---|
| **Demo** | `-DSPEAKER_OUTPUT=2 -DSONG_SD` |
| Demo + health lines (finding problems) | `-DSPEAKER_OUTPUT=2 -DSONG_SD -DSPEAKER_DEBUG` |
| Speaker test without a card | `-DSPEAKER_OUTPUT=2` |
| Effects without moving the wand | `-DSPEAKER_OUTPUT=2 -DSONG_SD -DFAKE_GESTURES` |
| Gesture work, no sound | `-DSPEAKER_OUTPUT=3 -DGESTURE_DEBUG` |

## 5. Check that it works

The wand starts playing a few seconds after the upload. To read what it prints:

```
arduino-cli monitor -p COM6 -c baudrate=115200
```

Flick or shake: you should see `flick up`, `flick down` or `shake`. With `-DSPEAKER_DEBUG`, also every 5 s:

- `[sd] card OK; valid: SONG1 SONG2 ...` lists the songs that were found.
- `[speaker] underruns N`: audio samples that came too late. It goes up a little at a song change; it should not keep rising.
- `[controls] next button up, previous button up`: `HELD` while nobody presses means a wiring mistake.

Press Ctrl+C to leave the monitor. **Close it before the next upload**: only one program can use the port.

## 6. If something goes wrong

| What you see | What to do |
|---|---|
| `arduino-cli` is not recognized | Reopen the terminal after installing. Hari's PC: run the `Set-Alias` line from step 1. |
| `Failed uploading`, `No device found`, `Access is denied` | Wrong port, or something has it open. Run `board list` again; close every Serial Monitor (also the one in the Arduino IDE) and `tools/listen`. |
| Board missing from `board list` | Try another USB cable (some only charge) or socket. Then press the board's reset button **twice quickly**: the orange light pulses, the board waits for an upload, and its port may have a new number. |
| `SD.h` or `Adafruit_MCP4725.h: No such file or directory` | A library is missing: step 1. |
| Upload worked, speaker silent | Was `-DSPEAKER_OUTPUT=2` in the command? Is the volume knob turned up (right)? Then check the wiring. |
| The wrong song plays (Maple Leaf Rag) | `-DSONG_SD` was left out, or no valid song was found: see the `[sd]` lines and [`audio/SD_SONG_FORMAT.md`](audio/SD_SONG_FORMAT.md). |
| `sensor failed to start` | The motion sensor did not answer. Unplug the board and plug it in again. |

Related: [song format](audio/SD_SONG_FORMAT.md), [songs from a list of links](../sd_card/README.md),
[wiring](hardware/HARDWARE_GUIDE.md).
