#include "midi_source.h"

#include <math.h>
#include <string.h>

static uint32_t bigEndian(const uint8_t *p, int bytes) {
  uint32_t value = 0;
  for (int i = 0; i < bytes; i++) value = (value << 8) | p[i];
  return value;
}

bool MidiSource::begin() {
  trackCount_ = 0;
  memset(voices_, 0, sizeof(voices_));

  // Header: "MThd", length, format, track count, ticks per quarter note.
  if (size_ < 14 || memcmp(data_, "MThd", 4) != 0) return false;
  uint32_t headerLength = bigEndian(data_ + 4, 4);
  uint16_t division = bigEndian(data_ + 12, 2);
  if (headerLength < 6 || headerLength > size_ - 8) return false;
  if (bigEndian(data_ + 8, 2) > 1) return false;           // format 2
  if (division == 0 || (division & 0x8000)) return false;  // SMPTE timing
  ticksPerQuarter_ = division;

  size_t offset = 8 + headerLength;
  while (offset + 8 <= size_ && trackCount_ < MAX_TRACKS) {
    uint32_t length = bigEndian(data_ + offset + 4, 4);
    if (length > size_ - offset - 8) {  // truncated file
      trackCount_ = 0;  // so read() ignores the tracks found so far
      return false;
    }
    if (memcmp(data_ + offset, "MTrk", 4) == 0) {
      Track &track = tracks_[trackCount_++];
      track.start = data_ + offset + 8;
      track.end = track.start + length;
    }
    offset += 8 + length;
  }
  if (trackCount_ == 0) return false;

  rewind();
  return true;
}

void MidiSource::rewind() {
  tick_ = 0;
  microsPerQuarter_ = 500000;
  updateSpeed();
  for (int i = 0; i < trackCount_; i++) {
    Track &track = tracks_[i];
    track.pos = track.start;
    track.nextTick = 0;
    track.status = 0;
    track.done = false;
    readDelta(track);
  }
  for (Voice &voice : voices_) voice.held = false;  // let notes fade out
}

bool MidiSource::setTempo(float factor) {
  if (!(factor > 0)) return false;
  tempoFactor_ = factor;
  updateSpeed();
  return true;
}

bool MidiSource::setPitch(int semitones) {
  semitones_ = semitones;
  for (Voice &voice : voices_) voice.step = stepFor(voice.note);
  return true;
}

void MidiSource::updateSpeed() {
  ticksPerSample_ = (double)ticksPerQuarter_ * 1000000.0 * tempoFactor_ /
                    ((double)microsPerQuarter_ * RATE);
}

// MIDI numbers are stored 7 bits per byte; the top bit means "more follows".
bool MidiSource::readNumber(Track &track, uint32_t &value) {
  value = 0;
  for (int i = 0; i < 4 && track.pos < track.end; i++) {
    uint8_t byte = *track.pos++;
    value = (value << 7) | (byte & 0x7F);
    if (!(byte & 0x80)) return true;
  }
  return false;
}

void MidiSource::readDelta(Track &track) {
  uint32_t delta;
  if (readNumber(track, delta)) {
    track.nextTick += delta;
  } else {
    track.done = true;
  }
}

