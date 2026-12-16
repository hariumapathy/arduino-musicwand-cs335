# arduino-musicwand-cs335

CS335 music wand on an Arduino Nano 33 BLE Sense Rev2. The board detects
gestures and generates the audio itself: songs from a microSD card, played
through a DAC, an amplifier and a small speaker (a laptop can also play the
audio over USB, see "Upload and listen").

## Status (12/16) - read this first

**Works on the board:**

| Control | What it does |
|---|---|
| Flick up | Underwater on / off (muffled, slow sway, bubbles); the next flick up turns it off |
| Flick down | Warble on / off (comical pitch wobble); the next flick down turns it off |
| Shake | Echo while shaking, then for 2 s + 2x the shake length, then it fades out |
| Volume knob (A0) | Volume, from silent (left) to the song's normal level (right) |

Effects stack: underwater, warble and echo can all be on at once. Songs: `sd_card/SONG1..4.WAV` (copy them to the
card). All effect numbers are named constants at the top of `src/audio/audio.cpp`.

**Song buttons (12/16):** NEXT (D2) and PREVIOUS (D3) work since Hari rewired them. If a button ever reads `HELD` without
being pressed (`[controls]` line of the debug build), its wiring is wrong: see the CONTROLS box in
[`docs/hardware/diagrams/wiring_diagram.svg`](docs/hardware/diagrams/wiring_diagram.svg).

**Open:** the shake echo is only OK on the speaker (Hari, 12/16, after a change to make it clearer). If it sounds
scratchy, turn down the amp's trim knob and check its screw terminals.

**Then:** tidy the physical device for the demo (Thu 12/17). Not yet heard: the low-pass filter (1 kOhm + 47 nF).

**Demo build** (wired speaker, songs from the card; gesture names print while a Serial Monitor is open):

    arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p <port> --build-property "compiler.cpp.extra_flags=-DSPEAKER_OUTPUT=2 -DSONG_SD" .

Add `-DSPEAKER_DEBUG` for the health lines every 5 s (speaker underruns, SD card, button states). No knob wired?
Add `-DNO_KNOB`. Decisions and test results: [`docs/gesture/PROJECT_LOG.md`](docs/gesture/PROJECT_LOG.md).

**How to compile and upload, step by step (setup, all flags, problems): [`docs/BUILD_AND_UPLOAD.md`](docs/BUILD_AND_UPLOAD.md).**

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
    arduino-cli lib install "Adafruit MCP4725"
    arduino-cli lib install SD

## Upload and listen

Find the port (`/dev/cu.usbmodem...` or `COM...`), then upload from this folder:

    arduino-cli board list
    arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p <port> .

Play the audio with `tools/listen.sh` (macOS) or `py tools/listen.py` (Windows).

- If you hear nothing right after an upload, the board may still have been
  restarting. Stop the player and start it again.
- Stop the player before uploading: only one program can use the port.
- Don't use `Serial.print` while the laptop is the speaker, since the text would
  be mixed into the audio.

## Who works where

| Side     | Edit these                                         | Test alone with     |
|----------|----------------------------------------------------|---------------------|
| Gesture  | `src/gesture/gesture.cpp`                          | printed detections, `tools/host_test` |
| Audio    | `src/audio/audio.cpp`, `*_source.*`, song data     | simulated gestures (`-DFAKE_GESTURES`), `tools/effect_preview.py` |
| Controls | `src/controls/controls.cpp`                        | printed `knob N%` / `[controls]` lines |

Gesture side docs, decisions, tools and recordings: [`docs/gesture/README.md`](docs/gesture/README.md).
Hardware guide (parts, pins, power, wiring + code diagrams): [`docs/hardware/HARDWARE_GUIDE.md`](docs/hardware/HARDWARE_GUIDE.md). Audio effect options (what was chosen and why): [`docs/audio/EFFECT_OPTIONS.md`](docs/audio/EFFECT_OPTIONS.md).

`gesture.h` is the contract between the two. It, `audio.h` and the `.ino` are
shared: both sides depend on them, so tell the other person when you change them.

## What every file is

The wand program is the `.ino` file plus everything under `src/` (Arduino
compiles `src/` automatically). Everything in `tools/`, `docs/` and `data/` is
NOT part of the wand program.

**The wand program**

