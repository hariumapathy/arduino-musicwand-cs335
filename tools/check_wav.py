"""check_wav.py - check that a WAV file is in the format the wand plays from the microSD card.

Usage:  python tools/check_wav.py SONG.WAV
Needs only Python (no extra packages). Format guide: docs/audio/SD_SONG_FORMAT.md
"""
import os
import sys
import wave

RATE = 8000


def main():
    if len(sys.argv) != 2:
        sys.exit("Usage: python tools/check_wav.py <file.wav>")
    path = sys.argv[1]
    name = os.path.basename(path)
    try:
        w = wave.open(path, "rb")
    except wave.Error as e:
        sys.exit("NOT OK: not a plain PCM WAV file (%s). Re-export as WAV, Signed 16-bit PCM." % e)
    except FileNotFoundError:
        sys.exit("File not found: %s" % path)
    rate, channels, width, frames = w.getframerate(), w.getnchannels(), w.getsampwidth(), w.getnframes()
    w.close()

    print("%s: %d Hz, %d channel(s), %d-bit, %.1f s, %d KB"
          % (name, rate, channels, width * 8, frames / float(rate), os.path.getsize(path) // 1024))
    problems = []
    if rate != RATE:
        problems.append("sample rate is %d Hz, must be %d Hz" % (rate, RATE))
    if channels != 1:
        problems.append("%d channels, must be mono (1)" % channels)
    if width != 2:
        problems.append("%d-bit samples, must be signed 16-bit PCM" % (width * 8))
    stem, ext = os.path.splitext(name)
    if len(stem) > 8 or ext.upper() != ".WAV" or " " in stem:
        problems.append("name '%s' is not a short 8.3 name (max 8 characters, no spaces, + .WAV)" % name)
    if problems:
        print("NOT OK:")
        for p in problems:
            print("  - " + p)
        sys.exit(1)
    print("OK: ready to copy to the card.")


if __name__ == "__main__":
    main()
