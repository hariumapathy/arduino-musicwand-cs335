# Audio effect options (for Hari + Dylan to choose from), 12/8

Nothing here is implemented yet. Today a gesture only plays a short placeholder tone over the song (`audio.cpp`).
This is a menu: pick which effects to build and which gesture triggers which. The effects live on Dylan's side
(`audio.cpp`, `*_source.*`); the gesture side only reports FlickUp / FlickDown / Shake.

## How every effect works (the one idea to understand)

The song is just a long list of numbers (samples), 8000 per second, each between -32768 and +32767. Every 8 ms
`audioRender(block)` gets the next 64 of them from the song. An **effect is a few lines of code that change those 64
numbers before they go to the DAC**. No special library is needed:

```cpp
void audioRender(int16_t *block) {
  song.read(block, SPEAKER_BLOCK);          // 64 plain song samples
  for (size_t i = 0; i < SPEAKER_BLOCK; i++) {
    float x = block[i];                      // one sample
    x = x * volume;                          // <- an effect: here, volume
    block[i] = (int16_t)constrain(x, -32768, 32767);  // keep it in range (else it wraps = loud crack)
  }
}
```

`audioOnGesture(event)` only changes a few settings (e.g. `volume = 0.5`); `audioRender` applies them on every block.

Why not a library: general Arduino audio libraries exist, but they are made for other boards or want to own the
output timing themselves, and our sound path (8 kHz samples to an I2C DAC) is our own. Simple effects are 5 to 30
lines each, and hand-written code is easier to explain in the report. (This board's chip has a hardware
floating-point unit, so `float` math is fast.)

**One rule for all effects: change things gradually.** Jumping from one volume to another between two samples makes
an audible click. Slide the setting over ~10-20 ms (80-160 samples) instead ("ramping"). Each effect below includes it.

**CPU cost:** the chip runs at 64 MHz. 64 samples x a few operations each is a few microseconds; even the reverb is
estimated well under 0.5 ms per block. The whole budget for gesture + audio work is ~2.2 ms per block in wired mode
(gesture uses up to 0.65 ms). All costs below are ESTIMATES until measured on the board.

---

## The menu

Difficulty: Easy = under ~20 lines, no new data structures. Medium = a buffer or a change inside the song source.

| # | Effect | Sounds like | How it works on the numbers | Difficulty | Extra memory | Works with |
|---|---|---|---|---|---|---|
| 1 | **Volume up / down** | louder / quieter | multiply every sample by a factor (0.5 = about -6 dB, 2 = +6 dB) | Easy | none | recording + MIDI |
| 2 | **Pause / play** | music stops / resumes where it was | while paused, don't read the song; output 0 (silence) | Easy | none | both |
| 3 | **Fade in / out** | music swells or dies away over ~1 s | volume that slides smoothly to a target | Easy | none | both |
| 4 | **Muffle (low-pass filter)** | under water / next room | each output = previous output + a fraction of the difference to the new sample; removes high notes | Easy | 1 number | both |
| 5 | **Tinny / telephone (high-pass)** | thin, small radio | subtract the muffled version from the original; keeps only high notes | Easy | 1 number | both |
| 6 | **Tremolo** | volume wobbles ("wah-wah-wah") | multiply by a slow wave, e.g. 1 + 0.5 x sin(2 pi x 5 Hz x t) | Easy | none | both |
| 7 | **Bitcrush / lo-fi** | crunchy 8-bit video game | round each sample to fewer levels, and/or repeat each sample 2-4 times | Easy | none | both |
| 8 | **Distortion** | fuzzy guitar | multiply up, then clip the tops off (or a soft curve like tanh) | Easy | none | both |
| 9 | **Echo / delay** | each sound repeats ~0.25 s later, quieter | remember the last N samples in a ring buffer; output = sample + 0.5 x sample from 0.25 s ago | Easy-Medium | 0.25 s = 2000 samples = 4 KB | both |
| 10 | **Reverb** | big hall / church | several short echoes mixed and fed back (classic "Schroeder" design: 4 comb + 2 all-pass filters) | Medium | ~10-20 KB | both |
| 11 | **Speed up / slow down (+ pitch)** | chipmunk / slow-motion | step through the song by 1.25 or 0.8 samples instead of 1 (blend neighbours = "interpolation"). Faster = higher pitch | Medium (change inside PcmSource) | none | recording |
| 12 | **Tempo or pitch alone** | faster without chipmunk / same speed, new key | already written: `song.setTempo(f)`, `song.setPitch(n)` | Easy (just call it) | none | **MIDI tune only** |
| 13 | **Reverse** | plays backwards | read the song from the end towards the start | Easy-Medium (inside PcmSource) | none | recording |
| 14 | **Stutter / repeat** | DJ "re-re-re-repeat" | record the last ~0.25 s, then loop it a few times | Medium | 4 KB | both |
| 15 | **Skip / next song** | jump ahead or change track | move the read position; a second song needs flash space | Easy | flash: ~16 KB per second of song | recording |

Memory check: the board has ~215 KB of free RAM, so even the reverb fits.

## Ramping, in code (used by 1, 3 and most others)

```cpp
static float volume = 1.0f, volumeTarget = 1.0f;
// in audioOnGesture:  volumeTarget = min(volumeTarget * 1.5f, 2.0f);   // e.g. flick up = louder
// in audioRender, per sample:
volume += (volumeTarget - volume) * 0.01f;   // creeps toward the target (~12 ms), so no click
x = x * volume;
```

## Echo, in code (to show that "medium" is still small)

```cpp
static int16_t past[2000];   // the last 0.25 s
static size_t pos = 0;
// in audioRender, per sample:
float delayed = past[pos];             // the sample from 0.25 s ago
float y = x + 0.5f * delayed;          // mix it in, quieter
past[pos] = (int16_t)constrain(y, -32768, 32767);  // store (feeding back gives repeating echoes)
pos = (pos + 1) % 2000;
x = y;
```

## Example gesture mappings (proposals only, not decided)

| Plan | Flick up | Flick down | Shake | Why |
|---|---|---|---|---|
| A. "DJ basics" | volume up | volume down | pause / play | Easiest; clearly audible in a demo; every effect is Easy |
| B. "Effects wand" | speed up (chipmunk) | slow down | echo on/off | More fun to hear; speed change needs the Medium PcmSource change |
| C. "Mix" | volume up | volume down | cycle effect: none -> echo -> muffle -> bitcrush | Shows several effects with only 3 gestures |

Suggested build order: 1 + 2 first (prove the pipeline: gesture -> audible change), then pick 1-2 "wow" effects
(echo, speed, bitcrush). Each one: write, build with `-DSPEAKER_OUTPUT=2`, listen, and check the loop still keeps up.

## Open questions

- Which mapping (A, B, C or your own)? Decide with Dylan.
- Toggle (shake = echo on, shake again = off) or one-shot (effect for 2 s then back to normal)?
- Recording (PCM) or MIDI tune for the demo? Tempo/pitch-without-chipmunk only exists for MIDI.
- Measure audioRender's time on the board once effects are in (not timed yet: add a micros() stopwatch like the
  one gestureRead uses in the debug build).
