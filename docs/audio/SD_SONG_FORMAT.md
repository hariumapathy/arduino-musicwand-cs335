# Putting a song on the microSD card (written 12/10)

How to turn any MP3 (or other audio file) into a file the wand can play from the microSD card.
The SD code is being written now; the file NAME it looks for is still to be decided (see the end).

## The target format, and why

| Setting | Value | Why |
|---|---|---|
| File type | **WAV**, uncompressed **PCM** | Inside it is the plain list of sample numbers the board plays, plus a small header the code checks. MP3 would have to be decoded on the board (heavy, complex). |
| Sample rate | **8000 Hz** | The board plays exactly 8000 samples per second (the DAC cannot go faster). Any other rate would play too slow or too fast. |
| Channels | **Mono** (1 channel) | One speaker. Stereo would play at half speed, left and right mixed up. |
| Sample format | **Signed 16-bit PCM** | What the code uses (the DAC keeps the top 12 bits). Not 8-bit, not 24-bit, not 32-bit float. |
| Card | **32 GB or smaller, formatted FAT32** | The Arduino SD library reads FAT32 only, not exFAT (which bigger cards come with). |
| File name | short, e.g. `SONG.WAV` (max 8 letters + `.WAV`) | The basic Arduino SD library only handles "8.3" names. |

Size: 8000 samples x 2 bytes = 16 KB per second, about 1 MB per minute. Any card is big enough.

## Option 1: Audacity (free, point and click)

Download from audacityteam.org (Windows installer). Steps for Audacity 3.x:

1. **File > Open** your MP3 (or WAV, M4A, FLAC...).
2. Optional: cut it. Drag to select the part you want, then **Edit > Remove Special > Trim Audio**.
3. **Tracks > Mix > Mix Stereo Down to Mono** (skip if the track is already mono).
4. Recommended for a small speaker: **Effect > Volume and Compression > Normalize**, "Normalize peak amplitude to"
   -1.0 dB. This makes it as loud as possible without clipping.
5. **File > Export Audio** (older versions: File > Export > Export as WAV):
   - Format: **WAV (Microsoft)**
   - Channels: **Mono**
   - Sample Rate: **8000 Hz** (type it if it is not in the list)
   - Encoding: **Signed 16-bit PCM**
   - File name: e.g. `SONG.WAV`
6. If a "Edit Metadata Tags" window appears, click **Clear** then OK (keeps the file simple; the code would skip
   tags anyway).

## Option 2: FFmpeg (free, one command, good for many files)

Install once in PowerShell (close and reopen PowerShell afterwards):

```powershell
winget install Gyan.FFmpeg
```

Convert (whole song):

```powershell
ffmpeg -i "input.mp3" -ac 1 -ar 8000 -c:a pcm_s16le -map_metadata -1 -fflags +bitexact SONG.WAV
```

Only the first 30 seconds: add `-t 30`. Start 15 s in: add `-ss 15` before `-i`. For example:

```powershell
ffmpeg -ss 15 -i "input.mp3" -t 30 -ac 1 -ar 8000 -c:a pcm_s16le -map_metadata -1 -fflags +bitexact SONG.WAV
```

What the options mean: `-ac 1` = mono, `-ar 8000` = 8000 Hz, `-c:a pcm_s16le` = signed 16-bit PCM,
`-map_metadata -1 -fflags +bitexact` = no tags or extra header blocks.

## Check the file before copying it (optional)

From the repo folder (needs only Python, no extra packages):

```powershell
python tools/check_wav.py SONG.WAV
```

It prints the sample rate, channels, bits and length, and says OK or what is wrong.

## Put it on the card

1. Insert the card into the laptop (a USB card reader or adapter).
2. If it is new or was used elsewhere: in File Explorer, right-click the card > **Format** > File system **FAT32**
   > Start (this erases it). If FAT32 is not offered, the card is bigger than 32 GB: use a 32 GB or smaller card.
3. Copy the WAV file into the card's top folder (not into a subfolder).
4. **Eject** the card in Windows before pulling it out, then insert it into the breakout (board unplugged).

## Where music can come from

Use music you are allowed to use: your own recordings, public domain, or Creative Commons (for example Wikimedia
Commons, Free Music Archive, Musopen). Note the source and licence for the report, as the README does for the
current song.

## Still to decide (Hari, 12/10)

- File name and whether more than one song is supported.
- What the wand does if the card or file is missing or in the wrong format.
