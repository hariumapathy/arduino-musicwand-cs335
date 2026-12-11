#include "pcm_source.h"

bool PcmSource::begin() {
  pos_ = 0;
  return count_ > 0;
}

void PcmSource::read(int16_t *out, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (count_ == 0) {
      out[i] = 0;
      continue;
    }
    out[i] = (int16_t)(data_[2 * pos_] | (data_[2 * pos_ + 1] << 8));
    pos_ = (pos_ + 1) % count_;
  }
}
