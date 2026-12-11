// Stand-in for the gesture side, so audio work needs no wand movement.
// Build with -DFAKE_GESTURES: flick up, flick down, shake start, shake end (a 3 s shake), one every 3 s.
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
  if (millis() - lastMs < 3000) return {Gesture::None, 0 /*, 0.0f */};
  lastMs = millis();

  const Gesture order[] = {Gesture::FlickUp, Gesture::FlickDown, Gesture::Shake, Gesture::ShakeEnd};
  Gesture type = order[next];
  next = (next + 1) % 4;
  return {type, type == Gesture::ShakeEnd ? 3000u : 0u /*, 0.5f */};
}

#endif
