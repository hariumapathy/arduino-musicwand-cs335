// Something that produces a song, whatever format it is stored in
#pragma once
#include <stddef.h>
#include <stdint.h>

// The wand plays songs from the microSD card. For testing only (not used for final demo):
// -DSONG_BUILTIN plays just the recording stored in the program
#if !defined(SONG_SD) && !defined(SONG_BUILTIN)
#define SONG_SD
#endif

class SongSource {
 public:
  static const uint32_t RATE = 8000;  // output samples per second, mono channel

  virtual ~SongSource() {}

  // Start from the beginning; returns false if the song data is unusable
  virtual bool begin() = 0;

  // Fill "count" samples, looping at the end of the song
  virtual void read(int16_t *out, size_t count) = 0;
};
