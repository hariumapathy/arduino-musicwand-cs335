// The interface between gesture detection and the rest of the wand
#pragma once

#include <stdint.h>

enum class Gesture {
  None,
  FlickUp,
  FlickDown,
  Shake,     // a shake has started (reported once)
  ShakeEnd,  // that shake is over
};

struct GestureEvent {
  Gesture type;
  uint32_t durationMs;  // ShakeEnd only: first swing to last swing. 0 for the others
};

// Call once at startup; returns false if the sensor could not start
bool gestureBegin();

// Call roughly about every 8 ms; reports each gesture exactly once
GestureEvent gestureRead();
