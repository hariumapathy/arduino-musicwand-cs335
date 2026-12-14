// What the main sketch needs from the audio side.
#pragma once
#include "../controls/controls.h"
#include "../gesture/gesture.h"
#include "../speaker/speaker.h"

void audioBegin();

// Called once for each detected gesture (never with Gesture::None).
// Which effect each gesture has is decided in here.
void audioOnGesture(const GestureEvent &event);

// Volume from the knob: 0.0 (silent) to 1.0 (the song's normal level). Called every loop; changes glide (~12 ms).
void audioSetVolume(float volume);

// A song button was pressed (never Control::None). Only does something when songs come from the SD card and
// there are at least 2 valid ones; wraps around.
void audioOnControl(Control control);

// Fill the next SPEAKER_BLOCK samples. Must take well under 8 ms.
void audioRender(int16_t *block);
