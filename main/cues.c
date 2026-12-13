#include "cues.h"

void cues_play(sfx_mixer_t *mixer, unsigned events)
{
    if (events & CUE_STOP) {
        sfx_init(mixer);
        return;
    }
    for (unsigned id = 0; id < SFX_COUNT; ++id)
        if (events & (1u << id)) sfx_play(mixer, (sfx_id_t)id);
}
