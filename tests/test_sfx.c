#include "sfx.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int16_t full[SFX_RATE], chunks[SFX_RATE];
static uint32_t signature(const int16_t *x, size_t n)
{
    uint32_t tag = 2166136261u;
    for (size_t j = 0; j < n; ++j) tag = (tag ^ (uint16_t)x[j]) * 16777619u;
    return tag;
}

static void check_cues(void)
{
    uint32_t tags[SFX_COUNT];
    for (int id = 0; id < SFX_COUNT; ++id) {
        sfx_mixer_t a, b;
        sfx_init(&a);
        assert(!sfx_active(&a));
        sfx_play(&a, (sfx_id_t)id);
        assert(sfx_active(&a));
        b = a;
        sfx_render(&a, full, SFX_RATE);
        int pos = 0;
        while (pos < SFX_RATE) {
            int n = (pos % 237) + 1;
            if (n > SFX_RATE - pos) n = SFX_RATE - pos;
            sfx_render(&b, chunks + pos, n);
            pos += n;
        }
        assert(!sfx_active(&a) && !sfx_active(&b));
        assert(!memcmp(full, chunks, sizeof(full)));
        assert(!full[0]);
        int last = 0, peak = 0;
        long long energy = 0;
        for (int i = 0; i < SFX_RATE; ++i) {
            int x = full[i];
            if (x) last = i;
            if (abs(x) > peak) peak = abs(x);
            energy += (long long)x * x;
        }
        assert(last > SFX_RATE / 40 && last < SFX_RATE * 9 / 10);
        if (id == SFX_BRICK || id == SFX_FIRE) {
            assert(last < SFX_RATE / 16);
            assert(peak < 2600);
        } else {
            assert(peak > 3000);
        }
        assert(abs(full[last]) < 24);
        assert(peak > 900 && peak < 16000);
        assert(energy / (last + 1) > 320 * 320);
        tags[id] = signature(full, SFX_RATE);
        for (int i = 0; i < id; ++i) assert(tags[id] != tags[i]);
    }
}

static void check_volley(void)
{
    sfx_mixer_t m;
    sfx_init(&m);
    uint32_t shots[4];
    for (int i = 0; i < 7; ++i) {
        sfx_play(&m, SFX_FIRE);
        sfx_render(&m, full, SFX_RATE / 7);
        assert(!sfx_active(&m));
        uint32_t h = signature(full, SFX_RATE / 7);
        if (i < 4) shots[i] = h;
        else assert(h == shots[i - 4]);
    }
    assert(shots[0] != shots[1] && shots[1] == shots[3]);
    assert(shots[2] != shots[0] && shots[2] != shots[1]);
    sfx_play(&m, SFX_START);
    sfx_render(&m, chunks, SFX_RATE);
    sfx_play(&m, SFX_FIRE);
    sfx_render(&m, full, SFX_RATE / 7);
    assert(signature(full, SFX_RATE / 7) == shots[0]);
}

static void check_restart(void)
{
    sfx_mixer_t game, fresh;
    sfx_init(&game);
    sfx_init(&fresh);
    sfx_play(&game, SFX_LOST);
    sfx_render(&game, full, 800);
    sfx_play(&game, SFX_START);
    sfx_play(&fresh, SFX_START);
    sfx_render(&game, chunks, SFX_RATE);
    sfx_render(&fresh, full, SFX_RATE);
    // After a 5 ms DMA block the old melody has faded entirely.
    assert(!memcmp(full + 80, chunks + 80, (SFX_RATE - 80) * sizeof(*full)));
}

static void check_overlap(void)
{
    sfx_mixer_t m;
    sfx_init(&m);
    sfx_play(&m, (sfx_id_t)-1);
    sfx_play(&m, SFX_COUNT);
    assert(!sfx_active(&m));
    // An impact reuses the same line, with a smooth bridge to the new attack.
    sfx_play(&m, SFX_SMASH);
    sfx_render(&m, full, 163);
    sfx_play(&m, SFX_SMASH);
    sfx_render(&m, chunks, 1);
    assert(chunks[0] == full[162]);
    int active = 0;
    for (int i = 0; i < SFX_VOICES; ++i) active += m.voice[i].note != NULL;
    assert(active == 2);

    // Light hits must not displace a full mix of higher-priority sounds.
    sfx_play(&m, SFX_PICKUP);
    sfx_play(&m, SFX_HURT);
    sfx_mixer_t baseline = m;
    sfx_play(&m, SFX_BRICK);
    sfx_render(&m, full, 160);
    sfx_render(&baseline, chunks, 160);
    assert(!memcmp(full, chunks, 160 * sizeof(*full)));

    for (int k = 0; k < 2000; ++k) {
        sfx_play(&m, (sfx_id_t)((k * 7) % SFX_COUNT));
        size_t n = 13 + k % 177;
        sfx_render(&m, chunks, n);
        for (size_t j = 0; j < n; ++j) assert(abs(chunks[j]) <= 30400);
    }
    sfx_render(&m, chunks, SFX_RATE);
    assert(!sfx_active(&m));
    sfx_render(&m, full, SFX_RATE);
    for (int j = 0; j < SFX_RATE; ++j) assert(full[j] == 0);
}

int main(void)
{
    check_cues();
    check_volley();
    check_restart();
    check_overlap();
    printf("Audio: %d cues, volley accents, seamless blocks, overlap and silence PASS (%zu B)\n",
           SFX_COUNT, sizeof(sfx_mixer_t));
    return 0;
}
