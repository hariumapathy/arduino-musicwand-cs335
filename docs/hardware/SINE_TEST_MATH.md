# The math behind `tools/sketches/dac_sine_test` (written 12/10)

How to go from "a 440 Hz tone" to the list of numbers the board sends to the DAC. No background assumed.

## 1. A pure tone is a sine wave

A pure tone (a whistle, a tuning fork) moves the speaker cone smoothly out and in. The shape of that movement
over time is a **sine wave**:

    s(t) = sin(2π · f · t)

- `t` is time in seconds. `f` is the pitch in Hz (cycles per second). Here f = 440.
- `sin` gives a value between -1 and +1. +1 = cone fully out, -1 = fully in, 0 = at rest.
- Why `2π · f · t`? `sin` repeats every 2π (one full circle, 360°). In 1 second we want `f` full repeats, so the
  angle must grow by `2π` per cycle, `f` cycles per second: `2π · f` radians per second. After `t` seconds the angle
  is `2π · f · t`.

The square wave in `dac_test` only has two values (high, low). Its sudden jumps add extra higher tones on top of
440 Hz (harmonics), which is what makes it buzzy. A sine has no jumps, so it is the cleanest possible tone.

## 2. Sampling: we can only send numbers at fixed moments

The board cannot draw a smooth curve; it sends one number every so often and the DAC holds it until the next.
How often is the **sample rate**, `fs`. Here fs = 4000 per second, so one sample every 1/4000 s = 250 µs.

Sample number `n` (0, 1, 2, ...) happens at time `t = n / fs`. Put that into the formula:

    s[n] = sin(2π · f · n / fs)

So the angle grows by the same amount every sample:

    step = 2π · f / fs = 2π · 440 / 4000 = 0.6912 radians  (= 39.6°)

and `fs / f = 4000 / 440 ≈ 9.09` samples make one full cycle.

**Why 4000 and not 8000?** One DAC write takes about 135 µs at best on this board (measured with `dac_timing`).
At 8000/s there are only 125 µs per sample, which is impossible. At 4000/s there are 250 µs: enough, with room.

**Rule (Nyquist):** to make a tone of frequency f you need more than 2 samples per cycle, so fs > 2 · f.
At 4000/s the highest possible tone is 2000 Hz. 440 Hz is well below that.

## 3. The running angle ("phase")

Computing `2π · f · n / fs` with an ever-growing `n` works on paper, but on the board the number gets huge and
loses precision. Instead the code keeps the current angle, `phase`, and each sample:

    phase = phase + step
    if phase >= 2π:  phase = phase - 2π      (one full circle further = the same point on the wave)

Subtracting 2π changes nothing in the sound, because sin repeats every 2π. This is called a **phase accumulator**.
It also makes changing the pitch later trivial: change `step`.

## 4. From -1..+1 to a DAC number (0..4095)

The DAC takes whole numbers 0..4095; voltage = number / 4096 × 3.3 V. Middle (2048 = 1.65 V) = cone at rest.

    value = 2048 + A · s

- `A` (amplitude) sets the loudness: how far from the middle the wave swings. A = 450 steps, the same swing as
  `dac_test` (2048 ± 450 is about 1.29 V to 2.01 V), so the two tests are equally loud and fair to compare.
- A must stay below 2048, or the value would go past 0 or 4095 and the wave's tops would be cut flat (distortion).
- The result is rounded to a whole number (`lroundf`), because the DAC only takes whole numbers.

## 5. Worked example: the first samples

step = 39.6° per sample, A = 450:

| n | time (µs) | angle | sin(angle) | DAC value = 2048 + 450·sin | voltage |
|---|---|---|---|---|---|
| 0 | 0 | 0° | 0.000 | 2048 | 1.650 V |
| 1 | 250 | 39.6° | 0.637 | 2335 | 1.881 V |
| 2 | 500 | 79.2° | 0.982 | 2490 | 2.006 V |
| 3 | 750 | 118.8° | 0.876 | 2442 | 1.967 V |
| 4 | 1000 | 158.4° | 0.368 | 2214 | 1.784 V |
| 5 | 1250 | 198.0° | -0.309 | 1909 | 1.538 V |
| 6 | 1500 | 237.6° | -0.844 | 1668 | 1.344 V |
| 7 | 1750 | 277.2° | -0.992 | 1602 | 1.291 V |
| 8 | 2000 | 316.8° | -0.685 | 1740 | 1.402 V |
| 9 | 2250 | 356.4° | -0.063 | 2020 | 1.627 V |
| 10 | 2500 | 36.0° | 0.588 | 2313 | 1.864 V |

Samples 0-9 rise to a peak near 2490, fall to a dip near 1602, and come back: one cycle in about 2273 µs
(= 1/440 s). Sample 10 starts the next cycle at 36.0°, not at 0°, because 9.09 samples per cycle is not a whole
number. That is fine: the phase accumulator keeps the wave exact over time.

You can check any row on a calculator (in degree mode): `2048 + 450 × sin(39.6 × n)`, rounded.

## 6. The fade (envelope): no clicks at start and end

Switching a tone on or off instantly makes a jump, and a jump is a click (that was likely the scratch at the end
of each `dac_test` beep). So the loudness is multiplied by an **envelope** `e` between 0 and 1:

    value = 2048 + e · A · sin(phase)

`e` rises from 0 to 1 over the first 50 ms (200 samples), stays 1, and falls back to 0 over the last 50 ms. The
rise uses half a cosine curve, `e = 0.5 - 0.5 · cos(π · i / 200)` for sample i of the fade, which starts and ends
flat, so there is no sharp corner anywhere. After the tone, the value sits at 2048 for 1 s of silence.

## 7. What is still not perfect

The DAC holds each number until the next one, so the output is a staircase that follows the sine, not a smooth
curve. Those steps add a faint high hiss near 4000 - 440 = 3560 Hz and 4000 + 440 = 4440 Hz, about 1/8 as strong as
the tone. It should sound like a clean tone with a slight "fizz", much smoother than the square wave. A low-pass
filter (resistor + capacitor) after the DAC, or a higher sample rate, would remove it.

## 8. How to read the result

- Clean (maybe slight fizz), no scratch: board, DAC, amp, speaker and power are fine. The song's scratch is the
  timing problem (one DAC write per sample is too slow at 8 kHz).
- Still scratchy: turn the amp knob to about half; hold the speaker in the air; wiggle the wires gently.
  If that changes it, it is volume, rattle or a loose contact. If not, suspect power and tell Claude.
- The Serial Monitor (optional) prints `tone done, late samples: N` after each tone. N should be 0. If it is not,
  samples came late, which itself causes roughness.
