// The contract between the gesture side and the audio side.
// Change it only after agreeing with your partner.
#pragma once

enum class Gesture {
  None,
  FlickUp,    // up and down are relative to how the user holds the wand
  FlickDown,
  Shake,
};

struct GestureEvent {
  Gesture type;
  // Not used for now:
  // float strength;  // 0.0 (barely counts) to 1.0 (very hard); 0.0 for None
};

// Call once at startup. Returns false if the sensor could not start.
bool gestureBegin();

// Called about every 8 ms, between blocks of audio.
// - Must return quickly (under 2 ms). Never use delay() or wait for data.
// - Reports each gesture exactly once, then None until the next one.
// - Cooldowns, thresholds and any button are handled in here.
GestureEvent gestureRead();