| File | Side | What it is |
|---|---|---|
| `arduino-musicwand-cs335.ino` | shared | Main loop: read gesture, tell audio, send sound to the speaker |
| `src/gesture/gesture.h` | shared | The contract: gesture names and the two gesture functions |
| `src/gesture/gesture.cpp` | gesture | The real detector (gyro based) |
| `src/gesture/gesture_fake.cpp` | gesture | Fake gestures every 3 s, used instead with `-DFAKE_GESTURES` |
| `src/audio/audio.h`, `audio.cpp` | audio | Plays the song and applies the effect for each gesture |
| `src/audio/song_source.h` | audio | Common interface for anything that produces a song |
| `src/audio/pcm_source.*`, `song_data.h` | audio | Plays the stored recording (default) |
| `src/audio/midi_source.*`, `midi_data.h` | audio | Plays a MIDI tune on a small synth (`-DSONG_MIDI`) |
| `src/audio/sd_source.*` | audio | Plays SONG1..SONG20.WAV from the microSD card (`-DSONG_SD`) |
| `src/audio/bubbles.h` | audio | Bubble sounds for the underwater effect |
| `src/controls/controls.h`, `controls.cpp` | controls | Volume knob (A0) and NEXT / PREVIOUS song buttons (D2 / D3), read every loop |
| `src/speaker/speaker.h`, `speaker.cpp` | audio | Where the sound goes: laptop over USB, MCP4725 DAC, or none |

**On the laptop**

| Path | What it is |
|---|---|
| `tools/listen.py` (Windows), `tools/listen.sh` (macOS) | Use the laptop as the wand's speaker |
| `tools/` | Recording, plotting and testing tools, `effect_preview.py` (hear effects on the laptop), `check_wav.py`, small test sketches ([`tools/README.md`](tools/README.md)) |
| `sd_card/` | The songs (SONG1..4.WAV) to copy onto the microSD card |
| `data/` | Recorded motion data used to tune and test the detector ([`data/README.md`](data/README.md)) |
| `docs/BUILD_AND_UPLOAD.md` | How to compile and upload: setup, flags, troubleshooting |
| `docs/gesture/` | Gesture side: how the detector works, decisions, project log ([start here](docs/gesture/README.md)) |
| `docs/hardware/` | Parts, pins, wiring and code diagrams |
| `docs/audio/` | Audio effect options (proposal) and how to make songs for the microSD card |
| `docs/hardware/photos/` | Photos of the build (e.g. the amp solder check) |
| `CLAUDE.md`, `docs/claude_context/` | Background and working rules for coding agents (Claude); also a quick project summary for people |

## Build flags

Add `--build-property "compiler.cpp.extra_flags=..."` to the upload command. No
file needs editing, and flags can be combined inside the quotes.

| Flag                  | Effect                                                 |
|-----------------------|--------------------------------------------------------|
| `-DFAKE_GESTURES`     | Simulated flick up, flick down, shake, one every 3 s   |
| `-DSPEAKER_OUTPUT=3`  | No sound; detected gestures are printed                |
| `-DGESTURE_DEBUG`     | With `=3`: also print how the detector decides         |
| `-DSONG_MIDI`         | Play the MIDI tune instead of the recording            |
| `-DSPEAKER_OUTPUT=2`  | Sound through the wired DAC -> amp -> speaker; gesture names are printed |
| `-DSPEAKER_DEBUG`     | With `=2`: every 5 s, print missed samples (`underruns`, should stay 0) |
| `-DSONG_SD`           | Play SONG1..SONG20.WAV from the microSD card (built-in song if none); see `docs/audio/SD_SONG_FORMAT.md` |
| `-DDAC_USE_LIBRARY`   | With `=2`: old, simpler DAC code via the Adafruit library (too slow: scratchy) |
| `-DNO_KNOB`           | No volume knob wired: volume stays at the normal level (otherwise the loose A0 pin makes it jump) |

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
    xxd -i -n song_raw song_raw src/audio/song_data.h

### The MIDI tune

`midi_data.h` is "Twinkle, Twinkle". To use another `.mid` file, run the command
below, then put `const` before `unsigned char midi_song[]` in the result and
`#include <stdint.h>` above it:

    xxd -i -n midi_song yourfile.mid src/audio/midi_data.h

## Real wired speaker

Wiring: MCP4725 DAC, amplifier, speaker (see `docs/hardware/HARDWARE_GUIDE.md`). Install the DAC library once,
then upload with `-DSPEAKER_OUTPUT=2`:

    arduino-cli lib install "Adafruit MCP4725"
    arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p <port> --build-property "compiler.cpp.extra_flags=-DSPEAKER_OUTPUT=2" .

Works on hardware since 12/10. Through the Wire library one DAC write took ~190 us,
too slow for 8 kHz (125 us per sample), so the sound was scratchy. `speaker.cpp` now drives the chip's I2C
hardware directly from a 125 us hardware timer (measured: 0 missed samples). The old version is kept behind
`-DDAC_USE_LIBRARY` and on branch `backup-dac-library`. For different parts, add another branch in `speaker.cpp`.
