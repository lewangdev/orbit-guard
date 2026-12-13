#include "tilt.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

typedef struct {
    tilt_t tilt;
    uint32_t now;
} trace_t;

static int raw(trace_t *s, unsigned ms, int x, int y, int z, int rate)
{
    int16_t a[] = {x, y, z};
    int16_t w[] = {0, rate, 0};
    s->now += ms;
    return tilt_sample(&s->tilt, s->now, a, w);
}

// Construct a 1 g reading from screen-relative tilt in accelerometer counts.
static int tip_after(trace_t *s, unsigned ms, int right, int up)
{
    int outward = (int)sqrt(8192 * 8192 - right * right - up * up);
    return raw(s, ms, -up, -right, -outward, 0);
}

static int tip(trace_t *s, int right, int up)
{
    return tip_after(s, 16, right, up);
}

static void calibrate(trace_t *s, int right, int up)
{
    tilt_reset(&s->tilt);
    assert(!tilt_ready(&s->tilt));
    for (int i = 0; i < 15; ++i) {
        int noise = (i & 1) ? 70 : -70;
        assert(tip(s, right + noise, up - noise) == TILT_NEUTRAL);
        assert(tilt_ready(&s->tilt) == (i == 14));
    }
}

static void test_button_press_and_settling(void)
{
    trace_t s = {0};
    // Changing only pitch while pressing OK must also restart the window.
    for (int i = 0; i < 7; ++i) assert(tip(&s, 0, 2750) == 0);
    assert(!tilt_ready(&s.tilt));
    for (int i = 0; i < 16; ++i) {
        assert(tip(&s, i == 9 ? 3100 : 0, -550) == 0);
        assert(tilt_ready(&s.tilt) == (i == 15));
    }
    assert(s.tilt.center[0] == 550 && s.tilt.center[1] == 0);
    // A single short press within the window's allowed spread is trimmed.
    tilt_reset(&s.tilt);
    for (int i = 0; i < 15; ++i) assert(tip(&s, i == 5 ? -610 : 0, 0) == 0);
    assert(tilt_ready(&s.tilt) && s.tilt.center[1] == 0);

    // Fast polling and duplicate timestamps cannot shorten calibration.
    tilt_reset(&s.tilt);
    for (int i = 0; i < 224; ++i) {
        assert(tip_after(&s, 1, 0, 0) == 0);
        assert(tip_after(&s, 0, 0, 0) == 0);
        assert(!tilt_ready(&s.tilt));
    }
    assert(tip_after(&s, 1, 0, 0) == 0 && tilt_ready(&s.tilt));
    tilt_reset(&s.tilt);
    for (int i = 0; i < 12; ++i) tip(&s, 0, 0);
    s.now += 100;
    for (int i = 0; i < 14; ++i) tip(&s, 0, 0);
    assert(!tilt_ready(&s.tilt));
    tip(&s, 0, 0);
    assert(tilt_ready(&s.tilt));

    // Reject periodic rocking even when the gyro is unavailable.
    for (int axis = 0; axis < 2; ++axis) {
        tilt_reset(&s.tilt);
        for (int i = 0; i < 100; ++i) {
            int amount = (i & 1) ? 2300 : -2300;
            assert(tip(&s, axis ? amount : 0, axis ? 0 : amount) == 0);
            assert(!tilt_ready(&s.tilt));
        }
        for (int i = 0; i < 16; ++i) tip(&s, 0, 0);
        assert(tilt_ready(&s.tilt));
    }
}

static void test_direction_codes_and_hysteresis(void)
{
    // Native X toward the screen top, Y to the right, -Z out of the screen.
    static const int pose[][2] = {{0,0}, {-1,0}, {0,-1}, {1,0}, {0,1}};
    for (int dir = 1; dir <= 4; ++dir) {
        trace_t s = {0};
        calibrate(&s, 0, 0);
        int x = pose[dir][0], y = pose[dir][1];
        // Accelerometer only. A sustained tilt must register within 60 ms.
        for (int i = 0; i < 5; ++i)
            raw(&s, 12, 2550*x, 2550*y, -7786, 0);
        assert(s.tilt.direction == dir);
        assert(raw(&s, 16, -3600*x, -3600*y, -7359, 0) == dir);
        for (int i = 0; i < 3000; ++i) {
            int strength = 2600 + i % 101;
            assert(raw(&s, 16, strength*x, strength*y, -7750, 0) == dir);
        }
        // Between entry and exit thresholds, keep the prior state.
        for (int i = 0; i < 32; ++i)
            assert(raw(&s, 16, 1200*x, 1200*y, -8104, 0) == dir);
        for (int i = 0; i < 4; ++i) tip_after(&s, i & 1 ? 13 : 16, 0, 0);
        assert(s.tilt.direction == TILT_NEUTRAL);
        for (int i = 0; i < 32; ++i)
            assert(raw(&s, 16, 1320*x, 1320*y, -8085, 0) == TILT_NEUTRAL);
        for (int i = 0; i < 3; ++i) raw(&s, 16, 2550*x, 2550*y, -7786, 0);
        assert(s.tilt.direction == dir);
        for (int i = 0; i < 6; ++i) raw(&s, 16, -2550*x, -2550*y, -7786, 0);
        assert(s.tilt.direction == 1 + (dir + 1) % 4);
    }
}

