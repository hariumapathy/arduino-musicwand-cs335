# Gesture side: start here

**12/11: branch `gesture-detection` is merged into `main`, and all work now happens on `main`.** The two tables
below are the history of what that branch added; file paths in them are from before the move into `src/`
(e.g. `gesture.cpp` is now `src/gesture/gesture.cpp`).

Owner: Hari (gesture detection). Reviewer before merging to `main`: Dylan (audio side).
This page is written for both people and coding agents: what this branch changes, what it relies on, what was
decided and why, and what to check before merging. Last updated 2026-12-08.

## What this branch changes

| Path | Change | Shared? |
|---|---|---|
| `gesture.cpp` | The real detector (was a placeholder) + fast gyro read + debug printing | Gesture side only |
| `docs/gesture/` | Documentation and decision history (this folder) | New |
| `tools/gesture_test.py` | PC tool: shows and logs detected gestures; guided hit/miss trials | New |
| `tools/record.py`, `view.py`, `wandplot.py` | Record raw IMU data to `data/*.csv` and plot it | New |
| `tools/simulate_detector.py` | Early Python prototype of the detector (superseded by `gesture.cpp` + host test) | New |
| `tools/host_test/` | Compiles the real `gesture.cpp` on a PC and replays every recording through it | New |
| `tools/sketches/imu_logger`, `imu_viewer`, `imu_check`, `dac_test` | Helper sketches (raw data logger, plotter view, fast-read check, DAC wiring check + beep) | New |
| `data/*.csv` | 59 raw IMU recordings (Hari 52, Jack 7); `data/live_tests/` = live detection logs | New |
| `docs/hardware/` | Hardware guide, parts list, wiring + code architecture diagrams. Wired 12/8: DAC found, no sound yet (amp solder joints suspected) | New, shared with audio side |
| `docs/audio/EFFECT_OPTIONS.md` | Menu of possible audio effects + gesture mappings (proposal only, no code) | New, for Dylan |
| `README.md` | Pointer lines + a "What every file is" map (additions only) | Small |
| `CLAUDE.md`, `docs/claude_context/` | Agent instructions + project background (moved in from Hari's local folder 12/9) | New, shared |
| `docs/hardware/photos/`, `data/*.png` | Build photos; one plot per recording | New |
| `tools/README.md`, `data/README.md` | What each tool/sketch does; recording names, labels and columns | New |

**Changed in the shared `.ino` (12/8, needs Dylan's review):** gesture names also print in the wired build (`SPEAKER_OUTPUT=2`), only while a Serial Monitor is open.
**Not changed:** `gesture.h`, `audio.h`, `audio.cpp`, `speaker.*`, `gesture_fake.cpp`, song files.
So merging should not conflict with audio work unless someone else edited `gesture.cpp` or `README.md`.

Arduino only compiles the sketch's top folder (and `src/`), so `tools/sketches/*` are NOT built into the wand
program. Each is its own sketch: open its `.ino` separately.

## What `gesture.cpp` relies on (the contract, check these on merge)

- `gesture.h` (12/11): `enum class Gesture {None, FlickUp, FlickDown, Shake, ShakeEnd}`, `GestureEvent{type, durationMs}`
  (no `strength` yet), `gestureBegin()`, `gestureRead()`. `Shake` = a shake started; `ShakeEnd` = it is over
  (0.5 s without swings), `durationMs` = first swing to last swing. If `gesture.h` changes, `gesture.cpp` must follow.
- `gestureRead()` is called about every 8 ms from `loop()`, never blocks, reports each gesture once. Measured on
  the board: **slowest call 0.65 ms** (contract: < 2 ms).
- The IMU sits on the internal I2C bus `Wire1`. `gestureBegin()` calls `IMU.begin()` and then sets **`Wire1` to
  400 kHz**. The DAC (MCP4725) is on the other bus, `Wire` (pins A4/A5), so they do not interfere.
  If audio code ever uses `Wire1`, or calls `IMU.gyroscopeAvailable()` / `IMU.accelerationAvailable()`, tell the
  gesture side: the fast read uses the same sensor "data ready" flags (reading them clears them).
- `speaker.h`'s `SPEAKER_OUTPUT` / `SPEAKER_NONE`: debug text is printed only with
  `-DSPEAKER_OUTPUT=3 -DGESTURE_DEBUG` (never while audio streams over USB).
- `-DFAKE_GESTURES` still switches the whole file off in favour of `gesture_fake.cpp`.

## How it works (one paragraph)

Gyro only (the accelerometer clips at +-4 g on flicks). gy = up/down wrist rotation, gz = side to side.
**Flick:** |gy| > 500 dps starts it; after 200 ms the sign of the biggest gy gives up/down; it must beat the biggest
|gz| and no shake may be forming; then 500 ms cooldown. **Shake:** 4 alternating gz swings beyond +-250 dps within
600 ms; reported once per burst, plus `ShakeEnd` with its length once 500 ms pass without swings (12/11). All numbers are in the `cfg` block at the top of `gesture.cpp`.
Details: `DETECTOR_EXPLAINED.md` (short), `GESTURE_CODE_WALKTHROUGH.md` (every line), `GESTURE_NOTES.md` (data).

## Decisions so far (dated history with evidence: `REPORT_NOTES.md`; full log: `PROJECT_LOG.md`)

| Date | Decision |
|---|---|
| 12/6 | Onboard IMU; board held with USB connector toward the body (axes depend on this grip) |
| 12/6 | Gestures: flick up, flick down, shake (side to side only). Gyro for flicks. Flick waits ~200 ms. No button yet |
| 12/8 | Detector rules and numbers above (first draft, tuned on Hari, tested on Jack's recordings) |
| 12/8 | Detector stays in `gesture.cpp` (clear ownership, PC replay test) |
| 12/8 | Gyro read directly over I2C at 400 kHz, library only for setup: 5.5 ms -> 0.65 ms per call |
| 12/8 | Skipped library cross-axis correction accepted (measured <= ~18 dps at gz = 1000) |
| 12/8 | Stray flick down: no fix yet; gather data first ("wait for calm" tried and rejected) |
| 12/8 | Work lives on `gesture-detection` until Hari and Dylan review and merge (dropped 12/11: no branch is gated; `main` is already merged) |

## Test status (2026-12-08)

- PC replay of all 59 recordings through the real `gesture.cpp`: 59/59 files correct, 0 false triggers on rest/other.
- Compiles: debug, laptop-speaker, wired-DAC (`-DSPEAKER_OUTPUT=2`) and fake-gesture builds (mbed_nano 4.6.0,
  Arduino_BMI270_BMM150 1.2.4).
- Real board: ~99 gyro samples/s, slowest gestureRead 0.65 ms. First live test by Hari: decent for a first try.
- **Known issue:** in a fast series of flick ups (~0.7 s apart) a stray flick down sometimes appears (likely the
  wrist's swing back after the cooldown). Two fixes were tried/measured and not adopted (see `REPORT_NOTES.md`).
  Plan: more data and live tests with other people first; fallback = tell users to flick firmly with short pauses.
- Sound hardware (12/8 night): `dac_test` finds the DAC at 0x62, but the speaker is silent. Wiring rows all checked
  from photos; the amp's Gnd/A- header pins and the screw terminal look unsoldered. Re-solder planned Wed 12/9.
- Not yet tested: other people live, hard "other" motion (walking, waving, twisting), the full loop with the wired
  DAC + speaker (audioRender and DAC write times unmeasured).

## Commands (Windows PowerShell, from the repo folder)

    $cli = "$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"   # or plain arduino-cli if installed
    & $cli compile --upload -b arduino:mbed_nano:nano33ble -p COM6 --build-property "compiler.cpp.extra_flags=-DSPEAKER_OUTPUT=3 -DGESTURE_DEBUG" .
    python tools/gesture_test.py --person <name> --guided        # pip install pyserial
    sh tools/host_test/run_host_test.sh src/gesture data                    # PC replay test; needs g++ (WSL/macOS/Linux)

Run the replay test after any change to `gesture.cpp` thresholds. Expected last line: `files with a wrong result: 0`.

## Before merging to main (checklist; 12/11: `gesture-detection` is already in `main`, kept as a sanity list)

1. `git diff main...gesture-detection -- gesture.h audio.h arduino-musicwand-cs335.ino` shows only the `.ino` printing change above, and Dylan has agreed to it.
2. If `main` changed `gesture.h` meanwhile, update `gesture.cpp` to match and re-run the replay test.
3. Default build (laptop speaker) and `-DSPEAKER_OUTPUT=2` build both compile.
4. Replay test: 0 wrong files.
5. Both people have tried the gestures live at least once.
