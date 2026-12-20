// Volume knob and next/previous buttons

#pragma once

enum class Control { None, NextSong, PreviousSong };

struct ControlsState {
  Control button;   // reported once per press
  float volume;     // 0.0 (silent) to 1.0 (the song's normal level)
  int knobPercent;  // knob position 0..100, for printing
};

void controlsBegin();

// Call once per loop. Never waits.
ControlsState controlsRead();

// Wiring check: is the button held right now? One that always reads held is wired across its switch.
bool controlsNextHeld();
bool controlsPreviousHeld();
