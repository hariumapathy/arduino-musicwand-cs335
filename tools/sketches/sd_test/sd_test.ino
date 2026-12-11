// Wiring check for the microSD breakout (SCLK D13, MISO D12, MOSI D11, CS D10, VCC 3V3).
// 1. Starts the card and lists the files in its top folder with their sizes.
// 2. Times reading the biggest file in 512-byte chunks: average and slowest read, and the speed in KB/s.
//    The wand needs 16 KB/s (8000 samples x 2 bytes), and no single read much longer than the audio buffer.
// Open the Serial Monitor (any baud rate). Uses the Arduino "SD" library.
#include <SD.h>
#include <SPI.h>

const int CS_PIN = 10;

void setup() {
  Serial.begin(115200);
  while (!Serial) {
  }  // waits until a Serial Monitor is opened, so no output is missed
  Serial.println("microSD test (CS = D10)");
  if (!SD.begin(CS_PIN)) {
    Serial.println("CARD NOT FOUND. Check: card inserted, VCC -> 3V3, GND, SCLK -> D13, MISO -> D12,");
    Serial.println("MOSI -> D11, CS -> D10, header soldered, card formatted FAT32.");
    return;
  }
  Serial.println("Card found. Files in the top folder:");
  File root = SD.open("/");
  String biggest;
  uint32_t biggestSize = 0;
  int count = 0;
  while (true) {
    File f = root.openNextFile();
    if (!f) break;
    Serial.print("  ");
    Serial.print(f.name());
    if (f.isDirectory()) {
      Serial.println("  (folder)");
    } else {
      Serial.print("  ");
      Serial.print(f.size());
      Serial.println(" bytes");
      if (f.size() > biggestSize) {
        biggestSize = f.size();
        biggest = f.name();
      }
    }
    count++;
    f.close();
  }
  root.close();
  if (count == 0) Serial.println("  (empty)");
  if (biggestSize < 4096) {
    Serial.println("No file of 4 KB or more to time reads with. Put any big file (e.g. a WAV) on the card.");
    return;
  }

  Serial.print("Timing 512-byte reads of ");
  Serial.println(biggest);
  File f = SD.open(biggest.c_str());
  static uint8_t buf[512];
  uint32_t total = 0, slowest = 0, reads = 0, bytes = 0;
  uint32_t start = micros();
  while (reads < 400 && f.available()) {  // up to 200 KB
    uint32_t t0 = micros();
    int n = f.read(buf, sizeof(buf));
    uint32_t dt = micros() - t0;
    if (n <= 0) break;
    total += dt;
    bytes += n;
    reads++;
    if (dt > slowest) slowest = dt;
  }
  uint32_t elapsed = micros() - start;
  f.close();
  Serial.print("  reads: ");
  Serial.print(reads);
  Serial.print(", average ");
  Serial.print(total / reads);
  Serial.print(" us, slowest ");
  Serial.print(slowest);
  Serial.println(" us");
  Serial.print("  speed: ");
  Serial.print((uint32_t)((uint64_t)bytes * 1000000ULL / elapsed / 1024));
  Serial.println(" KB/s  (the wand needs 16 KB/s)");
}

void loop() {
}
