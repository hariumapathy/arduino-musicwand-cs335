// Detects flick up, flick down and shake from the gyroscope (rotation speed in degrees per second).
//   gy = up/down wrist rotation (flicks), gz = side-to-side rotation (shakes),
//   with the board held so that its USB connector faces the user
//
// Flick: gy passes a threshold. Wait a moment to see the whole flick, take the direction from its biggest swing,
//        then ignore the hand swinging back (cooldown).
// Shake: several quick gz swings that alternate in direction. Reported once at the start and once at the end (for elapsed time purposes)
#include "gesture.h"

#ifndef FAKE_GESTURES  // otherwise gesture_fake.cpp is used

#include <Arduino.h>
#include <Arduino_BMI270_BMM150.h>
#include <math.h>
#include <stdint.h>
#ifndef REPLAY_BUILD  // REPLAY_BUILD: a PC test that feeds recorded motion to this file
#include <Wire.h>
#endif

// Testing only: -DSPEAKER_OUTPUT=3 -DGESTURE_DEBUG prints every decision
#if defined(GESTURE_DEBUG)
#include "../speaker/speaker.h"
#if SPEAKER_OUTPUT == SPEAKER_NONE
#define GDBG 1
#endif
#endif

// Tuning numbers (experimentally chosen based on plotted data of gyro)
namespace cfg {
const float FLICK_START_DPS = 500;       // |gy| must pass this to start a flick
const uint32_t FLICK_CONFIRM_MS = 200;   // watch this long before deciding
const uint32_t FLICK_COOLDOWN_MS = 500;  // ignore everything this long after a flick
const float FLICK_GY_OVER_GZ = 1.0f;     // up/down must beat side-to-side by this factor

const float SHAKE_SWING_DPS = 250;        // a swing counts if |gz| passes this
const int SHAKE_SWINGS_NEEDED = 4;        // number of alternating swings required...
const uint32_t SHAKE_WINDOW_MS = 600;     // ...within this time
const uint32_t SHAKE_END_QUIET_MS = 500;  // the shake is over after this long without the pattern
const uint32_t SHAKE_COOLDOWN_MS = 300;   // ignore everything this long after a shake
const int SHAKE_FORMING_SWINGS = 3;       // drop a flick if this many alternating swings are already there
}  // namespace cfg

