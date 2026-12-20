// Where the sound goes.
#pragma once
#include <Arduino.h>

#define SPEAKER_LAPTOP 1   // testing only: stream samples over USB, play them with tools/listen.py or listen.sh
#define SPEAKER_MCP4725 2  // the wand: MCP4725 DAC -> amplifier -> speaker
#define SPEAKER_NONE 3     // testing only: no sound

// The wand's own speaker, unless a build flag such as -DSPEAKER_OUTPUT=1 says otherwise.
#ifndef SPEAKER_OUTPUT
#define SPEAKER_OUTPUT SPEAKER_MCP4725
#endif

// Audio format: mono, signed 16-bit.
const uint32_t SPEAKER_RATE = 8000;
const size_t SPEAKER_BLOCK = 64;  // samples per write (8 ms)

void speakerBegin();

// Plays SPEAKER_BLOCK samples. Waits as needed, which keeps the whole loop running in real time.
void speakerWrite(const int16_t *samples);
