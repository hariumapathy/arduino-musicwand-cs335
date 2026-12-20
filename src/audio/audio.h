// Plays the song and applies the gesture effects.
#pragma once
#include "../controls/controls.h"
#include "../gesture/gesture.h"
#include "../speaker/speaker.h"

void audioBegin();

// Call once for each detected gesture (never with Gesture::None).
void audioOnGesture(const GestureEvent &event);

// 0.0 (silent) to 1.0 (the song's normal level). Call every loop.
void audioSetVolume(float volume);

// Call when a song button is pressed. Switches between the songs on the SD card, wrapping around.
void audioOnControl(Control control);

// Fills the next SPEAKER_BLOCK samples.
void audioRender(int16_t *block);
