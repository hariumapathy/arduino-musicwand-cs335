"""Hear candidate wand effects on the laptop before they go on the board.

Takes a song in the wand's format (8000 Hz, mono, 16-bit WAV) and writes short WAV clips: the song plays normally,
then the effect comes in, holds, and goes away again, so the contrast is easy to hear. The math is the same as the
firmware would use (per-sample filters at 8000 Hz), so the character matches the wand; the laptop speaker is better.

Usage (from the repo folder):
    python tools/effect_preview.py sd_card/SONG1.WAV
    python tools/effect_preview.py sd_card/SONG1.WAV --start 20 --out effect_previews

Effects (12/14, candidates for flick up / flick down; nothing chosen yet):
  underwater : low-pass filter (keeps only low tones) that glides down to ~500 Hz and slowly wobbles, plus make-up
               gain so it is muffled rather than just quieter.
  warble     : vibrato. The sound is read from a short delay line (a 20 ms memory) whose delay swings back and
               forth, which bends the pitch up and down like a stretched tape.
Needs numpy (Anaconda has it).
"""
import argparse
import math
import os
import wave

import numpy as np

RATE = 8000


def read_wav(path):
    with wave.open(path, "rb") as w:
        if w.getframerate() != RATE or w.getnchannels() != 1 or w.getsampwidth() != 2:
            raise SystemExit(f"{path}: needs 8000 Hz mono 16-bit (check with tools/check_wav.py)")
        data = np.frombuffer(w.readframes(w.getnframes()), dtype="<i2")
    return data.astype(np.float64)


def write_wav(path, x):
    y = np.clip(np.round(x), -32768, 32767).astype("<i2")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(y.tobytes())


def envelope(n, t_on, t_off, attack_s, release_s):
    """0 before t_on, rises to 1 over attack_s, holds, falls to 0 over release_s ending at t_off (seconds)."""
    t = np.arange(n) / RATE
    env = np.clip((t - t_on) / attack_s, 0, 1)
    env = np.minimum(env, np.clip((t_off - t) / release_s, 0, 1))
    return env


def underwater(x, amount, cutoff_low=500.0, wobble_hz=0.6, wobble_depth=0.25, q=0.9, makeup_db=2.0):
    """Biquad low-pass (RBJ cookbook), recomputed every sample. amount 0..1 = how far the cutoff has glided down."""
    out = np.zeros_like(x)
    x1 = x2 = y1 = y2 = 0.0
    top = 3800.0  # amount 0: cutoff near the top of the 8 kHz band = no audible change
    for i in range(len(x)):
        a = amount[i]
        # glide on a log scale (ears hear pitch logarithmically), then a slow wobble around it
        fc = top * (cutoff_low / top) ** a
        fc *= 1.0 + wobble_depth * a * math.sin(2 * math.pi * wobble_hz * i / RATE)
        w0 = 2 * math.pi * fc / RATE
        alpha = math.sin(w0) / (2 * q)
        cw = math.cos(w0)
        b0 = (1 - cw) / 2
        b1 = 1 - cw
        b2 = b0
        a0 = 1 + alpha
        a1 = -2 * cw
        a2 = 1 - alpha
        y = (b0 * x[i] + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2) / a0
        x2, x1 = x1, x[i]
        y2, y1 = y1, y
        gain = 10 ** (makeup_db * a / 20)  # muffled sounds quieter: add some level back as it goes down
        out[i] = y * gain
    return out


def warble(x, amount, rate_hz, depth_ms, base_ms=10.0):
    """Vibrato: read from a delay line whose delay swings by +-depth_ms (scaled by amount) around base_ms."""
    out = np.zeros_like(x)
    n = len(x)
    for i in range(n):
        d = (base_ms + depth_ms * amount[i] * math.sin(2 * math.pi * rate_hz * i / RATE)) * RATE / 1000.0
        pos = i - d
        j = int(math.floor(pos))
        f = pos - j
        if j < 0:
            out[i] = 0.0
            continue
        a = x[j]
        b = x[j + 1] if j + 1 < n else a
        out[i] = a + (b - a) * f  # straight-line interpolation between the two nearest samples
    # the fixed base delay (10 ms) is too short to hear as an echo; it only makes room for the swing
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("song")
    ap.add_argument("--start", type=float, default=0.0, help="where in the song to start (seconds)")
    ap.add_argument("--out", default="effect_previews")
    args = ap.parse_args()

    song = read_wav(args.song)
    name = os.path.splitext(os.path.basename(args.song))[0]
    seg = song[int(args.start * RATE): int((args.start + 16) * RATE)]
    if len(seg) < 16 * RATE:
        raise SystemExit("song too short for a 16 s clip from that start")
    n = len(seg)
    os.makedirs(args.out, exist_ok=True)

    # timeline: 4 s normal, effect comes in over 0.4 s, holds until 11 s, fades out over 1 s, normal to 16 s
    amount = envelope(n, 4.0, 12.0, 0.4, 1.0)

    clips = {
        "0_original": seg,
        "1_underwater": underwater(seg, amount),
        "2_underwater_deep": underwater(seg, amount, cutoff_low=300.0, wobble_depth=0.35, makeup_db=3.0),
        "3_warble_gentle": warble(seg, amount, rate_hz=1.5, depth_ms=3.0),
        "4_warble_strong": warble(seg, amount, rate_hz=5.0, depth_ms=2.0),
        "5_underwater_plus_warble": warble(underwater(seg, amount), amount, rate_hz=1.5, depth_ms=3.0),
    }
    # one file with both, back to back, to judge how different they are
    a1 = envelope(n, 2.0, 7.0, 0.4, 1.0)
    a2 = envelope(n, 9.0, 14.0, 0.4, 1.0)
    clips["6_compare_underwater_then_warble"] = warble(underwater(seg, a1), a2, rate_hz=1.5, depth_ms=3.0)

    for label, x in clips.items():
        peak = np.max(np.abs(x))
        path = os.path.join(args.out, f"{name}_{label}.wav")
        write_wav(path, x)
        clipped = int(np.sum(np.abs(x) > 32767))
        print(f"{path}: peak {peak / 32768 * 100:.0f}% of full scale, clipped samples {clipped}")


if __name__ == "__main__":
    main()
