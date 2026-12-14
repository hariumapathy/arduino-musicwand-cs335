// Physical controls (12/11, Hari): a volume knob and two song buttons.
//
// Wiring (see docs/hardware/diagrams/wiring_diagram.svg, CONTROLS box):
//   knob (potentiometer): left leg GND, middle leg A0, right leg 3V3
//   NEXT button:     D2 -> button -> GND   (no resistor: the pin's internal pull-up is used)
//   PREVIOUS button: D3 -> button -> GND
//
// Build without a knob wired? Add -DNO_KNOB, otherwise the unconnected A0 pin floats and the volume jumps around.
#pragma once

enum class Control { None, NextSong, PreviousSong };

struct ControlsState {
  Control button;  // a button press, reported once per press (None most of the time)
  float volume;    // knob position turned into a volume: 0.0 (silent) to 1.0 (the song's normal level)
  int knobPercent; // knob position 0..100 (for printing)
};

// Call once at startup.
void controlsBegin();

// Call once per loop (about every 8 ms). Takes a few microseconds; never waits.
ControlsState controlsRead();

// For debugging the wiring: is each button held down right now? (A button that is ALWAYS held is wired across
// its switch: rotate it 90 degrees.)
bool controlsNextHeld();
bool controlsPreviousHeld();
