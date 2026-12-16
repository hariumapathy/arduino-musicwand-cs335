// Plays songs from the microSD card: SONG1.WAV ... SONG20.WAV in the card's top folder.
// Each must be WAV, PCM signed 16-bit, mono, 8000 Hz (how to make one: docs/audio/SD_SONG_FORMAT.md).
// Used only when built with -DSONG_SD; if no valid song is found, audio.cpp plays the built-in song instead.
//
// Decisions (Hari, 12/10): Arduino "SD" library; all valid SONG1..SONG20 are used (missing or wrong ones are
// skipped, with the reason printed); the current song loops; nextSong()/previousSong() are called by the
// NEXT / PREVIOUS buttons (src/controls, 12/11).
//
// Wiring: SCLK D13, MISO D12, MOSI D11, CS (chosen in the constructor, D10), VCC 3V3, GND.
#pragma once
#include <SD.h>

#include "song_source.h"

class SdSource : public SongSource {
 public:
  static const int MAX_SONGS = 20;  // 9 until 12/16 (Hari); at most 31, the bits in skippedMask_

  explicit SdSource(int csPin) : cs_(csPin) {}

  // Starts the card, checks SONG1..SONG20, opens the first valid one. False if the card or no valid song is found.
  bool begin() override;

  // Hands out samples from a 250 ms read-ahead buffer and refills it from the card. Loops at the song's end.
  void read(int16_t *out, size_t count) override;

  // Song switching (not connected to a gesture yet). Wrap around at the ends. False if there is only one song.
  bool nextSong();
  bool previousSong();

  int songCount() const { return count_; }
  int currentSongNumber() const { return count_ ? numbers_[current_] : 0; }  // 1..20, as in the file name
  uint32_t starvedSamples() const { return starved_; }  // samples the card did not deliver in time (should be 0)

  // One line for the Serial Monitor, e.g. "card OK; valid: SONG1 SONG2; skipped: SONG3" or "card not found".
  void printSummary(Print &out) const;

 private:
  struct WavInfo {
    uint32_t dataStart;  // byte position of the first sample in the file
    uint32_t dataBytes;  // number of sample bytes
  };

  bool checkWav(File &f, WavInfo &info, const char *name);
  bool openSong(int index);
  void refill(int maxReads);

  int cs_;
  bool cardFound_ = false;
  uint32_t skippedMask_ = 0;  // bit n set = SONGn.WAV exists but was skipped (wrong format)
  struct SkipInfo {
    const char *why;  // short reason
    uint32_t rate;
    uint16_t channels, bits, format;  // 0 if the header was not read that far
  };
  SkipInfo skips_[MAX_SONGS + 1] = {};  // indexed by song number 1..20
  int checking_ = 0;                    // song number being checked (for recording the reason)
  int count_ = 0;
  int current_ = 0;
  uint8_t numbers_[MAX_SONGS];  // which SONGn files are valid, e.g. {1, 3, 4}
  WavInfo infos_[MAX_SONGS];
  File file_;
  uint32_t left_ = 0;  // sample bytes left before the song's end (then jump back to its start)

  // Read-ahead buffer: 4096 bytes = 2048 samples = 256 ms at 8 kHz. Size must be a power of two.
  static const uint32_t BUF_BYTES = 4096;
  uint8_t buf_[BUF_BYTES];
  uint32_t bufHead_ = 0;  // where the next byte from the card goes
  uint32_t bufTail_ = 0;  // where the next byte to play is
  uint32_t starved_ = 0;
  uint32_t slowestReadUs_ = 0;  // longest single card read (the main loop waits during it)
  uint32_t slowestLoopSeekUs_ = 0;  // longest jump back to the song's start
  uint32_t loops_ = 0;
};
