#!/usr/bin/env bash
# Links in, SD card songs out (WSL / Linux / macOS; needs yt-dlp and ffmpeg).
#
#   cd sd_card
#   bash get_songs.sh                  # reads song_links.txt
#   bash get_songs.sh other_list.txt   # or another list
#
# The list has one link per line. Empty lines and lines starting with # are skipped.
# Result: wavs/SONG1.WAV, SONG2.WAV, ... in list order, in the wand's format (8000 Hz, mono, 16-bit).
# Copy the files INSIDE wavs/ to the top folder of the microSD card.
# A link that fails is skipped and does not use up a number. The mp3s stay in mp3s/.
# Each run first deletes the SONG<number>.WAV files of the previous run in wavs/ (never the ones in sd_card/).

set -u

WAND_MAX=20  # the wand only looks for SONG1..SONG20 (MAX_SONGS in src/audio/sd_source.h)

links="$(realpath -- "${1:-song_links.txt}" 2>/dev/null)"
cd -- "$(dirname -- "${BASH_SOURCE[0]}")" || exit 1

for tool in yt-dlp ffmpeg; do
  command -v "$tool" >/dev/null || { echo "Missing program: $tool"; exit 1; }
done
if [ ! -f "$links" ]; then
  echo "No list of links found: ${1:-song_links.txt}"
  echo "Make a text file with one link per line."
  exit 1
fi

mkdir -p wavs mp3s || exit 1
for old in wavs/SONG*.WAV; do
  [[ "$old" =~ ^wavs/SONG[0-9]+\.WAV$ ]] && rm -f -- "$old"
done

path_file="$(mktemp)"
trap 'rm -f "$path_file"' EXIT

n=0
failed=()
made=()

# The list is read on channel 3, so yt-dlp and ffmpeg cannot swallow the rest of it.
while IFS= read -r link <&3 || [ -n "$link" ]; do
  link="${link//$'\r'/}"                       # Windows line endings
  link="${link#$'\xef\xbb\xbf'}"               # marker Windows Notepad may put at the start of the file
  link="${link#"${link%%[![:space:]]*}"}"      # spaces before...
  link="${link%"${link##*[![:space:]]}"}"      # ...and after
  [[ -z "$link" || "$link" == \#* ]] && continue

  next=$((n + 1))
  echo
  echo "=== SONG$next: $link"

  : > "$path_file"
  yt-dlp -t mp3 --no-playlist \
    -o "mp3s/%(title).120B [%(id)s].%(ext)s" \
    --print-to-file after_move:filepath "$path_file" \
    -- "$link" </dev/null
  mp3="$(tail -n 1 "$path_file")"
  if [ -z "$mp3" ] || [ ! -f "$mp3" ]; then
    echo "!!! download failed, skipped"
    failed+=("$link")
    continue
  fi

  # Same conversion as docs/audio/SD_SONG_FORMAT.md
  if ffmpeg -nostdin -hide_banner -loglevel error -y -i "$mp3" \
      -vn -ac 1 -ar 8000 -c:a pcm_s16le -map_metadata -1 -fflags +bitexact "wavs/SONG$next.WAV"; then
    n=$next
    made+=("SONG$n.WAV  $(basename -- "$mp3" .mp3)")
  else
    echo "!!! conversion failed, skipped"
    rm -f -- "wavs/SONG$next.WAV"
    failed+=("$link")
  fi
done 3< "$links"

echo
echo "=== Done: $n song(s) in $(pwd)/wavs"
for line in "${made[@]+"${made[@]}"}"; do echo "  $line"; done
if [ "$n" -gt "$WAND_MAX" ]; then
  echo "NOTE: the wand only plays SONG1..SONG$WAND_MAX; it ignores the higher numbers."
fi
if [ "${#failed[@]}" -gt 0 ]; then
  echo "FAILED (${#failed[@]}):"
  for link in "${failed[@]}"; do echo "  $link"; done
  exit 1
fi
[ "$n" -gt 0 ] || { echo "The list has no links."; exit 1; }
