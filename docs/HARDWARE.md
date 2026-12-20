# Hardware documentation/notes

The complete wiring diagram is here: [wiring_diagram.svg](wiring_diagram.svg).

## Main parts used

- Arduino Nano 33 BLE Sense Rev2 microcontroller (from class kit)
- Adafruit MCP4725 DAC (from class kit)
- Adafruit PAM8302 amplifier
- Speaker, 4 ohm, 3 W
- Soldered microSD breakout
- microSD card, 32 GB or smaller, FAT32
- Potentiometer (from class kit)
- push buttons (from class kit)
- 1 kohm resistor and 47 nF capacitor

## Wiring

| From | To |
|---|---|
| Arduino 3V3 | 3V3 row |
| Arduino GND | GND row |
| **DAC** VDD | 3V3 row |
| DAC GND | GND row |
| DAC SDA | Arduino A4 |
| DAC SCL | Arduino A5 |
| DAC VOUT | 1 kohm resistor, then amplifier A+ |
| 47 nF capacitor | between amplifier A+ and the GND row |
| **Amplifier** VIN | 3V3 row |
| Amplifier GND and A- | GND row |
| Amplifier + and - (screw terminal) | speaker red and black |
| **microSD** VCC | 3V3 row|
| microSD GND | GND row |
| microSD SCLK | Arduino D13 |
| microSD MISO | Arduino D12 |
| microSD MOSI | Arduino D11 |
| microSD CS | Arduino D10 |
| Volume knob/potentiometer, outer legs | GND row (left) and 3V3 row (right) |
| Volume knob/potentiometer, middle leg | Arduino A0 |
| Next button | Arduino D2 and GND row |
| Previous button | Arduino D3 and GND row |

## Power

USB powers everything: a laptop or a USB power bank. The amplifier runs from the Arduino's 3V3 pin, like the rest.

For more volume, the amplifier could have its own battery of 2.0 to 5.5 V, such as 3 x AA. We did not get around to testing external power for the amplifier, however.

## Adjusting trim pot on amplifier for volume and/or scratchy audio

- Turn the amplifier's small onboard knob (called the trim pot) most of the way down.
- Upload the code to the board and turn the volume knob up. Music should play quietly.
- Raise the trim pot slowly. Medium works best: higher settings sound scratchy. (Note that external power will likely solve this problem, we had to adjust the trim pot as a stop-gap, trading some volume for less scratchy audio.)
