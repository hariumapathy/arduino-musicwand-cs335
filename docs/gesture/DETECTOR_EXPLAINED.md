# How the detector (gesture.cpp) works - for beginners

## The one-minute picture
The board's gyroscope tells us how fast the wand is turning, 3 numbers (gx, gy, gz) in degrees per second.
We only use two:
- **gy** = turning up/down (wrist flick). Positive peak = flick up, negative peak = flick down.
- **gz** = turning side to side (shake).
Every ~8 ms the main program calls `gestureRead()`. If the sensor has a new reading, we hand it to `process()`.
Almost always the answer is "None". A gesture is reported once, when we are confident.

## Flick up / down (a tiny state machine)
1. WAITING: nothing happening. If |gy| goes past 500 deg/s -> go to 2.
2. CONFIRMING (200 ms): keep watching. Remember the biggest gy (with its sign) and the biggest |gz|.
3. After 200 ms decide. Report a flick only if:
   - up/down turning beat side-to-side turning (otherwise it looks like a shake), and
   - a shake is not already forming (3+ alternating side-to-side swings).
   Direction = sign of the biggest gy. Why the *biggest*: after a flick your hand swings back, which gives a smaller
   opposite peak; the biggest one is the real flick.
4. COOLDOWN (500 ms): ignore everything so the swing-back is not read as a second flick.

## Shake
Each time gz goes beyond +-250 deg/s and comes back, that is one "swing" (its direction is remembered).
A shake = 4 swings in a row that alternate (left, right, left, right) within 600 ms. When that happens we report
Shake ONCE and stay quiet until the shaking has been absent for 500 ms. This waiting is what makes it confident:
one big wobble or a flick is never enough.

## Where the numbers are
All thresholds are in the `cfg` block at the top of gesture.cpp (plain constants). To change a number, edit it,
upload, and re-run the PC test: `sh tools/host_test/run_host_test.sh src/gesture data`.
Measured on 2 people only; "other" motion in the data is still gentle, so false triggers from hard everyday motion
(walking, waving, twisting) are NOT yet ruled out.

## Timing
`gestureRead()` takes at most one sample per call and does a few dozen comparisons. Since 12/8 the gyro is read
directly over I2C at 400 kHz (the library is only used to start the sensor): measured on the board, slowest call
0.65 ms, ~99 samples/s. (With the library's read it was 5.5 ms, too slow for the wired speaker.) The debug build
prints the slowest call every 5 s.

## How hard are the next features?
- **Strength (soft vs strong flick): easy.** The peak gy is already measured (it is printed in debug mode). Map it to
  0..1 (e.g. 500 -> 0, 1700 -> 1). The only hard part is the contract: `gesture.h` has a commented-out `strength`
  field. Turning it on touches the shared files (`gesture.h`, the `.ino`, `gesture_fake.cpp`) so Dylan must agree,
  and the audio side must decide what strength does.
- **Button: easy (about 15 lines + two wires).** Wire a push button between a free pin and GND (not A4/A5, those are
  the DAC), `pinMode(pin, INPUT_PULLUP)` (pressed = LOW), debounce ~30 ms. The hook is already in gesture.cpp:
  `gestureEnabled()` (returns true now). Hold-to-gesture = return "button held". Catches: pressing a button jolts the
  board, so ignore the first ~150 ms after a press and reset any half-finished flick on release. Other uses (button
  switches effect mode) need a contract change.
- **Tilt: medium.** Tilt = which way gravity points, from the accelerometer (needs a second I2C read and smoothing).
  Rules: only trust it when the gyro is quiet (not mid-flick), and require it to hold ~300 ms. Two design choices
  that need approval: (a) tilt as an event (new enum values TiltLeft/TiltRight -> shared-file change) or (b) as a
  continuous value like a volume knob (new field/function in the contract). We also have no tilt recordings or axis map
  yet, and the axes depend on how the board is held (currently USB connector toward the body).
- **Calibration (adapt to each person): easy to start.** Make a few `cfg` numbers variables and set them from a "flick
  three times" step at startup. Better after more people's data show how much people differ.
