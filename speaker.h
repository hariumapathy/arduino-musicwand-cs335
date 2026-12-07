#pragma once
#include <Arduino.h>

#define SPEAKER_LAPTOP 1   // stream samples over USB; play them with ./listen.sh
#define SPEAKER_MCP4725 2  // MCP4725 DAC -> amplifier -> wired speaker

// Change this line when the real speaker arrives.
#define SPEAKER_OUTPUT SPEAKER_LAPTOP

// Audio format: mono, signed 16-bit. listen.sh must use the same rate.
const uint32_t SPEAKER_RATE = 8000;
const size_t SPEAKER_BLOCK = 64;  // samples per write (8 ms)

void speakerBegin();

// Plays SPEAKER_BLOCK samples. Waits as needed so audio runs in real time.
void speakerWrite(const int16_t *samples);
