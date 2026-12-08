// Wiring check for the sound path: board -> MCP4725 DAC -> PAM8302 amp -> speaker.
// 1. Looks for I2C devices on the Wire bus (A4 = SDA, A5 = SCL) and prints what it finds.
// 2. If it finds the DAC, plays a steady 440 Hz beep forever (2 s on, 1 s off).
// Open the Serial Monitor (any baud rate) to read the results.
#include <Adafruit_MCP4725.h>
#include <Wire.h>

static Adafruit_MCP4725 dac;
static uint8_t dacAddr = 0;

void setup() {
  Serial.begin(115200);
  uint32_t start = millis();
  while (!Serial && millis() - start < 5000) {
  }  // wait up to 5 s for a Serial Monitor

  Wire.begin();
  Wire.setClock(400000);
  Serial.println("I2C scan on Wire (SDA = A4, SCL = A5):");
  int found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      found++;
      Serial.print("  device at 0x");
      Serial.println(a, HEX);
      if (a >= 0x60 && a <= 0x67 && dacAddr == 0) dacAddr = a;  // MCP4725 addresses
    }
  }
  if (found == 0) Serial.println("  nothing found");

  if (dacAddr == 0) {
    Serial.println("NO DAC FOUND. Check: DAC VDD -> 3V3, DAC GND -> GND, DAC SDA -> A4, DAC SCL -> A5.");
    return;
  }
  dac.begin(dacAddr);
  Serial.print("DAC found at 0x");
  Serial.print(dacAddr, HEX);
  Serial.println(". Playing a 440 Hz beep: 2 s on, 1 s off, forever.");
}

void loop() {
  if (dacAddr == 0) return;
  // Square wave around mid-scale (about 1.3 V to 2.0 V on the DAC's VOUT pin).
  uint32_t t = millis() % 3000;
  bool on = t < 2000;
  static bool high = false;
  static uint32_t lastFlip = 0;
  if (micros() - lastFlip >= 1136) {  // half of a 440 Hz period
    lastFlip = micros();
    high = !high;
    dac.setVoltage(on ? (high ? 2500 : 1600) : 2048, false, 400000);
  }
  static uint32_t lastMsg = 0;
  if (millis() - lastMsg > 5000) {
    lastMsg = millis();
    Serial.println("still beeping...");
  }
}
