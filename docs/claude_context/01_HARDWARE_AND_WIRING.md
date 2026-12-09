# Hardware, wiring and data flow

> Updated 12/8: the full, current version is `docs/hardware/HARDWARE_GUIDE.md` + `docs/hardware/diagrams/`. Parts now: genuine Adafruit PAM8302
> (has input caps + trim pot), 4 ohm 3 W speaker (HIBOX3070-K), Soldered 333050 microSD breakout (power it from 3V3,
> NOT 5 V: its data pins follow VCC). Amp power: 3V3 pin first, 3 x AA (4.5 V) if needed.
> 12/8 night: wired. The DAC answers at 0x62 but the speaker is silent; the amp's Gnd/A- pins and screw terminal
> look unsoldered (`docs/hardware/photos/amp_solder_check.jpg`). Re-solder Wed 12/9.

## Data flow (what happens, in order)
1. **IMU (inside the Arduino board)** measures rotation (gyro, deg/s) and acceleration (g) ~67-100 times a second.
2. **Arduino CPU** (one program) does both jobs in a loop of ~8 ms:
   - `gestureRead()` looks at the newest gyro sample and may report FlickUp / FlickDown / Shake.
   - `audioRender()` fills the next 64 audio samples (8 kHz, 16-bit, from a song stored in flash, plus effects).
   - `speakerWrite()` sends those samples out one every 125 microseconds.
3. **MCP4725 DAC** gets each sample as a number over I2C (wires SDA, SCL) and outputs a matching voltage.
   The stream of voltages is the audio waveform. It is a voltage that cannot push much current.
4. **PAM8302 amp** takes that voltage on A+ (A- to GND) and outputs a much stronger version on its two speaker terminals.
5. **Speaker** (4 ohm, 3 W) turns it into sound.

## Wiring (built 12/8; sound not yet working - see docs/hardware/HARDWARE_GUIDE.md)
- Board 3.3 V -> DAC VCC; board GND -> DAC GND; board A4 -> DAC SDA; board A5 -> DAC SCL.
- DAC OUT -> amp A+. Amp A- -> GND. Amp VIN -> board 3.3 V (or 5 V); amp GND -> GND. All grounds shared.
- Amp output terminals -> speaker. Neither speaker wire goes to GND (the amp output is bridge-tied).
- The onboard IMU uses a separate internal I2C bus, so it does not clash with the DAC on A4/A5.
- Power: the whole thing is powered through the Arduino's USB (laptop now, USB power bank later). The amp does not
  strictly need its own battery; whether the board's 3.3 V pin can feed the amp at loud volume is UNVERIFIED.

## Laptop test path (no speaker needed)
`SPEAKER_LAPTOP` (default in speaker.h): the board streams raw audio over USB serial; `listen.py` / `listen.sh`
plays it on the laptop. Because serial carries audio, do NOT use Serial.print in that mode. For gesture debugging
build with `-DSPEAKER_OUTPUT=3` (no sound, detected gestures printed).

## Risks (unmeasured)
- Audio timing: one sample every 125 us; a DAC write over I2C takes ~90 us. Only ~2 ms per 8 ms block is spare,
  so `gestureRead()` + `audioRender()` must average well under 2 ms or the sound clicks. The MCP4725 path in the
  repo compiles but has not been run on hardware.
- Genuine Adafruit PAM8302 has 1 uF input capacitors; the ordered amp (Amazon B0H3467G81) could not be inspected.
  Keep a 1-10 uF capacitor as backup (+ toward the DAC).
- Fallback if the DAC path fails: DFPlayer Mini (UART, microSD): only track/volume/EQ control. Decision checkpoint Wed 12/9.
- Sampling rate observed ~67 Hz (accel-driven logger), not 100; cause uninvestigated.
