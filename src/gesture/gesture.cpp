// GESTURE SIDE. Detects flick up, flick down and shake from the gyroscope.
//
// How it works (the reasoning and measurements are in the project notes):
//   - The gyroscope reports how fast the board is rotating, in degrees/second.
//     gy = the up/down wrist rotation (flicks), gz = the side-to-side one (shakes).
//   - Flick: gy goes past a threshold. We then WAIT a short time, so we see the
//     whole flick and pick the direction from its biggest swing, and only then
//     report it. After any gesture there is a cooldown, so the "return stroke"
//     of a flick is not mistaken for a second flick.
//   - Shake: several quick swings of gz that alternate in direction. We only
//     report it once enough swings have been seen, and only once per burst.
//   - Anything that doesn't clearly match (gentle motion, mixed motion) reports nothing.
//
// All the numbers a person may want to tune are in `cfg` right below.
// They were chosen from recordings of 2 people, not proven.
//
// Debug text: build with -DSPEAKER_OUTPUT=3 -DGESTURE_DEBUG to see every decision
// printed over USB (see README.md, "Build flags").
#include "gesture.h"

#ifndef FAKE_GESTURES  // gesture_fake.cpp takes over when this is defined

#include <Arduino.h>
#include <Arduino_BMI270_BMM150.h>
#include <math.h>
#include <stdint.h>
#ifndef REPLAY_BUILD
#include <Wire.h>  // I2C: the 2-wire bus the board uses to talk to its sensors
#endif

// Debug text is only allowed when no audio is going over USB and -DGESTURE_DEBUG is set.
#if defined(GESTURE_DEBUG)
#include "../speaker/speaker.h"
#if SPEAKER_OUTPUT == SPEAKER_NONE
#define GDBG 1
#endif
#endif

namespace cfg {
// ---- Flick (up/down) --------------------------------------------------------
const float FLICK_START_DPS = 500;      // |gy| must pass this to start a flick
const uint32_t FLICK_CONFIRM_MS = 200;  // wait this long before deciding (accuracy over speed)
const uint32_t FLICK_COOLDOWN_MS = 500; // ignore everything this long after a flick
// A flick is mostly an up/down rotation. If the side-to-side rotation (gz) is as big
// as the up/down one, it is probably a shake, not a flick.
const float FLICK_GY_OVER_GZ = 1.0f;

// ---- Shake (side to side) ---------------------------------------------------
const float SHAKE_SWING_DPS = 250;       // a swing counts if |gz| passes this
const int SHAKE_SWINGS_NEEDED = 4;       // alternating swings required...
const uint32_t SHAKE_WINDOW_MS = 600;    // ...within this time
const uint32_t SHAKE_END_QUIET_MS = 500; // the burst is over after this long without a shake pattern
const uint32_t SHAKE_COOLDOWN_MS = 300;  // ignore everything this long after a burst ends

// Don't report a flick if a shake looks like it is about to be confirmed.
const int SHAKE_FORMING_SWINGS = 3;

}  // namespace cfg

