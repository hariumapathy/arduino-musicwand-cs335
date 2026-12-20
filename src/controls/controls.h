// Volume knob and song buttons.
//   knob (potentiometer): GND, A0 (middle leg), 3V3
//   NEXT button:     D2 to GND   (internal pull-up, no resistor)
//   PREVIOUS button: D3 to GND
// No knob wired? Build with -DNO_KNOB, or the loose A0 pin makes the volume jump around.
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
