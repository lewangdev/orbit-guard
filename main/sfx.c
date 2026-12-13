// Orbit Guard. Four integer voices, no samples or heap allocations.
#include "sfx.h"

enum { BELL, CHIP, GRIT, DRUM };
enum { ATTACK = 64, PEAK = 7600, ONE = 1 << 24 };
_Static_assert(SFX_RATE == 16000, "phase and timing constants assume 16 kHz");
_Static_assert(PEAK * SFX_VOICES < INT16_MAX, "reserve mixer headroom");

typedef struct sfx_note {
    uint16_t from_hz, to_hz, ms;
    uint8_t color, level;  // percentage of one voice's peak
} note_t;

#define NOTE(f, d, c, l) {f, f, d, c, l}
#define END {0, 0, 0, 0, 0}

// The launch call returns a fifth higher at the end of each wave.
static const note_t start[] = {
    NOTE(392, 66, CHIP, 80), NOTE(523, 120, CHIP, 87),
    NOTE(659, 65, CHIP, 81), NOTE(784, 202, BELL, 89), END
};
static const note_t launch_bass[] = {
    NOTE(196, 186, CHIP, 55), NOTE(262, 267, CHIP, 58), END
};

// A soft, slightly accented four-shot pattern leaves space between volleys.
static const note_t shots[4][2] = {
    {{864, 440, 49, BELL, 34}, END}, {{766, 394, 43, BELL, 28}, END},
    {{813, 422, 46, BELL, 31}, END}, {{766, 394, 43, BELL, 28}, END}
};
static const note_t brick[] = {{630, 308, 29, GRIT, 33}, END};
static const note_t pop[] = {
    {357, 751, 37, BELL, 71}, {586, 205, 62, DRUM, 68}, END
};
static const note_t pickup[] = {
    NOTE(659, 53, CHIP, 74), NOTE(784, 53, CHIP, 75),
    NOTE(988, 53, CHIP, 72), NOTE(1319, 193, BELL, 82), END
};

// The short metallic overtone keeps the heavy impact audible on a small speaker.
static const note_t smash[] = {
    {463, 164, 51, DRUM, 100}, {166, 89, 134, CHIP, 90}, END
};
static const note_t clang[] = {
    {976, 596, 24, GRIT, 67}, {544, 353, 99, BELL, 52}, END
};
static const note_t hurt[] = {
    {571, 316, 105, CHIP, 98}, {479, 198, 155, CHIP, 93}, END
};
static const note_t lost[] = {
    NOTE(523, 116, CHIP, 86), NOTE(494, 111, CHIP, 81),
    NOTE(392, 190, CHIP, 84), NOTE(311, 108, CHIP, 80),
    {262, 196, 323, CHIP, 80}, END
};
static const note_t lost_bass[] = {
    NOTE(208, 227, CHIP, 64), NOTE(196, 298, CHIP, 60),
    {131, 98, 323, CHIP, 61}, END
};
static const note_t clear[] = {
    NOTE(587, 62, CHIP, 78), NOTE(784, 126, CHIP, 83),
    NOTE(988, 62, CHIP, 80), NOTE(1175, 125, BELL, 85),
    NOTE(988, 63, CHIP, 79), NOTE(1319, 310, BELL, 90), END
};
static const note_t clear_bass[] = {
    NOTE(294, 188, CHIP, 58), NOTE(392, 187, CHIP, 59),
    NOTE(494, 63, CHIP, 54), NOTE(523, 310, CHIP, 60), END
};
static const note_t pause_cue[] = {
    NOTE(784, 70, BELL, 67), NOTE(523, 143, BELL, 66), END
};
static const note_t tick[] = {{1001, 988, 62, BELL, 60}, END};

typedef struct {
    const note_t *melody, *harmony;
    uint8_t priority;
} cue_t;
static const cue_t cues[SFX_COUNT] = {
    [SFX_START]  = {start, launch_bass, 4},
    [SFX_FIRE]   = {shots[0], NULL, 1},
    [SFX_BRICK]  = {brick, NULL, 1},
    [SFX_POP]    = {pop, NULL, 2},
    [SFX_PICKUP] = {pickup, NULL, 4},
    [SFX_SMASH]  = {smash, clang, 3},
    [SFX_HURT]   = {hurt, NULL, 5},
    [SFX_LOST]   = {lost, lost_bass, 6},
    [SFX_CLEAR]  = {clear, clear_bass, 6},
    [SFX_PAUSE]  = {pause_cue, NULL, 5},
    [SFX_TICK]   = {tick, NULL, 2}
};

void sfx_init(sfx_mixer_t *m)
{
    *m = (sfx_mixer_t){0};
}

