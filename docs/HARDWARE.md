# Hardware: parts, wiring and power

Every wire is in [wiring_diagram.svg](wiring_diagram.svg).

## Parts

| Part | Job |
|---|---|
| Arduino Nano 33 BLE Sense **Rev2** | The brain. Its built-in motion sensor (IMU) contains the gyroscope |
| Adafruit MCP4725 DAC | Turns each audio sample (a number) into a voltage |
| Adafruit PAM8302 amplifier | Makes that signal strong enough to drive a speaker |
| Speaker, 4 ohm, 3 W (ours: HIBOX3070-K) | Makes the sound |
| Soldered microSD breakout, SKU 333050 | Holds the card with the songs |
| microSD card, 32 GB or smaller, FAT32 | The songs |
| Potentiometer, 1 to 100 kohm | Volume knob |
| 2 push buttons | Next and previous song |
| 1 kohm resistor and 47 nF capacitor | Low-pass filter: softens the DAC's "static" |
| Breadboard, jumper wires, USB data cable | |

Solder the header pins of the DAC, the amplifier and the microSD breakout, and the amplifier's screw terminal. Pins that
are only pushed in do not make reliable contact: our speaker stayed silent until we re-soldered the amplifier.

## Wiring

Unplug USB first. Use the breadboard's long side rows as a **3V3 row** and a **GND row**.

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
| **microSD** VCC | 3V3 row (**never 5 V**) |
| microSD GND | GND row |
| microSD SCLK | Arduino D13 |
| microSD MISO | Arduino D12 |
| microSD MOSI | Arduino D11 |
| microSD CS | Arduino D10 |
| **Volume knob**, outer legs | GND row (left) and 3V3 row (right) |
| Volume knob, middle leg | Arduino A0 |
| **NEXT button** | Arduino D2 and GND row |
| **PREVIOUS button** | Arduino D3 and GND row |

- **Never put 5 V on the Arduino's pins.** It is a 3.3 V board. The microSD breakout's data pins follow its VCC, so
  powering it with 5 V could damage the Arduino.
- **Neither speaker wire goes to GND.** Both amplifier outputs carry signal, and grounding one could damage it.
- **Buttons** need no resistor. Put each one across the breadboard's middle gap and use two diagonally opposite legs.
- Leave the DAC's A0 pin, the amplifier's SD pin and the microSD breakout's jumpers as they are.
- Match the microSD pins by their printed label: the header order is CS, MOSI, MISO, SCLK, GND, VCC.
- If the knob gets louder when turned left, swap its two outer legs.

## Power

USB powers everything: a laptop or a USB power bank. The amplifier runs from the Arduino's 3V3 pin, like the rest.

For more volume, the amplifier (only the amplifier) could have its own battery of 2.0 to 5.5 V, such as 3 x AA. Connect
the battery's + to VIN **instead of** the 3V3 row, and its - to the GND row. A 9 V battery or 4 x AA is too much. We did not
test this fully.

## First power-up

1. Turn the amplifier's small onboard knob (the trim pot) most of the way down.
2. Check that no speaker wire touches GND and nothing is connected to a 5 V pin.
3. [Upload the program](BUILD_AND_UPLOAD.md) and turn the volume knob right. Music should play quietly.
4. Raise the trim pot slowly. Medium works best: higher settings sound scratchy.
