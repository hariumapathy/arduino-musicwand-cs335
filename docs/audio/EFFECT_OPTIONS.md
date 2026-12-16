# Audio effect options (for Hari + Dylan to choose from), 12/8, updated 12/10

**Status 12/11: volume (#1, x1.5 per flick = about 3.5 dB, range 0.25 to 2.0) and echo (#9) are implemented in
`src/audio/audio.cpp` and heard on the board. Flick volume steps were replaced on 12/11 by a volume knob (Hari: "not
that impressive" on gestures). Since 12/14: flick up = underwater on/off (low-pass filter gliding to 500 Hz with a
slow sway; bubbles on top since 12/16, `src/audio/bubbles.h`), flick down = warble on/off (vibrato, 5 Hz, +-3 ms; was +-2 ms); both chosen by ear from preview clips made with
`tools/effect_preview.py`; heard on the board. Shake = echo while shaking, then for 2 s + 2x the shaking time (shakes add up, max 10 s), then a 1 s
fade; repeats 0.4 s apart (Hari, 12/11; replaced the on/off toggle). Since 12/16: repeats at 75 % and muffled, song dips to 60 %.
Nothing else here is implemented; the placeholder tones are gone. Echo was used instead of the reverb in the leading
proposal below because it is far smaller (a 6.4 KB buffer, a few lines); swapping in reverb (#10) later is a change
inside `audioRender` only.** This is a menu: pick which effects to build and which gesture triggers
which. The effects go in `audio.cpp` (and `*_source.*`); the gesture side only reports FlickUp / FlickDown / Shake.
Since 12/11 all work (both sides) happens on `main`.

**Leading proposal (Hari, 12/8; details still open):** flick up / flick down = volume up / down in ~3 dB steps,
smoothed; shake = reverb on / off, faded; otherwise the song loops at a comfortable volume. See plan D below.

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

**CPU cost:** the chip runs at 64 MHz, about 8000 clock cycles per sample at 8 kHz. 64 samples x a few operations
each is a few microseconds; even the reverb is estimated well under 0.5 ms per block. Since 12/10 the DAC is fed by
a hardware timer from a 32 ms ring buffer (`speaker.cpp`), so gesture + audio work may use most of each 8 ms block
(gesture: up to 0.65 ms). Check with `-DSPEAKER_DEBUG`: `underruns` must stay 0. All costs below are ESTIMATES
until measured on the board.

---

## The menu

Difficulty: Easy = under ~20 lines, no new data structures. Medium = a buffer or a change inside the song source.

| # | Effect | Sounds like | How it works on the numbers | Difficulty | Extra memory | Works with |
|---|---|---|---|---|---|---|
| 1 | **Volume up / down** | louder / quieter | multiply every sample by a factor (0.5 = about -6 dB). Above 1.0 the loud parts clip (harsh), so cap at 1.0 or clamp | Easy | none | recording + MIDI |
| 2 | **Pause / play** | music stops / resumes where it was | while paused, don't read the song; output 0 (silence) | Easy | none | both |
| 3 | **Fade in / out** | music swells or dies away over ~1 s | volume that slides smoothly to a target | Easy | none | both |
| 4 | **Muffle (low-pass filter)** | under water / next room | each output = previous output + a fraction of the difference to the new sample; removes high notes | Easy | 1 number | both |
| 5 | **Tinny / telephone (high-pass)** | thin, small radio | subtract the muffled version from the original; keeps only high notes | Easy | 1 number | both |
| 6 | **Tremolo** | volume wobbles ("wah-wah-wah") | multiply by a slow wave, e.g. 1 + 0.5 x sin(2 pi x 5 Hz x t) | Easy | none | both |
| 7 | **Bitcrush / lo-fi** | crunchy 8-bit video game | round each sample to fewer levels, and/or repeat each sample 2-4 times | Easy | none | both |
| 8 | **Distortion** | fuzzy guitar | multiply up, then clip the tops off (or a soft curve like tanh) | Easy | none | both |
| 9 | **Echo / delay** | each sound repeats ~0.25 s later, quieter | remember the last N samples in a ring buffer; output = sample + 0.5 x sample from 0.25 s ago | Easy-Medium | 0.25 s = 2000 samples = 4 KB | both |
| 10 | **Reverb** | big hall / church | several short echoes mixed and fed back (classic "Schroeder" design: 4 comb + 2 all-pass filters) | Medium | ~3-6 KB at 8 kHz (4 delay lines of ~30-45 ms) | both |
| 11 | **Speed up / slow down (+ pitch)** | chipmunk / slow-motion | step through the song by 1.25 or 0.8 samples instead of 1 (blend neighbours = "interpolation"). Faster = higher pitch | Medium (change inside PcmSource) | none | recording |
| 12 | **Tempo or pitch alone** | faster without chipmunk / same speed, new key | already written: `song.setTempo(f)`, `song.setPitch(n)` | Easy (just call it) | none | **MIDI tune only** |
| 13 | **Reverse** | plays backwards | read the song from the end towards the start | Easy-Medium (inside PcmSource) | none | recording |
| 14 | **Stutter / repeat** | DJ "re-re-re-repeat" | record the last ~0.25 s, then loop it a few times | Medium | 4 KB | both |
| 15 | **Skip / next song** | jump ahead or change track | move the read position; a second song needs flash space | Easy | flash: ~16 KB per second of song | recording |

Memory check: the board has ~215 KB of free RAM, so even the reverb fits.

## Ramping, in code (used by 1, 3 and most others)

```cpp
static float volume = 0.5f, volumeTarget = 0.5f;
// in audioOnGesture:  volumeTarget = min(volumeTarget * 1.41f, 1.0f);   // flick up = +3 dB, never above 1.0
//                      volumeTarget = max(volumeTarget / 1.41f, 0.1f);  // flick down = -3 dB, never silent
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

## Volume details (for the leading proposal)

- Ears hear loudness by ratio, so steps should multiply, not add: x1.41 per step = +3 dB, which sounds even.
  From 0.1 to 1.0 that is about 7 steps.
- Above 1.0 the loudest samples pass +-32767 and get cut flat (clipping = harsh). Cap at 1.0.
- The DAC has only 12 bits (4096 levels): turning down in software uses fewer of them, so very quiet settings get
  a little grainy. Keep the amp knob at medium (louder knob settings distort, Hari 12/10) and use software
  volume in about 0.1-1.0.

## Reverb, in code (sketch, not written yet)

A single feedback echo (above) sounds like a stutter. Reverb runs several echo lines of different, unrelated
lengths in parallel, so the reflections blur into a smooth tail, then 2 "all-pass" stages add more blur:

```cpp
// 4 comb filters: delay lengths in samples at 8 kHz (~30, 37, 41, 44 ms; not multiples of each other)
static const int LEN[4] = {241, 297, 331, 353};
// per sample: each comb:  d = line[k][pos[k]];  line[k][pos[k]] = x + 0.7 * d;  sum += d;
//             then 2 all-pass stages on sum (delays ~5 ms and ~1.7 ms), giving `wet`
// mix:        out = (1 - mix) * x + mix * wet;      mix slides 0 <-> ~0.3 when shake toggles it
```

- Feedback (0.7) sets the room size / tail length; it must stay below 1 or the sound builds up into noise.
- Fade `mix` in and out (ramping) instead of switching, and let the tail die out naturally when turned off.
- Memory: ~1300 samples total (~2.6 KB as int16, ~5 KB as float). CPU: ~20-40 multiply/adds per sample.

## Example gesture mappings (proposals only, not decided)

| Plan | Flick up | Flick down | Shake | Why |
|---|---|---|---|---|
| A. "DJ basics" | volume up | volume down | pause / play | Easiest; clearly audible in a demo; every effect is Easy |
| B. "Effects wand" | speed up (chipmunk) | slow down | echo on/off | More fun to hear; speed change needs the Medium PcmSource change |
| C. "Mix" | volume up | volume down | cycle effect: none -> echo -> muffle -> bitcrush | Shows several effects with only 3 gestures |
| **D. Hari's proposal (leading)** | volume up (+3 dB) | volume down (-3 dB) | reverb on / off (faded) | Clear in a demo; volume is Easy, reverb Medium |

Suggested build order: 1 + 2 first (prove the pipeline: gesture -> audible change), then pick 1-2 "wow" effects
(echo, speed, bitcrush). Each one: write, build with `-DSPEAKER_OUTPUT=2`, listen, and check the loop still keeps up.

## Open questions

- Which mapping? D is Hari's leading proposal (12/8), not yet confirmed or built.
- For D: step size (3 dB?), starting volume, min/max (0.1-1.0?), reverb room size (feedback) and amount (mix).
- Keep the placeholder gesture tones as feedback, or remove them once the effects are audible?
- Toggle (shake = echo on, shake again = off) or one-shot (effect for 2 s then back to normal)?
- Recording (PCM) or MIDI tune for the demo? Tempo/pitch-without-chipmunk only exists for MIDI.
- Measure audioRender's time on the board once effects are in (not timed yet: add a micros() stopwatch like the
  one gestureRead uses in the debug build), and confirm `underruns` stays 0 with `-DSPEAKER_DEBUG`.
