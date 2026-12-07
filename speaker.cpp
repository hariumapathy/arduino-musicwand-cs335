#include "speaker.h"

static uint32_t nextUs = 0;

// Wait until the next chunk of audio is due, then schedule the one after it.
static void pace(uint32_t periodUs) {
  while ((int32_t)(micros() - nextUs) < 0) {
  }
  // If we fell far behind, start over instead of rushing to catch up.
  if (micros() - nextUs > 20000) nextUs = micros();
  nextUs += periodUs;
}

#if SPEAKER_OUTPUT == SPEAKER_LAPTOP

void speakerBegin() {
  Serial.begin(115200);  // USB serial ignores the baud rate
}

void speakerWrite(const int16_t *samples) {
  pace(SPEAKER_BLOCK * 1000000UL / SPEAKER_RATE);
  if (Serial) {  // only send while the laptop is listening
    Serial.write((const uint8_t *)samples, SPEAKER_BLOCK * sizeof(int16_t));
  }
}

#elif SPEAKER_OUTPUT == SPEAKER_MCP4725

#include <Adafruit_MCP4725.h>
#include <Wire.h>

static Adafruit_MCP4725 dac;

void speakerBegin() {
  dac.begin(0x62);  // default address; some breakouts differ
  Wire.setClock(400000);
}

void speakerWrite(const int16_t *samples) {
  for (size_t i = 0; i < SPEAKER_BLOCK; i++) {
    pace(1000000UL / SPEAKER_RATE);
    // Signed 16-bit to the DAC's unsigned 12-bit range.
    dac.setVoltage((uint16_t)(samples[i] + 32768) >> 4, false, 400000);
  }
}

#elif SPEAKER_OUTPUT == SPEAKER_NONE

void speakerBegin() {
  Serial.begin(115200);
}

void speakerWrite(const int16_t *) {
  pace(SPEAKER_BLOCK * 1000000UL / SPEAKER_RATE);  // keep the same timing
}

#else
#error "Unknown SPEAKER_OUTPUT"
#endif
