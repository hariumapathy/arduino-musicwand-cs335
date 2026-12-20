// Something that produces a song, whatever format it is stored in
#pragma once
#include <stddef.h>
#include <stdint.h>

// The wand plays songs from the microSD card. For testing only (not used for final demo):
// -DSONG_BUILTIN plays just the recording stored in the program, -DSONG_MIDI plays a small MIDI tune
#if !defined(SONG_SD) && !defined(SONG_BUILTIN) && !defined(SONG_MIDI)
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

  // factor: 1.0 is as written, 2.0 is twice as fast
  // Returns false if this format cannot do it
  virtual bool setTempo(float factor) {
    (void)factor;
    return false;
  }

  // Shift up or down from the written key; returns false if unsupported
  virtual bool setPitch(int semitones) {
    (void)semitones;
    return false;
  }
};
