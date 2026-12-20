// Loops a song and applies the gesture effects to each block of 64 samples:
//   flick up   -> underwater on / off (muffled + slow sway + bubbles)
//   flick down -> warble on / off (pitch wobble)
//   shake      -> echo while shaking, then for 2 s + 2x the shake's length, then a fade
#include "audio.h"

#include "bubbles.h"
#include "midi_source.h"
#include "pcm_source.h"

#ifdef SONG_MIDI  // testing only

#include "midi_data.h"
static MidiSource midiSong(midi_song, sizeof(midi_song));
static SongSource *song = &midiSong;

#else

// The built-in recording: plays if there is no card or no valid song on it.
// `const` (song_data.h has none) keeps the samples in flash; they do not fit in RAM.
const
#include "song_data.h"
static PcmSource flashSong(song_raw, sizeof(song_raw));
static SongSource *song = &flashSong;

#ifdef SONG_SD  // the wand: SONG1.WAV ... SONG20.WAV from the microSD card
#include "sd_source.h"
static SdSource sdSong(10);  // chip select on D10
#endif

#endif

static_assert(SongSource::RATE == SPEAKER_RATE, "song and speaker rates differ");

// ---- Settings (tune by ear) ----
static const float RAMP = 0.01f;         // share of the gap closed per sample (~12 ms): sudden changes would click
static const float SWITCH_FADE_MS = 20;  // fade out and in around a song change

static const float FX_ON_SECONDS = 0.4f;   // flick effects glide in...
static const float FX_OFF_SECONDS = 1.0f;  // ...and out

// Underwater: a low-pass filter whose cutoff glides from FILTER_TOP_HZ to UNDERWATER_HZ and sways around it.
static const float FILTER_TOP_HZ = 3800.0f;
static const float UNDERWATER_HZ = 500.0f;
static const float UNDERWATER_SWAY_HZ = 0.6f;
static const float UNDERWATER_SWAY = 0.25f;       // +-25 %
static const float UNDERWATER_Q = 0.9f;           // filter sharpness
static const float UNDERWATER_MAKEUP_DB = -2.0f;  // leaves room for the bubbles

// Warble: the song is read back from a short delay line whose delay swings, which bends the pitch.
static const float WARBLE_HZ = 5.0f;
static const float WARBLE_DEPTH_MS = 3.0f;
static const float WARBLE_BASE_MS = 10.0f;
static const size_t WARBLE_SAMPLES = 128;  // must exceed BASE + DEPTH (104 samples)

// Echo: muffled repeats every 0.4 s; the song dips to make room for them.
static const size_t ECHO_SAMPLES = SPEAKER_RATE * 2 / 5;
static const float ECHO_LEVEL = 0.75f;        // each repeat compared with the sound before it
static const float ECHO_SONG_LEVEL = 0.6f;    // the song while the echo is fully on
static const float ECHO_SOFTEN_HZ = 1800.0f;  // repeats lose the sound above this
static const uint32_t ECHO_AFTER_BASE_MS = 2000;  // after a shake: this + ECHO_AFTER_FACTOR x its length...
static const float ECHO_AFTER_FACTOR = 2.0f;
static const uint32_t ECHO_AFTER_MAX_MS = 10000;  // ...shakes add up to at most this
static const uint32_t ECHO_FADE_MS = 1000;

// ---- State ----
static float volume = 1.0f, volumeTarget = 1.0f;
static int switchRequest = 0;    // +1 next song, -1 previous song
static float switchGain = 1.0f;  // 0 = faded out for a song change
static float echoSoft = 0.0f;    // filter memory
static float echoGain = 0.0f, echoTarget = 0.0f;
static bool shakingNow = false;
static uint32_t echoAfterLeft = 0;  // samples of echo left after the shaking stopped
static int16_t past[ECHO_SAMPLES];  // the last 0.4 s of output
static size_t pastPos = 0;

static bool underwaterOn = false, warbleOn = false;
static float underwaterAmount = 0.0f, warbleAmount = 0.0f;      // 0 (off) .. 1 (on)
static float lpB0 = 1, lpB1 = 0, lpB2 = 0, lpA1 = 0, lpA2 = 0;  // filter coefficients
static float lpX1 = 0, lpX2 = 0, lpY1 = 0, lpY2 = 0;            // filter memory
static Bubbles bubbles(SPEAKER_RATE);
static float swayPhase = 0.0f, warblePhase = 0.0f;
static float warbleLine[WARBLE_SAMPLES];
static size_t warblePos = 0;

