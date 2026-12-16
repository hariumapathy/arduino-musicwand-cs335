// Built only with -DSONG_SD (the SD library is not compiled into the other builds).
#ifdef SONG_SD

#include "sd_source.h"

#include <stdio.h>
#include <string.h>

#include "../speaker/speaker.h"

// Messages go to the Serial Monitor, except when the audio itself streams over USB (laptop mode).
#if SPEAKER_OUTPUT != SPEAKER_LAPTOP
#define SD_PRINT(x) \
  do {              \
    if (Serial) Serial.print(x); \
  } while (0)
#else
#define SD_PRINT(x) \
  do {              \
  } while (0)
#endif

static uint32_t readU32(const uint8_t *p) { return p[0] | (p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static uint16_t readU16(const uint8_t *p) { return p[0] | (p[1] << 8); }

// A WAV file is a list of labelled blocks ("chunks"): "RIFF....WAVE", then "fmt " (the format) and "data" (the
// samples), possibly with others (e.g. "LIST" = tags) in between, which are skipped.
bool SdSource::checkWav(File &f, WavInfo &info, const char *name) {
  uint8_t h[12];
  if (f.read(h, 12) != 12 || memcmp(h, "RIFF", 4) != 0 || memcmp(h + 8, "WAVE", 4) != 0) {
    SD_PRINT(name); SD_PRINT(": skipped, not a WAV file\n");
    skips_[checking_].why = "not a WAV file";
    return false;
  }
  bool haveFormat = false;
  while (f.available() >= 8) {
    uint8_t c[8];
    f.read(c, 8);
    uint32_t size = readU32(c + 4);
    uint32_t start = f.position();
    if (memcmp(c, "fmt ", 4) == 0) {
      uint8_t fmt[16];
      if (size < 16 || f.read(fmt, 16) != 16) break;
      uint16_t format = readU16(fmt), channels = readU16(fmt + 2), bits = readU16(fmt + 14);
      uint32_t rate = readU32(fmt + 4);
      if (format != 1 || channels != 1 || rate != SongSource::RATE || bits != 16) {
        skips_[checking_] = {"wrong format", rate, channels, bits, format};
        SD_PRINT(name); SD_PRINT(": skipped, it is ");
        SD_PRINT(rate); SD_PRINT(" Hz, "); SD_PRINT(channels); SD_PRINT(" channel(s), ");
        SD_PRINT(bits); SD_PRINT("-bit, format "); SD_PRINT(format);
        SD_PRINT("; need 8000 Hz, 1 channel, 16-bit, format 1 (PCM). See docs/audio/SD_SONG_FORMAT.md\n");
        return false;
      }
      haveFormat = true;
    } else if (memcmp(c, "data", 4) == 0) {
      if (!haveFormat) break;
      info.dataStart = start;
      info.dataBytes = size & ~1UL;  // whole samples only
      if (info.dataBytes > f.size() - start) info.dataBytes = (f.size() - start) & ~1UL;  // cut-off file
      if (info.dataBytes < 2) {
        SD_PRINT(name); SD_PRINT(": skipped, no samples\n");
        skips_[checking_].why = "no samples";
        return false;
      }
      return true;
    }
    f.seek(start + size + (size & 1));  // chunks are padded to an even length
  }
  SD_PRINT(name); SD_PRINT(": skipped, WAV header not understood\n");
  skips_[checking_].why = "WAV header not understood";
  return false;
}

bool SdSource::begin() {
  count_ = 0;
  skippedMask_ = 0;
  cardFound_ = SD.begin(cs_);
  if (!cardFound_) {
    SD_PRINT("[sd] card not found (check card, FAT32 format, wiring). Playing the built-in song.\n");
    return false;
  }
  for (int n = 1; n <= MAX_SONGS; n++) {
    char name[16];
    snprintf(name, sizeof(name), "SONG%d.WAV", n);
    File f = SD.open(name);
    if (!f) continue;  // gaps are fine
    WavInfo info;
    checking_ = n;
    if (checkWav(f, info, name)) {
      numbers_[count_] = n;
      infos_[count_] = info;
      count_++;
      SD_PRINT("[sd] "); SD_PRINT(name); SD_PRINT(": ");
      SD_PRINT(info.dataBytes / 2 / SongSource::RATE); SD_PRINT(" s\n");
    } else {
      skippedMask_ |= 1UL << n;
    }
    f.close();
  }
  if (count_ == 0) {
    SD_PRINT("[sd] no valid SONG1.WAV ... SONG20.WAV on the card. Playing the built-in song.\n");
    return false;
  }
  return openSong(0);
}

bool SdSource::openSong(int index) {
  if (file_) file_.close();
  char name[16];
  snprintf(name, sizeof(name), "SONG%d.WAV", (int)numbers_[index]);
  file_ = SD.open(name);
  if (!file_) return false;
  current_ = index;
  file_.seek(infos_[index].dataStart);
  left_ = infos_[index].dataBytes;
  bufHead_ = bufTail_ = 0;
  refill(BUF_BYTES / 512);  // fill the whole read-ahead buffer before playing
  SD_PRINT("[sd] playing "); SD_PRINT(name); SD_PRINT("\n");
  return true;
}

// Reads from the card in 512-byte pieces (the card's own block size) while there is room, at most maxReads times.
void SdSource::refill(int maxReads) {
  for (int r = 0; r < maxReads; r++) {
    uint32_t used = bufHead_ - bufTail_;
    uint32_t space = BUF_BYTES - used;
    if (space < 512) return;
    uint32_t at = bufHead_ & (BUF_BYTES - 1);
    uint32_t chunk = 512;
    if (chunk > BUF_BYTES - at) chunk = BUF_BYTES - at;  // stop at the buffer's end, wrap next time
    if (left_ == 0) {  // end of the song: jump back to its first sample (loop)
      uint32_t t0 = micros();
      file_.seek(infos_[current_].dataStart);
      uint32_t dt = micros() - t0;
      if (dt > slowestLoopSeekUs_) slowestLoopSeekUs_ = dt;
      loops_++;
      left_ = infos_[current_].dataBytes;
    }
    if (chunk > left_) chunk = left_;
    uint32_t t0 = micros();
    int got = file_.read(buf_ + at, chunk);
    uint32_t dt = micros() - t0;
    if (dt > slowestReadUs_) slowestReadUs_ = dt;
    if (got <= 0) return;  // card hiccup: try again next time
    bufHead_ += got;
    left_ -= got;
  }
}

void SdSource::read(int16_t *out, size_t count) {
  if (count_ == 0) {
    memset(out, 0, count * sizeof(int16_t));
    return;
  }
  for (size_t i = 0; i < count; i++) {
    if (bufHead_ - bufTail_ >= 2) {
      uint32_t at = bufTail_ & (BUF_BYTES - 1);  // 2-byte samples never straddle the end (all sizes are even)
      out[i] = (int16_t)(buf_[at] | (buf_[at + 1] << 8));
      bufTail_ += 2;
    } else {
      out[i] = 0;  // card fell behind: silence for this sample
      starved_++;
    }
  }
  // 64 samples = 128 bytes used per call; one 512-byte read per call is 4x that, so it catches up after a hiccup.
  // Only ONE read per call: a single read can take ~25 ms, and two in a row could empty the DAC's 32 ms line.
  refill(1);
}

void SdSource::printSummary(Print &out) const {
  if (!cardFound_) {
    out.print("card not found");
    return;
  }
  out.print("card OK; valid:");
  if (count_ == 0) out.print(" none");
  for (int i = 0; i < count_; i++) {
    out.print(" SONG");
    out.print(numbers_[i]);
  }
  out.print("; slowest read ");
  out.print(slowestReadUs_);
  out.print(" us, slowest loop-seek ");
  out.print(slowestLoopSeekUs_);
  out.print(" us, loops ");
  out.print(loops_);
  if (skippedMask_) {
    out.print("; skipped:");
    for (int n = 1; n <= MAX_SONGS; n++) {
      if (skippedMask_ & (1UL << n)) {
        const SkipInfo &k = skips_[n];
        out.print(" SONG");
        out.print(n);
        out.print(" (");
        out.print(k.why ? k.why : "?");
        if (k.rate) {
          out.print(": ");
          out.print(k.rate);
          out.print(" Hz, ");
          out.print(k.channels);
          out.print(" ch, ");
          out.print(k.bits);
          out.print("-bit, format ");
          out.print(k.format);
          out.print("; need 8000 Hz, 1 ch, 16-bit, format 1");
        }
        out.print(")");
      }
    }
  }
}

bool SdSource::nextSong() {
  if (count_ < 2) return false;
  return openSong((current_ + 1) % count_);
}

bool SdSource::previousSong() {
  if (count_ < 2) return false;
  return openSong((current_ + count_ - 1) % count_);
}

#endif  // SONG_SD
