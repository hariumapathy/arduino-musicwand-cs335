#!/bin/sh
# Use the Mac as the wand's speaker. Needs SoX (brew install sox). Ctrl+C stops.
# Usage: ./listen.sh [port]
port="${1:-$(ls /dev/cu.usbmodem* 2>/dev/null | head -n 1)}"
if [ -z "$port" ]; then
  echo "No board found. Plug it in, or pass the port as an argument." >&2
  exit 1
fi
# The port stays open across both commands so the raw mode setting sticks.
{
  stty raw -echo
  exec sox -q --buffer 1024 -t raw -r 8000 -e signed -b 16 -L -c 1 - -d
} < "$port"
