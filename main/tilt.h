#pragma once

#include <stdbool.h>
#include <stdint.h>

enum {
    TILT_NEUTRAL = 0, TILT_UP = 1, TILT_RIGHT = 2, TILT_DOWN = 3, TILT_LEFT = 4
};

// Screen-relative steering state, owned exclusively by the IMU reader.
typedef struct {
    uint32_t last_ms, window_ms;
    int center[3], low[3], high[3];
    int right, up;
    int direction, pending;
    unsigned samples;
    bool ready, skipped;
} tilt_t;

// Reset on start or resume. Hold the screen facing up in a comfortable,
// fairly flat position for about a quarter second to set the neutral grip.
void tilt_reset(tilt_t *t);
bool tilt_ready(const tilt_t *t);

// Raw XYZ samples from bsp_motion_read(). Lower the corresponding edge to
// steer. Returns one TILT_* direction, or TILT_NEUTRAL while calibrating.
int tilt_sample(tilt_t *t, uint32_t now_ms, const int16_t accel[3], const int16_t gyro[3]);
