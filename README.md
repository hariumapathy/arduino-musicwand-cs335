# Arduino SoundWand (CS335)

A hand-held wand that changes the music it plays when you move it. An Arduino Nano 33 BLE Sense Rev2 detects the
gestures with its built-in gyroscope, plays songs from a microSD card, and applies the effects itself. No laptop needed.

By Dylan Sommer and Hari Umapathy, UMass Amherst, December 2026.

![The wand: volume knob on the left, song buttons on the right, hold it in the middle](docs/wand.jpg)

## What it does

| Control | Effect |
|---|---|
| Flick up | Underwater on / off: muffled music with bubbles |
| Flick down | Warble on / off: a comical pitch wobble |
| Shake side to side | Echo while you shake, then for 2 s plus twice the shake's length (at most 10 s), then it fades out |
| Volume knob | Silent (left) to the song's normal level (right) |
| NEXT / PREVIOUS buttons | Change the song, wrapping around |

Effects can be on at the same time. Hold the wand level, components up, with the **USB connector facing you**: the
gesture directions depend on this grip.

## Build your own

1. **Wire the parts:** [docs/HARDWARE.md](docs/HARDWARE.md) has the parts list and steps,
   [docs/wiring_diagram.svg](docs/wiring_diagram.svg) shows every wire.
2. **Put songs on the microSD card:** [docs/SONGS.md](docs/SONGS.md). Without a card, the wand plays a built-in
   15-second recording.
3. **Upload the program:** [docs/BUILD_AND_UPLOAD.md](docs/BUILD_AND_UPLOAD.md). Use the Arduino IDE's Upload button, or:

       arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p <port> .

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
| `arduino-musicwand-cs335.ino` | Setup and main loop |
| `src/gesture/gesture.*` | Gesture detection. The thresholds are at the top of `gesture.cpp` |
| `src/audio/audio.*` | Song playback and effects. The effect settings are at the top of `audio.cpp` |
| `src/audio/bubbles.h` | Bubble sounds for the underwater effect |
| `src/audio/sd_source.*` | Reads songs from the microSD card |
| `src/audio/pcm_source.*`, `song_data.h` | The built-in recording, used when there is no card |
| `src/controls/controls.*` | Volume knob and song buttons |
| `src/speaker/speaker.*` | Sends the samples to the DAC |
| `docs/` | Wiring, songs, and upload guides |

**Only for testing, not needed for the wand:** `src/gesture/gesture_fake.cpp` (pretend gestures),
`src/audio/midi_*` (a MIDI tune) and `tools/listen.*` (the laptop as the speaker). They are off unless you
add a [build flag](docs/BUILD_AND_UPLOAD.md#test-flags-not-needed-for-the-wand).

## Known limits

- The sound is like a small radio: 8000 samples per second and a small speaker. Voices suffer the most, and some
  scratchiness remains, mainly at high volume.
- A quick series of flick ups can sometimes register a stray flick down. Leave a short pause between flicks.
- The gesture thresholds were set with recordings from two people. Vigorous movement that is not a gesture (walking,
  waving) was not tested systematically.

## Credits

The built-in recording is the start of Scott Joplin's "Maple Leaf Rag", played by the United States Air Force Band's
Strolling Strings (public domain,
[Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Maple_Leaf_Rag_-_Strolling_Strings_-_United_States_Air_Force_Band.mp3)).
