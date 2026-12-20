#include "controls.h"

#include <Arduino.h>

namespace {

const int PIN_KNOB = A0;
const int PIN_NEXT = 2;
const int PIN_PREVIOUS = 3;

const uint32_t DEBOUNCE_MS = 30;        // button contacts bounce: a new state must last this long to count
const uint32_t KNOB_EVERY_MS = 20;
const float KNOB_SMOOTHING = 0.3f;      // share of each new reading taken (smaller = steadier, slower)
const float KNOB_SILENT_BELOW = 0.02f;

struct Button {
  int pin;
  bool pressed;       // after debouncing
  bool rawPressed;    // latest reading
  uint32_t rawSince;  // when the reading last changed
};

Button next = {PIN_NEXT, false, false, 0};
Button previous = {PIN_PREVIOUS, false, false, 0};

float knob = 0.0f;  // smoothed position 0..1
bool knobStarted = false;
uint32_t lastKnobMs = 0;

// True once per press.
bool justPressed(Button &b, uint32_t now) {
  bool raw = digitalRead(b.pin) == LOW;  // pressed connects the pin to GND
  if (raw != b.rawPressed) {
    b.rawPressed = raw;
    b.rawSince = now;
  }
  if (b.rawPressed != b.pressed && now - b.rawSince >= DEBOUNCE_MS) {
    b.pressed = b.rawPressed;
    return b.pressed;
  }
  return false;
}

}  // namespace

bool controlsNextHeld() { return digitalRead(PIN_NEXT) == LOW; }
bool controlsPreviousHeld() { return digitalRead(PIN_PREVIOUS) == LOW; }

void controlsBegin() {
  pinMode(PIN_NEXT, INPUT_PULLUP);
  pinMode(PIN_PREVIOUS, INPUT_PULLUP);
  delay(5);  // let the pull-ups settle
  // A button already held at power-on does not count as a press.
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
    float reading = analogRead(PIN_KNOB) / 1023.0f;
    knob = knobStarted ? knob + (reading - knob) * KNOB_SMOOTHING : reading;
    knobStarted = true;
  }
#endif

  // Squared, because ears hear loudness on a log scale.
  float v = knob < KNOB_SILENT_BELOW ? 0.0f : knob * knob;
  state.volume = v > 1.0f ? 1.0f : v;
  state.knobPercent = (int)(knob * 100.0f + 0.5f);
  return state;
}
