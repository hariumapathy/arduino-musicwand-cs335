// Plays raw 8 kHz, signed 16-bit, little-endian, mono samples from memory.
#pragma once
#include "song_source.h"

class PcmSource : public SongSource {
 public:
  PcmSource(const uint8_t *data, size_t bytes) : data_(data), count_(bytes / 2) {}

  bool begin() override;
  void read(int16_t *out, size_t count) override;

 private:
  const uint8_t *data_;
  size_t count_;
  size_t pos_ = 0;
};
