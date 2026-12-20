// Testing only (-DSONG_MIDI): plays a Standard MIDI File (.mid) from memory on a small built-in synth.
//
// Supported: formats 0 and 1, notes, velocity and tempo changes.
// Ignored: instruments, sustain pedal, pitch bend and drums (channel 10).
#pragma once
#include "song_source.h"

class MidiSource : public SongSource {
 public:
  MidiSource(const uint8_t *data, size_t size) : data_(data), size_(size) {}

  bool begin() override;
  void read(int16_t *out, size_t count) override;
  bool setTempo(float factor) override;
  bool setPitch(int semitones) override;

 private:
  static const int MAX_TRACKS = 24;
  static const int MAX_VOICES = 8;  // notes that can sound at once

  struct Track {
    const uint8_t *start;
    const uint8_t *end;
    const uint8_t *pos;
    uint32_t nextTick;  // when the event at `pos` happens
    uint8_t status;     // last status byte, for "running status"
    bool done;
  };

  struct Voice {
    bool active;
    bool held;  // key still down
    bool attacking;
    uint8_t note;
    uint8_t channel;
    uint32_t phase;
    uint32_t step;
    uint32_t age;
    float level;  // envelope, 0 to 1
    float peak;   // loudness from velocity
  };

  void rewind();
  void runDueEvents();
  void runEvent(Track &track);
  bool readNumber(Track &track, uint32_t &value);
  void readDelta(Track &track);
  void noteOn(uint8_t channel, uint8_t note, uint8_t velocity);
  void noteOff(uint8_t channel, uint8_t note);
  uint32_t stepFor(uint8_t note) const;
  void updateSpeed();

  const uint8_t *data_;
  size_t size_;
  Track tracks_[MAX_TRACKS];
  Voice voices_[MAX_VOICES] = {};
  int trackCount_ = 0;
  uint16_t ticksPerQuarter_ = 96;
  uint32_t microsPerQuarter_ = 500000;  // 120 beats per minute
  float tempoFactor_ = 1.0f;
  int semitones_ = 0;
  double tick_ = 0;  // current position in the song
  double ticksPerSample_ = 0;
  uint32_t noteCounter_ = 0;
};
