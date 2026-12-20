# Arduino SoundWand (CS335, Fall 2026)

## By: Dylan Sommer, Hari Umapathy

A hand-held wand that applies audio effects via select gestures. An Arduino Nano 33 BLE Sense Rev2 detects the gestures with its built-in gyroscope, plays audio files read from a microSD card, and applies audio effects to the current audio playing.

![The wand photo as included in our demo day poster](docs/demo_day_poster_image.jpg)

## What it does

| Control/Input | Effect/Behavior |
|---|---|
| Flick up | Toggle underwater on / off: muffled music with bubbles |
| Flick down | Toggle warble on / off: a comical pitch wobble |
| Shake side to side | Echo while you shake, then for 2 s plus twice the shake's length (at most 10 s), then it fades out |
| Volume knob | Blue potentiometer controls volume |
| Next / Previous buttons | Changes to the next/previous audio file on the microSD card, with wraparound (currently up to 20 audio files are supported) |

Multiple effects can be active at the same time. Hold the wand level, components up, with the microcontroller USB connector facing you: the gestures depend on this orientation.

## General Notes/Documentation

1. Hardware & Wiring: [docs/HARDWARE.md](docs/HARDWARE.md), [docs/wiring_diagram.svg](docs/wiring_diagram.svg)
2. microSD card audio file formats and steps: [docs/AUDIO_FILE_FORMATS.md](docs/AUDIO_FILE_FORMATS.md). Without any microSD card, the wand plays a simple built-in recording.
3. Uploading code to the board: [docs/BUILD_AND_UPLOAD.md](docs/BUILD_AND_UPLOAD.md).

## How it works

The main loop runs once per 8 ms block of audio (64 samples at 8000 per second):

1. `gestureRead()` takes the newest gyroscope sample and checks for a gesture.
   - **Flick:** fast up/down rotation (over 500 degrees per second). The biggest swing in the next 200 ms gives the direction.
   - **Shake:** 4 side-to-side swings in alternating directions within 0.6 s.
2. `audioOnGesture()` switches an effect on or off. `controlsRead()` reads the knob and the buttons.
3. `audioRender()` takes the next 64 samples of the song and applies the effects to them.
4. `speakerWrite()` queues the samples. A hardware timer sends one to the DAC every 125 microseconds, so the sound
   stays steady while the rest of the program works.

The sound then goes DAC (numbers to voltage) -> low-pass filter -> amplifier -> speaker.

## Files

| Path | What it is |
|---|---|
| `arduino-musicwand-cs335.ino` | Arduino sketch file, setup and main loop |
| `src/gesture/gesture.*` | Gesture detection. The thresholds are at the top of `gesture.cpp` |
| `src/audio/audio.*` | Song playback and effects. The effect settings are at the top of `audio.cpp` |
| `src/audio/bubbles.h` | Bubble sounds for the underwater effect |
| `src/audio/sd_source.*` | Reads songs from the microSD card |
| `src/audio/pcm_source.*`, `song_data.h` | The built-in recording, used when there is no card |
| `src/controls/controls.*` | Volume knob and song buttons |
| `src/speaker/speaker.*` | Sends the samples to the DAC |
| `docs/` | General documentation to get things running |

**Only for testing, not needed for the final code:** `src/gesture/gesture_fake.cpp` (pretend gestures),
`src/audio/midi_*` (a MIDI tune) and `tools/listen.py` (the laptop as the speaker). They are off unless you
add a [build flag](docs/BUILD_AND_UPLOAD.md).

## Limitations

- The sound is like a small FM radio: 8000 samples per second and a small speaker. Voices suffer the most, and some scratchiness remains, mainly at high volume. External power to the amplifier (rather than the Arduino 3.3V), might be a good first fix.

## Credits

The built-in recording (only played when no microSD card or valid song is found; we used it during testing) is the start of Scott Joplin's "Maple Leaf Rag", played by the United States Air Force Band's
Strolling Strings (https://commons.wikimedia.org/wiki/File:Maple_Leaf_Rag_-_Strolling_Strings_-_United_States_Air_Force_Band.mp3).
