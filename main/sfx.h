#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { SFX_RATE = 16000, SFX_VOICES = 4 };
typedef enum {
    SFX_START, SFX_FIRE, SFX_BRICK, SFX_POP, SFX_PICKUP, SFX_SMASH,
    SFX_HURT, SFX_LOST, SFX_CLEAR, SFX_PAUSE, SFX_TICK, SFX_COUNT
} sfx_id_t;

struct sfx_note;
typedef struct {
    const struct sfx_note *note;
    uint32_t phase, step, noise, partial;
    int32_t sweep, gain, decay, wind;
    int16_t last, tail;
    uint16_t samples, index;
    uint8_t priority, line;
} sfx_voice_t;

typedef struct {
    sfx_voice_t voice[SFX_VOICES];
    unsigned volley;
} sfx_mixer_t;

// One audio task owns the mixer. Render produces signed 16-bit mono.
void sfx_init(sfx_mixer_t *m);
void sfx_play(sfx_mixer_t *m, sfx_id_t id);
void sfx_render(sfx_mixer_t *m, int16_t *dst, size_t n);
bool sfx_active(const sfx_mixer_t *m);
