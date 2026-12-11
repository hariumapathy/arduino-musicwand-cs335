// Cleaner sound check: a smooth 440 Hz sine tone that fades in and out (2 s on, 1 s off), forever.
// Tones alternate: BIG swing, then SMALL swing (quieter), then BIG again, ...
// Compare with dac_test (square wave). If this sounds clean, the board, DAC, amp, speaker and power are fine,
// and any scratch in the song comes from timing. If this still scratches, look at hardware or volume.
//
// The math (full explanation in docs/hardware/SINE_TEST_MATH.md):
//   A sound wave:        s(t) = sin(2*pi*f*t)                 f = 440 Hz, t in seconds
//   Sampled every 1/fs:  s[n] = sin(2*pi*f*n/fs)              fs = 4000 samples per second, n = 0, 1, 2, ...
//   Kept as a running angle ("phase") that grows by 2*pi*f/fs each sample and wraps at 2*pi.
//   Turned into a DAC number: value = 2048 + envelope * amplitude * sin(phase)    (2048 = middle = silence)
//
// Why 4000 samples per second and not 8000: one DAC write takes ~135 us even with the short command used below
// (measured with tools/sketches/dac_timing), so 8000/s (125 us each) is impossible. 4000/s gives 250 us each.
// No text is printed while the tone plays, so USB printing cannot cause glitches.
#include <Wire.h>
#include <math.h>

const uint8_t DAC_ADDR = 0x62;     // found by dac_test
const float TONE_HZ = 440.0f;      // pitch: the A that orchestras tune to
const uint32_t RATE = 4000;        // samples per second
const uint32_t PERIOD_US = 1000000UL / RATE;  // 250 us between samples
// Swing in DAC steps. Tones alternate BIG (450 = about +-0.36 V, same as dac_test) and SMALL (120 = about +-0.10 V),
// to tell amp overload (small one sounds cleaner, not just quieter) from other causes (both sound the same).
const float AMP_BIG = 450.0f;
const float AMP_SMALL = 120.0f;
const uint16_t MIDDLE = 2048;      // middle of 0..4095 = 1.65 V = cone at rest
const uint32_t TONE_SAMPLES = 2 * RATE;   // 2 s of tone
const uint32_t SILENCE_SAMPLES = RATE;    // 1 s of silence
const uint32_t FADE_SAMPLES = RATE / 20;  // 50 ms fade in and fade out (no clicks)

// Writes one number (0..4095) with the DAC's 2-byte "fast mode" command.
// Byte 1: 0 0 (fast mode) 0 0 (power on) then the top 4 bits of the value. Byte 2: the low 8 bits.
static void dacWrite(uint16_t value) {
  Wire.beginTransmission(DAC_ADDR);
  Wire.write((uint8_t)((value >> 8) & 0x0F));
  Wire.write((uint8_t)(value & 0xFF));
  Wire.endTransmission();
}

// How loud the tone is at sample number i of the 2 s tone: 0 = silent, 1 = full.
// Rises smoothly over the first 50 ms and falls over the last 50 ms (half a cosine curve, so no sharp corners).
static float envelope(uint32_t i) {
  if (i < FADE_SAMPLES) return 0.5f - 0.5f * cosf(PI * i / FADE_SAMPLES);
  uint32_t left = TONE_SAMPLES - i;
  if (left < FADE_SAMPLES) return 0.5f - 0.5f * cosf(PI * left / FADE_SAMPLES);
  return 1.0f;
}

void setup() {
  Serial.begin(115200);
  uint32_t start = millis();
  while (!Serial && millis() - start < 3000) {
  }  // wait up to 3 s for a Serial Monitor (optional)
  Wire.begin();
  Wire.setClock(400000);
  dacWrite(MIDDLE);
  Serial.println("Sine test: 440 Hz, 2 s on (with fades), 1 s off. Text appears only during the silence.");
}

void loop() {
  static float phase = 0.0f;  // the angle inside the current wave cycle, 0 .. 2*pi
  const float step = 2.0f * PI * TONE_HZ / RATE;  // how far the angle moves per sample (0.691 rad = 39.6 deg)
  static uint32_t nextUs = 0;
  static uint32_t late = 0;  // samples that started late (should stay 0)

  static bool big = true;
  const float amplitude = big ? AMP_BIG : AMP_SMALL;
  nextUs = micros() + PERIOD_US;  // fresh start for each tone, even if printing was slow

  // One tone + one silence = 3 s = 12000 samples.
  for (uint32_t i = 0; i < TONE_SAMPLES + SILENCE_SAMPLES; i++) {
    // Wait for this sample's time slot. nextUs moves forward by exactly 250 us each time, so the timing never drifts.
    if (i < TONE_SAMPLES && (int32_t)(micros() - nextUs) > (int32_t)PERIOD_US) late++;
    while ((int32_t)(micros() - nextUs) < 0) {
    }
    nextUs += PERIOD_US;

    if (i < TONE_SAMPLES) {
      float s = sinf(phase);                              // -1 .. +1
      float v = MIDDLE + envelope(i) * amplitude * s;     // around 2048
      dacWrite((uint16_t)lroundf(v));
      phase += step;
      if (phase >= 2.0f * PI) phase -= 2.0f * PI;         // keep the angle small (same wave, better precision)
    } else {
      dacWrite(MIDDLE);
      if (i == TONE_SAMPLES && Serial) {  // start of the silence: report (only if a monitor is open)
        Serial.print(big ? "BIG tone done, late samples: " : "small tone done, late samples: ");
        Serial.println(late);
        late = 0;
      }
    }
  }
  phase = 0.0f;  // start each tone at angle 0 (value 2048), matching the fade-in
  big = !big;    // alternate big and small tones
}
