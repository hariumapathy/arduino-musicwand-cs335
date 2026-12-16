# Music Wand project log (CS335)

> The project log (the only copy since 12/9). Entries before 12/9 were written in Hari's old local folder:
> `firmware_drafts/`, `imu_*` sketches and `logs/` there correspond to `gesture.cpp`, `tools/sketches/` and
> `data/live_tests/` in this repo.

Team: Hari Umapathy (gestures), Dylan Sommer (sound and hardware, to confirm with Dylan).
Demo: Thu 12/17/2026. Written report due later that week.
Shared doc (parts, plan, decisions): https://claude.ai/artifact/LmHzDyMvvayX2FQ5H9t3C4

## Decisions made

| Date | Decision | Why |
|---|---|---|
| 12/6 | Use the board's built-in IMU for now (layout P1). | Simplest mental model. Revisit only if the layout gets in the way. |
| 12/6 | Make sound on the device: MCP4725 DAC, then a PAM8302 mono amp, then an 8 ohm speaker. | Answers the professor's comment that the laptop made the board look like an input device. |
| 12/6 | Keep the DFPlayer Mini as an optional fallback. Choose the sound path at the Wed 12/9 checkpoint. | The DFPlayer can only do volume, 6 EQ presets and track control, so it is a remote control, not a sound engine. |
| 12/6 | Lean toward one board for gestures plus audio. Test at the Wed 12/9 checkpoint. | The arithmetic says the processor has room. The risk is audio timing, not speed. |
| 12/6 | Minimum gestures: flick up, flick down, shake/wiggle. Stretch: tilt, then soft versus strong strength. | Hari's call. |
| 12/6 | Development setup: board on a small breadboard, held with the USB connector facing the body. | Hari's call, subject to change. If the setup changes, redo the axis map. |
| 12/6 | Shake is side to side only. | Does not collide with flick up and flick down. |
| 12/6 | Flick up and down are detected with the gyroscope (wrist rotation). The accelerometer stays available. | A flick is mostly a wrist rotation. Confirm with the plots. |
| 12/6 | A flick waits about 200 ms before firing, to rule out a shake. Accuracy over speed. | Hari's call. |
| 12/6 | No hold-to-gesture button for the proof of concept. Reconsider soon. | Keeps the first version simple. |
| 12/8 | Detector stays in `gesture.cpp` (not a .ino). | Clear ownership, shared contract `gesture.h`, PC replay test compiles the same file. |
| 12/8 | Read the gyro directly over I2C at 400 kHz; library only starts the sensor. | Library read took 5.5 ms per call, wired audio needs < 2 ms. Now 0.65 ms. Details in REPORT_NOTES.md. |
| 12/8 | Accept the fast read without the cross-axis correction. | imu_check: at most ~17-18 dps difference at gz = 1000 dps. |
| 12/8 | Stray flick down after fast flick ups: no fix yet. "Wait for calm" tried and rejected (worse on recordings); opposite-direction rule not adopted. Gather more data / live tests with others first; fallback = instruct users to flick firmly with short pauses. | Evidence in REPORT_NOTES.md. |
| 12/8 | Gesture work lives on branch `gesture-detection` until Hari and Dylan review and merge. | Hari's call. |

## Open decisions (see GESTURE_NOTES.md)

- What each gesture does to the sound.
- Tilt (stretch) and soft versus strong strength (stretch).
- The actual threshold numbers. They come from the plots and recorded trials.
- Whether to add a hold-to-gesture button, and a quick calibration step, later.

## Log

### 12/4
- Read the proposal and the professor's feedback. Professor wants the project self-contained: IMU on the wand, board on the forearm, sound generated on the board.
- Built the shared doc: concepts, gesture options, sound options, parts, plan 12/4 to 12/17, decisions.

### 12/6
- Cleared up: real-time effects are possible in principle. They were ruled out for schedule and risk, not because they are impossible.
- Learned the kit has an Arduino Nano 33 BLE Sense Rev2 and an MCP4725 DAC.
- Explained the DFPlayer Mini and the DAC path. Chose speaker and amp to order (see PARTS_LIST.md).
- Wrote the first IMU sketch: imu_viewer/imu_viewer.ino (not yet run on hardware).
- Hari chose the gesture setup (see the decisions table above).
- Discussed whether thresholds tuned by one person work for others. Plan: record several people, tune on one, test on the others, keep margin, and give the user instant sound feedback. Details in GESTURE_NOTES.md.
- The Arduino Serial Plotter cannot scroll, so wrote a recorder: imu_logger sketch plus tools/record.py and tools/view.py (see HOW_TO_RECORD.md). The Python scripts were tested against a fake serial port, not the real board.

