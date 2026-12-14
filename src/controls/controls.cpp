// Volume knob + NEXT / PREVIOUS buttons. Read by polling once per loop (no interrupts):
// a press lasts 50-200 ms and the loop runs every 8 ms, so no press is missed.
#include "controls.h"

#include <Arduino.h>

namespace {

const int PIN_KNOB = A0;
const int PIN_NEXT = 2;
const int PIN_PREVIOUS = 3;

const uint32_t DEBOUNCE_MS = 30;     // a button must stay in its new state this long to count (contacts bounce)
const uint32_t KNOB_EVERY_MS = 20;   // read the knob this often (plenty for a hand turning it)
const float KNOB_SMOOTHING = 0.3f;   // 0..1: how much of each new reading is taken (smaller = steadier, slower)
const float KNOB_SILENT_BELOW = 0.02f;  // the last 2 % at the left end is fully silent

// One button: remembers its settled state and when the raw reading last changed.
struct Button {
  int pin;
  bool pressed;      // settled state
  bool rawPressed;   // latest raw reading
  uint32_t rawSince; // when the raw reading last changed
};

Button next = {PIN_NEXT, false, false, 0};
Button previous = {PIN_PREVIOUS, false, false, 0};

float knob = 0.0f;  // smoothed position 0..1
bool knobStarted = false;
uint32_t lastKnobMs = 0;

// Returns true once, when the button has just been pressed (after debouncing).
bool justPressed(Button &b, uint32_t now) {
  bool raw = digitalRead(b.pin) == LOW;  // pressed = connected to GND = LOW
  if (raw != b.rawPressed) {
    b.rawPressed = raw;
    b.rawSince = now;
  }
  if (b.rawPressed != b.pressed && now - b.rawSince >= DEBOUNCE_MS) {
    b.pressed = b.rawPressed;
    return b.pressed;  // report presses, not releases
  }
  return false;
}

}  // namespace

bool controlsNextHeld() { return digitalRead(PIN_NEXT) == LOW; }
bool controlsPreviousHeld() { return digitalRead(PIN_PREVIOUS) == LOW; }

void controlsBegin() {
  pinMode(PIN_NEXT, INPUT_PULLUP);
  pinMode(PIN_PREVIOUS, INPUT_PULLUP);
  delay(5);  // let the pull-ups settle before the first reading
  // Start from each button's real state: a button already held at power-on (or wired so it always reads as held)
  // does not count as a press, so the wand still starts on the first song (12/14).
  uint32_t now = millis();
  for (Button *b : {&next, &previous}) {
    b->rawPressed = b->pressed = digitalRead(b->pin) == LOW;
    b->rawSince = now;
  }
  knobStarted = false;
}

ControlsState controlsRead() {
  uint32_t now = millis();
  ControlsState state;

  state.button = Control::None;
  if (justPressed(next, now)) state.button = Control::NextSong;
  if (justPressed(previous, now)) state.button = Control::PreviousSong;  // both at once: previous wins

#ifdef NO_KNOB
  knob = 1.0f;
#else
  if (!knobStarted || now - lastKnobMs >= KNOB_EVERY_MS) {
    lastKnobMs = now;
    float reading = analogRead(PIN_KNOB) / 1023.0f;  // 0 (fully left) .. 1 (fully right)
    knob = knobStarted ? knob + (reading - knob) * KNOB_SMOOTHING : reading;
    knobStarted = true;
  }
#endif

  // Ears hear loudness on a log scale, so square the position: the first half of the turn covers the quiet range.
  float v = knob < KNOB_SILENT_BELOW ? 0.0f : knob * knob;
  state.volume = v > 1.0f ? 1.0f : v;
  state.knobPercent = (int)(knob * 100.0f + 0.5f);
  return state;
}
