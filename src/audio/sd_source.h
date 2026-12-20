// Plays SONG1.WAV ... SONG20.WAV from the top folder of the microSD card (FAT32).
// Format: WAV, PCM signed 16-bit, mono, 8000 Hz (see docs/SONGS.md). Missing or wrong files are skipped.
// Wiring: SCLK D13, MISO D12, MOSI D11, CS D10, VCC 3V3, GND.
#pragma once
#include <SD.h>

#include "song_source.h"

class SdSource : public SongSource {
 public:
  static const int MAX_SONGS = 20;  // at most 31, the bits in skippedMask_

  explicit SdSource(int csPin) : cs_(csPin) {}

  // Checks all songs and opens the first valid one. False if there is no card or no valid song.
  bool begin() override;

  void read(int16_t *out, size_t count) override;

  // Both wrap around. False if there is only one song.
  bool nextSong();
  bool previousSong();

  int songCount() const { return count_; }
  int currentSongNumber() const { return count_ ? numbers_[current_] : 0; }  // 1..20, as in the file name
  uint32_t starvedSamples() const { return starved_; }  // not delivered by the card in time (should be 0)

  void printSummary(Print &out) const;

 private:
  struct WavInfo {
    uint32_t dataStart;  // file position of the first sample
    uint32_t dataBytes;
  };

  bool checkWav(File &f, WavInfo &info, const char *name);
  bool openSong(int index);
  void refill(int maxReads);

  int cs_;
  bool cardFound_ = false;
  uint32_t skippedMask_ = 0;  // bit n set = SONGn.WAV was skipped
  struct SkipInfo {
    const char *why;
    uint32_t rate;
    uint16_t channels, bits, format;  // 0 if the header was not read that far
  };
  SkipInfo skips_[MAX_SONGS + 1] = {};  // by song number
  int checking_ = 0;                    // song number being checked
  int count_ = 0;
  int current_ = 0;
  uint8_t numbers_[MAX_SONGS];  // which SONGn files are valid, e.g. {1, 3, 4}
  WavInfo infos_[MAX_SONGS];
  File file_;
  uint32_t left_ = 0;  // sample bytes left before the song loops

  // Read-ahead buffer: 256 ms. The size must be a power of two.
  static const uint32_t BUF_BYTES = 4096;
  uint8_t buf_[BUF_BYTES];
  uint32_t bufHead_ = 0;  // where the next byte from the card goes
  uint32_t bufTail_ = 0;  // where the next byte to play is
  uint32_t starved_ = 0;
  uint32_t slowestReadUs_ = 0;
  uint32_t slowestLoopSeekUs_ = 0;
  uint32_t loops_ = 0;
};
