# Gesture code walkthrough (line by line)

Written 12/8 for Hari (and Dylan). Covers `gesture.cpp` plus the code around it:
`gesture.h`, the `.ino`, the build flags, and `tools/gesture_test.py`.
For the *why* behind the numbers see `GESTURE_NOTES.md`; for the short picture see `DETECTOR_EXPLAINED.md`.

---

## 0. ".cpp files on an Arduino? I thought it had to be .ino"

An Arduino **sketch is a folder**, not a file. The folder name must match one `.ino` file inside it
(the repo folder `arduino-musicwand-cs335/` holds `arduino-musicwand-cs335.ino`). When you compile, the Arduino tools:

1. Take the `.ino` file, add `#include <Arduino.h>` at the top and auto-write declarations for its functions.
   After that it is just C++. (`.ino` is "C++ with a few conveniences added for you".)
2. Compile **every** `.cpp` file in the same folder as ordinary C++, and link them all into one program.
3. `.h` files are "headers": promises like "a function called `gestureRead()` exists and returns a `GestureEvent`".
   A `.cpp` file includes a header to use what another file provides.

So the repo already is one sketch: `setup()` and `loop()` live in the `.ino`, and the gesture code lives in
`gesture.cpp`. They talk only through the promises in `gesture.h`. That split is what lets you and Dylan edit
different files without stepping on each other.

**Could the detector be a `.ino` file?** Yes. You could rename `gesture.cpp` to `gesture.ino` and it would still
compile, because extra `.ino` files are glued onto the main one. But there is no benefit, and you would lose
two things: the clear "your file / Dylan's file" boundary, and the PC replay test (`tools/host_test`), which compiles
`gesture.cpp` as plain C++. **Recommendation: keep `gesture.cpp`.** No separate test sketch is needed either: the
team sketch built with two flags (below) prints every gesture.

The only difference you must remember in a `.cpp` file: write `#include <Arduino.h>` yourself if you use
Arduino functions such as `millis()` or `Serial` (the `.ino` gets it automatically).

---

## 1. How it all fits together at run time

```
loop() in the .ino, about every 8 ms:
   gestureRead()            <- gesture.cpp: maybe read one gyro sample, run the detector
     -> returns None / FlickUp / FlickDown / Shake
   if not None: audioOnGesture(event)   <- Dylan's side changes the sound
                (and, in the debug build, the .ino prints "flick up" etc.)
   audioRender(block)       <- compute the next 8 ms of audio
   speakerWrite(block)      <- send it out (and wait so audio stays real-time)
```

The `.ino`, `gesture.h` and `audio.h` are **shared files**: both sides depend on them, so a change there affects Dylan's code too.
`gesture.cpp` is yours.

---

## 2. `gesture.h` (the contract, shared)

```cpp
enum class Gesture { None, FlickUp, FlickDown, Shake };
```
A list of named values. A variable of type `Gesture` can only be one of these four. `None` means "nothing happened".
The order matters: the `.ino` turns the value into a number to look up a name ("flick up").

```cpp
struct GestureEvent { Gesture type; /* float strength; */ };
```
A small box holding the result. Today it only has `type`. `strength` is reserved for the stretch goal.

```cpp
bool gestureBegin();       // call once at startup; false if the sensor failed
GestureEvent gestureRead(); // call every ~8 ms; quick; reports each gesture once
```

---

## 3. `gesture.cpp`, top to bottom

### 3.1 Includes and the debug switch

```cpp
#include "gesture.h"
#ifndef FAKE_GESTURES
```
`#ifndef X` = "only compile the following if X is NOT defined". When you build with `-DFAKE_GESTURES`,
`gesture_fake.cpp` provides fake gestures instead, so the real detector must vanish. The matching `#endif` is
the very last line of the file.

```cpp
#include <Arduino.h>               // millis(), micros(), Serial
#include <Arduino_BMI270_BMM150.h> // the IMU library: gives us the object called IMU
#include <Wire.h>                  // I2C bus (Wire1 = the internal bus the sensor sits on); not in the PC test
#include <math.h>                  // fabsf() = absolute value of a float
#include <stdint.h>                // uint32_t (whole number 0..4 billion), int8_t (-128..127)
```

