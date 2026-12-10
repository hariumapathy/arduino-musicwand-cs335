# Parts list (updated 12/10)

Pins, power and wiring for each part: HARDWARE_GUIDE.md and diagrams/wiring_diagram.svg.

## Have now

| Item | Job in the project | Notes |
|---|---|---|
| Arduino Nano 33 BLE Sense Rev2 | Brain: gyro, gesture detection, audio | 3.3 V logic. Built-in IMU. Confirm Dylan's kit has a Rev2 too. |
| Adafruit MCP4725 12-bit DAC | Numbers -> audio voltage | I2C address 0x62 (A0 unconnected). Power from 3V3. Headers may need soldering. |
| Adafruit PAM8302 amp (genuine) | Boosts the DAC signal to drive the speaker | VIN 2.0-5.5 V. Has 1 uF input capacitors and a volume trim pot onboard. 2.5 W max into 4 ohm. |
| Speaker HIBOX3070-K, 4 ohm, 3 W | Makes the sound | Red = +, black = -, into the amp's screw terminal. Replaces the planned 8 ohm CQRobot speaker. |
| Soldered microSD Card Reader Breakout, SKU 333050 ([product page](https://soldered.com/products/microsd-breakout), [docs](https://docs.soldered.com/microsd-reader/overview/)) | Optional: store a longer song | Confirmed 12/10 as the exact board we have. SPI; pins VCC, GND, SCK, MISO, MOSI, CS. Sold as 5 V with a 3.3 V regulator and level shifter; power it from 3V3 (its data pins follow VCC). Jumpers: JP1 (closed) = regulator in use, JP2 (open) = short it to bypass the regulator. Max 32 GB card, FAT32. Library: Soldered-SdFat. No code yet. |
| Battery packs (various) | Optional: power for the amp | Only 2.0-5.5 V. 3 x AA (4.5 V) is ideal. NOT 4 x AA alkaline (6 V) or 9 V. |
| Breadboard, jumper wires, push buttons, resistors | Wiring, optional button | |
| Micro-USB DATA cable | Upload + power | Must be a data cable, not charge-only. |

## Coming

- microSD card, 32 GB or smaller (FAT32).

## Still need / borrow

- Soldering iron (DAC and amp header pins, if not already soldered) and a small flat screwdriver (speaker terminal).
- USB power bank for the demo (powers the Arduino through its USB port).
- Multimeter (makerspace) to check battery voltages and the SD breakout's pin voltage.
- Armband, strap or tape (later).

## No longer needed

- The backup 1-10 uF capacitor: the genuine Adafruit PAM8302 already has input capacitors.
- CQRobot 8 ohm speaker and the unknown Amazon PAM8302 clone (replaced by the parts above).
- DFPlayer Mini fallback: only if the DAC path fails.
- Dropped earlier: I2S amplifier (MAX98357A), piezo buzzers, external IMU breakout.
