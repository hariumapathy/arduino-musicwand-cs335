# Music Wand (CS335) - start here (for coding agents and people)

A gesture-controlled "music wand" on an Arduino Nano 33 BLE Sense Rev2, for UMass CS335.
Team: Hari Umapathy (gesture detection, `gesture.cpp`) and Dylan Sommer (sound side: audio, speaker).
Demo Thu 2026-12-17; written report the same week. Everything about the project lives in this repo.

## How to work with the team (standing instructions)
- Hari and Dylan are new to hardware. Explain hardware terms the first time they come up.
- Do NOT make design decisions silently. Propose, explain the trade-off, and let Hari/Dylan approve.
  Record approved decisions in `docs/gesture/PROJECT_LOG.md` and, with evidence, in `docs/gesture/REPORT_NOTES.md`.
- Say plainly what is untested. Nothing has run on the real board unless the log says so.
- Hari uses Windows (PowerShell), Dylan uses macOS. Give the command for both when they differ.
- `backup-dac-library` is a frozen archive: never commit to it again (delete only after the whole project).
- Commit or push only when asked.

## Where things are
- `README.md`: setup, build flags, and a map of every file (wand program vs tools vs docs vs data).
- `docs/claude_context/`: short background: brief, hardware, decisions snapshot, repo guide, links.
  `docs/gesture/PROJECT_LOG.md` is the live version of the decisions and status.
- `docs/gesture/README.md`: gesture side index (contract, tests, decisions; history of the old `gesture-detection` branch).
- `docs/hardware/`: parts, pins, power, wiring guide, diagrams, photos. `docs/audio/`: effect options.
- `tools/README.md`, `data/README.md`: tools, test sketches, recordings.
- **Hari's PC only:** arduino-cli lives inside the Arduino IDE install (not on PATH):
  `$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe`. Board port: COM6.
  (On Dylan's Mac, `arduino-cli` is on PATH via Homebrew; the port looks like `/dev/cu.usbmodem1301`.)

@docs/claude_context/00_PROJECT_BRIEF.md
@docs/claude_context/02_DECISIONS_AND_STATUS.md

Also read when relevant: `docs/claude_context/01_HARDWARE_AND_WIRING.md`, `03_REPO_GUIDE.md`, `04_LINKS.md`.