### 12/8
- Recorded 33 files (flick_up 7, flick_down 8, shake 6, rest 6, other 6). Reviewed them: data is clean and repeatable. Flick up and down separate by the sign of gy, shake shows up on gz, rest and other stay far below the gestures. Numbers are in GESTURE_NOTES.md.
- Found: the accelerometer clips at +-4 g on flicks and shakes (so the gyro is the right sensor), and the real sampling rate is about 67 Hz, not 100.
- Gaps: "other" motion is too gentle, there are only about 3 flicks per file, and there is no data from other people yet.

## Unverified / open questions

- Does the second kit also have a Rev2 board?
- The amp's Amazon listing (B0H3467G81) could not be read. It may be a generic copy of the Adafruit PAM8302.
- Achievable DAC sample rate and CPU load are unmeasured. Plan is about 8 kHz.
- I2S on this board is unconfirmed, so it is not part of the plan.
- Can the board's 3.3 V pin power the amp at loud volume? Not checked.
- The imu_viewer and imu_logger sketches have only been syntax-checked against stand-in libraries, not compiled with the real Arduino core or run on the board.
- record.py has not been run against the real board. Windows port detection is untested.
- (resolved 12/8) The GitHub repo is readable now; it holds the gesture/audio contract and the audio side.

## Next steps

0. (12/8) Record harder 'other' motion, gentle and hard flicks, and get Dylan's recordings. Then write the first detector sketch.

1. Install the Arduino IDE board package (Arduino Mbed OS Nano Boards) and the Arduino_BMI270_BMM150 library.
2. Upload imu_logger, then follow HOW_TO_RECORD.md: record flick_up, flick_down, shake, rest and other for Hari.
3. Look at the plots (tools/view.py) and fill in the axis map and measurement tables in GESTURE_NOTES.md.
4. Order the speaker and amp (check delivery by Wed 12/9). Ask the makerspace for a capacitor, soldering iron and screwdriver.
5. Wed 12/9 checkpoint: tone through the speaker, plus a shake detector running at the same time. Listen for clicks.

### 12/8 (night): second data review
- 59 recordings (Hari 52, Jack 7). Replay detector (tools/simulate_detector.py): all flicks right direction (Hari 70, Jack 19), all 12 shake files found, 0 false triggers on 23 rest/other files. Details in GESTURE_NOTES.md.
- PROPOSED (awaiting Hari + Dylan): flick threshold 500, gz-dominance check, shake = 4 alternating gz peaks, one event per burst.
- Next: harder "other" data, more Jack/Dylan flicks (esp. flick_down), then write the Arduino detector sketch.

### 12/8 (late night): detector draft + handoff
- Read the repo: `gesture.h` contract (gestureRead every ~8 ms, < 2 ms, report once), audio side with laptop-speaker path, MCP4725 path untested.
- Wrote the detector inside `gesture.cpp` only (draft in firmware_drafts/gesture.cpp): wait-and-confirm flicks, 4-swing shake, cooldowns, thresholds in one `cfg` block, optional debug output (-DGESTURE_DEBUG).
- Tested the real file on a PC against all 59 recordings (tools/host_test): 59/59 files correct. Not compiled with the real Arduino core and not run on the board.
- Hari corrected: counts in recordings are approximate; continuous shake, rest and other have no count.
- Created CLAUDE.md + CLAUDE_CONTEXT/ so Claude Code can pick up from this folder (clone the repo inside it).

### 12/8 (Claude Code session): detector in the repo, first run on the real board
- Repo was already cloned in `arduino-musicwand-cs335/`. Copied the detector into its `gesture.cpp` (logic unchanged
  from the draft; `firmware_drafts/gesture.cpp` now mirrors it). Debug output improved: settings banner on connect,
  timestamped decisions with peak gy/gz, why a flick was ignored, slowest read + gyro samples/s every 5 s.
- Answered: `.cpp` files are fine. A sketch is a folder; all `.ino`/`.cpp` in it compile together. Kept as `.cpp`
  (clear ownership + PC replay test). See GESTURE_CODE_WALKTHROUGH.md section 0.
