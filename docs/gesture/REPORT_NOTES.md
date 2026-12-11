# Report notes: engineering decisions, with evidence (Hari, gesture side)

Dated entries written as the work happens, so the written report can be drafted from them.
Each entry: problem -> what we measured -> options -> what we chose and why -> result -> what is still open.
(Short decisions also go in the table in PROJECT_LOG.md.)

---

## 2026-12-06 to 12-08: Gyroscope, not accelerometer, for gestures
- **Problem:** which sensor shows flicks and shakes reliably?
- **Measured:** 59 recordings, 2 people (Hari 52, Jack 7). The accelerometer hit its +-4 g limit ("clipped") on every
  flick and shake. The gyroscope (+-2000 deg/s range) peaked at 1678 deg/s on the hardest flick, so it never clipped.
- **Chose:** gyro. gy (up/down wrist rotation) for flicks, gz (side-to-side) for shakes.

## 2026-12-08: Threshold detector rules (first draft, tuned on Hari, tested on Jack)
- **Flick:** |gy| > 500 deg/s starts it; wait 200 ms; direction = sign of the biggest gy; must beat the biggest |gz|;
  dropped if a shake is forming; 500 ms cooldown.
- **Shake:** 4 alternating gz swings beyond +-250 deg/s within 600 ms; reported once per burst.
- **Why these numbers:** real flick peaks 630 to 1678 deg/s; non-gesture motion so far stayed under ~310 deg/s on gy.
  Any flick threshold from 400 to 650 gave the same results; 500 leaves margin on both sides.
- **Result (PC replay of all 59 recordings through the real gesture.cpp):** 59/59 files correct, every flick in the
  right direction, 12/12 shake files detected, 0 false triggers on 23 rest/other files.
- **Open:** "other" motion in the data is gentle; harder everyday motion and more people still to test.

## 2026-12-08: Kept the detector as gesture.cpp (not a .ino)
- An Arduino sketch is a folder; every .ino and .cpp file in it is compiled into one program.
- **Chose .cpp** because: (1) clear ownership (gesture side vs audio side, fewer git merge conflicts), (2) the
  shared header gesture.h is the contract between the two sides, (3) plain C++ lets the PC replay test compile the
  exact same file.

## 2026-12-08: First run on the real board
- Compiled with the real Arduino core and uploaded. The board starts and reads the gyro at **~98-99 samples/s**.
- Finding: the recordings showed only ~67 samples/s. So that slowdown came from the logger sketch (printing every
  line over USB), not from the sensor. The detector's time windows (200/500/600 ms) do not depend on the rate.

## 2026-12-08: Sped up the sensor read from 5.5 ms to 0.65 ms (needed for the wired speaker)
- **Problem:** gestureRead() is called once per 8 ms audio block. The agreed contract says it must take < 2 ms. With the
  wired speaker, the board sends one sample to the DAC every 125 us and each DAC write takes ~90 us, so only about
  2 ms per 8 ms block is left for everything else. Measured on the board: the slowest gestureRead() took **5.5 ms**.
  That would make the wired audio stutter.
- **Measured where the time went** (test sketch on the board, averages):
  | Read method | gyroscopeAvailable | readGyroscope | total |
  |---|---|---|---|
  | Library, default 100 kHz I2C | 1.10 ms | 4.22 ms | ~5.3 ms |
  | Library, 400 kHz I2C | 0.69 ms | 2.31 ms | ~3.0 ms |
  | Library, 1 MHz I2C | 0.69 ms | 2.32 ms | ~3.0 ms (no gain: 400 kHz is the chip's limit) |
  | Direct register read, 400 kHz | | | **0.44 ms avg, 0.63 ms max** |
- **Cause (from reading the library source):** the Bosch driver inside the library runs the BMI270 in "advanced power
  save" mode and therefore pauses 450 us after every register read. One readGyroscope() does several reads (power
  register, then accel+gyro block). The I2C bus also defaults to 100 kHz.
- **Options:** (a) only raise the bus to 400 kHz: one line, but ~3 ms, still over budget. (b) read the gyro registers
  directly (1 byte "is a sample ready?" + 6 bytes of gyro data) and keep the library for the sensor setup:
  ~0.5 ms. (c) change or fork the library: harder to share and explain.
- **Chose (b) + 400 kHz** (Hari, 12/8: wiring the speaker soon, stutter is a concern). About 40 lines in gesture.cpp,
  no shared files changed. Same axis directions and scale as the library, so the recordings and thresholds still apply.
- **Result:** on the board, slowest gestureRead() **0.65 ms** (was 5.5 ms), ~99 samples/s; values identical to the
  library's with the board at rest; PC replay still 59/59 correct.
- **Trade-off / open:** the direct read skips one small factory correction the library applies (it subtracts a
  share of gz from gy, "cross-axis sensitivity"). Its size on our board is being measured with imu_check.ino while
  moving. If it is more than ~30 deg/s at gz = 1000 deg/s, we add it back. Not yet measured with the full wired audio
  loop (audioRender and DAC write times still to measure).