```cpp
#if defined(GESTURE_DEBUG)
#include "speaker.h"
#if SPEAKER_OUTPUT == SPEAKER_NONE
#define GDBG 1
#endif
#endif
```
Turns debug printing on (`GDBG`) only when **both** are true: you asked for it (`-DGESTURE_DEBUG`) **and**
the USB cable is not carrying audio (`-DSPEAKER_OUTPUT=3`). In the laptop-speaker mode, any text would be
played as noise, so debug printing is impossible there.

### 3.2 The tuning numbers (`namespace cfg`)

A `namespace` is just a labelled box for names. You write `cfg::FLICK_START_DPS`. `const` means "never changes
while running". dps = degrees per second.

| Name | Value | Meaning |
|---|---|---|
| `FLICK_START_DPS` | 500 | A flick starts when \|gy\| passes this. Real flicks: 630 to 1678. Non-gestures so far: under 310. |
| `FLICK_CONFIRM_MS` | 200 | After the start, keep watching 200 ms before deciding (your "accuracy over speed" decision). |
| `FLICK_COOLDOWN_MS` | 500 | After deciding, ignore everything for 500 ms, so the hand swinging back is not a second flick. |
| `FLICK_GY_OVER_GZ` | 1.0 | Up/down turning must beat side-to-side turning, or it is not a flick. |
| `SHAKE_SWING_DPS` | 250 | A side-to-side "swing" counts when \|gz\| passes this. |
| `SHAKE_SWINGS_NEEDED` | 4 | Number of alternating swings (L, R, L, R) needed for a shake... |
| `SHAKE_WINDOW_MS` | 600 | ...inside this time window. |
| `SHAKE_END_QUIET_MS` | 500 | A shake burst is over after 500 ms without the pattern. |
| `SHAKE_COOLDOWN_MS` | 300 | After a burst ends, ignore everything for 300 ms. |
| `SHAKE_FORMING_SWINGS` | 3 | If 3 alternating swings are already there, a pending flick is dropped (a shake is coming). |

### 3.3 Remembering swings (the shake helper)

```cpp
namespace {
```
An *unnamed* namespace means "private to this file". Dylan's files cannot see or clash with these names.

```cpp
const int MAX_SWINGS = 8;
struct Swing { uint32_t t; int8_t dir; };
Swing swings[MAX_SWINGS];
int swingCount = 0;
```
A tiny memory of the last 8 swings: when each happened (`t`, in ms) and which way (`dir` = +1 or -1).
`swingCount` = how many slots are filled. Index 0 is the oldest.

```cpp
int runDir = 0; uint32_t runPeakT = 0; float runPeakAbs = 0;
```
The swing happening *right now*: its direction (0 = no swing), and when its biggest point was and how big.

```cpp
void addSwing(uint32_t t, int dir) {
  if (swingCount == MAX_SWINGS) {             // memory full?
    for (int i = 1; i < MAX_SWINGS; i++) swings[i - 1] = swings[i];  // shift all left, dropping the oldest
    swingCount--;
  }
  swings[swingCount++] = {t, (int8_t)dir};    // store at the end, then count it
}
```

```cpp
void trackGz(uint32_t now, float gz) {
  int dir = 0;
  if (gz > 250) dir = 1; else if (gz < -250) dir = -1;   // which side are we on right now? (0 = in the middle)
  if (dir != runDir) {                                   // changed side: the previous swing has ended
    if (runDir != 0) addSwing(runPeakT, runDir);         //   if there was one, remember it
    runDir = dir; runPeakAbs = 0;                        //   start tracking the new one
  }
  if (dir != 0 && fabsf(gz) >= runPeakAbs) {             // inside a swing: is this its biggest point so far?
    runPeakAbs = fabsf(gz); runPeakT = now;
  }
}
```
Picture gz as a wave. Every time the wave goes above +250 and comes back, or below -250 and comes back, that is
one swing, stamped with the time of its tip.

```cpp
int alternatingSwings(uint32_t now, uint32_t windowMs) {
  int count = 0, last = 0;
  for (int i = 0; i < swingCount; i++) {
    if (now - swings[i].t <= windowMs) {         // only swings in the last 600 ms
      if (swings[i].dir != last) count++;        // count it only if it flipped direction
      last = swings[i].dir;
    }
  }
  return count;
}
```
Answers "how many back-and-forth swings in the last 600 ms?". Two swings the same way in a row count once.

### 3.4 Detector state (what it remembers between samples)

