// Music wand: gestures and controls in, sound out. One loop = one 8 ms block of audio.
#include "src/audio/audio.h"
#include "src/controls/controls.h"
#include "src/gesture/gesture.h"
#include "src/speaker/speaker.h"

// Text over USB is allowed unless USB carries the audio (laptop test mode).
#define CAN_PRINT (SPEAKER_OUTPUT != SPEAKER_LAPTOP)

static int16_t block[SPEAKER_BLOCK];
static bool sensorOk = false;

void setup() {
#if SPEAKER_OUTPUT == SPEAKER_MCP4725
  Serial.begin(115200);  // the other modes do this in speakerBegin()
#endif
  speakerBegin();
  audioBegin();
  controlsBegin();
  sensorOk = gestureBegin();
}

void loop() {
  GestureEvent event = {Gesture::None, 0};
  if (sensorOk) event = gestureRead();

  if (event.type != Gesture::None) {
    audioOnGesture(event);
#if CAN_PRINT
    if (Serial) {  // print only while a Serial Monitor is open, so nothing waits on USB
      const char *names[] = {"none", "flick up", "flick down", "shake", "shake ended"};  // same order as Gesture
      Serial.print(names[(int)event.type]);
      if (event.type == Gesture::ShakeEnd) {
        Serial.print(" (");
        Serial.print(event.durationMs);
        Serial.print(" ms)");
      }
      Serial.println();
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
    static uint32_t lastButtonReport = 0;
    if (millis() - lastButtonReport > 5000) {
      lastButtonReport = millis();
      Serial.print("[controls] next button ");
      Serial.print(controlsNextHeld() ? "HELD" : "up");
      Serial.print(", previous button ");
      Serial.println(controlsPreviousHeld() ? "HELD" : "up");
    }
#endif
    static int lastKnob = -100;
    if (abs(controls.knobPercent - lastKnob) >= 5) {
      lastKnob = controls.knobPercent;
      Serial.print("knob ");
      Serial.print(controls.knobPercent);
      Serial.println("%");
    }
  }

  static uint32_t lastWarning = 0;
  if (!sensorOk && Serial && millis() - lastWarning > 1000) {
    lastWarning = millis();
    Serial.println("sensor failed to start");
  }
#endif

  audioRender(block);
  speakerWrite(block);
}
