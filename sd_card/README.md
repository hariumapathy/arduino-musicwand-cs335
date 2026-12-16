# sd_card/ - the songs for the microSD card

Copy these into the TOP folder of the microSD card (FAT32), then build with `-DSONG_SD`.
How to make your own songs: [`docs/audio/SD_SONG_FORMAT.md`](../docs/audio/SD_SONG_FORMAT.md).
Check a file first with `python tools/check_wav.py sd_card/SONG1.WAV`.

| File | Length | What it is |
|---|---|---|
| `SONG1.WAV` | 2:07 | Hari's song (a cappella vocal, "Tom's Diner") |
| `SONG2.WAV` | 5:36 | Hari's song |
| `SONG3.WAV` | 4:12 | Hari's song |
| `SONG4.WAV` | 3:18 | Hari's song |

All are 8000 Hz, mono, 16-bit PCM. Added 12/14 by Hari; the repo is private (commercial songs, class use only).
Until 12/14, `SONG1.WAV` / `SONG2.WAV` were test files (Maple Leaf Rag from `song_data.h`, a C major scale);
they are in the git history if needed.

The wand uses every valid `SONG1.WAV` ... `SONG20.WAV`, starts with the lowest number and loops it. The NEXT /
PREVIOUS buttons (D2 / D3) switch songs, wrapping around.

## Make songs from a list of links: `get_songs.sh` (WSL / Linux / macOS)

Needs `yt-dlp` and `ffmpeg`. Put one link per line in `sd_card/song_links.txt`, then:

    cd sd_card
    bash get_songs.sh

It downloads each link as an mp3 (`mp3s/`) and converts it to `wavs/SONG1.WAV`, `SONG2.WAV`, ... in list order. A dead
link is skipped without leaving a gap in the numbers. Copy the files inside `wavs/` to the top folder of the card.
Each run replaces the files in `wavs/`; the tracked `SONG1..4.WAV` here are never touched. `mp3s/` and `wavs/` are not
in git. The wand only plays `SONG1` ... `SONG20`.
