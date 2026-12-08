# arduino-musicwand-cs335

CS335 music wand on an Arduino Nano 33 BLE Sense Rev2. The board detects
gestures and generates the audio itself. Until the speaker is wired up, a laptop
plays that audio over USB.

## One-time setup

macOS (needs Homebrew):

    brew install arduino-cli sox

Windows, in PowerShell (needs Python and Git; reopen PowerShell after the first
line):

    winget install ArduinoSA.CLI
    py -m pip install pyserial sounddevice

Then on either system:

    arduino-cli core update-index
    arduino-cli core install arduino:mbed_nano
    arduino-cli lib install Arduino_BMI270_BMM150

## Upload and listen

Find the port (`/dev/cu.usbmodem...` or `COM...`), then upload from this folder:

    arduino-cli board list
    arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p <port> .

Play the audio with `./listen.sh` (macOS) or `py listen.py` (Windows).

- If you hear nothing right after an upload, the board may still have been
  restarting. Stop the player and start it again.
- Stop the player before uploading: only one program can use the port.
- Don't use `Serial.print` while the laptop is the speaker, since the text would
  be mixed into the audio.

## Who works where

| Side    | Edit these                           | Test alone with     |
|---------|--------------------------------------|---------------------|
| Gesture | `gesture.cpp`                        | printed detections  |
| Audio   | `audio.cpp`, `*_source.*`, song data | simulated gestures  |

Gesture side docs, decisions, tools and recordings: [`docs/gesture/README.md`](docs/gesture/README.md).
Hardware guide (parts, pins, power, wiring + code diagrams): [`docs/hardware/HARDWARE_GUIDE.md`](docs/hardware/HARDWARE_GUIDE.md). Audio effect options (not decided): [`docs/audio/EFFECT_OPTIONS.md`](docs/audio/EFFECT_OPTIONS.md).

`gesture.h` is the contract between the two. It, `audio.h` and the `.ino` are
shared: agree before changing them.

## Build flags

Add `--build-property "compiler.cpp.extra_flags=..."` to the upload command. No
file needs editing, and flags can be combined inside the quotes.

| Flag                  | Effect                                                 |
|-----------------------|--------------------------------------------------------|
| `-DFAKE_GESTURES`     | Simulated flick up, flick down, shake, one every 3 s   |
| `-DSPEAKER_OUTPUT=3`  | No sound; detected gestures are printed                |
| `-DSONG_MIDI`         | Play the MIDI tune instead of the recording            |

To read the printed gestures:

    arduino-cli monitor -p <port> -c baudrate=115200

## Songs

`audio.cpp` plays a `SongSource` (`song_source.h`):

- `PcmSource` (default): a recording stored as raw samples.
- `MidiSource`: a `.mid` file on a small built-in synth. It also supports
  `setTempo()` and `setPitch()`. It ignores drums, instruments, sustain pedal and
  pitch bend, and plays at most 8 notes at once.

### The recording

`song_data.h` holds the first 15 seconds of Scott Joplin's "Maple Leaf Rag",
played by the United States Air Force Band's Strolling Strings (public domain,
from [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Maple_Leaf_Rag_-_Strolling_Strings_-_United_States_Air_Force_Band.mp3)).

To use a different one (needs SoX and `xxd`; delete `song_raw` afterwards):

    sox input.mp3 -t raw -r 8000 -c 1 -e signed -b 16 -L song_raw trim 0 15 gain -n -6
    xxd -i -n song_raw song_raw song_data.h

### The MIDI tune

`midi_data.h` is "Twinkle, Twinkle". To use another `.mid` file, run the command
below, then put `const` before `unsigned char midi_song[]` in the result and
`#include <stdint.h>` above it:

    xxd -i -n midi_song yourfile.mid midi_data.h

## Real wired speaker

Wiring: MCP4725 DAC, amplifier, speaker. Install the DAC library, then set
`SPEAKER_OUTPUT` to `SPEAKER_MCP4725` in `speaker.h` and upload:

    arduino-cli lib install "Adafruit MCP4725"

This path compiles but has not been tried on hardware. For different parts, add
another branch in `speaker.cpp`.
