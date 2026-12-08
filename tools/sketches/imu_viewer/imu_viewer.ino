/*
  imu_viewer.ino  -  STEP 1: just LOOK at the motion data. No gestures yet.

  Board:    Arduino Nano 33 BLE Sense Rev2
  Library:  Arduino_BMI270_BMM150   (Arduino IDE: Tools > Manage Libraries, search for it, Install)
  How to use:
    1. Upload this sketch.
    2. Open Tools > Serial Plotter and set the speed (baud) to 115200.
       (The Serial Monitor and Serial Plotter cannot both be open at once.)
    3. Move the board and watch the lines.

  What it does: the board's motion chip (the IMU) produces about 100 new readings per second.
  This sketch reads each one and prints it, so the Serial Plotter draws it as moving lines.

  Accelerometer numbers are in "g" (1 g = the pull of gravity).
  Gyroscope numbers are in degrees per second (how fast the board is rotating).
  They use very different number ranges, so plot ONE at a time using the switch below.
*/

#include <Arduino_BMI270_BMM150.h>

// ---- Choose what to plot -------------------------------------------------
// 0 = accelerometer (ax, ay, az, and "total" = overall strength of the push)
// 1 = gyroscope     (gx, gy, gz)
#define PLOT_GYRO 0
// --------------------------------------------------------------------------

float ax, ay, az;   // acceleration along the board's three axes, in g
float gx, gy, gz;   // rotation speed around the board's three axes, in degrees/second

void setup() {
  Serial.begin(115200);

  // Wait up to 3 seconds for the computer to connect, then carry on anyway
  // (so the sketch also runs when powered from a battery).
  unsigned long start = millis();
  while (!Serial && millis() - start < 3000) {
  }

  if (!IMU.begin()) {
    Serial.println("Failed to start the motion sensor (IMU).");
    while (true) {
    }   // stop here forever
  }
}

void loop() {
#if PLOT_GYRO
  if (IMU.gyroscopeAvailable()) {            // true when a NEW reading is ready
    IMU.readGyroscope(gx, gy, gz);           // fills gx, gy, gz
    Serial.print("gx:");  Serial.print(gx);
    Serial.print(",gy:"); Serial.print(gy);
    Serial.print(",gz:"); Serial.println(gz);
  }
#else
  if (IMU.accelerationAvailable()) {         // true when a NEW reading is ready
    IMU.readAcceleration(ax, ay, az);        // fills ax, ay, az
    float total = sqrt(ax * ax + ay * ay + az * az);   // overall strength, ignoring direction
    Serial.print("ax:");    Serial.print(ax);
    Serial.print(",ay:");   Serial.print(ay);
    Serial.print(",az:");   Serial.print(az);
    Serial.print(",total:"); Serial.println(total);
  }
#endif
}
