# How to format songs/audio for the microSD card

The code looks for .WAV files named: `SONG1.WAV`, `SONG2.WAV`, ... up to `SONG20.WAV` from the microSD card's top folder. It starts with the
lowest number file available, and loops that until you press the Next/Previous buttons. Files in the wrong format, or those that do not follow the `SONG#.WAV` naming scheme are skipped.

## The format of these .WAV files

| Setting | Value |
|---|---|
| File type | WAV, uncompressed PCM |
| Sample rate | **8000 Hz** |
| Channels | **Mono** |
| Sample format | Signed 16-bit |
| Card | 32 GB or smaller, formatted as **FAT32** (formats such as exFAT may not be compatible)|

## Option 1: Convert a song with Audacity GUI

1. **File > Open** your song.
2. **Tracks > Mix > Mix Stereo Down to Mono**.
3. Optional, for more volume: **Effect > Volume and Compression > Normalize** to -1.0 dB.
4. **File > Export Audio:** WAV (Microsoft), Mono, 8000 Hz, Signed 16-bit PCM, named `SONG1.WAV`, or whatever number in the file name you want.

Note that with various GUI updates to Audacity, these steps might change or be found under different menus over time. For a more standardized method, consider Option 2 (ffmpeg).

## Option 2: Use ffmpeg command line tool to convert mp3

Example usage (replace input.mp3 with your MP3 file name, and SONG1.WAV with whatever number you want in the output file name):
```
ffmpeg -i "input.mp3" -ac 1 -ar 8000 -c:a pcm_s16le -map_metadata -1 -fflags +bitexact SONG1.WAV
```
