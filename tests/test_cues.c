#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "cues.h"

#define SOUND(id) (1u << (id))

int main(void)
{
    sfx_mixer_t a, b;
    int16_t frame[400], reference[400]; // 40 fps
    for (int id = 0; id < SFX_COUNT; ++id) {
        sfx_init(&a);
        sfx_init(&b);
        cues_play(&a, SOUND(id));
        sfx_play(&b, (sfx_id_t)id);
        sfx_render(&a, frame, 400);
        sfx_render(&b, reference, 400);
        assert(!memcmp(frame, reference, sizeof(frame)));
    }

    sfx_init(&a);
    sfx_init(&b);
    cues_play(&a, SOUND(SFX_FIRE) | SOUND(SFX_BRICK) | SOUND(SFX_SMASH));
    sfx_play(&b, SFX_FIRE);
    sfx_play(&b, SFX_BRICK);
    sfx_play(&b, SFX_SMASH);
    for (int i = 0; i < 3; ++i) {
        cues_play(&a, 0);
        sfx_render(&a, frame, 400);
        sfx_render(&b, reference, 400);
        assert(!memcmp(frame, reference, sizeof(frame)));
    }
    assert(sfx_active(&a));
    cues_play(&a, CUE_STOP | SOUND(SFX_CLEAR));
    assert(!sfx_active(&a));
    cues_play(&a, CUE_STOP << 1);
    assert(!sfx_active(&a));
    sfx_render(&a, frame, 400);
    for (int i = 0; i < 400; ++i) assert(frame[i] == 0);
    cues_play(&a, SOUND(SFX_TICK));
    assert(sfx_active(&a));
    cues_play(&a, CUE_STOP);
    assert(!sfx_active(&a));
    puts("Audio events: bit mapping, simultaneous impacts, mute and resume PASS");
}