namespace {

// ---- Swing memory: one swing = gz staying beyond +-SHAKE_SWING_DPS in one direction ----
const int MAX_SWINGS = 8;
struct Swing {
  uint32_t t;  // time of its biggest point
  int8_t dir;  // +1 or -1
};
Swing swings[MAX_SWINGS];  // oldest first
int swingCount = 0;

int runDir = 0;  // direction of the swing in progress (0 = none)
uint32_t runPeakT = 0;
float runPeakAbs = 0;

void addSwing(uint32_t t, int dir) {
  if (swingCount == MAX_SWINGS) {  // drop the oldest
    for (int i = 1; i < MAX_SWINGS; i++) swings[i - 1] = swings[i];
    swingCount--;
  }
  swings[swingCount++] = {t, (int8_t)dir};
}

void trackGz(uint32_t now, float gz) {
  int dir = 0;
  if (gz > cfg::SHAKE_SWING_DPS) dir = 1;
  else if (gz < -cfg::SHAKE_SWING_DPS) dir = -1;

  if (dir != runDir) {  // the swing in progress ended, or a new one starts
    if (runDir != 0) addSwing(runPeakT, runDir);
    runDir = dir;
    runPeakAbs = 0;
  }
  if (dir != 0 && fabsf(gz) >= runPeakAbs) {
    runPeakAbs = fabsf(gz);
    runPeakT = now;
  }
}

// Direction changes in the last `windowMs`. Two swings in a row in the same direction count once.
int alternatingSwings(uint32_t now, uint32_t windowMs) {
  int count = 0, last = 0;
  for (int i = 0; i < swingCount; i++) {
    if (now - swings[i].t <= windowMs) {
      if (swings[i].dir != last) count++;
      last = swings[i].dir;
    }
  }
  return count;
}

uint32_t firstSwingTime(uint32_t now, uint32_t windowMs) {
  for (int i = 0; i < swingCount; i++) {
    if (now - swings[i].t <= windowMs) return swings[i].t;
  }
  return now;
}

// detecting settings
bool flickPending = false;
uint32_t flickStartT = 0;
float flickBestGy = 0;  // biggest gy since the start, with its sign
float flickBestGz = 0;  // biggest |gz| since the start

bool shaking = false;
uint32_t shakeStartT = 0;      // first swing
uint32_t shakeLastSwingT = 0;  // latest swing
uint32_t lastShakePatternT = 0;
uint32_t shakeDurationMs = 0;
uint32_t quietUntil = 0;  // cooldown: detect nothing before this time

bool timeBefore(uint32_t now, uint32_t t) { return (int32_t)(now - t) < 0; }  // still right when millis() wraps

// The last decision, for the debug build
const char *note = nullptr;
float noteGy = 0, noteGz = 0;

// Takes one new gyro sample. Returns the gesture to report (None if no gesture to report)
Gesture process(uint32_t now, float gy, float gz) {
  trackGz(now, gz);

  bool shakePattern =
      alternatingSwings(now, cfg::SHAKE_WINDOW_MS) >= cfg::SHAKE_SWINGS_NEEDED;
  Gesture out = Gesture::None;

  if (shakePattern) {
    flickPending = false;  // a shake is not a flick
    lastShakePatternT = now;
    if (swingCount > 0) shakeLastSwingT = swings[swingCount - 1].t;
    if (!shaking) {
      shaking = true;
      shakeStartT = firstSwingTime(now, cfg::SHAKE_WINDOW_MS);
      out = Gesture::Shake;
      note = "SHAKE (alternating side-to-side swings)";
      noteGy = 0;
      noteGz = 0;
    }
  }
  if (shaking && now - lastShakePatternT > cfg::SHAKE_END_QUIET_MS) {
    shaking = false;
    quietUntil = now + cfg::SHAKE_COOLDOWN_MS;
    shakeDurationMs = shakeLastSwingT - shakeStartT;
    out = Gesture::ShakeEnd;
    note = "shake burst over";
    noteGy = 0;
    noteGz = 0;
  }
  if (shaking || timeBefore(now, quietUntil)) return out;

  if (!flickPending) {
    if (fabsf(gy) > cfg::FLICK_START_DPS) {
      flickPending = true;
      flickStartT = now;
      flickBestGy = gy;
      flickBestGz = fabsf(gz);
    }
  } else {
    if (fabsf(gy) > fabsf(flickBestGy)) flickBestGy = gy;
    if (fabsf(gz) > flickBestGz) flickBestGz = fabsf(gz);

    if (now - flickStartT >= cfg::FLICK_CONFIRM_MS) {
      flickPending = false;
      quietUntil = now + cfg::FLICK_COOLDOWN_MS;  // whether or not a flick is reported
      bool upDownDominates = fabsf(flickBestGy) > cfg::FLICK_GY_OVER_GZ * flickBestGz;
      bool shakeForming =
          alternatingSwings(now, cfg::SHAKE_WINDOW_MS) >= cfg::SHAKE_FORMING_SWINGS;
      noteGy = flickBestGy;
      noteGz = flickBestGz;
      if (upDownDominates && !shakeForming) {
        out = flickBestGy > 0 ? Gesture::FlickUp : Gesture::FlickDown;
        note = flickBestGy > 0 ? "FLICK UP" : "FLICK DOWN";
      } else if (!upDownDominates) {
        note = "flick ignored: side-to-side turn was as big as up/down";
      } else {
        note = "flick ignored: a shake was forming";
      }
    }
  }
  return out;
}

// prints for debugging
#if GDBG
uint32_t worstReadUs = 0;  // since the last status line
uint32_t samples = 0;      // since the last status line
uint32_t lastReportMs = 0;
bool wasConnected = false;

void printSettings() {
  Serial.println("  [gesture] detector settings:");
  Serial.print("  [gesture]   flick: |gy| > ");
  Serial.print(cfg::FLICK_START_DPS);
  Serial.print(" dps, decide after ");
  Serial.print(cfg::FLICK_CONFIRM_MS);
  Serial.print(" ms, cooldown ");
  Serial.print(cfg::FLICK_COOLDOWN_MS);
  Serial.println(" ms");
  Serial.print("  [gesture]   shake: ");
  Serial.print((uint32_t)cfg::SHAKE_SWINGS_NEEDED);
  Serial.print(" alternating swings beyond ");
  Serial.print(cfg::SHAKE_SWING_DPS);
  Serial.print(" dps within ");
  Serial.print(cfg::SHAKE_WINDOW_MS);
  Serial.println(" ms");
}

void debugPrint(uint32_t readUs, bool gotSample) {
  if (readUs > worstReadUs) worstReadUs = readUs;
  if (gotSample) samples++;

  bool connected = (bool)Serial;
  if (connected && !wasConnected) printSettings();
  wasConnected = connected;
  if (!connected) {
    note = nullptr;
    return;
  }

  if (note != nullptr) {
    Serial.print("  [gesture] t=");
    Serial.print(millis());
    Serial.print(" ms  ");
    Serial.print(note);
    if (noteGy != 0 || noteGz != 0) {
      Serial.print("  (biggest gy ");
      Serial.print(noteGy);
      Serial.print(", biggest |gz| ");
      Serial.print(noteGz);
      Serial.print(" dps)");
    }
    Serial.println("");
    note = nullptr;
  }

  uint32_t now = millis();
  if (now - lastReportMs >= 5000) {
    Serial.print("  [gesture] status: slowest gestureRead ");
    Serial.print(worstReadUs);
    Serial.print(" us, gyro samples/s ");
    Serial.println((float)samples * 1000.0f / (float)(now - lastReportMs));
    lastReportMs = now;
    worstReadUs = 0;
    samples = 0;
  }
}
#endif

// Sensor
// The library starts the sensor, but its reads take ~5 ms, too slow next to 8 ms audio blocks.
// So the gyro registers are read directly over the board's internal I2C bus (Wire1)
#ifndef REPLAY_BUILD
const uint8_t BMI270_ADDR = 0x68;
const uint8_t REG_INT_STATUS_1 = 0x1D;  // GYRO_READY_BIT is set when a new sample is ready; reading clears it
const uint8_t GYRO_READY_BIT = 0x40;
const uint8_t REG_GYRO_DATA = 0x12;     // x, y, z: 2 bytes each, low byte first
const float RAW_PER_DPS = 16.384f;      // +-2000 dps range

bool readRegisters(uint8_t reg, uint8_t *out, uint8_t count) {
  Wire1.beginTransmission(BMI270_ADDR);
  Wire1.write(reg);
  if (Wire1.endTransmission(false) != 0) return false;  // false = keep the bus for the read
  if (Wire1.requestFrom(BMI270_ADDR, count) != count) return false;
  for (uint8_t i = 0; i < count; i++) out[i] = Wire1.read();
  return true;
}

// True if a new sample was ready
bool readGyroFast(float &gx, float &gy, float &gz) {
  uint8_t status;
  if (!readRegisters(REG_INT_STATUS_1, &status, 1)) return false;
  if (!(status & GYRO_READY_BIT)) return false;

  uint8_t b[6];
  if (!readRegisters(REG_GYRO_DATA, b, 6)) return false;
  int16_t rawX = (int16_t)(b[0] | (b[1] << 8));
  int16_t rawY = (int16_t)(b[2] | (b[3] << 8));
  int16_t rawZ = (int16_t)(b[4] | (b[5] << 8));

  // The chip sits rotated on the board; these are the axis directions the library uses
  gx = -rawY / RAW_PER_DPS;
  gy = -rawX / RAW_PER_DPS;
  gz = rawZ / RAW_PER_DPS;
  return true;
}

bool startSensor() {
  if (!IMU.begin()) return false;
  Wire1.setClock(400000);
  return true;
}
#else
bool readGyroFast(float &gx, float &gy, float &gz) {
  if (!IMU.gyroscopeAvailable()) return false;
  IMU.readGyroscope(gx, gy, gz);
  return true;
}
bool startSensor() { return IMU.begin(); }
#endif

}  // namespace

bool gestureBegin() {
  swingCount = 0;
  runDir = 0;
  runPeakAbs = 0;
  flickPending = false;
  shaking = false;
  shakeStartT = 0;
  shakeLastSwingT = 0;
  lastShakePatternT = 0;
  shakeDurationMs = 0;
  quietUntil = 0;
  note = nullptr;
  return startSensor();
}

GestureEvent gestureRead() {
#if GDBG
  uint32_t t0 = micros();
#endif
  GestureEvent event = {Gesture::None, 0};
  bool gotSample = false;

  // At most one sample per call. The sensor makes one about every 10 ms; we are called every ~8 ms
  float gx, gy, gz;
  if (readGyroFast(gx, gy, gz)) {
    gotSample = true;
    event.type = process(millis(), gy, gz);
    if (event.type == Gesture::ShakeEnd) event.durationMs = shakeDurationMs;
  }

#if GDBG
  debugPrint(micros() - t0, gotSample);
#else
  (void)gotSample;
#endif
  return event;
}

#endif
