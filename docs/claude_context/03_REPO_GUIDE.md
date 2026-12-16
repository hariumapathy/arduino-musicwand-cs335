# The team repo: https://github.com/hariumapathy/arduino-musicwand-cs335

Branches: since 12/11 both Hari and Dylan work on `main`. `gesture-detection` was merged into `main` on 12/11 and is
no longer used; `refactor` was Dylan's layout cleanup, also in `main`. `backup-dac-library` is a frozen archive.
Since 12/9 everything about the project lives in this repo; nothing is kept outside it.

## Files
The wand program is the `.ino` plus `src/` (since 12/11: `src/gesture`, `src/audio`, `src/speaker`).
| File | Side | Purpose |
|---|---|---|
| `src/gesture/gesture.h` | shared | The contract: `enum class Gesture {None, FlickUp, FlickDown, Shake, ShakeEnd}`, `GestureEvent` (type, durationMs), `gestureBegin()`, `gestureRead()` |
| `src/gesture/gesture.cpp` | gesture (Hari) | Detector. `gestureRead()` is called ~every 8 ms; must return in < 2 ms; no delay(); report each gesture once |
| `src/gesture/gesture_fake.cpp` | gesture | `-DFAKE_GESTURES`: one simulated gesture every 3 s, for audio testing |
| `src/audio/audio.h/.cpp`, `*_source.*`, `song_data.h`, `midi_*` | audio (Dylan) | Song playback (PCM recording, MIDI synth or SD card) and the effect per gesture (`audioOnGesture`) |
| `src/audio/bubbles.h` | audio | Bubble sounds for the underwater effect |
| `src/controls/controls.h/.cpp` | controls | Volume knob on A0, NEXT / PREVIOUS buttons on D2 / D3; polled every loop |
| `src/speaker/speaker.h/.cpp` | audio | Output: `SPEAKER_LAPTOP` (USB stream), `SPEAKER_MCP4725` (DAC), `SPEAKER_NONE` (debug text) |
| `arduino-musicwand-cs335.ino` | shared | Glue: gesture -> audioOnGesture, then render + write one 64-sample block per loop |
| `tools/listen.py` / `tools/listen.sh` | tools | Play the USB-streamed audio on the laptop (Windows / macOS) |

`gesture.h`, `audio.h` and the `.ino` are shared: both sides depend on them, so a change there affects the other side.
The `Gesture` enum order is used by the .ino's debug name table; adding values means editing the .ino too.
`GestureEvent` has a commented-out `strength` field reserved for the strength stretch goal.

## Build (Windows PowerShell; from the repo folder)
    arduino-cli core update-index
    arduino-cli core install arduino:mbed_nano
    arduino-cli lib install Arduino_BMI270_BMM150
    arduino-cli board list
    arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p COM6 --build-property "compiler.cpp.extra_flags=-DSPEAKER_OUTPUT=3 -DGESTURE_DEBUG" .
    arduino-cli monitor -p COM6 -c baudrate=115200
(Replace COM6 with the port from `board list`. Stop any player / serial monitor before uploading.)
`-DGESTURE_DEBUG` (only with `-DSPEAKER_OUTPUT=3`) prints each gesture's strength and the slowest gestureRead every 5 s.

## Test without a board (needs g++: WSL, Linux or macOS)
    sh tools/host_test/run_host_test.sh src/gesture data          # macOS / Linux
    wsl sh tools/host_test/run_host_test.sh src/gesture data      # Windows PowerShell (WSL Ubuntu, has g++)
Native Windows g++ (WinLibs) is not used: the antivirus deletes the freshly built test program (12/11).
Compiles the real gesture.cpp against stand-in Arduino/IMU headers and replays every CSV in `data/`.
Expected: "files with a wrong result: 0". Run it after every change to thresholds.