```cpp
bool flickPending = false;  // are we in the 200 ms "watching" period of a possible flick?
uint32_t flickStartT = 0;   // when it started
float flickBestGy = 0;      // biggest gy seen so far, WITH its sign (+ = up, - = down)
float flickBestGz = 0;      // biggest |gz| seen so far (to compare against)
bool shaking = false;       // inside a shake burst that was already reported
uint32_t lastShakePatternT = 0; // last time the shake pattern was present
uint32_t quietUntil = 0;    // cooldown: detect nothing before this time
```

```cpp
bool timeBefore(uint32_t now, uint32_t t) { return (int32_t)(now - t) < 0; }
```
"Is `now` earlier than `t`?" written in a way that still works when `millis()` wraps around to 0 (after 49 days).

```cpp
bool gestureEnabled() { return true; }
```
A hook for a future hold-to-gesture button. Today it always says yes.

```cpp
const char *note = nullptr; float noteGy = 0, noteGz = 0;
```
A short sentence about the latest decision ("FLICK UP", "flick ignored: ..."), plus the peak numbers. Only printed in
the debug build. Costs almost nothing otherwise.

### 3.5 `process()`: the brain, called once per gyro sample

```cpp
Gesture process(uint32_t now, float gy, float gz) {
  trackGz(now, gz);                                    // 1. update the swing memory
  bool shakePattern = alternatingSwings(now, 600) >= 4;
  Gesture out = Gesture::None;                         // default answer: nothing
```

**Shake part**
```cpp
  if (shakePattern) {
    flickPending = false;            // whatever flick we were watching was really part of a shake
    lastShakePatternT = now;
    if (!shaking) {                  // first time in this burst?
      shaking = true;
      out = Gesture::Shake;          // report Shake ONCE
      note = "SHAKE ...";
    }
  }
  if (shaking && now - lastShakePatternT > 500) {      // pattern gone for 500 ms: burst over
    shaking = false;
    quietUntil = now + 300;                            // short cooldown
    note = "shake burst over";
  }
  if (shaking || timeBefore(now, quietUntil)) return out;  // during a shake or a cooldown: no flicks
```

**Flick part**
```cpp
  if (!flickPending) {
    if (fabsf(gy) > 500) {                 // big up/down turn: maybe a flick. Start watching.
      flickPending = true; flickStartT = now;
      flickBestGy = gy; flickBestGz = fabsf(gz);
    }
  } else {
    if (fabsf(gy) > fabsf(flickBestGy)) flickBestGy = gy;   // keep the biggest gy (and its sign)
    if (fabsf(gz) > flickBestGz) flickBestGz = fabsf(gz);   // keep the biggest side-to-side turn
    if (now - flickStartT >= 200) {                          // watched long enough: decide
      flickPending = false;
      quietUntil = now + 500;                                // cooldown whether or not we report
      bool upDownDominates = fabsf(flickBestGy) > 1.0 * flickBestGz;
      bool shakeForming = alternatingSwings(now, 600) >= 3;
      if (upDownDominates && !shakeForming)
        out = flickBestGy > 0 ? Gesture::FlickUp : Gesture::FlickDown;  // direction = sign of biggest gy
      else
        note = "flick ignored: ...";                         // say why (debug only)
    }
  }
  return out;
}
```
`a ? b : c` means "if a then b else c".
Why the *biggest* gy decides the direction: after a flick your hand swings back, giving a smaller peak in the
opposite direction. The biggest peak in the 200 ms is the real flick.

### 3.6 Debug printing (`#if GDBG` ... `#endif`)

Only compiled in the debug build. `debugPrint()` runs at the end of every `gestureRead()`:
- Keeps the slowest `gestureRead()` time and counts gyro samples.
- When a serial monitor connects (`Serial` turns true), prints the settings, so every log says which numbers were used.
- If nobody is listening, prints nothing (so it can never get stuck waiting on USB).
- If `note` is set, prints e.g. `[gesture] t=12345 ms  FLICK UP  (biggest gy 1023.00, biggest |gz| 120.00 dps)`.
- Every 5 s prints `status: slowest gestureRead ... us, gyro samples/s ...`.

### 3.7 The fast gyro read (added 12/8, see REPORT_NOTES.md for why)

**Library vs. "reading directly".** The sensor (BMI270) is its own little chip on the board. The Arduino CPU talks to
it over **I2C**, a 2-wire bus (on this board the internal one is called `Wire1`). The chip exposes numbered memory
slots called **registers**: e.g. register `0x12`-`0x17` always holds the newest gyro sample (6 bytes), and register
`0x1D` has a bit that says "a new sample is ready".

