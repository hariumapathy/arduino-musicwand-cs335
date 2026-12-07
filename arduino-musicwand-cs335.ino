// Connects the gesture side to the audio side. Keep logic out of this file.
#include "audio.h"
#include "gesture.h"
#include "speaker.h"

static int16_t block[SPEAKER_BLOCK];
static bool sensorOk = false;

void setup() {
  speakerBegin();
  audioBegin();
  sensorOk = gestureBegin();
}

void loop() {
  GestureEvent event = {Gesture::None /*, 0.0f */};
  if (sensorOk) event = gestureRead();

  if (event.type != Gesture::None) {
    audioOnGesture(event);
#if SPEAKER_OUTPUT == SPEAKER_NONE
    const char *names[] = {"none", "flick up", "flick down", "shake"};
    Serial.println(names[(int)event.type]);
    // Serial.println(event.strength);
#endif
  }

#if SPEAKER_OUTPUT == SPEAKER_NONE
  static uint32_t lastWarning = 0;
  if (!sensorOk && millis() - lastWarning > 1000) {
    lastWarning = millis();
    Serial.println("sensor failed to start");
  }
#endif

  audioRender(block);
  speakerWrite(block);
}