// ---- Small helper: remembers the last few gz swings ---------------------------
// A "swing" is one stretch of time during which gz stays beyond +-SHAKE_SWING_DPS in one
// direction. It is recorded (time of its biggest point, direction) when that stretch ends.
namespace {

const int MAX_SWINGS = 8;
struct Swing {
  uint32_t t;
  int8_t dir;  // +1 or -1
};
Swing swings[MAX_SWINGS];
int swingCount = 0;  // oldest first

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

// Track gz swings. Call with every new sample.
void trackGz(uint32_t now, float gz) {
  int dir = 0;
  if (gz > cfg::SHAKE_SWING_DPS) dir = 1;
  else if (gz < -cfg::SHAKE_SWING_DPS) dir = -1;

  if (dir != runDir) {  // the swing in progress just ended (or a new one starts)
    if (runDir != 0) addSwing(runPeakT, runDir);
    runDir = dir;
    runPeakAbs = 0;
  }
  if (dir != 0 && fabsf(gz) >= runPeakAbs) {
    runPeakAbs = fabsf(gz);
    runPeakT = now;
  }
}

// How many alternating-direction swings happened in the last `windowMs`?
// (Two swings in a row in the same direction count once.)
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

// Time of the oldest swing in the last `windowMs` (the first swing of a shake being recognised now).
uint32_t firstSwingTime(uint32_t now, uint32_t windowMs) {
  for (int i = 0; i < swingCount; i++) {
    if (now - swings[i].t <= windowMs) return swings[i].t;
  }
  return now;
}

// ---- Detector state ---------------------------------------------------------
bool flickPending = false;
uint32_t flickStartT = 0;
float flickBestGy = 0;  // signed gy with the biggest size seen since the start
float flickBestGz = 0;  // biggest |gz| seen since the start

bool shaking = false;  // inside a shake burst (already reported)
uint32_t shakeStartT = 0;      // time of this burst's first swing
uint32_t shakeLastSwingT = 0;  // time of its latest swing
uint32_t lastShakePatternT = 0;
uint32_t shakeDurationMs = 0;  // for the ShakeEnd report: first swing to last swing (Hari, 12/11)
uint32_t quietUntil = 0;  // no detections before this time (cooldown)

bool timeBefore(uint32_t now, uint32_t t) { return (int32_t)(now - t) < 0; }

// Hook for later: return false to ignore all gestures (for example, a button
// that must be held). Always true for now.
bool gestureEnabled() { return true; }

// A short note about the last decision, so the debug build can print WHY something
// happened. Filling these in costs almost nothing; they are only printed in debug builds.
const char *note = nullptr;  // nullptr = nothing to say this sample
float noteGy = 0, noteGz = 0;

// Feed one new gyro sample. Returns the gesture to report (usually None).
Gesture process(uint32_t now, float gy, float gz) {
  trackGz(now, gz);

  // --- shake pattern check ---
  bool shakePattern =
      alternatingSwings(now, cfg::SHAKE_WINDOW_MS) >= cfg::SHAKE_SWINGS_NEEDED;
  Gesture out = Gesture::None;

  if (shakePattern) {
    flickPending = false;  // a shake is not a flick
    lastShakePatternT = now;
    if (swingCount > 0) shakeLastSwingT = swings[swingCount - 1].t;
    if (!shaking) {  // first time in this burst: report it once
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
    out = Gesture::ShakeEnd;  // reported once per burst, like Shake (12/11: the echo lasts longer after longer shakes)
    note = "shake burst over";
    noteGy = 0;
    noteGz = 0;
  }
  if (shaking || timeBefore(now, quietUntil)) return out;

  // --- flick check ---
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
      quietUntil = now + cfg::FLICK_COOLDOWN_MS;  // cooldown whether or not we report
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

// ---- Debug printing (only in debug builds) -------------------------------------
#if GDBG
uint32_t worstReadUs = 0;  // slowest gestureRead() since the last status line
uint32_t samples = 0;      // gyro samples since the last status line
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

  // Print the settings each time a serial monitor connects, so every log says
  // which numbers were used.
  bool connected = (bool)Serial;
  if (connected && !wasConnected) printSettings();
  wasConnected = connected;
  if (!connected) {  // nobody is listening: don't print (and never block)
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

// ---- Fast gyro read -----------------------------------------------------------
// The IMU library is used to START the sensor (IMU.begin() does the hard setup).
// For the reads we talk to the sensor chip ourselves, because the library's reads
// are slow (~5 ms: it waits 450 us after every register read, and does 3 reads).
// The audio needs gestureRead() to stay under ~2 ms. This read takes ~0.5 ms.
//
// The sensor (BMI270) is a chip on the board's internal I2C bus, called Wire1.
// Its "registers" are numbered memory slots we can read:
//   0x1D  INT_STATUS_1: bit 0x40 is 1 when a new gyro sample is ready (reading it resets it)
//   0x12..0x17  the newest gyro sample: x, y, z, each 2 bytes, low byte first
#ifndef REPLAY_BUILD  // on the PC replay test there is no I2C bus: use the stand-in IMU instead
const uint8_t BMI270_ADDR = 0x68;      // the sensor's I2C address on this board
const uint8_t REG_INT_STATUS_1 = 0x1D;
const uint8_t REG_GYRO_DATA = 0x12;
const uint8_t GYRO_READY_BIT = 0x40;
const float RAW_PER_DPS = 16.384f;     // +-2000 dps range: 32768 raw units / 2000 dps

// Read `count` bytes starting at register `reg`. Returns false on an I2C error.
bool readRegisters(uint8_t reg, uint8_t *out, uint8_t count) {
  Wire1.beginTransmission(BMI270_ADDR);  // "sensor, listen"
  Wire1.write(reg);                      // "I want register reg"
  if (Wire1.endTransmission(false) != 0) return false;  // false = keep the bus for the read
  if (Wire1.requestFrom(BMI270_ADDR, count) != count) return false;  // "send me count bytes"
  for (uint8_t i = 0; i < count; i++) out[i] = Wire1.read();
  return true;
}

// If a new gyro sample is ready, put it in gx, gy, gz (dps) and return true.
bool readGyroFast(float &gx, float &gy, float &gz) {
  uint8_t status;
  if (!readRegisters(REG_INT_STATUS_1, &status, 1)) return false;
  if (!(status & GYRO_READY_BIT)) return false;  // no new sample yet

  uint8_t b[6];
  if (!readRegisters(REG_GYRO_DATA, b, 6)) return false;
  int16_t rawX = (int16_t)(b[0] | (b[1] << 8));  // glue low byte + high byte into one number
  int16_t rawY = (int16_t)(b[2] | (b[3] << 8));
  int16_t rawZ = (int16_t)(b[4] | (b[5] << 8));

  // Same axis directions as the library uses on the Nano 33 BLE (so the recordings,
  // which were made with the library, still match): the chip sits rotated on the board.
  gx = -rawY / RAW_PER_DPS;
  gy = -rawX / RAW_PER_DPS;
  gz = rawZ / RAW_PER_DPS;
  return true;
}

bool startSensor() {
  if (!IMU.begin()) return false;
  Wire1.setClock(400000);  // 400 kHz I2C instead of 100 kHz (all sensors on Wire1 support it)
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
  // Start from a clean slate (also lets the PC test replay many recordings in a row).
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
  GestureEvent event = {Gesture::None, 0 /*, 0.0f */};
  bool gotSample = false;

  // Take at most one new sample per call, so this always returns quickly.
  // (The sensor makes a new reading about every 10 ms; we are called every ~8 ms.)
  float gx, gy, gz;  // degrees per second
  if (readGyroFast(gx, gy, gz)) {
    gotSample = true;
    if (gestureEnabled()) {
      event.type = process(millis(), gy, gz);
      if (event.type == Gesture::ShakeEnd) event.durationMs = shakeDurationMs;
    }
  }

#if GDBG
  debugPrint(micros() - t0, gotSample);  // time measured BEFORE printing
#else
  (void)gotSample;
#endif
  return event;
}

#endif
