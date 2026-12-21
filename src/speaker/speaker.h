// Where the sound goes: MCP4725 DAC -> low-pass filter -> amplifier -> speaker
#pragma once
#include <Arduino.h>

// Audio format: mono, signed 16-bit
const uint32_t SPEAKER_RATE = 8000;
const size_t SPEAKER_BLOCK = 64;  // samples per write (8 ms)

void speakerBegin();

// Plays SPEAKER_BLOCK samples; waits as needed, keeps the whole loop running in real time
void speakerWrite(const int16_t *samples);
