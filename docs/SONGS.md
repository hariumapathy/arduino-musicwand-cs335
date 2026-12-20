# Put songs on the microSD card

The wand plays `SONG1.WAV`, `SONG2.WAV`, ... up to `SONG20.WAV` from the card's **top folder**. It starts with the
lowest number and repeats that song until you press NEXT or PREVIOUS. Missing numbers and wrong files are skipped.

## The format

| Setting | Value |
|---|---|
| File type | WAV, uncompressed PCM |
| Sample rate | **8000 Hz** |
| Channels | **Mono** |
| Sample format | Signed 16-bit |
| Card | 32 GB or smaller, formatted as **FAT32** |

The size is about 1 MB per minute. MP3 files do not work: convert them first.

## Convert a song with Audacity (free)

1. **File > Open** your song.
2. **Tracks > Mix > Mix Stereo Down to Mono**.
3. Optional, for more volume: **Effect > Volume and Compression > Normalize** to -1.0 dB.
4. **File > Export Audio:** WAV (Microsoft), Mono, 8000 Hz, Signed 16-bit PCM, named `SONG1.WAV`.

## Or with FFmpeg (one command)

```
ffmpeg -i "input.mp3" -ac 1 -ar 8000 -c:a pcm_s16le -map_metadata -1 -fflags +bitexact SONG1.WAV
```

## Copy it to the card

1. If the card is not FAT32: in Windows File Explorer, right-click it > **Format** > **FAT32**. **This erases the card.**
2. Copy the files into the top folder, eject the card, and insert it while the board is unplugged.

Use music you are allowed to use.

## Change the built-in recording (optional)

It plays when there is no card, and is stored in the program itself (about 16 KB per second of music). With
[SoX](https://sourceforge.net/projects/sox/) and `xxd`, from the repo folder:

```
sox input.mp3 -t raw -r 8000 -c 1 -e signed -b 16 -L song_raw trim 0 15 gain -n -6
xxd -i -n song_raw song_raw src/audio/song_data.h
```