- Compiled with the real core (arduino:mbed_nano 4.6.0, Arduino_BMI270_BMM150 1.2.4, the IDE's bundled arduino-cli):
  debug, laptop-speaker and fake-gesture builds all compile. PC replay (WSL g++): 59 files, 0 wrong.
- Uploaded to the real board (COM6). It runs: prints settings, **~98 gyro samples/s** (so the 67 Hz in the recordings
  came from the logger sketch, not the sensor).
- Found: slowest `gestureRead()` ~5.5 ms (contract says < 2 ms). Cause: the IMU library waits 450 us after each register
  read (advanced power-save) + 100 kHz I2C. Measured: 400 kHz I2C -> ~3 ms; direct register read -> 0.44 ms.
  Hari: a few ms is fine for the first draft, keep it basic. Nothing changed; revisit when audio runs alongside.
- New: `tools/gesture_test.py` (free + guided mode, logs to `logs/`), `GESTURE_CODE_WALKTHROUGH.md` (line by line).
- NOT yet done: live gestures by a person on the board. Repo changes are not committed.

### 12/8 (Claude Code, later): fast gyro read
- Hari: wiring the speaker soon, audio stutter is a concern -> speed up the loop.
- gesture.cpp now reads the gyro registers directly at 400 kHz (IMU.begin() still does the setup). On the board:
  slowest gestureRead 0.65 ms (was 5.5 ms), ~99 samples/s. PC replay 59/59. All builds compile incl. the DAC build.
- New: `imu_check/imu_check.ino` (one-off: compare fast read vs library while moving), `REPORT_NOTES.md`
  (dated decisions with evidence, for the report). Walkthrough section 3.7 explains the fast read line by line.
- Open: run imu_check while shaking; live gesture test; measure audioRender + DAC timing once wired.

### 12/8 (night): first live test + push
- imu_check (Hari): fast read vs library differs at most ~17-18 dps at gz = 1000. Accepted.
- Live test (Hari, gesture_test.py): decent for a first try. Issue: stray flick down in a rapid series of flick ups
  (~0.72 s apart): likely the swing back after the 500 ms cooldown. Fix options in REPORT_NOTES.md; not decided.
- gesture_test.py fix: events CSV rows are now written to disk immediately (the first run's CSV was empty).
- Pushed branch `gesture-detection` with the docs, tools, recordings (CSV) and this log under `docs/gesture/`.

### 12/8 (late): stray flick-down fix attempt
- Tried "wait for the wrist to calm down" after a flick: worse on the recordings (1 wrong file, 2 missed flicks). Reverted.
- Longer cooldown also worse (600/700/800 ms -> 2/3/7 wrong files). Opposite-direction rule looked fine on data but
  was not adopted (Hari): first record more data and test live with other people.
- Next: live tests with other people; record some deliberate up/down/up/down sequences (none exist yet).

### 12/8 (night): hardware guide
- Parts in hand: Adafruit PAM8302 (genuine), 4 ohm 3 W speaker (HIBOX3070-K), Soldered 333050 microSD breakout,
  MCP4725, battery packs, buttons/resistors. microSD card coming.
- Wrote HARDWARE_GUIDE.md (each part, pins, power, wiring checklist, first power-up steps) and diagrams/
  wiring_diagram.svg + architecture_diagram.svg. Updated PARTS_LIST.md and CLAUDE_CONTEXT/01.
- Findings from the makers' docs: amp VIN 2.0-5.5 V (3 x AA = 4.5 V fine; 4 x AA alkaline and 9 V are NOT);
  Nano's 5V pin is off by default; the SD breakout is sold as 5 V but its data pins follow VCC, so power it
  from 3V3 (UNVERIFIED that it works at 3.3 V).
- Open decisions (Hari + Dylan): amp power (3V3 vs battery), use the SD card or keep the song in flash, button use.
- Nothing wired or tested yet.

### 12/8 (night): audio effect options
- Checked the audio code: no real effects yet (a gesture plays a 0.4 s placeholder tone). MIDI source has
  setTempo/setPitch but nothing calls them; the recording supports neither.
- Wrote EFFECT_OPTIONS.md: 15 effects (volume, pause, filters, echo, reverb, speed, bitcrush, ...) with how each
  changes the sample numbers, difficulty, memory, CPU estimate, and 3 example gesture mappings. Not decided.
- Songs: stored in song_data.h (compiled into flash), ~50 s fits; SD only for longer. Use public-domain / CC music.

### 12/8 (night): wiring done, first sound test
- Hari wired board -> MCP4725 -> PAM8302 (powered from 3V3) -> speaker. Wired build gave no sound.
- New helper sketch `tools/sketches/dac_test` (repo): I2C scan + 440 Hz beep. On the board: DAC found at 0x62
  (matches speaker.cpp), so board -> DAC (power, SDA/SCL) works. Remaining suspects: DAC VOUT -> amp A+,
  amp GND/A-, amp volume pot, speaker on the amp's + / - screw terminals.
- `.ino` changed (Hari approved, Dylan to review): gesture names now also print in the wired build
  (only while a Serial Monitor is open). Builds for modes 1/2/3 compile; wired printing not yet tried on the board.
- Still silent after the finger test and a battery-pack test (Hari unsure both were done right).
- Photo check (Drive photos IMG_1416-1423): every breadboard row matches the plan (Nano 3V3/GND/A4/A5,
  DAC VIN/GND/SCL/SDA, VOUT row 6 -> amp A+ row 10, A- -> GND, Vin -> + rail, Gnd -> - rail).
  Suspect: amp A- and Gnd header pins look thin or unsoldered; can't tell if the speaker terminal block is
  soldered underneath. Next: inspect/reflow at the makerspace. Marked-up photo: amp_solder_check.jpg.

## 12/8 (late): branch tidy-up (docs only, no code changed)
- Root README: new "What every file is" map (wand program vs laptop tools vs docs vs data).
- New `tools/README.md` (each tool and test sketch, what the board must run) and `data/README.md`
  (file names, labels, columns and units).
- `docs/gesture/README.md`: refreshed stale lines (hardware status, `.ino` change in the merge checklist).
- Nothing moved or deleted. Amp re-solder planned Wed 12/9.

## 12/9: everything moved into the repo
- Hari: no private context; everything goes on the branch for others to see.
- Added: `CLAUDE.md` (repo root, rewritten for both people's agents), `docs/claude_context/` (brief, hardware,
  decisions snapshot refreshed to 12/9, repo guide, links), `docs/hardware/photos/amp_solder_check.jpg`,
  `data/*.png` (59 plots, ~10 MB).
- The old local folder's docs/tools/sketches/data were already in the repo (same or newer); the repo copies are now
  the only ones. Old local README dropped (replaced by the README file map).

## 12/9: amp re-soldered, sound works but scratchy
- After re-soldering the amp, the speaker plays, but the song sounds scratchy.
- Measured with new `tools/sketches/dac_timing` (board, 2000 writes each, repeated 4x):
  - `dac.setVoltage(...)` as speaker.cpp uses it: average ~185-193 us, slowest ~210-300 us.
  - Raw 2-byte "fast mode" write through `Wire`: average ~135 us, slowest ~160-180 us. 1 MHz clock: no change.
  - Budget at 8 kHz: 125 us per sample, and gestureRead + audioRender also need time.
- Conclusion: the DAC cannot be fed fast enough through the Arduino `Wire` library, so samples come late, the
  pacing code keeps resetting, and the sound breaks up (and likely plays slower/lower than it should).
  The bottleneck is per-write software overhead (~70-100 us), not the I2C clock.
- Options proposed to Hari + Dylan (not decided): drive the I2C hardware directly (keep DAC and 8 kHz),
  lower the sample rate, or switch to PWM output + RC filter (drop the DAC).

## 12/10: microSD breakout confirmed
- Hari confirmed the exact board: Soldered microSD Card Reader Breakout, SKU 333050 (same as already listed).
- From Soldered's docs, added to PARTS_LIST and HARDWARE_GUIDE: product/docs links, pin names, the Soldered-SdFat
  library, and the two jumpers (JP1 = regulator connected, JP2 = bypass). Plan unchanged: VCC from 3V3, jumpers
  left as shipped. Still no SD code; still untested.

## 12/10: dac_test beep mostly clear; sine test written
- Hari: dac_test beeps are "somewhat clear", a little scratchy towards the end. Likely the click when the square wave
  jumps back to the middle at the end of each beep (not confirmed); also possible: amp knob at max, rattle, loose wire.
- Wrote `tools/sketches/dac_sine_test`: 440 Hz sine, 4000 samples/s (raw 2-byte DAC writes, ~135 us each),
  50 ms fades, no printing during the tone, counts late samples. Math explained in docs/hardware/SINE_TEST_MATH.md.
  Compiles; NOT yet run on the board.
- Ran on the board: 0 late samples on every tone. Hari: sine sounds like a buzz, worse when the amp knob is turned
  up (kept at midway). Fade not audible (expected: 50 ms only removes clicks).
- Changed the test to alternate a BIG (450) and SMALL (120) swing. Hari: both sound similar, only the volume differs.
  So amp overload is NOT the main cause at midway knob. Remaining suspects: the staircase "fizz" of 4000 samples/s
  (images near 3.5-4.5 kHz, which a small speaker reproduces well), the speaker itself, or power/ground noise.
- Hari: the 1 s gaps are completely silent, so no power/ground hum. Remaining cause of the test buzz: the 4000/s
  staircase fizz and/or the small speaker. Hardware chain judged OK. Next: option A (direct I2C hardware writes,
  8000/s) for the song, needs Dylan's OK; optional RC low-pass (e.g. 1 kohm + 47 nF) between DAC VOUT and amp A+.

## 12/10: option A implemented (direct I2C hardware for the DAC)
- Hari approved option A on his branch (Dylan owns main; no need for his OK while it stays on `gesture-detection`).
  Backup of the old version: branch `backup-dac-library` (commit f7dbe08), and build flag `-DDAC_USE_LIBRARY`.
- Probe on the board: Wire drives A4/A5 with I2C block 0 (TWI mode, SCL P0.02, SDA P0.31); block 1 unused before
  the IMU starts; TIMER4 and PPI unused.
- speaker.cpp (`SPEAKER_OUTPUT=2`): library only for setup; then block 0 is switched to TWIM mode; a TIMER4
  interrupt every 125 us takes the next sample from a 256-sample ring buffer and starts a 2-byte fast-mode write
  (~1 us CPU, ~68 us on the wires). speakerWrite fills the ring and waits when full (paces the loop).
- Measured on the board, real gestures + song, 20 s: underruns 0, busy ticks 2, bus errors 0.
  All 6 build combinations compile. Not yet checked: how it sounds (Hari to listen), gestures + sound together.
- Hari listened (12/10): "maybe" better than before. At medium knob it sounds like a budget speaker; turning the
  knob up brings back scratchiness (likely the amp/speaker running out of headroom on 3.3 V; not measured).
- Branch `backup-dac-library` got one last commit (README banner: frozen archive, delete after the project) and is
  not to be touched again. All work continues on `gesture-detection`. `main` untouched (Dylan's).

## 12/10: microSD breakout being wired
- Hari is wiring the Soldered 333050 microSD breakout. Wiring diagram + HARDWARE_GUIDE checklist updated: wires
  13-18 (VCC 3V3, GND, SCLK D13, MISO D12, MOSI D11, CS D10); header order from Soldered's pinout v1.2.0:
  CS, MOSI, MISO, SCLK, GND, VCC; jumpers as shipped. Diagram now marks DAC/amp/speaker as built and working.
- Still open before SD code: which SPI hardware block the SPI library uses (probe written, board was unplugged).
  No SD code exists; wiring alone changes nothing.

## 12/10: microSD song playback written
- Hari wired the breakout (all parts on the board's 3V3). Probe: the SPI library uses hardware block 2 (no clash with
  the DAC on block 0 or the gyro on block 1). `tools/sketches/sd_test`: card found on 3.3 V (blank card).
- Decisions (Hari): Arduino SD library; songs SONG1..SONG9.WAV, all valid ones used (gaps / wrong format skipped
  with the reason printed); start with the first; the current song loops; nextSong()/previousSong() written but
  not connected to a gesture; only with build flag `-DSONG_SD`; if the card or songs fail, play the built-in song.
  Claude's default, changeable: 250 ms read-ahead buffer (4 KB RAM).
- New: `sd_source.h/.cpp` (SdSource: WAV header check, 512-byte reads into the buffer, loop), hook in audio.cpp,
  `-DSPEAKER_DEBUG` also prints late card samples, `sd_card/` test files, `tools/check_wav.py`,
  `docs/audio/SD_SONG_FORMAT.md` (Audacity / FFmpeg conversion guide).
- Compiles (SD, wired, MIDI builds). NOT yet run with songs on the card.
- Startup messages were printed before a monitor could connect, so `-DSPEAKER_DEBUG` now repeats a card summary
  every 5 s. On the board with the blank card: "card OK; valid: none. Playing the built-in song.", underruns 0.
  Fallback path works. Waiting for Hari to copy sd_card/*.WAV onto the card.

## 12/11: SD test files on the card
- Board report: "card OK; valid: SONG1 SONG2; skipped (wrong format): SONG3. Playing SONG1", card late samples 0.
- But one DAC underrun burst (15-29 samples) appeared once, around the first loop of the song. Measured: slowest
  single card read 25.6 ms (seek back to the start only 10 us). Two reads in one loop pass could exceed the DAC
  line's 32 ms. Fix: at most one 512-byte read per audioRender (still 4x the 128 bytes used per pass).
  Retest: 65 s, 4 song loops, underruns 0, card late samples 0.
- Remaining risk: 25.6 ms is close to 32 ms. If clicks are heard, option: longer DAC line (e.g. 64 ms) at the cost
  of 64 ms latency for gesture effects. Not changed (Hari to decide if needed).
- Debug printout now also shows slowest card read, slowest loop-seek and loop count.
- Next: Hari's own MP3 -> WAV songs; listen to real music quality.

## 12/11: real effects replace the placeholder tones (Dylan approved the mapping; NOT yet heard on the board)
- `audio.cpp`: flick up = volume x1.5 (max 2.0), flick down = volume /1.5 (min 0.25), shake = echo on/off
  (0.25 s delay, each repeat half as loud, 4 KB buffer). Steps, not timed effects, so a new gesture never has to
  interrupt an old one. Volume and echo level glide over ~12 ms so there are no clicks. Numbers are constants at the
  top of `audio.cpp` to tune by ear.
- MIDI source kept (Dylan), including `setTempo`/`setPitch`; not used by the gesture mapping yet.
- Rules in `CLAUDE.md` changed (Dylan, on branch `refactor`): removed "all work on `gesture-detection`, `main` is
  Dylan's, never touch it" and the shared-files review rule; commands now cover Windows and macOS; the hardware-newbie
  rule shortened; the `arduino-cli` path/COM6 line marked "Hari's PC only". Hari to be told.
- Firmware moved into `src/gesture`, `src/audio`, `src/speaker` (Dylan asked for a tidier layout); `listen.*` moved to
  `tools/`. Move only, no code changes beyond include paths: all 6 build modes compile to the same sizes, and the
  gesture replay test still gives 0 wrong results (now `sh tools/host_test/run_host_test.sh src/gesture data`).
- Tested on the Mac only (effects test against the real song data: gain 1.5x / 2.0x cap / 0.25x floor, echo audible
  and fully gone after the second shake, no wrap-around). All 6 build modes compile. NOT yet run on the board:
  listen for clicks, check the loop still keeps up (`-DSPEAKER_DEBUG` underruns should stay 0).

## 12/11: Hari's own SONG8.WAV skipped
- Board: SONG8 skipped, "8000 Hz, 2 ch, 16-bit, format 1": the export was stereo (needs mono). Built-in song played.
- The skip reason used to print only once at startup (before a monitor can connect). `-DSPEAKER_DEBUG` now repeats
  it in the card summary (rate, channels, bits, format per skipped file).

## 12/11: low-pass filter
- Hari: SONG8 (a vocal track, re-exported) plays, but the voice sounds really bad on the speaker.
- Adding a low-pass filter with parts Hari has: 1 kohm resistor in place of the DAC VOUT -> amp A+ wire, 47 nF
  capacitor from A+ to GND (cutoff ~3.4 kHz). Not yet listened to.
- Diagrams: wiring_diagram.svg now shows the filter; the previous version is kept as
  wiring_diagram_before_filter.svg. HARDWARE_GUIDE checklist rows 7 / 7b updated.

## 12/11: everything on `main`; work continues on `main` (Hari)
- Dylan rebased `gesture-detection` onto `main` and pushed his effects + the `src/` layout to both. Hari's last two
  local commits (SD skip reasons, filter diagram) were replayed onto `main`; the SD code change landed in
  `src/audio/sd_source.*` without conflicts. `gesture-detection` is no longer used (kept on GitHub for now).
- Hari's own song file `sd_card/SONG8.WAV` (copyrighted, 4 MB) had been committed by mistake; it was left out, and
  `.gitignore` now ignores every `sd_card/*.WAV` except the two test files. Keep personal songs on your own PC.
- `.gitattributes`: `.sh` files keep Linux line endings (they failed under WSL with Windows line endings).
- Checked on `main`: gesture replay test 0 wrong results (59 files, run in WSL Ubuntu on Hari's PC); build modes
  compile: default, wired, wired + SD + debug, wired + DAC library, debug-only, fake gestures, MIDI, SD over
  USB. NOT yet run on the board (board unplugged). Docs updated for working on `main` (CLAUDE.md, repo guide, decisions snapshot, gesture
  README, effect options). Hari told about Dylan's `CLAUDE.md` rule changes.

## 12/11: `main` on the board: SD song + effects
- Build `-DSPEAKER_OUTPUT=2 -DSONG_SD -DSPEAKER_DEBUG` from `main` (after the merge). SONG8 (Hari's re-exported mono
  song) accepted and played; looped once in 2 min, card late samples 0, slowest card read 27 ms.
- Hari waved the wand for 2 min: board reported 11 shakes, 6 flick ups, 2 flick downs. DAC underruns 0, busy 0,
  bus errors 0 the whole time, so the effects (volume + echo) do not slow the loop. How they sound: Hari to report.
- An earlier run died when the USB cable was tugged during flicks (the recorder now reconnects by itself).

## 12/11: shake controls the echo (Hari's design; replaces Dylan's on/off toggle)
- Hari heard the effects: volume steps "not that impressive" (kept for now, may change); the echo right after a shake
  was not obvious, and an on/off toggle was not wanted.
- Hari's design: the echo is on while shaking; after the shake it continues for a time based on how long you shook,
  then fades out; shakes "queue" (a new shake adds to the echo time left).
- Gesture side: new `Gesture::ShakeEnd` and `GestureEvent::durationMs` in `gesture.h`. Shake is still reported when
  recognised; ShakeEnd when 500 ms pass without swings. Length = first swing to last swing (Hari chose this after the
  first version, timed from recognition, measured a 1 s shake as ~0.3 s). The `.ino` prints "shake ended (N ms)".
  `gesture_fake.cpp` sends ShakeEnd (3000 ms) after each Shake.
- Audio side (`audio.cpp`): echo after the shake = 2 s + 2x shake length, shakes add up, max 10 s, then a 1 s fade.
  Tried 2x alone (too short, ~1 s: real shakes measure 0.25-0.6 s), then 3 s + 2x (Hari: "a touch too long"), now 2 s.
  Echo repeats 0.4 s apart at 60 % (were 0.25 s, 50 %), 6.4 KB buffer.
- Replay test: now also checks every Shake has exactly one ShakeEnd and prints shake lengths; after each recording it
  feeds 1.5 s of still-hand readings (otherwise a shake lasting to the end of a file could never end). 0 wrong results;
  flick and shake counts identical to before for all 59 files. Recorded shakes measure 0.5-1 s (short) to 3-7 s (long).
- Board (`-DSPEAKER_OUTPUT=2 -DSONG_SD -DSPEAKER_DEBUG`): three 2-minute shake tests, every shake and its end reported;
  underruns 0 in two runs. One run had 9 underrun samples (~1 ms) once near the song's loop, another 3: card reads take
  up to 27 ms vs the 32 ms DAC line. If ticks are audible: lengthen the DAC line (adds gesture latency; not decided).
- All 8 build combinations compiled with ShakeEnd; the two later tweaks (first-swing timing, 2 s) only in the wired
  build. The final 2 s version was uploaded but not yet listened to.

## 12/11: volume knob + song buttons (Hari)
- Hari: volume on flicks is "not that impressive" / not a good use of gestures. Decided: a volume knob (the kit's
  potentiometer) and two buttons, next / previous song, wrapping around.
- Approved choices: knob on A0 (left leg GND, right leg 3V3), fully left = silent, fully right = x1.0 (the old x2.0
  max clipped loud songs); volume = position squared (sounds even); NEXT on D2, PREVIOUS on D3 (to GND, internal
  pull-up, no resistor); flicks do nothing for now.
- Code: new `src/controls/controls.*`, polled every loop (no interrupts: presses last 50-200 ms vs an 8 ms loop;
  30 ms debounce; knob read every 20 ms and smoothed). `audioSetVolume` / `audioOnControl` in `audio.*`. A song switch
  fades out over 20 ms, opens the next file, fades back in (opening can briefly starve the DAC, but it is silent then;
  expect a few underruns per switch). The `.ino` prints "knob N%" (every 5 %) and "button: next song".
  Added `-DNO_KNOB` (my addition): without a knob wired, A0 floats and the volume would jump around.
- Wiring diagram: CONTROLS box added; the previous version kept as `wiring_diagram_before_controls.svg`.
  HARDWARE_GUIDE pin table and checklist rows 19-23 updated.
- Compiles. NOT yet wired or run on the board.

## 12/14: new flick effects: underwater + warble (Hari)
- Flicks were free after volume moved to the knob. Proposed candidates (underwater, warble, tape stop, rewind,
  lo-fi, tremolo); Hari picked underwater + warble. Made `tools/effect_preview.py`: renders 16 s clips of each
  candidate on Hari's songs at the wand's quality, so the choice was made by ear on the laptop first. Checked: no
  clipping (first underwater version clipped: make-up gain lowered 6 -> 2 dB, Q 1.2 -> 0.9); underwater keeps the
  loudness but removes almost all sound above 1 kHz (10-18 % -> under 0.5 % of the energy); warble only bends pitch.
- Hari's choice: "underwater" (cutoff glides 3800 -> 500 Hz, +-25 % sway at 0.6 Hz, +2 dB) and "strong warble"
  (5 Hz, +-2 ms around a 10 ms delay). Toggles (Hari): flick up = underwater on, next flick up = off; flick down =
  warble on / off. Each glides in over 0.4 s and out over 1 s. Both can be on together; the shake echo still works.
- Code: `src/audio/audio.cpp` (filter coefficients once per 8 ms block, delay line of 128 samples). Prints
  "[audio] underwater ON" etc. Settings are named constants at the top.
- Board test (2 min): 6 flick ups and 4 flick downs, each toggled the right effect; 3 shakes worked alongside.
  Speaker: 12 underrun samples (~1.5 ms) once, otherwise 0 (the 891 at startup were the song switch caused by the
  song buttons reading as held). How it sounds on the speaker: Hari to report.
- Hari's own songs SONG1-4 now tracked in `sd_card/` (Hari: repo is private); they replace the old test files.
- Hari: warble "a little stronger": depth +-2 -> +-3 ms (pitch bend about +-1 -> +-1.6 semitones), still 5 Hz.
  Retest 2 min: 7 flick downs / ups toggled correctly; warble + underwater + echo all on at once (50-57 s) with
  0 new underruns.
- Hari: the warble is "very comical, which is kind of what I want", strong enough even on the tinny speaker. Effects
  layering (underwater + warble + echo at once) was not planned but Hari likes it: kept.
- Song buttons: still NOT working (both read "held" even after rotating them; to be re-wired, next priority). Code
  fix: a button already held at power-on no longer counts as a press, so the wand starts on SONG1 instead of jumping
  (it opened on SONG4). Compiled; not yet checked on the board (board was unplugged).
- README now starts with a 12/14 status section (what works, what does not, the demo build command). Wiring diagram
  marks the buttons as not working.

## 12/16: song buttons work; shake echo sounds scratchy
- Buttons: the fault was wiring; Hari rewired them. On the board both read "up" when not pressed, and a NEXT press switched
  SONG2 -> SONG3. No PREVIOUS press happened in the recording (Hari reports both work).
- Hari: the shake echo is scratchy and hard to tell from noise on the speaker. Cause NOT confirmed. Measured:
  - 3 min recording with 6 shakes (1.3-3.6 s): 0 underruns and 0 bus errors during the shakes. The only gap was
    962 samples (0.12 s) at the song switch, where the sound is faded out on purpose.
  - Simulated firmware echo on SONG1-4: at most 0.006 % of samples clip; the echo makes the sound ~2 dB louder.
  - The songs already peak at -2.1 to 0 dBFS, so normalizing them would gain almost nothing.
- Suspects: amp overloading on the louder sound, or a loose wire while shaking. Echo variants rendered for Hari to
  hear (A = now, B = song dips to 60 %, C = B + softer repeats); no firmware change yet.
- Echo changed to variant C (Hari: "whatever minimizes scratchiness and makes the echo noticeable"; C recommended): the
  song dips to 60 % while the echo is on, repeats are 75 % (was 60 %) and lose the sound above ~1.8 kHz. Timing is
  unchanged. Simulated with the echo on for all of SONG1-4: 0 clipped samples, ~1 dB quieter than the song (the old echo
  was ~2 dB louder). Uploaded; how it sounds on the speaker: Hari to report.
- Hari on the new echo: "whatever, but idk how to improve it"; kept for now. The cause of the scratchiness is still not confirmed.

## 12/16: song list script; up to 20 songs
- `sd_card/get_songs.sh` (Hari): reads links from `song_links.txt`, downloads mp3s with yt-dlp, converts them to
  `wavs/SONG1.WAV`, ... Tested in WSL with a short video and a dead link; `check_wav.py` accepts the output.
- The wand now looks for SONG1..SONG20 (was 9; Hari). `MAX_SONGS` in `src/audio/sd_source.h`, can go up to 31.
  Compiles; on the board it finds SONG1-4 as before; two-digit song numbers NOT yet tested (no such files on the card).
- `docs/BUILD_AND_UPLOAD.md` (Hari): how to compile and upload, all flags, problems. Its upload command and all five flag
  combinations were run on Hari's PC; the macOS commands were not tried.

## 12/16: bubbles in the underwater effect (Hari: more than "a damper")
- `src/audio/bubbles.h`: short tones that slide up in pitch, in random groups of 2-5; a burst of 9 when the effect turns on.
  The muffled song is 4 dB quieter than before (make-up +2 -> -2 dB) to leave room. Settings are at the top of the file.
- First version was 10-14 dB below the song, too faint: made louder, longer and higher. Now 16-22 dB above the muffled song
  at 800-2500 Hz. First 2 min of SONG1-4 simulated: 0 clipped samples (the old underwater clipped a little on SONG2, SONG4).
- Board, 45 s of pretend gestures with underwater + warble + echo together: 0 underruns. The sound is NOT yet judged by Hari.
- Hari: bubbles "less aggressive and less often". Loudest bubble 17000 -> 10000 (-4.6 dB), smaller pitch slide (1.7 -> 1.45),
  softer start (3 -> 8 ms); groups of 1-3 (was 2-5) every 1.5-3.5 s (was 0.35-1.1 s); burst of 5 (was 9) when turned on.
  Bubbles are now heard about 8 % of the time (was 35 %). Hari: "its good".
