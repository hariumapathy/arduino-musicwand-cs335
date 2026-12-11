// Connects the gesture side to the audio side. Keep logic out of this file.
#include "src/audio/audio.h"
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
