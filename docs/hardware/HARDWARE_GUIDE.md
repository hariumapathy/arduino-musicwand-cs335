# Hardware guide: parts, pins, power and wiring (12/8)

Written for Hari and Dylan, assuming no hardware background. Diagrams:
- `diagrams/wiring_diagram.svg`: what connects to what
- `diagrams/architecture_diagram.svg`: how the code moves data from the gyro and the song to the speaker

**Status: nothing in this guide has been built or tested yet.** Specs come from the makers' pages (Adafruit,
Soldered, Arduino), checked 12/8. Items marked UNVERIFIED are reasoned guesses that need a real test.

---

## 1. The short answers

**Does the PAM8302 amp need external power?** It needs *some* power on its VIN pin (2.0 to 5.5 V). That power does
not have to be a separate battery. Two options:

| Option | How | Good | Bad |
|---|---|---|---|
| **A. Board's 3V3 pin** (start here) | amp VIN -> Arduino 3V3, amp GND -> GND | No extra parts, one power source | Quieter (lower voltage = less power). At high volume the amp's current spikes *might* disturb the board (crackles or a reset). UNVERIFIED. |
| **B. Separate battery pack** | pack + -> amp VIN, pack - -> GND (shared with the Arduino's GND) | Louder, keeps the amp's current away from the board | One more thing to carry and switch on |

**Battery voltage for option B: anything from 2.0 to 5.5 V; best around 3.7 to 5 V.**

| Pack | Voltage | OK? |
|---|---|---|
| 2 x AA | 3.0 V | Yes (quieter) |
| **3 x AA** | 4.5 V (up to 4.8 V fresh) | **Yes, recommended** |
| 4 x AA alkaline | 6.0 V (up to 6.4 V fresh) | **NO**: above 5.5 V can destroy the amp |
| 4 x AA rechargeable NiMH | 4.8 V (up to ~5.6 V fresh off the charger) | Risky, avoid |
| 1-cell LiPo / Li-ion | 3.7 V (4.2 V full) | Yes |
| USB power bank | 5.0 V | Yes, but you need a USB breakout or cut cable to reach its 5 V and GND wires |
| 9 V battery | 9 V | **NO** |

Check a pack's label (or measure with a multimeter) before connecting it. **Always connect the pack's - to the same
GND row as the Arduino**: signals are measured relative to GND, so every part must share it.

Volume: 3 W speaker vs 2.5 W amp (at 5.5 V into 4 ohm), so the speaker cannot be overpowered by this amp.

---

## 2. The parts, one by one

### Arduino Nano 33 BLE Sense Rev2 (the brain)
**What it is:** a small computer (nRF52840 chip) with sensors built in, including the IMU (gyro + accelerometer).
**Job in the project:** reads the gyro, detects gestures, computes the audio samples, and sends them to the DAC.
**Key rule:** it is a **3.3 V** board. Its pins must never see more than 3.3 V. 5 V on a pin can kill it.

| Pin | Meaning | We use it for |
|---|---|---|
| USB | power + data from the laptop | uploading code, power (laptop now, USB power bank for the demo) |
| 3V3 | 3.3 V **output** from the board's regulator | powering the DAC, the SD breakout, maybe the amp |
| GND | ground = 0 V reference | shared by every part |
| A4 (SDA), A5 (SCL) | the board's I2C bus ("Wire") | talking to the DAC |
| D13 (SCK), D12 (MISO), D11 (MOSI) | the board's SPI bus | talking to the SD card (being wired 12/10). D13 also drives the orange LED, so it may flicker; harmless |
| D10 | ordinary digital pin | SD "chip select" (any free pin works; D10 is the usual choice) |
| A0 | analog input (measures 0 to 3.3 V) | the volume knob's middle leg (12/11) |
| D2, D3 | ordinary digital pins | NEXT and PREVIOUS song buttons (12/11) |
| VIN | power **input**, 4.5 to 21 V (per Arduino docs) | not used (USB powers the board) |
| "5V" | **switched off by default** (needs a solder jumper on the back) | not used |

**I2C** = a 2-wire bus: SDA carries the data, SCL is the clock that says when to read each bit. Many chips can share
the same two wires; each has an **address** (the DAC is 0x62). The gyro is on a *separate internal* I2C bus
("Wire1"), so the DAC and the gyro do not get in each other's way.
**SPI** = a 4-wire bus, faster than I2C: SCK clock, MOSI = data from the board to the device, MISO = data from the
device back to the board, CS = "you, listen now" (one CS wire per device).

### MCP4725 DAC, Adafruit (turns numbers into a voltage)
**What it is:** a Digital-to-Analog Converter. The board sends it a number 0..4095 (12 bits) and its VOUT pin
immediately becomes a voltage from 0 V to VDD (3.3 V here). Send 8000 numbers a second that follow the shape of a
sound wave, and VOUT *is* that sound wave.
**Job:** the bridge from the Arduino's numbers to an audio signal. Silence = 2048 = 1.65 V (the middle).

| Pin | Meaning | Connect to |
|---|---|---|
| VDD (VIN) | power, 2.7 to 5.5 V; also sets the top of the output range | Arduino 3V3 (use the same voltage as the board's logic) |
| GND | ground | GND |
| SDA | I2C data | Arduino A4 |
| SCL | I2C clock | Arduino A5 |
| A0 | address select: unconnected = 0x62, tied to VDD = 0x63 | leave unconnected (our code uses 0x62) |
| VOUT | the audio voltage | amp A+ |
| extra +/- or VOUT/GND pads, if your board has them | the same VOUT and GND again, spaced for a terminal block | optional, use either set |

### PAM8302 amp, Adafruit (makes the signal strong enough for a speaker)
**What it is:** a class-D amplifier. The DAC's signal is a voltage that cannot push much current; a speaker needs
current to move its cone. The amp copies the signal's shape with much more power (fixed 24 dB gain = about 16 times
the voltage). Class-D = it switches on/off 250,000 times a second and the speaker smooths that out: very efficient,
which is good on batteries.
**Job:** drive the speaker.

| Pin | Meaning | Connect to |
|---|---|---|
| VIN | power, 2.0 to 5.5 V | 3V3 (option A) or battery + (option B) |
| GND | ground | GND (shared) |
| A+ | audio input + | DAC VOUT |
| A- | audio input - | GND (our DAC has only one output, so the - input is tied to ground) |
| SD | "shutdown": connect to GND to switch the amp off | leave unconnected (it is pulled up inside = amp on). Later the code could use it to mute |
| + and - (screw terminal) | speaker output | speaker red to +, black to - |
| trim pot (tiny knob) | input volume | **start turned down**, then raise |

Important:
- **Neither speaker wire goes to GND.** The output is "bridge-tied": both terminals swing. Grounding one could damage the amp.
- A+ and A- go through 1 uF capacitors on the board. These block the DAC's steady 1.65 V middle level and pass
  only the wiggle (the sound). So no extra capacitor is needed. (The parts list's backup capacitor was for an
  unknown clone; this genuine Adafruit board has them.)
- The DAC's output is large (up to 3.3 V peak to peak) and the amp multiplies by ~16, so at full volume the sound
  will clip (distort). Fix: turn the trim pot down, and/or make the samples smaller in code (Dylan's side). If it
  still distorts with the pot low, a 2-resistor divider between VOUT and A+ (e.g. 10 kohm in series, 1 kohm to GND)
  cuts the signal ~10 times.

### Speaker, 4 ohm 3 W (HIBOX3070-K)
**What it is:** a coil and a magnet attached to a cone; current through the coil pushes the cone back and forth.
**4 ohm** is its resistance to the amp (the amp supports 4 to 8 ohm). **3 W** is the most power it can take; the amp
gives at most 2.5 W, so it is safe.
**Pins:** red = +, black = -. They go into the amp's screw terminal (small flat screwdriver).

### microSD breakout, Soldered 333050 (optional: a bigger song store)
Exact board confirmed 12/10: [product page](https://soldered.com/products/microsd-breakout),
[hardware details](https://docs.soldered.com/microsd-reader/hardware/).
**What it is:** a holder for a microSD card plus a voltage regulator and a level-shifter chip (TXB0104), talked to
over SPI. Cards up to 32 GB, FAT32.
**Job (if used):** hold a longer or better-quality song than fits in the board's memory. **No code for it exists
yet**, and it costs extra time inside the 8 ms loop. Today the 15 s song sits in the board's flash memory: that
uses ~240 KB, and ~600 KB of flash is still free (~35-40 more seconds at the same quality). So the SD card is only
needed if the song must be longer than ~50 s total, or of higher quality. **Decision for Hari + Dylan.**

| Pin | Meaning | Connect to |
|---|---|---|
| VCC | power | **Arduino 3V3** (see warning) |
| GND | ground | GND |
| SCLK | SPI clock | D13 |
| MISO | data from the card to the board | D12 |
| MOSI | data from the board to the card | D11 |
| CS | chip select | D10 |

**Warning:** Soldered sells it as a 5 V board. Its level shifter makes the data pins run at the VCC voltage, so with
VCC = 5 V the MISO pin could send 5 V into the Nano (damage). With VCC = 3.3 V the pins stay at 3.3 V (safe), and
the card should still get enough voltage (cards run on 2.7 to 3.6 V). This is UNVERIFIED: try it once the card
arrives with a simple SD test sketch before relying on it.

**Jumpers on the board** (small solder pads, from Soldered's docs): **JP1** is closed by default and connects the
onboard 3.3 V regulator. **JP2** is open by default; bridging it with solder bypasses the regulator. On 3V3 the
regulator may pass on a little less than 3.3 V (still within the card's 2.7-3.6 V). Leave both jumpers as they are
unless the card fails to work. If JP2 is ever bridged, the board must NEVER be connected to 5 V again: the card
would get 5 V directly and could be damaged.

### Buttons, resistors, other small parts
- **Push button:** one leg to a digital pin (e.g. D2), the other to GND. In code: `pinMode(2, INPUT_PULLUP)`. The
  pin then reads HIGH normally and LOW while pressed. No resistor needed (the board has a built-in pull-up).
  Used 12/11: D2 = next song, D3 = previous song (wraps around).
- **Volume knob (potentiometer, 3 legs):** outer legs to GND and 3V3, middle leg (the "wiper") to A0. Turning it
  slides the middle contact along a resistive strip, so A0 sees 0 to 3.3 V; `analogRead(A0)` gives 0..1023. Fully
  left = silent, fully right = the song's normal level. Louder when turned left? Swap the outer legs. Any value from
  1 kOhm to 100 kOhm works. Without a knob wired, build with `-DNO_KNOB` (otherwise A0 floats and the volume jumps).
- **Resistors:** only needed for the optional divider above.
- **Battery pack:** see section 1.

---

## 3. Wiring checklist (tick each wire)

Unplug USB and batteries while wiring. Use the breadboard's long side rows as a **3V3 row** and a **GND row**.

| # | From | To | Wire colour |
|---|---|---|---|
| 1 | Arduino 3V3 | breadboard 3V3 row | red |
| 2 | Arduino GND | breadboard GND row | black |
| 3 | DAC VDD | 3V3 row | red |
| 4 | DAC GND | GND row | black |
| 5 | DAC SDA | Arduino A4 | blue |
| 6 | DAC SCL | Arduino A5 | yellow/orange |
| 7 | DAC VOUT | amp A+, **through a 1 kΩ resistor** instead of a plain wire (12/11; was a green wire) | resistor |
| 7b | 47 nF capacitor | from the amp A+ row to the GND row (either way round) | capacitor |
| 8 | amp A- | GND row | black |
| 9 | amp GND | GND row | black |
| 10 | amp VIN | 3V3 row (option A) **or** battery + (option B; battery - to GND row) | red |
| 11 | speaker red | amp + terminal | (speaker wire) |
| 12 | speaker black | amp - terminal | (speaker wire) |
| 13 | SD VCC | 3V3 row (**never** 5 V) | red |
| 14 | SD GND | GND row | black |
| 15 | SD SCLK | Arduino D13 | purple |
| 16 | SD MISO | Arduino D12 | purple |
| 17 | SD MOSI | Arduino D11 | purple |
| 18 | SD CS | Arduino D10 | purple |
| 19 | knob left leg | GND row | black |
| 20 | knob middle leg | Arduino A0 | any |
| 21 | knob right leg | 3V3 row | red |
| 22 | NEXT button (diagonal legs, across the middle gap) | D2 and GND row | any (**NOT working yet 12/14**: reads as always held) |
| 23 | PREVIOUS button (same) | D3 and GND row | any (**NOT working yet 12/14**: same) |

The DAC and amp may need their header pins soldered first (press-fit pins do not make reliable contact).

**Low-pass filter, rows 7 and 7b (added 12/11, untested):** the 1 kΩ resistor (bands brown, black, red) and the
47 nF capacitor (printed "473") smooth the DAC's staircase steps, which cause the "static". Cutoff about 3.4 kHz;
2.2 kΩ + 22 nF gives the same. Wiring without the filter: `diagrams/wiring_diagram_before_filter.svg`.

**microSD wires 13-18 (added 12/10):** the breakout's header pins are in this order: **CS, MOSI, MISO, SCLK, GND,
VCC** (from Soldered's pinout). Match each wire by the printed label, not by position: the wires cross on the
breadboard, which is fine. Solder the breakout's header first, like the amp. Leave jumpers JP1/JP2 as shipped.
Insert a FAT32-formatted card. There is no SD code yet: wiring it changes nothing until code uses it.

---

## 4. Suggested first power-up (step by step)

1. Wire rows 1-12 with **amp option A (3V3)** and the **trim pot turned most of the way down**.
2. Before plugging in, check: no wire from either speaker terminal to GND; nothing goes to the 5V pin; the battery is not connected.
3. Plug in USB. Upload the team sketch in wired-speaker mode (from the repo folder):
   `& $cli compile --upload -b arduino:mbed_nano:nano33ble -p COM6 --build-property "compiler.cpp.extra_flags=-DSPEAKER_OUTPUT=2" .`
4. You should hear the song (quietly). Raise the trim pot slowly. Flick: you should hear the gesture tone.
5. Listen for crackles or stutter, and note whether the board ever resets. If it is too quiet, or crackles at higher
   volume, switch the amp to a 3 x AA pack (option B).
6. Write what happened in PROJECT_LOG.md.

---

## 5. Open questions / decisions (for Hari + Dylan)

- Amp power: A (3V3) or B (battery)? Decide after step 5 above.
- Use the microSD card at all, or keep the song in flash? (SD = no code yet + extra loop time.)
- Buttons (decided 12/11): D2 next song, D3 previous song; knob on A0 = volume.
- Demo power: USB power bank into the Arduino's USB port (simplest).

## 6. UNVERIFIED (needs a real test)

- Whether the 3V3 pin can feed the amp at loud volume without crackles or resets.
- The SD breakout working with VCC = 3.3 V, and which SPI hardware block the SPI library uses (the chip shares
  blocks 0/1 between I2C and SPI; block 0 now drives the DAC, block 1 the gyro). Check before writing SD code.
- ~~Whether the loop keeps up in wired mode~~ Measured 12/10: Wire-library DAC writes took ~190 us (too slow);
  `speaker.cpp` now uses a hardware timer + direct I2C: 0 missed samples. audioRender's own time is still unmeasured.
- Whether the DAC's full-scale output distorts the amp, and the right trim-pot setting.