static void begin_note(sfx_voice_t *v, const note_t *note, uint8_t priority)
{
    // Q32 cycles, rounded phase increment per Hz. Only note boundaries divide.
    const int per_hz = 268435;
    const int n = note->ms * (SFX_RATE / 1000);
    *v = (sfx_voice_t) {
        .note = note,
        .step = note->from_hz * per_hz,
        .sweep = ((int)note->to_hz - note->from_hz) * per_hz / n,
        .noise = 0x5a1f02bdu,
        .samples = n,
        .gain = ONE,
        .decay = ONE / (n - ATTACK),
        .priority = priority,
        .line = v->line,
        .tail = v->last,
        .last = v->last
    };
}

static void play_line(sfx_mixer_t *m, const note_t *line, uint8_t key, uint8_t priority)
{
    sfx_voice_t *slot = NULL;
    for (int i = 0; i < SFX_VOICES; ++i) {
        sfx_voice_t *v = &m->voice[i];
        // Retrigger on the same voice so rapid impacts never stack in unison.
        if (v->note && v->line == key) { slot = v; break; }
        if (!v->note) { slot = v; continue; }
        if (v->priority > priority || (slot && !slot->note)) continue;
        if (!slot || v->priority < slot->priority ||
            (v->priority == slot->priority && v->gain < slot->gain)) slot = v;
    }
    if (slot) {
        slot->line = key;
        begin_note(slot, line, priority);
    }
}

void sfx_play(sfx_mixer_t *m, sfx_id_t id)
{
    if ((unsigned)id >= SFX_COUNT) return;
    const cue_t *cue = &cues[id];
    if (id == SFX_START) m->volley = 0;
    const note_t *melody = id == SFX_FIRE ? shots[m->volley++ & 3u] : cue->melody;
    // A quick restart replaces the previous jingle instead of layering two tunes.
    const uint8_t key = 2 * ((id == SFX_CLEAR || id == SFX_LOST) ? SFX_START : id);
    play_line(m, melody, key, cue->priority);
    if (cue->harmony) play_line(m, cue->harmony, key + 1, cue->priority - 1);
}

// Bipolar parabolic oscillator, peak 16384. Continuous across both half-cycles.
static inline int wave(uint32_t phase)
{
    int x = (int)((phase >> 16) & 32767u);
    int y = (x * (32768 - x)) >> 14;
    return (phase >> 31) ? -y : y;
}

static inline int next_sample(sfx_voice_t *v)
{
    uint32_t p = v->phase;
    v->phase += v->step;
    v->step += (uint32_t)v->sweep;
    int tone = wave(p);
    int env = v->gain >> 10;
    switch (v->note->color) {
        case BELL:
            tone = (3 * tone + wave(v->partial)) / 4;
            v->partial += 2u * v->step + (v->step >> 7);
            env = (env * env) >> 14;
            break;
        case CHIP:
            // Rounded square. Even the fifth harmonic stays below Nyquist.
            tone = (5 * tone + 2 * wave(3u * p) + wave(5u * p)) / 8;
            break;
        default: {
            // A pitched thud and a noisier debris click share one low-pass filter.
            uint32_t x = v->noise;
            x ^= x << 13; x ^= x >> 17; x ^= x << 5;
            v->noise = x;
            v->wind += ((int)(x >> 17) - 16384 - v->wind) / 2;
            tone = v->note->color == GRIT ? (tone + 3 * v->wind) / 4
                                         : (3 * tone + v->wind) / 4;
            break;
        }
    }
    int value = ((tone * env) / 16384) * ((PEAK * v->note->level) / 100) / 16384;
    if (v->index < ATTACK) {
        // Bridge a stolen voice smoothly to the replacement's attack.
        value = (value * v->index + v->tail * (ATTACK - v->index)) / ATTACK;
    } else {
        v->gain -= v->decay;
    }
    v->last = (int16_t)value;
    if (++v->index == v->samples) {
        const note_t *next = v->note + 1;
        if (next->ms) begin_note(v, next, v->priority);
        else { v->note = NULL; v->last = 0; }
    }
    return value;
}

void sfx_render(sfx_mixer_t *m, int16_t *dst, size_t n)
{
    for (size_t j = 0; j < n; ++j) dst[j] = 0;
    for (int i = 0; i < SFX_VOICES; ++i) {
        sfx_voice_t *v = &m->voice[i];
        for (size_t j = 0; j < n && v->note; ++j)
            dst[j] = (int16_t)(dst[j] + next_sample(v));
    }
}

bool sfx_active(const sfx_mixer_t *m)
{
    for (int i = 0; i < SFX_VOICES; ++i)
        if (m->voice[i].note) return true;
    return false;
}
