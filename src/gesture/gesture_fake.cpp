// For testing only, not used in final demo (-DFAKE_GESTURES): pretend gestures, one every 3 s, so audio can be tested without moving the wand
#include "gesture.h"

#ifdef FAKE_GESTURES

#include <Arduino.h>

static uint32_t lastMs = 0;
static int next = 0;

bool gestureBegin() {
  lastMs = millis();
  return true;
}

GestureEvent gestureRead() {
  if (millis() - lastMs < 3000) return {Gesture::None, 0};
  lastMs = millis();

  const Gesture order[] = {Gesture::FlickUp, Gesture::FlickDown, Gesture::Shake, Gesture::ShakeEnd};
  Gesture type = order[next];
  next = (next + 1) % 4;
  return {type, type == Gesture::ShakeEnd ? 3000u : 0u};
}

#endif