## 2026-12-08: imu_check: the skipped cross-axis correction is small enough
- **Measured** with imu_check.ino while shaking and flicking (Hari): the fast read and the library's gy differ by at
  most ~17-18 deg/s when gz = 1000 deg/s (under 2% of the side-to-side speed).
- **Chose:** accept it, no correction added (Hari). It is far below the 500 deg/s flick threshold, and during a shake
  flicks are already blocked.

## 2026-12-08: First live gesture test on the board (Hari, gesture_test.py, log in data/live_tests/)
- **Result (Hari's impression):** decently accurate for a first try. Flicks with a pause between them and shakes work.
- **Issue found: stray FLICK DOWN inside a fast series of flick ups.** Example from the log, flicks ~0.72 s apart:
  up (gy +1051) at 262.92 s, then DOWN (gy -544) at 263.64 s, then up again. Also -717 and -912 in other series.
- **Likely cause (from the timestamps, not yet proven):** a flick is reported 200 ms after it starts, then 500 ms of
  cooldown. The stray down started ~20 ms after the cooldown ended, i.e. the wrist's swing back after a fast flick up
  outlasted the cooldown. In the recordings flicks were always >= 0.78 s apart, so the replay test never saw this.
- **Possible fixes (to decide):** (a) longer cooldown (simple, but slows fast repeated flicks); (b) end the cooldown
  only once the wrist has calmed down (|gy| below ~200 deg/s for a moment), so a swing back can never start a new
  flick; (c) after a flick, require a bigger peak for the opposite direction for a short time.
- **Open:** more trials, especially by other people (Dylan, others), and harder "other" motion.

## 2026-12-08: Tried "wait for the wrist to calm down" after a flick: rejected
- **Idea:** after the 500 ms cooldown, re-arm only once |gy| < 200 deg/s for 80 ms (max wait 1.5 s), so the swing
  back after a fast flick up cannot start a false flick down.
- **Result on the 59 recordings:** worse. 1 wrong file (a flick up turned into a flick down) and 2 real flick ups missed.
- **Why (replayed with event times):** at fast pacing the next real flick often starts ~80 ms *before* the cooldown
  ends. "Still moving" then blocks the real flick, and the detector re-arms in the short calm moment between that
  flick and its swing back, so the swing back becomes a false flick down: the exact error we wanted to remove.
  Lesson: "is the wrist moving?" cannot tell a new real flick from a swing back.
- **Also checked, a longer cooldown:** 600 ms -> 2 wrong files, 700 ms -> 3, 800 ms -> 7 (it misses real fast flicks).
- **Candidate instead (not yet approved):** for 1 s after a flick, a flick in the OPPOSITE direction must be at
  least 80% as strong as the previous one. Same direction is unaffected. On the recordings: 0 wrong (no change).
  On the live log it blocks all 3 stray downs (they were 52%, 68%, 73% of the preceding up). Downside: a deliberate
  quick up-then-down needs a down at least 80% as strong as the up (Hari's downs are usually stronger than his ups, so
  up->down is likely fine; quick down->up is the risky direction). The recordings have no alternating up/down
  sequences, so this downside is untested.
- **Decision (Hari, 12/8):** do not implement the opposite-direction rule for now. Keep the 500 ms cooldown.
  Next: record more data and test live with other people to see where it actually fails. Fallback if the stray
  flick down stays rare: tell users to flick firmly and leave a short pause between flicks.

## 12/9 - DAC write too slow for 8 kHz audio (measurement)
Evidence: `tools/sketches/dac_timing` on the board. Adafruit `setVoltage` ~190 us per sample, raw `Wire` 2-byte
write ~135 us; 8 kHz needs < 125 us including the rest of the loop. Raising the I2C clock to 1 MHz changed nothing,
so the cost is library overhead per transaction. Symptom: scratchy, broken-up sound after the amp was fixed.
Decision: pending (options: direct I2C hardware access, lower sample rate, PWM output).

## 12/10 - DAC driven through the I2C hardware directly (option A)
Problem: Wire library DAC writes ~190 us vs 125 us budget at 8 kHz. Options: direct hardware (keep DAC, 8 kHz),
lower sample rate (muffled), PWM output (rewire, drop DAC). Chosen by Hari: direct hardware, old code kept as
fallback (`-DDAC_USE_LIBRARY`, branch `backup-dac-library`). Design: hardware timer interrupt every 125 us starts
a 2-byte transfer from a ring buffer, so timing no longer depends on the main loop. Evidence: 0 missed samples in
20 s with the song and gesture detection running. Side checks before this: sine test 0 late samples; big vs small
swing sounded the same (no amp overload at mid knob); silent gaps (no power noise).

## 12/10 - Songs from a microSD card (design decisions)
Why: flash holds ~50 s of 8 kHz audio; the card holds hours and songs can change without re-uploading. It does not
improve quality (8 kHz is the DAC limit). Choices (Hari): plain WAV (PCM 16-bit mono 8 kHz) rather than MP3 (no
decoding on the board); Arduino SD library (simplest; switch to SdFat only if too slow); SONG1..9 with skipping of
bad files; fall back to the built-in song so the demo always has sound; opt-in build flag. Checked first: SPI uses
hardware block 2, so it cannot clash with the I2C blocks used by the DAC and gyro.
