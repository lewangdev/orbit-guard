// Standalone listening test. Write signed 16-bit mono PCM at 16 kHz.
#include "sfx.h"
#include <stdio.h>
#include <stdlib.h>

static sfx_mixer_t mixer;

static void trigger(sfx_id_t id, int ms)
{
    sfx_play(&mixer, id);
    int16_t pcm[SFX_RATE / 1000];
    for (int i = 0; i < ms; ++i) {
        sfx_render(&mixer, pcm, SFX_RATE / 1000);
        if (fwrite(pcm, sizeof(pcm), 1, stdout) != 1) exit(1);
    }
}

int main(void)
{
    sfx_init(&mixer);
    trigger(SFX_TICK, 250);
    trigger(SFX_START, 550);
    for (int i = 0; i < 14; ++i) {
        trigger(SFX_FIRE, 66);
        if (i == 7) sfx_play(&mixer, SFX_PICKUP);
        trigger(i % 3 == 0 ? SFX_POP : SFX_BRICK, 77);
    }
    trigger(SFX_SMASH, 370);
    trigger(SFX_PICKUP, 520);
    trigger(SFX_CLEAR, 1040);
    trigger(SFX_PAUSE, 445);
    trigger(SFX_HURT, 320);
    trigger(SFX_LOST, 990);
    return 0;
}
