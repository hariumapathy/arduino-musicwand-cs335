// What the main sketch needs from the audio side.
#pragma once
#include "../gesture/gesture.h"
#include "../speaker/speaker.h"

void audioBegin();

// Called once for each detected gesture (never with Gesture::None).
// Which effect each gesture has is decided in here.
void audioOnGesture(const GestureEvent &event);

// Fill the next SPEAKER_BLOCK samples. Must take well under 8 ms.
void audioRender(int16_t *block);
