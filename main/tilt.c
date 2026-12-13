#include "tilt.h"
#include "motion_link.h"
#include <stdlib.h>

enum {
    G = 8192, DPS = 64, STALE_MS = 160,
    WINDOW_MS = 224, MIN_SAMPLES = 8, MAX_GAP_MS = 80, MAX_SPREAD = 700,
    // Sine of approximately 11, 6 and 3 degrees, in accelerometer counts.
    ENTER = 1550, EXIT = 850, SWITCH_MARGIN = 420
};

void tilt_reset(tilt_t *t)
{
    *t = (tilt_t){0};
}

bool tilt_ready(const tilt_t *t)
{
    return t->ready;
}

// Measure the steady grip on all axes. Skip one isolated tap per window,
// but restart if a press or sustained motion changes the grip.
static void settle(tilt_t *t, uint32_t now, const int16_t a[3])
{
    for (int i = 0; t->samples && i < 3; ++i) {
        if (a[i] - t->low[i] <= MAX_SPREAD && t->high[i] - a[i] <= MAX_SPREAD)
            continue;
        if (!t->skipped) {
            t->skipped = true;
            return;
        }
        t->samples = 0;
    }
    if (!t->samples) {
        t->skipped = false;
        t->window_ms = now;
        for (int i = 0; i < 3; ++i) {
            t->center[i] = 0;
            t->low[i] = t->high[i] = a[i];
        }
    }
    for (int i = 0; i < 3; ++i) {
        if (a[i] < t->low[i]) t->low[i] = a[i];
        if (a[i] > t->high[i]) t->high[i] = a[i];
        t->center[i] += a[i];
    }
    ++t->samples;
    if (t->samples >= MIN_SAMPLES && now - t->window_ms >= WINDOW_MS) {
        // Trim the extremes to avoid bias from a smaller button tap.
        for (int i = 0; i < 3; ++i)
            t->center[i] = (t->center[i] - t->low[i] - t->high[i]) / (int)(t->samples - 2);
        t->ready = true;
    }
}

static int steer(int current, int right, int up)
{
    int x = abs(right), y = abs(up);
    int horizontal = right > 0 ? TILT_RIGHT : TILT_LEFT;
    int vertical = up > 0 ? TILT_UP : TILT_DOWN;
    // Keep the selected direction near a diagonal. The other axis needs
    // both a full tilt and a clear lead before it can take over.
    if (current == horizontal && x > EXIT && (y < ENTER || y < x + SWITCH_MARGIN))
        return current;
    if (current == vertical && y > EXIT && (x < ENTER || x < y + SWITCH_MARGIN))
        return current;
    if (x < ENTER && y < ENTER) return TILT_NEUTRAL;
    return x > y ? horizontal : vertical;
}

static int smooth(int filtered, int value, int ms)
{
    // About half a step per 16 ms tick, with a bound on single-sample jolts.
    int step = (value - filtered) * ms / (ms + 16);
    int limit = ms * 84;
    return filtered + (step > limit ? limit : step < -limit ? -limit : step);
}

int tilt_sample(tilt_t *t, uint32_t now, const int16_t a[3], const int16_t w[3])
{
    uint32_t dt = now - t->last_ms;
    if (t->samples && dt == 0) return t->direction;
    if (!t->ready && dt > MAX_GAP_MS) tilt_reset(t);
    if (dt > STALE_MS) {
        // Keep the calibrated grip across a brief outage, clear stale motion.
        t->direction = t->pending = TILT_NEUTRAL;
        t->right = t->up = 0;
    }

    int max_rate = 0;
    for (int i = 0; i < 3; ++i) {
        int rate = abs((int)w[i]);
        if (rate > max_rate) max_rate = rate;
    }
    if (!motion_gravity(a) || max_rate > 450 * DPS) {
        if (!t->ready) tilt_reset(t);
        t->pending = t->direction;
        return t->direction;
    }
    t->last_ms = now;
    if (!t->ready) {
        if (max_rate > 45 * DPS) tilt_reset(t);
        else settle(t, now, a);
        return TILT_NEUTRAL;
    }

    // Board axes (screen right, top, outward) = (Y, X, -Z). Compare each
    // axis and Z with the original grip to measure relative tilt even when
    // the screen starts inclined. With a flat grip these reduce to -Y, -X.
    int right = (a[1] * t->center[2] - a[2] * t->center[1]) / G;
    int up = (a[0] * t->center[2] - a[2] * t->center[0]) / G;
    int ms = dt > 32 ? 32 : (int)dt;
    t->right = smooth(t->right, right, ms);
    t->up = smooth(t->up, up, ms);

    // A transition needs two consecutive confirmations from both the
    // instantaneous and filtered readings, including when returning to rest.
    int next = steer(t->direction, t->right, t->up);
    if (next != steer(t->direction, right, up)) next = t->direction;
    if (next == t->pending) t->direction = next;
    t->pending = next;
    return t->direction;
}
