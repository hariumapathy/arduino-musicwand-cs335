# sd_card/ - test files for the microSD card

Copy these into the TOP folder of the microSD card (FAT32), then build with `-DSONG_SD`.
How to make your own songs: [`docs/audio/SD_SONG_FORMAT.md`](../docs/audio/SD_SONG_FORMAT.md).

| File | What it is |
|---|---|
| `SONG1.WAV` | The built-in song (first 15 s of "Maple Leaf Rag", public domain; see the main README), made from `song_data.h` |
| `SONG2.WAV` | Test melody: C major scale up and down (6 s), easy to recognise |

The wand uses every valid `SONG1.WAV` ... `SONG9.WAV`, starts with the lowest number and loops it.
`nextSong()` / `previousSong()` exist in `sd_source.cpp` but no gesture uses them yet.

A deliberately wrong `SONG3.WAV` (44.1 kHz stereo) was used on 12/11 to test that bad files are skipped with a
printed reason (it worked); it was removed afterwards. `tools/check_wav.py` catches the same problems on the laptop.
