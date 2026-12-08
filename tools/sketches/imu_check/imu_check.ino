/*
  imu_check.ino  -  one-off check: does our fast gyro read (in gesture.cpp) give the same
  numbers as the IMU library while the board is MOVING?

  Why: the library applies a tiny factory correction to one axis (it subtracts a small share
  of gz from gy, called "cross-axis sensitivity"). Our fast read skips it. This sketch measures
  how big that difference is on YOUR board.

  How: upload, open the Serial Monitor (115200), and when it says GO, shake the board side to
  side and flick it for 10 seconds. It prints the result. Then re-upload the team sketch.
*/
#include <Arduino_BMI270_BMM150.h>
#include <Wire.h>

bool readRegisters(uint8_t reg, uint8_t *out, uint8_t count) {
  Wire1.beginTransmission(0x68);
  Wire1.write(reg);
  if (Wire1.endTransmission(false) != 0) return false;
  if (Wire1.requestFrom((uint8_t)0x68, count) != count) return false;
  for (uint8_t i = 0; i < count; i++) out[i] = Wire1.read();
  return true;
}

// Same as readGyroFast() in gesture.cpp.
bool readGyroFast(float &gx, float &gy, float &gz) {
  uint8_t status;
  if (!readRegisters(0x1D, &status, 1) || !(status & 0x40)) return false;
  uint8_t b[6];
  if (!readRegisters(0x12, b, 6)) return false;
  int16_t rx = (int16_t)(b[0] | (b[1] << 8)), ry = (int16_t)(b[2] | (b[3] << 8)), rz = (int16_t)(b[4] | (b[5] << 8));
  gx = -ry / 16.384f;
  gy = -rx / 16.384f;
  gz = rz / 16.384f;
  return true;
}

void setup() {
  Serial.begin(115200);
  while (!Serial) {}
  if (!IMU.begin()) { Serial.println("IMU_FAIL"); while (1) {} }
  Wire1.setClock(400000);

  Serial.println("Shake and flick the board for 10 seconds, starting in 3 s...");
  delay(3000);
  Serial.println("GO");

  float maxDiff = 0, factorSum = 0;
  int factorCount = 0;
  uint32_t start = millis();
  while (millis() - start < 10000) {
    float fx, fy, fz, lx, ly, lz;
    if (!readGyroFast(fx, fy, fz)) continue;
    IMU.readGyroscope(lx, ly, lz);                         // the library's version of the same sample
    if (fabsf(lx - fx) > 1 || fabsf(lz - fz) > 1) continue;  // a newer sample arrived in between: skip
    float d = fabsf(ly - fy);
    if (d > maxDiff) maxDiff = d;
    if (fabsf(fz) > 200) {  // the correction is (factor / 512) * gz, so measure it where gz is big
      factorSum += 512.0f * (ly - fy) / fz;
      factorCount++;
    }
  }
  Serial.println("STOP");
  Serial.print("biggest gy difference (dps): ");
  Serial.println(maxDiff);
  if (factorCount > 0) {
    float factor = factorSum / factorCount;
    Serial.print("correction factor: ");
    Serial.print(factor);
    Serial.print("  -> at gz = 1000 dps, gy differs by ");
    Serial.print(factor / 512.0f * 1000.0f);
    Serial.println(" dps");
  } else {
    Serial.println("gz never passed 200 dps: shake harder side to side and try again (press reset).");
  }
}

void loop() {}
