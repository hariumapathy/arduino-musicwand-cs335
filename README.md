# arduino-musicwand-cs335

CS335 music wand on an Arduino Nano 33 BLE Sense.

## Build and upload

    arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p /dev/cu.usbmodemXXXX .

Find the port with `arduino-cli board list`. Stop `listen.sh` before uploading.

## Laptop as speaker (default)

    brew install sox
    ./listen.sh

The board sends raw audio over USB and SoX plays it. While in this mode, don't
use `Serial.print`: any text would be mixed into the audio.

### Windows

One-time setup in PowerShell (needs Python and Git):

    winget install ArduinoSA.CLI
    arduino-cli core update-index
    arduino-cli core install arduino:mbed_nano
    py -m pip install pyserial sounddevice

Reopen PowerShell after installing `arduino-cli`. Then, from this folder:

    arduino-cli board list
    arduino-cli compile --upload -b arduino:mbed_nano:nano33ble -p COM5 .
    py listen.py

Replace `COM5` with the port from `board list`. Close `listen.py` and any Serial
Monitor before uploading, since only one program can use the port at a time.

## Real wired speaker

In `speaker.h`, set `SPEAKER_OUTPUT` to `SPEAKER_MCP4725`, then upload. This needs
the Adafruit MCP4725 library:

    arduino-cli lib install "Adafruit MCP4725"

This path compiles but has not been tried on hardware. For a different amplifier
or DAC, add another branch in `speaker.cpp`.
