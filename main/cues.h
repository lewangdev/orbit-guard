#pragma once

#include "sfx.h"

// Each bit (1u << id) triggers one cue per frame. Mute takes precedence.
enum { CUE_STOP = 1u << SFX_COUNT };
void cues_play(sfx_mixer_t *mixer, unsigned events);