static void audioSay(const char *text) {
#if SPEAKER_OUTPUT != SPEAKER_LAPTOP
  if (Serial) Serial.println(text);
#else
  (void)text;
#endif
}

// Low-pass biquad filter with cutoff fc (Audio EQ Cookbook formulas).
static void setLowPass(float fc) {
  float w0 = 2.0f * PI * fc / SPEAKER_RATE;
  float alpha = sinf(w0) / (2.0f * UNDERWATER_Q);
  float cw = cosf(w0);
  float a0 = 1.0f + alpha;
  lpB0 = (1.0f - cw) / 2.0f / a0;
  lpB1 = (1.0f - cw) / a0;
  lpB2 = lpB0;
  lpA1 = -2.0f * cw / a0;
  lpA2 = (1.0f - alpha) / a0;
}

static inline int16_t clip16(float x) {
  return (int16_t)(x > 32767.0f ? 32767.0f : (x < -32768.0f ? -32768.0f : x));
}

void audioBegin() {
#ifdef SONG_SD
  if (sdSong.begin()) {
    song = &sdSong;
    return;
  }
#endif
  song->begin();  // unusable song data plays as silence
}

void audioOnGesture(const GestureEvent &event) {
  switch (event.type) {
    case Gesture::FlickUp:
      underwaterOn = !underwaterOn;
      if (underwaterOn) bubbles.start();
      audioSay(underwaterOn ? "[audio] underwater ON" : "[audio] underwater OFF");
      break;
    case Gesture::FlickDown:
      warbleOn = !warbleOn;
      audioSay(warbleOn ? "[audio] warble ON" : "[audio] warble OFF");
      break;
    case Gesture::Shake:
      shakingNow = true;
      echoTarget = ECHO_LEVEL;
      break;
    case Gesture::ShakeEnd: {
      shakingNow = false;
      uint32_t addMs = ECHO_AFTER_BASE_MS + (uint32_t)(event.durationMs * ECHO_AFTER_FACTOR);
      uint32_t totalMs = echoAfterLeft / (SPEAKER_RATE / 1000) + addMs;
      if (totalMs > ECHO_AFTER_MAX_MS) totalMs = ECHO_AFTER_MAX_MS;
      echoAfterLeft = totalMs * (SPEAKER_RATE / 1000);
      break;
    }
    default:
      break;
  }
}

