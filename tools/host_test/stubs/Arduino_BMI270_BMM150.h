// Stand-in for the IMU library: serves recorded samples as if the sensor produced them.
#pragma once
#include <stdint.h>
struct FakeIMU {
  bool begin() { return true; }
  bool gyroscopeAvailable();
  void readGyroscope(float& x, float& y, float& z);
  bool accelerationAvailable() { return false; }
  void readAcceleration(float&, float&, float&) {}
};
extern FakeIMU IMU;
