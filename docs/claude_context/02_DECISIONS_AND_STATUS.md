# Decisions and status (snapshot 2026-12-09; docs/gesture/PROJECT_LOG.md is the live version)

## Decided (by Hari unless noted)
- Onboard IMU (layout P1); breadboard held with the USB connector facing the body.
- Sound on the device: MCP4725 DAC -> Adafruit PAM8302 amp -> 4 ohm 3 W speaker. DFPlayer Mini only as fallback.
- One board for gestures + audio.
- Gestures: flick up, flick down, shake (side to side only). Flicks use the gyro. Flick waits ~200 ms before firing.
- Accuracy over speed: a gesture is reported only when confident, and once.
- No hold-to-gesture button for the proof of concept.
- Gyro read directly over I2C at 400 kHz (5.5 ms -> 0.65 ms per gestureRead).
- Stray flick down in fast flick-up series: no fix yet; gather data first.
- Wired build (`-DSPEAKER_OUTPUT=2`) also prints gesture names while a Serial Monitor is open (Hari approved;
  `.ino` change, Dylan to review).
- Everything project-related lives in the repo on `gesture-detection` (12/9), nothing in a private folder.

## Detector (first draft, numbers NOT formally approved) - in `gesture.cpp`, `cfg` block
- Flick: |gy| > 500 deg/s starts; wait 200 ms; direction = sign of biggest gy; must be bigger than biggest |gz|;
  dropped if 3+ alternating gz swings are already present (shake forming); 500 ms cooldown.
- Shake: >= 4 alternating gz swings beyond +-250 deg/s within 600 ms; one event per burst; burst ends after 500 ms quiet.
Replay of all 59 recordings (2 people): 59/59 files correct, 0 false triggers on 23 rest/other files.
Live on the board (Hari): works, ~99 gyro samples/s, slowest gestureRead 0.65 ms.
NOT yet validated: hard "other" motion (walking, arm swings, waving, twisting, tapping), more people live.

## Status
- Sound path: wired 12/8. `tools/sketches/dac_test` finds the DAC at 0x62, but the speaker is silent.
  Every breadboard row checked from photos. Suspect: amp Gnd/A- header pins and the screw terminal are
  unsoldered (`docs/hardware/photos/amp_solder_check.jpg`). Re-solder at the makerspace Wed 12/9.
- Audio effects: placeholder tones only. Proposal (not approved; Hari + Dylan): flick up/down = volume up/down,
  shake = toggle reverb, plus a wav -> song_data.h converter. Options: `docs/audio/EFFECT_OPTIONS.md`.

## Next steps
1. Re-solder the amp; upload `dac_test` and hear the beep; then the wand program with `-DSPEAKER_OUTPUT=2`.
2. Measure the full loop timing with the DAC (audioRender + DAC writes) for clicks.
3. Agree the effects with Dylan, then implement.
4. Record harder "other" motion and other people; adjust `cfg`; re-run the replay test.
5. Review with Dylan and merge `gesture-detection` into `main` (checklist in `docs/gesture/README.md`).
