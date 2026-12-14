// Connects the gesture side to the audio side. Keep logic out of this file.
#include "src/audio/audio.h"
#include "src/controls/controls.h"
#include "src/gesture/gesture.h"
#include "src/speaker/speaker.h"

// Text over USB is allowed unless the audio itself goes over USB (laptop mode).
#define CAN_PRINT (SPEAKER_OUTPUT != SPEAKER_LAPTOP)

static int16_t block[SPEAKER_BLOCK];
static bool sensorOk = false;

void setup() {
#if SPEAKER_OUTPUT == SPEAKER_MCP4725
  Serial.begin(115200);  // wired mode: USB is free for text (the other modes start it in speakerBegin)
#endif
  speakerBegin();
  audioBegin();
  controlsBegin();
  sensorOk = gestureBegin();
}

void loop() {
  GestureEvent event = {Gesture::None, 0 /*, 0.0f */};
  if (sensorOk) event = gestureRead();

  if (event.type != Gesture::None) {
    audioOnGesture(event);
#if CAN_PRINT
    // Only print while a Serial Monitor is open, so nothing waits on USB.
    if (Serial) {
      const char *names[] = {"none", "flick up", "flick down", "shake", "shake ended"};  // same order as Gesture
      Serial.print(names[(int)event.type]);
      if (event.type == Gesture::ShakeEnd) {
        Serial.print(" (");
        Serial.print(event.durationMs);
        Serial.print(" ms)");
      }
      Serial.println();
      // Serial.println(event.strength);
    }
#endif
  }

  ControlsState controls = controlsRead();
  audioSetVolume(controls.volume);
  if (controls.button != Control::None) audioOnControl(controls.button);
#if CAN_PRINT
  if (Serial) {
    if (controls.button != Control::None) {
      Serial.println(controls.button == Control::NextSong ? "button: next song" : "button: previous song");
    }
#ifdef SPEAKER_DEBUG
    static uint32_t lastButtonReport = 0;  // wiring check: a button that is always "held" is wired across its switch
    if (millis() - lastButtonReport > 5000) {
      lastButtonReport = millis();
      Serial.print("[controls] next button ");
      Serial.print(controlsNextHeld() ? "HELD" : "up");
      Serial.print(", previous button ");
      Serial.println(controlsPreviousHeld() ? "HELD" : "up");
    }
#endif
    static int lastKnob = -100;  // print the knob only when it moved at least 5 %
    if (abs(controls.knobPercent - lastKnob) >= 5) {
      lastKnob = controls.knobPercent;
      Serial.print("knob ");
      Serial.print(controls.knobPercent);
      Serial.println("%");
    }
  }
#endif

#if CAN_PRINT
  static uint32_t lastWarning = 0;
  if (!sensorOk && Serial && millis() - lastWarning > 1000) {
    lastWarning = millis();
    Serial.println("sensor failed to start");
  }
#endif

  audioRender(block);
  speakerWrite(block);
}
