# Project brief

**Idea:** a hand-held wand. Gestures (flick up, flick down, shake) change the music it plays.
**Hardware:** Arduino Nano 33 BLE Sense Rev2 (nRF52840, 3.3 V logic, built-in BMI270 gyro/accel IMU),
MCP4725 12-bit DAC, Adafruit PAM8302 mono class-D amp, 4 ohm 3 W speaker. Breadboard, jumper wires, push buttons.
**Course:** CS335, UMass. Demo Thu 2026-12-17; written report later that week.

**Professor feedback (12/4):** make it self-contained - the sound must be generated on the board, not on a laptop.
Suggested an IMU breakout on the wand and the board on the forearm. Team decision 12/6: use the onboard IMU for now.

**Original proposal:** Arduino wand uses the IMU to detect gestures that apply audio effects to a song.

**Scope:** minimum = flick up, flick down, shake/wiggle. Stretch = tilt, then soft vs strong strength.
No hold-to-gesture button for the proof of concept (to be reconsidered).

**People:** Hari Umapathy (gesture detection), Dylan Sommer (sound/hardware). A third person "Jack" helped
record test data (not on the team). Hari knows no hardware; Dylan is also weak at hardware.

**Why gestures are done with the gyroscope:** a flick is a wrist rotation; the accelerometer clips at +-4 g
on flicks and shakes, the gyro (+-2000 deg/s range) does not. See `docs/gesture/GESTURE_NOTES.md` for measurements.