void audioSetVolume(float v) {
  volumeTarget = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

void audioOnControl(Control control) {
#ifdef SONG_SD
  if (song != &sdSong || sdSong.songCount() < 2) return;
  switchRequest = (control == Control::PreviousSong) ? -1 : 1;  // audioRender() switches once the sound has faded out
#else
  (void)control;
#endif
}

void audioRender(int16_t *block) {
#ifdef SONG_SD
  // Opening a file can take tens of ms, so change songs only while the sound is faded out.
  if (switchRequest != 0 && switchGain <= 0.0f) {
    if (switchRequest > 0) sdSong.nextSong();
    else sdSong.previousSong();
    switchRequest = 0;
  }
#endif
  song->read(block, SPEAKER_BLOCK);
#if defined(SONG_SD) && defined(SPEAKER_DEBUG) && SPEAKER_OUTPUT != SPEAKER_LAPTOP
  static uint32_t lastReport = 0;
  if (Serial && millis() - lastReport > 5000) {
    lastReport = millis();
    Serial.print("[sd] ");
    sdSong.printSummary(Serial);
    if (song == &sdSong) {
      Serial.print(". Playing SONG");
      Serial.print(sdSong.currentSongNumber());
      Serial.print(", samples the card delivered late: ");
      Serial.println(sdSong.starvedSamples());
    } else {
      Serial.println(". Playing the built-in song.");
    }
  }
#endif

  // Echo timer: counts down once the shaking has stopped.
  if (!shakingNow && echoTarget > 0.0f) {
    if (echoAfterLeft > SPEAKER_BLOCK) {
      echoAfterLeft -= SPEAKER_BLOCK;
    } else {
      echoAfterLeft = 0;
      echoTarget = 0.0f;
    }
  }
  static const float ECHO_SOFTEN = 1.0f - expf(-2.0f * PI * ECHO_SOFTEN_HZ / SPEAKER_RATE);
  static const float ECHO_FADE_STEP = ECHO_LEVEL / (SPEAKER_RATE * ECHO_FADE_MS / 1000.0f);
  static const float SWITCH_STEP = 1.0f / (SPEAKER_RATE * SWITCH_FADE_MS / 1000.0f);
  static const float FX_ON_STEP = 1.0f / (SPEAKER_RATE * FX_ON_SECONDS);
  static const float FX_OFF_STEP = 1.0f / (SPEAKER_RATE * FX_OFF_SECONDS);

  // Underwater: one new filter setting per block is smooth enough.
  swayPhase += 2.0f * PI * UNDERWATER_SWAY_HZ * SPEAKER_BLOCK / SPEAKER_RATE;
  if (swayPhase > 2.0f * PI) swayPhase -= 2.0f * PI;
  {
    float fc = FILTER_TOP_HZ * powf(UNDERWATER_HZ / FILTER_TOP_HZ, underwaterAmount);
    fc *= 1.0f + UNDERWATER_SWAY * underwaterAmount * sinf(swayPhase);
    setLowPass(fc);
  }
  float makeup = powf(10.0f, UNDERWATER_MAKEUP_DB * underwaterAmount / 20.0f);

  for (size_t i = 0; i < SPEAKER_BLOCK; i++) {
    if (underwaterOn) underwaterAmount = min(underwaterAmount + FX_ON_STEP, 1.0f);
    else underwaterAmount = max(underwaterAmount - FX_OFF_STEP, 0.0f);
    if (warbleOn) warbleAmount = min(warbleAmount + FX_ON_STEP, 1.0f);
    else warbleAmount = max(warbleAmount - FX_OFF_STEP, 0.0f);

    float x = block[i];

    // Underwater. The filter always runs, so switching it in is seamless.
    float lp = lpB0 * x + lpB1 * lpX1 + lpB2 * lpX2 - lpA1 * lpY1 - lpA2 * lpY2;
    lpX2 = lpX1;
    lpX1 = x;
    lpY2 = lpY1;
    lpY1 = lp;
    if (underwaterAmount > 0.0f) x = lp * makeup + underwaterAmount * bubbles.next();

    // Warble: read from a swinging position, in between two stored samples.
    warbleLine[warblePos] = x;
    warblePhase += 2.0f * PI * WARBLE_HZ / SPEAKER_RATE;
    if (warblePhase > 2.0f * PI) warblePhase -= 2.0f * PI;
    float delay = (WARBLE_BASE_MS + WARBLE_DEPTH_MS * warbleAmount * sinf(warblePhase)) * SPEAKER_RATE / 1000.0f;
    float readPos = (float)warblePos - delay;
    if (readPos < 0) readPos += WARBLE_SAMPLES;
    size_t j = (size_t)readPos;
    float frac = readPos - j;
    float a = warbleLine[j];
    float b = warbleLine[(j + 1) % WARBLE_SAMPLES];
    x = a + (b - a) * frac;
    warblePos = (warblePos + 1) % WARBLE_SAMPLES;
    block[i] = clip16(x);

    volume += (volumeTarget - volume) * RAMP;
    if (switchRequest != 0) {
      switchGain = switchGain > SWITCH_STEP ? switchGain - SWITCH_STEP : 0.0f;
    } else if (switchGain < 1.0f) {
      switchGain = switchGain + SWITCH_STEP < 1.0f ? switchGain + SWITCH_STEP : 1.0f;
    }
    if (echoTarget > echoGain) {
      echoGain += (echoTarget - echoGain) * RAMP;
    } else if (echoGain > 0.0f) {
      echoGain -= ECHO_FADE_STEP;
      if (echoGain < 0.0f) echoGain = 0.0f;
    }

    // Echo: mix in the output from 0.4 s ago. Storing the result makes it repeat and die away.
    echoSoft += (past[pastPos] - echoSoft) * ECHO_SOFTEN;
    float songLevel = 1.0f - (1.0f - ECHO_SONG_LEVEL) * (echoGain / ECHO_LEVEL);
    float mixed = songLevel * block[i] + echoGain * echoSoft;
    past[pastPos] = clip16(mixed);
    pastPos = (pastPos + 1) % ECHO_SAMPLES;

    block[i] = clip16(mixed * volume * switchGain);
  }
}
