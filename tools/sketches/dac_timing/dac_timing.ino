// Timing check for the sound path: how long does one DAC write take?
// The wand plays 8000 samples per second, so each write must finish well inside 125 us.
// Prints the average and slowest write time for the way speaker.cpp writes, a plain write, and a raw
// 2-byte "fast mode" write straight through Wire.
// Open the Serial Monitor (any baud rate). The DAC outputs a quiet ramp while measuring.
#include <Adafruit_MCP4725.h>
#include <Wire.h>

Adafruit_MCP4725 dac;

void measure(const char *name, bool passClock) {
  const int N = 2000;
  uint32_t total = 0, slowest = 0;
  for (int i = 0; i < N; i++) {
    uint16_t v = 1800 + (i % 400);
    uint32_t t0 = micros();
    if (passClock) dac.setVoltage(v, false, 400000);  // what speaker.cpp does
    else dac.setVoltage(v, false);
    uint32_t dt = micros() - t0;
    total += dt;
    if (dt > slowest) slowest = dt;
  }
  Serial.print(name);
  Serial.print(": average ");
  Serial.print(total / N);
  Serial.print(" us, slowest ");
  Serial.print(slowest);
  Serial.println(" us  (budget per sample: 125 us)");
}

// The DAC's short "fast mode" command: 2 bytes, written straight through Wire (no Adafruit layer).
void measureRaw(uint32_t clock) {
  Wire.setClock(clock);
  const int N = 2000;
  uint32_t total = 0, slowest = 0;
  for (int i = 0; i < N; i++) {
    uint16_t v = 1800 + (i % 400);
    uint32_t t0 = micros();
    Wire.beginTransmission(0x62);
    Wire.write((uint8_t)(v >> 8));
    Wire.write((uint8_t)(v & 0xFF));
    Wire.endTransmission();
    uint32_t dt = micros() - t0;
    total += dt;
    if (dt > slowest) slowest = dt;
  }
  Serial.print("raw Wire fast-mode write at ");
  Serial.print(clock / 1000);
  Serial.print(" kHz: average ");
  Serial.print(total / N);
  Serial.print(" us, slowest ");
  Serial.print(slowest);
  Serial.println(" us");
  Wire.setClock(400000);
}

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 5000) {}
  if (!dac.begin(0x62)) { Serial.println("DAC not found at 0x62"); while (true) {} }
  Wire.setClock(400000);
}

void loop() {
  measure("setVoltage(v, false, 400000) [speaker.cpp]", true);
  measure("setVoltage(v, false) after Wire.setClock(400k)", false);
  measureRaw(400000);
  measureRaw(1000000);
  dac.setVoltage(2048, false);
  Serial.println();
  delay(3000);
}
