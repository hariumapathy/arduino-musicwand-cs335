# Decisions and status (snapshot 2026-12-11; docs/gesture/PROJECT_LOG.md is the live version)

## Decided (by Hari unless noted)
- Onboard IMU (layout P1); breadboard held with the USB connector facing the body.
- Sound on the device: MCP4725 DAC -> Adafruit PAM8302 amp -> 4 ohm 3 W speaker. DFPlayer Mini only as fallback.
- One board for gestures + audio.
- Gestures: flick up, flick down, shake (side to side only). Flicks use the gyro. Flick waits ~200 ms before firing.
- Accuracy over speed: a gesture is reported only when confident, and once.
- No hold-to-gesture button for the proof of concept.
- Gyro read directly over I2C at 400 kHz (5.5 ms -> 0.65 ms per gestureRead).
- Stray flick down in fast flick-up series: no fix yet; gather data first.
- Wired build (`-DSPEAKER_OUTPUT=2`) also prints gesture names while a Serial Monitor is open (Hari approved).
- Everything project-related lives in the repo, nothing in a private folder (12/9). Since 12/11 all work is on `main`;
  firmware is in `src/gesture`, `src/audio`, `src/speaker` (Dylan's layout).
- DAC driven through the chip's I2C hardware directly, paced by a timer at 8 kHz (12/10; fixed the scratchy sound).
  Old library code: `-DDAC_USE_LIBRARY` or the frozen `backup-dac-library` branch.
- Songs from the microSD card with `-DSONG_SD` (12/10): SONG1..20.WAV, 8000 Hz mono 16-bit; built-in song if none;
  loops the song. Format guide: `docs/audio/SD_SONG_FORMAT.md`.
- Controls (Hari, 12/11): volume knob (potentiometer on A0: left silent, right x1.0, squared curve); NEXT / PREVIOUS
  song buttons on D2 / D3 (wrap around; 20 ms fade around a switch). Polled every loop, no interrupts.
- Effects: flick up = underwater on/off (low-pass to 500 Hz with a slow sway; bubbles on top since 12/16), flick down = warble on/off (5 Hz, +-3 ms pitch
  wobble); toggles, glide in 0.4 s / out 1 s (Hari, 12/14; chosen by ear from tools/effect_preview.py clips). Shake = echo while shaking, then
  2 s + 2x the shake length (shakes add up, max 10 s), 1 s fade; 0.4 s repeats (Hari).
  Since 12/16: repeats at 75 % and muffled (~1.8 kHz), song dips to 60 % meanwhile. Hari: "whatever", kept for now.

## Detector (first draft, numbers NOT formally approved) - in `gesture.cpp`, `cfg` block
- Flick: |gy| > 500 deg/s starts; wait 200 ms; direction = sign of biggest gy; must be bigger than biggest |gz|;
  dropped if 3+ alternating gz swings are already present (shake forming); 500 ms cooldown.
- Shake: >= 4 alternating gz swings beyond +-250 deg/s within 600 ms; one event per burst; burst ends after 500 ms quiet.
Replay of all 59 recordings (2 people): 59/59 files correct, 0 false triggers on 23 rest/other files.
Live on the board (Hari): works, ~99 gyro samples/s, slowest gestureRead 0.65 ms.
NOT yet validated: hard "other" motion (walking, arm swings, waving, twisting, tapping), more people live.

## Status
- Sound path works on the board (amp re-soldered 12/9). Quality: budget-radio sound; static from the DAC's staircase
  steps. Low-pass filter (1 kohm + 47 nF) being added 12/11, not yet heard. Voices suffer most at 8 kHz.
- SD card works on the board (test songs and Hari's own song; 0 underruns after the one-read-per-pass fix).
- Effects: shake echo (12/11) and flick underwater / warble (12/14) work on the board. Knob works; song buttons
  work since Hari rewired them (12/16).

## Next steps
1. Optional: make the shake echo more impressive (new version 12/16 is only OK, Hari); check the amp trim and wires for scratch.
2. Listen with the low-pass filter; if voices still suffer, consider a higher sample rate (11-12 kHz, not decided).
3. Record harder "other" motion and other people; adjust `cfg`; re-run the replay test.
4. Tune the effect numbers at the top of `src/audio/audio.cpp` by ear if needed.