static void test_diagonals(void)
{
    trace_t s = {0};
    for (int x = -1; x <= 1; x += 2) {
        for (int y = -1; y <= 1; y += 2) {
            calibrate(&s, 0, 0);
            int horizontal = x > 0 ? TILT_RIGHT : TILT_LEFT;
            int vertical = y > 0 ? TILT_UP : TILT_DOWN;
            for (int i = 0; i < 5; ++i) tip(&s, 2700*x, 1800*y);
            assert(s.tilt.direction == horizontal);
            // Both axes are over threshold. Crossing 45 degrees by a
            // degree or two must not alternate directions every tick.
            for (int i = 0; i < 150; ++i)
                assert(tip(&s, 2300*x, (i % 10 < 5 ? 2500 : 2100)*y) == horizontal);
            for (int i = 0; i < 5; ++i) tip(&s, 1800*x, 2700*y);
            assert(s.tilt.direction == vertical);
            for (int i = 0; i < 150; ++i)
                assert(tip(&s, (i % 10 < 5 ? 2500 : 2100)*x, 2300*y) == vertical);
            for (int i = 0; i < 5; ++i) tip(&s, 2800*x, 1800*y);
            assert(s.tilt.direction == horizontal);
        }
    }
}

static void test_grip_and_gaps(void)
{
    trace_t s = {.now = UINT32_MAX - 90};
    // Cross the millisecond rollover while preparing an inclined grip.
    calibrate(&s, 1100, -3400);
    for (int i = 0; i < 1000; ++i) assert(tip(&s, 1100, -3400) == 0);
    for (int i = 0; i < 5; ++i) tip(&s, 1100, -1100);
    assert(s.tilt.direction == TILT_UP);
    assert(tip_after(&s, 60, 1100, -1100) == TILT_UP);
    assert(tip_after(&s, 300, 1100, -1100) == TILT_NEUTRAL);
    for (int i = 0; i < 5; ++i) tip(&s, 1100, -1100);
    assert(s.tilt.direction == TILT_UP);
    // Returning to the original neutral grip still works after the gap.
    for (int i = 0; i < 6; ++i) tip(&s, 1100, -3400);
    assert(s.tilt.direction == TILT_NEUTRAL);
    for (int i = 0; i < 6; ++i) tip(&s, 1100, -5650);
    assert(s.tilt.direction == TILT_DOWN);
    for (int i = 0; i < 6; ++i) tip(&s, -1550, -3400);
    assert(s.tilt.direction == TILT_LEFT);
    calibrate(&s, -2200, 1700);
    for (int i = 0; i < 30; ++i) assert(tip(&s, -2200, 1700) == 0);
}

static void test_shakes_and_bad_samples(void)
{
    trace_t s = {0};
    for (int i = 0; i < 10; ++i) {
        assert(raw(&s, 16, INT16_MIN, INT16_MAX, INT16_MIN, INT16_MIN) == 0);
        assert(raw(&s, 16, 0, 0, 0, 0) == 0);
        assert(raw(&s, 16, 0, 0, -8192, INT16_MIN) == 0);
        assert(raw(&s, 16, 2400, 0, -7800, 240*64) == 0);
    }
    assert(!tilt_ready(&s.tilt));
    for (int i = 0; i < 15; ++i) assert(tip(&s, 0, 0) == 0);
    assert(tilt_ready(&s.tilt));
    for (int i = 0; i < 80; ++i) {
        int sign = (i & 1) ? -1 : 1;
        assert(tip(&s, sign * 3600, sign * 2000) == 0);
    }
    for (int i = 0; i < 30; ++i) assert(tip(&s, 0, 0) == 0);
    assert(tip_after(&s, 32, 8192, 0) == 0);
    for (int i = 0; i < 12; ++i) {
        // Duplicate timestamps must not count as confirmation.
        assert(tip_after(&s, 0, 8192, 0) == 0);
        assert(tip(&s, 0, 0) == 0);
    }
    for (int i = 0; i < 8; ++i) tip(&s, 3000, 0);
    assert(s.tilt.direction == TILT_RIGHT);
    assert(raw(&s, 16, INT16_MIN, INT16_MAX, INT16_MIN, INT16_MIN) == TILT_RIGHT);
    assert(raw(&s, 200, 0, 0, -8192, INT16_MIN) == TILT_NEUTRAL);
    for (int i = 0; i < 8; ++i) tip(&s, -3000, 0);
    assert(s.tilt.direction == TILT_LEFT);
}

int main(void)
{
    test_button_press_and_settling();
    test_direction_codes_and_hysteresis();
    test_diagonals();
    test_grip_and_gaps();
    test_shakes_and_bad_samples();
    puts("Four-way tilt, grip, diagonal hysteresis, noise and dropout: PASS");
    return 0;
}
