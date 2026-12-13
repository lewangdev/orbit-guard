#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { GRID=28, FIELD=GRID*8, BASE_X=112, BASE_Y=216, MAX_BOTS=5, MAX_SHOTS=96,
       MAX_FX=38, WAVES=3, FLEET=20, ORBIT_TICKS=1200, ICE_TICKS=550, STAR_TICKS=900 };
typedef enum { TITLE, READY, PLAY, PAUSED, CLEAR, IMPACT, RESULTS } phase_t;
typedef enum { STILL, NORTH, EAST, SOUTH, WEST } dir_t;
typedef enum { KEY_UP, KEY_DOWN, KEY_OK, HOLD_OK } control_t;
typedef enum { EMPTY, BRICK, STEEL } tile_t;
typedef enum { HAMMER, STAR, CLOCK, REPAIR } power_t;
typedef enum { GLINT, CHIPS, BURST, RING, CRUSH } fx_kind;
typedef struct {
    int16_t x,y,wait,think,spawn;
    uint8_t face,kind,hp,step;
} cart_t;
typedef struct {
    int16_t x,y,vx,vy; // 1/64 pixel units
    uint8_t life;
    bool hostile;
} shot_t;
typedef struct { uint8_t x,y,kind,life; } burst_t;
typedef struct { int x,y,kind,time; } gift_t;
typedef struct {
    phase_t phase;
    bool sensor, motion, chosen, calibrated, motion_lost, muted;
    bool moving, lost_base, personal_best, won;
    unsigned fraction,seed,score,best,events,t,age,elapsed;
    int wave,lives,down,created,next,guard,orbit,star,ice,heading;
    int ball_x,ball_y,ball_dir,fx_next,spawn_idx;
    uint8_t map[GRID][GRID];
    cart_t hero, bots[MAX_BOTS];
    shot_t shots[MAX_SHOTS];
    burst_t fx[MAX_FX];
    gift_t gift;
} game_t;

void game_init(game_t *g, uint32_t seed, uint32_t best);
void game_sensor(game_t *g, bool available);
void game_calibrated(game_t *g);
void game_steer(game_t *g, int direction);
void game_press(game_t *g, control_t button);
void game_advance(game_t *g, unsigned ms);
unsigned game_audio(game_t *g);
int orbit_sin(unsigned phase); // 256 units per turn, amplitude 256
