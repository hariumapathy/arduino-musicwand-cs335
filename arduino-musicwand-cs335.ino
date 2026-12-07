// Speaker test: a low beep, a high beep, then a pause, repeating.
#include "speaker.h"

static int16_t block[SPEAKER_BLOCK];
static uint32_t sampleCount = 0;
static float phase = 0;

void setup() {
  speakerBegin();
}

void loop() {
  for (size_t i = 0; i < SPEAKER_BLOCK; i++) {
    // Each step of the pattern lasts half a second.
    uint32_t step = (sampleCount / (SPEAKER_RATE / 2)) % 3;
    float freq = step == 0 ? 440.0f : step == 1 ? 660.0f : 0.0f;

    phase += 2.0f * PI * freq / SPEAKER_RATE;
    if (phase >= 2.0f * PI) phase -= 2.0f * PI;
    block[i] = freq > 0 ? (int16_t)(8000.0f * sinf(phase)) : 0;
    sampleCount++;
  }
  speakerWrite(block);
}
