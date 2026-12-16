// Bubble sounds for the underwater effect (Hari, 12/16: more than just a muffled song).
// One bubble = a short tone ("bloop") whose pitch slides up while it dies away. Bubbles come in little groups that
// climb in pitch, at random times. start() plays a "plunge": a quick burst right when the effect turns on.
// Plain C++ without Arduino calls, so exactly this code can also run on a laptop.
#pragma once

#include <math.h>
#include <stdint.h>

class Bubbles {
 public:
  // ---- Settings (the numbers to tune by ear) ----
  static constexpr float LEVEL = 10000.0f;       // loudest bubble, out of 32767
  static constexpr float LOW_HZ = 550.0f;        // a group starts between these two pitches...
  static constexpr float HIGH_HZ = 1000.0f;      // ...(the small speaker is weak below ~400 Hz)
  static constexpr float MAX_HZ = 1500.0f;       // highest starting pitch of any bubble
  static constexpr float STEP_UP = 1.15f;        // each bubble of a group starts this much higher than the last
  static constexpr float SLIDE = 1.45f;          // pitch at the end of a bubble / at its start
  static constexpr int PLUNGE_BUBBLES = 5;       // burst when the effect turns on
  static constexpr int GROUP_MIN = 1, GROUP_MAX = 3;                // bubbles per group
  static constexpr float PAUSE_MIN_S = 1.5f, PAUSE_MAX_S = 3.5f;    // silence between groups

  explicit Bubbles(float sampleRate) : rate_(sampleRate) {}

  // Call when the effect turns on: the plunge starts at once.
  void start() {
    left_ = PLUNGE_BUBBLES;
    pitch_ = LOW_HZ;
    wait_ = 0;
  }

  // The next sample. Call only while the effect is on or fading; multiply by the effect's amount (0..1).
  float next() {
    if (wait_ > 0) {
      wait_--;
    } else {
      launch();
    }
    float sum = 0.0f;
    for (Voice &v : voices_) {
      if (v.left == 0) continue;
      v.left--;
      if (v.attack < 1.0f) v.attack += v.attackStep;  // ~8 ms fade-in: soft start
      v.phase += v.step;
      if (v.phase > 6.2831853f) v.phase -= 6.2831853f;
      v.step *= v.slide;
      v.amp *= v.decay;
      sum += v.amp * (v.attack < 1.0f ? v.attack : 1.0f) * sinf(v.phase);
    }
    return sum;
  }

 private:
  struct Voice {
    uint32_t left = 0;  // samples still to play; 0 = free
    float phase = 0, step = 0, slide = 1, amp = 0, decay = 1, attack = 0, attackStep = 0;
  };

  float random01() {  // small random number generator (xorshift)
    seed_ ^= seed_ << 13;
    seed_ ^= seed_ >> 17;
    seed_ ^= seed_ << 5;
    return (seed_ >> 8) * (1.0f / 16777216.0f);
  }
  float between(float a, float b) { return a + (b - a) * random01(); }

  void launch() {
    if (left_ == 0) {  // new group
      left_ = GROUP_MIN + (int)(random01() * (GROUP_MAX - GROUP_MIN + 1));
      pitch_ = between(LOW_HZ, HIGH_HZ);
    }
    for (Voice &v : voices_) {
      if (v.left != 0) continue;
      float seconds = between(0.08f, 0.15f);
      uint32_t n = (uint32_t)(seconds * rate_);
      v.left = n;
      v.phase = 0.0f;
      v.step = 6.2831853f * pitch_ * between(0.92f, 1.08f) / rate_;
      v.slide = powf(SLIDE, 1.0f / n);
      v.amp = LEVEL * between(0.55f, 1.0f);
      v.decay = powf(0.05f, 1.0f / n);  // down to 5 % at the end
      v.attack = 0.0f;
      v.attackStep = 1.0f / (0.008f * rate_);
      break;
    }
    pitch_ *= STEP_UP;
    if (pitch_ > MAX_HZ) pitch_ = between(LOW_HZ, HIGH_HZ);
    left_--;
    float gap = left_ > 0 ? between(0.06f, 0.12f) : between(PAUSE_MIN_S, PAUSE_MAX_S);
    wait_ = (uint32_t)(gap * rate_);
  }

  float rate_;
  Voice voices_[4];
  uint32_t seed_ = 2463534242u;
  int left_ = 0;        // bubbles left in this group
  uint32_t wait_ = 0;   // samples until the next bubble
  float pitch_ = LOW_HZ;
};
