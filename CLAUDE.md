# Music Wand (CS335) - start here (for coding agents and people)

A gesture-controlled "music wand" on an Arduino Nano 33 BLE Sense Rev2, for UMass CS335.
Team: Hari Umapathy (gesture detection, `gesture.cpp`) and Dylan Sommer (sound side: audio, speaker).
Demo Thu 2026-12-17; written report the same week. Everything about the project lives in this repo.

## How to work with the team (standing instructions)
- Hari and Dylan know almost nothing about hardware. Explain step by step, assume no background,
  and answer naive follow-ups properly. Do not skip steps.
- Do NOT make design decisions silently. Propose, explain the trade-off, and let Hari/Dylan approve.
  Record approved decisions in `docs/gesture/PROJECT_LOG.md` and, with evidence, in `docs/gesture/REPORT_NOTES.md`.
- Say plainly what is untested. Nothing has run on the real board unless the log says so.
- Both use Windows (PowerShell, arduino-cli, Python + pyserial). Give Windows commands first.
- Branches (Hari, 12/10): all work happens on `gesture-detection`. `main` is Dylan's: never touch it.
  `backup-dac-library` is a frozen archive: never commit to it again (delete only after the whole project).
- On `gesture-detection`, shared files (`gesture.h`, `audio.h`, `audio.cpp`, `speaker.*`, the `.ino`) may be changed
  without Dylan's OK (Hari, 12/10); he reviews before anything reaches `main`.
- Commit or push only when asked.

## Where things are
- `README.md`: setup, build flags, and a map of every file (wand program vs tools vs docs vs data).
- `docs/claude_context/`: short background: brief, hardware, decisions snapshot, repo guide, links.
  `docs/gesture/PROJECT_LOG.md` is the live version of the decisions and status.
- `docs/gesture/README.md`: gesture side index (what this branch changes, contract, tests, merge checklist).
- `docs/hardware/`: parts, pins, power, wiring guide, diagrams, photos. `docs/audio/`: effect options.
- `tools/README.md`, `data/README.md`: tools, test sketches, recordings.
- arduino-cli on Hari's PC lives inside the Arduino IDE install (not on PATH):
  `$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe`. Board port: COM6.

@docs/claude_context/00_PROJECT_BRIEF.md
@docs/claude_context/02_DECISIONS_AND_STATUS.md

Also read when relevant: `docs/claude_context/01_HARDWARE_AND_WIRING.md`, `03_REPO_GUIDE.md`, `04_LINKS.md`.