The IMU library is a convenience layer on top of that. It does two jobs:
1. **Setup (`IMU.begin()`)**: hard. It uploads an 8 KB configuration file into the chip, sets 100 samples/s and the
   +-2000 dps range. **We still use the library for this.**
2. **Reading (`IMU.gyroscopeAvailable()` + `IMU.readGyroscope()`)**: it calls Bosch's general-purpose driver, which
   makes 3 separate register reads, reads accel + gyro together, and **waits 450 us after each read** (a safety pause
   meant for the chip's low-power mode). At the default 100 kHz bus speed that is ~5.3 ms in total.

"Reading directly" = for job 2 only, we skip the layer and ask the chip for exactly what we need, using the same
`Wire1` bus the library uses: 1 byte ("new sample?") then 6 bytes (the gyro sample), at 400 kHz. ~0.5 ms.

```cpp
const uint8_t BMI270_ADDR = 0x68;   // the sensor's address on the bus (each chip on a bus has one)
const uint8_t REG_INT_STATUS_1 = 0x1D, REG_GYRO_DATA = 0x12, GYRO_READY_BIT = 0x40;
const float RAW_PER_DPS = 16.384f;  // the chip sends whole numbers -32768..32767 for -2000..+2000 dps
```

```cpp
bool readRegisters(uint8_t reg, uint8_t *out, uint8_t count) {
  Wire1.beginTransmission(BMI270_ADDR);                     // address the sensor
  Wire1.write(reg);                                         // say which register we want
  if (Wire1.endTransmission(false) != 0) return false;      // send that; false = keep the bus, a read follows
  if (Wire1.requestFrom(BMI270_ADDR, count) != count) return false;  // ask for `count` bytes back
  for (uint8_t i = 0; i < count; i++) out[i] = Wire1.read();         // copy them out
  return true;
}
```

```cpp
bool readGyroFast(float &gx, float &gy, float &gz) {
  uint8_t status;
  if (!readRegisters(0x1D, &status, 1)) return false;   // read the "what's new" byte
  if (!(status & 0x40)) return false;                   // & 0x40 picks out the gyro-ready bit; 0 = nothing new
  uint8_t b[6];
  if (!readRegisters(0x12, b, 6)) return false;         // read x, y, z (2 bytes each)
  int16_t rawX = (int16_t)(b[0] | (b[1] << 8));         // high byte shifted left 8 places + low byte = one number
  ...
  gx = -rawY / 16.384f;  gy = -rawX / 16.384f;  gz = rawZ / 16.384f;
  return true;
}
```
`float &gx` means "write the answer into the caller's variable". The swapped/negated axes copy exactly what the
library does on the Nano 33 BLE (the chip is mounted rotated on the board). That matters: the recordings and all
thresholds were made with the library's directions. Reading the "ready" byte also resets it, so each sample is
used once.

What we skip: the library also subtracts a tiny factory correction ("cross-axis sensitivity": a small share of gz
from gy). Its size on our board is measured with `tools/sketches/imu_check/imu_check.ino` (see section 8).

```cpp
bool startSensor() {
  if (!IMU.begin()) return false;  // library does the hard setup
  Wire1.setClock(400000);          // then speed the bus up from 100 kHz to 400 kHz (all onboard sensors allow it)
  return true;
}
```

```cpp
#ifndef REPLAY_BUILD ... #else ... #endif
```
The PC replay test has no I2C bus, so when it compiles this file (it defines `REPLAY_BUILD`), `readGyroFast()`
and `startSensor()` simply use the stand-in IMU that serves recorded data.

### 3.8 `gestureBegin()` and `gestureRead()`

```cpp
bool gestureBegin() {
  swingCount = 0; runDir = 0; ...   // forget everything (also needed by the PC replay test)
  return startSensor();             // start the sensor; false if it is not answering
}
```

```cpp
GestureEvent gestureRead() {
  uint32_t t0 = micros();                 // (debug) start the stopwatch
  GestureEvent event = {Gesture::None};
  bool gotSample = false;
  float gx, gy, gz;
  if (readGyroFast(gx, gy, gz)) {         // a NEW reading? (about 99 per second) then it is in gx, gy, gz
    gotSample = true;
    if (gestureEnabled()) event.type = process(millis(), gy, gz);
  }
  debugPrint(micros() - t0, gotSample);   // (debug) time measured BEFORE printing
  return event;
}
```
We take at most one sample per call and never wait, so the audio loop is never held up for long.
`gx` (roll around the wand's long axis) is read but not used yet.

---

## 4. The `.ino` (shared, unchanged)

```cpp
void setup() { speakerBegin(); audioBegin(); sensorOk = gestureBegin(); }
void loop() {
  GestureEvent event = {Gesture::None};
  if (sensorOk) event = gestureRead();
  if (event.type != Gesture::None) {
    audioOnGesture(event);
    #if SPEAKER_OUTPUT == SPEAKER_NONE
    Serial.println(names[(int)event.type]);   // prints "flick up", "flick down" or "shake"
    #endif
  }
  ... prints "sensor failed to start" once a second if gestureBegin() failed ...
  audioRender(block); speakerWrite(block);     // still runs in the debug build, so timing is realistic
}
```
In `SPEAKER_NONE` mode `speakerWrite()` makes no sound but still waits so each loop takes 8 ms, like the real thing.

---

## 5. Build flags (no file editing needed)

`--build-property "compiler.cpp.extra_flags=-DSPEAKER_OUTPUT=3 -DGESTURE_DEBUG"`
- `-DNAME` defines NAME for the whole build. `-DSPEAKER_OUTPUT=3` = `SPEAKER_NONE`: no audio over USB, so text can be printed.
- `-DGESTURE_DEBUG` turns on the `[gesture]` lines.

---

## 6. `tools/gesture_test.py` (PC side)

- Finds the board's port (or use `--port COM6`) and reads its text lines.
- Writes **every** line, with the PC time in front, to `logs/<person>_<date>_<time>.txt`.
- Lines that are exactly `flick up` / `flick down` / `shake` (printed by the `.ino`) count as detected gestures.
  Each one becomes a row in `logs/..._events.csv`, together with the `[gesture]` detail line (peak numbers).
- **Free mode** (default): prints until Ctrl+C, then shows totals.
- **Guided mode** (`--guided`): you type what you will do (e.g. `flick_up`, 5 times), it counts down, listens for
  10 s, then says "detected 5 of 5 flick_up, wrong gestures 0". For `rest` / `other`, anything detected is a false
  trigger. A summary table prints at the end. These are the numbers for the report.

---

## 7. What is tested and what is not (12/8)

- Tested: compiles with the real Arduino core (debug, laptop-speaker, wired-DAC and fake-gesture builds). Uploaded
  to the real board (COM6): it starts, prints its settings, reads ~99 gyro samples/s, **slowest gestureRead 0.65 ms**
  (was 5.5 ms before the fast read). PC replay of all 59 recordings: 0 wrong.
- **Not yet tested: real gestures performed live on the board**, and the cross-axis check while moving (section 8).
- Not yet tested: the whole loop with the wired DAC + speaker (parts not wired). The gesture side is now well inside
  its 2 ms budget; audioRender() time and the DAC write time are still unmeasured.

---

## 8. How to test on the board (Windows PowerShell)

The Arduino IDE already contains arduino-cli; it is just not on PATH. Save its location once per PowerShell window:

    $cli = "$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"

1. Plug the board in, close the Arduino IDE's Serial Monitor, find the port (it was COM6 on 12/8):

       & $cli board list

2. Upload the gesture-debug build (run all commands from the repo folder):

       & $cli compile --upload -b arduino:mbed_nano:nano33ble -p COM6 --build-property "compiler.cpp.extra_flags=-DSPEAKER_OUTPUT=3 -DGESTURE_DEBUG" .

3. (Once) check the fast read against the library while moving: open `tools/sketches/imu_check/imu_check.ino` in the Arduino IDE,
   Upload, open the Serial Monitor (115200), shake and flick for 10 s after GO, and note the printed
   "correction factor". Then re-upload the team sketch (step 2). (Done 12/8 by Hari: at most ~17-18 dps at
   gz = 1000, accepted. Only re-run if the board or the IMU library changes.)

4. Watch + log gestures (hold the board USB-toward-you, like the recordings):

       python tools/gesture_test.py --person Hari --guided

   Suggested trials: flick_up 10, flick_down 10, shake 5 (separate bursts), rest, other (walk, wave, twist,
   pick up / put down). Logs land in `logs/`.
