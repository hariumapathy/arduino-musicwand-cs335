// GESTURE SIDE. Starting point: reads the sensor but detects nothing yet.
#include "gesture.h"

#ifndef FAKE_GESTURES  // gesture_fake.cpp takes over when this is defined

#include <Arduino_BMI270_BMM150.h>

bool gestureBegin() {
  return IMU.begin();
}

GestureEvent gestureRead() {
  GestureEvent event = {Gesture::None /*, 0.0f */};
  if (!IMU.accelerationAvailable()) return event;

  float x, y, z;  // in g
  IMU.readAcceleration(x, y, z);

  // TODO: detect flicks and shakes and fill in `event`.
  return event;
}

#endif
