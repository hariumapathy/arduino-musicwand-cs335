/*
  imu_logger.ino  -  STEP 2: send every motion reading to the computer as one line of text.

  Board:    Arduino Nano 33 BLE Sense Rev2
  Library:  Arduino_BMI270_BMM150
  Used with: tools/record.py (on the computer), which saves these lines to a file.

  Each line looks like:   t_ms,ax,ay,az,gx,gy,gz
    t_ms     = milliseconds since the board started (the timestamp)
    ax,ay,az = acceleration in g
    gx,gy,gz = rotation speed in degrees per second

  IMPORTANT: close the Arduino Serial Monitor and Serial Plotter before running record.py.
  Only one program can use the USB serial port at a time.
*/

#include <Arduino_BMI270_BMM150.h>

float ax = 0, ay = 0, az = 0;   // latest acceleration, in g
float gx = 0, gy = 0, gz = 0;   // latest rotation speed, in degrees per second

void setup() {
  Serial.begin(115200);

  // Wait up to 3 seconds for the computer to connect, then carry on anyway.
  unsigned long start = millis();
  while (!Serial && millis() - start < 3000) {
  }

  if (!IMU.begin()) {
    Serial.println("IMU_FAIL");
    while (true) {
    }   // stop here forever
  }

  Serial.println("t_ms,ax,ay,az,gx,gy,gz");   // column names, sent once
}

void loop() {
  // Keep the newest gyroscope reading. The accelerometer and gyroscope each make
  // about 100 readings per second, so at worst the gyro value is one reading (10 ms) old.
  if (IMU.gyroscopeAvailable()) {
    IMU.readGyroscope(gx, gy, gz);
  }

  // Send one line each time a new accelerometer reading arrives.
  if (IMU.accelerationAvailable()) {
    IMU.readAcceleration(ax, ay, az);

    Serial.print(millis());  Serial.print(',');
    Serial.print(ax, 3);     Serial.print(',');
    Serial.print(ay, 3);     Serial.print(',');
    Serial.print(az, 3);     Serial.print(',');
    Serial.print(gx, 2);     Serial.print(',');
    Serial.print(gy, 2);     Serial.print(',');
    Serial.println(gz, 2);
  }
}