void MidiSource::runEvent(Track &track) {
  if (track.pos >= track.end) {
    track.done = true;
    return;
  }
  if (*track.pos & 0x80) track.status = *track.pos++;
  uint8_t status = track.status;
  size_t left = track.end - track.pos;

  if (status == 0xFF || status == 0xF0 || status == 0xF7) {
    uint8_t type = 0;
    if (status == 0xFF) {
      if (left == 0) {
        track.done = true;
        return;
      }
      type = *track.pos++;
    }
    uint32_t length;
    if (!readNumber(track, length) || length > (size_t)(track.end - track.pos)) {
      track.done = true;
      return;
    }
    if (status == 0xFF && type == 0x51 && length == 3) {
      uint32_t tempo = bigEndian(track.pos, 3);
      if (tempo > 0) {
        microsPerQuarter_ = tempo;
        updateSpeed();
      }
    }
    if (status == 0xFF && type == 0x2F) track.done = true;  // end of track
    track.pos += length;
    track.status = 0;
    return;
  }

  uint8_t kind = status & 0xF0;
  size_t needed = (kind == 0xC0 || kind == 0xD0) ? 1 : 2;
  if (kind < 0x80 || kind == 0xF0 || left < needed) {
    track.done = true;  // not a valid event
    return;
  }
  uint8_t channel = status & 0x0F;
  if (kind == 0x90 && track.pos[1] > 0) {
    noteOn(channel, track.pos[0] & 0x7F, track.pos[1] & 0x7F);
  } else if (kind == 0x80 || kind == 0x90) {  // note on at velocity 0 is off
    noteOff(channel, track.pos[0] & 0x7F);
  }
  track.pos += needed;
}

void MidiSource::runDueEvents() {
  bool playing = false;
  for (int i = 0; i < trackCount_; i++) {
    Track &track = tracks_[i];
    while (!track.done && track.nextTick <= tick_) {
      runEvent(track);
      if (!track.done) readDelta(track);
    }
    if (!track.done) playing = true;
  }
  if (!playing) rewind();  // loop the song
}

uint32_t MidiSource::stepFor(uint8_t note) const {
  int shifted = note + semitones_;
  if (shifted < 0) shifted = 0;
  if (shifted > 107) shifted = 107;  // higher would exceed half the sample rate
  float freq = 440.0f * powf(2.0f, (shifted - 69) / 12.0f);
  return (uint32_t)(freq / RATE * 4294967296.0f);
}

void MidiSource::noteOn(uint8_t channel, uint8_t note, uint8_t velocity) {
  if (channel == 9) return;  // drums

  // Use a free voice, else a released one, else the oldest.
  Voice *best = &voices_[0];
  int bestRank = 3;
  for (Voice &voice : voices_) {
    int rank = !voice.active ? 0 : !voice.held ? 1 : 2;
    if (rank < bestRank || (rank == bestRank && voice.age < best->age)) {
      best = &voice;
      bestRank = rank;
    }
  }
  best->active = true;
  best->held = true;
  best->attacking = true;
  best->note = note;
  best->channel = channel;
  best->phase = 0;
  best->step = stepFor(note);
  best->age = ++noteCounter_;
  best->level = 0;
  best->peak = velocity / 127.0f;
}

void MidiSource::noteOff(uint8_t channel, uint8_t note) {
  for (Voice &voice : voices_) {
    if (voice.held && voice.note == note && voice.channel == channel) {
      voice.held = false;
    }
  }
}

void MidiSource::read(int16_t *out, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (trackCount_ > 0) {
      runDueEvents();
      tick_ += ticksPerSample_;
    }

    float mix = 0;
    for (Voice &voice : voices_) {
      if (!voice.active) continue;

      if (!voice.held) {
        voice.level *= 0.995f;  // quick release
      } else if (voice.attacking) {
        voice.level += 0.025f;  // 5 ms attack
        if (voice.level >= 1.0f) {
          voice.level = 1.0f;
          voice.attacking = false;
        }
      } else {
        voice.level *= 0.9998f;  // slow fade while held
      }
      if (!voice.attacking && voice.level < 0.001f) voice.active = false;
      if (!voice.held) voice.attacking = false;

      // Triangle wave from the top 16 bits of the phase: -1 to 1.
      voice.phase += voice.step;
      int32_t p = voice.phase >> 16;
      int32_t triangle = (p < 32768 ? p : 65535 - p) - 16384;
      mix += triangle / 16384.0f * voice.level * voice.peak;
    }

    // 4000 per voice leaves room for all 8 at once without clipping.
    out[i] = (int16_t)(mix * 4000.0f);
  }
}
