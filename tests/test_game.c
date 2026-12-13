// Exercise the same inputs, simulation clock and event drain as the device.
#include "game.h"
#include "cues.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SOUND(id) (1u << (id))

static void advance(game_t *g, unsigned ms)
{
    while (ms > 100) {
        game_advance(g, 100);
        ms -= 100;
    }
    game_advance(g, ms);
}

static void start(game_t *g)
{
    game_press(g, KEY_OK);
    assert(g->phase == READY);
    if (g->motion) {
        assert(!g->calibrated);
        game_calibrated(g);
    }
    assert(g->calibrated);
    advance(g, 690);
    assert(g->phase == READY);
    game_advance(g, 10);
    assert(g->phase == PLAY);
    if (g->motion) assert(!g->moving);
    unsigned cues = game_audio(g);
    if (g->muted) assert(cues == 0);
    else assert(cues & SOUND(SFX_START));
    assert(!game_audio(g));
}

static void controls(void)
{
    game_t g;
    game_init(&g, 0, 77);
    assert(g.phase == TITLE && g.best == 77 && g.lives == 3 && g.wave == 1);
    game_press(&g, KEY_UP);
    assert(!g.motion);
    game_sensor(&g, true);
    assert(g.motion);
    game_press(&g, KEY_UP);
    game_sensor(&g, true);
    assert(g.chosen && !g.motion);
    game_press(&g, KEY_DOWN);
    assert(g.muted && game_audio(&g) == CUE_STOP);
    start(&g);
    assert(g.hero.face == NORTH);
    game_advance(&g, 9);
    assert(!g.elapsed);
    game_advance(&g, 1);
    assert(g.elapsed == 1);
    game_advance(&g, 999);
    assert(g.elapsed == 11 && g.hero.y < 216);
    assert(!game_audio(&g));
    game_press(&g, KEY_UP);
    assert(g.moving && g.hero.face == WEST);
    game_press(&g, KEY_OK);
    game_press(&g, KEY_DOWN);
    game_steer(&g, SOUTH);
    assert(!g.moving && g.hero.face == NORTH);
    int y = g.hero.y;
    advance(&g, 260);
    assert(g.hero.y == y);
    game_press(&g, HOLD_OK);
    start(&g);
    assert(!g.moving && g.hero.y == y);
    game_press(&g, KEY_OK);
    assert(g.moving);
    game_press(&g, HOLD_OK);
    assert(g.phase == PAUSED);
    unsigned elapsed = g.elapsed;
    int guard = g.guard;
    advance(&g, 1000);
    assert(g.elapsed == elapsed && g.guard == guard && g.hero.y == y);
    game_press(&g, KEY_DOWN);
    assert(!g.muted && game_audio(&g) == SOUND(SFX_TICK));
    start(&g);
    assert(g.elapsed == elapsed && g.hero.y == y);
    game_press(&g, HOLD_OK);
    game_press(&g, HOLD_OK);
    assert(g.phase == TITLE && g.best == 77 && !g.score && !g.motion && g.chosen);
}

static int pellets(const game_t *g)
{
    int count = 0;
    for (int i = 0; i < MAX_SHOTS; ++i)
        count += g->shots[i].life && !g->shots[i].hostile;
    return count;
}

static void tilt(void)
{
    game_t g;
    game_init(&g, 8, 0);
    game_sensor(&g, true);
    game_calibrated(&g);
    game_press(&g, KEY_OK);
    advance(&g, 3900);
    assert(g.phase == READY && !g.calibrated && !g.elapsed);
    advance(&g, 200);
    assert(g.phase == PAUSED && !g.motion && g.motion_lost);
    game_press(&g, KEY_UP);
    assert(g.motion && !g.motion_lost);
    start(&g);
    game_steer(&g, WEST + 1);
    game_steer(&g, -1);
    game_advance(&g, 10);
    assert(g.hero.x == 80 && g.hero.y == 216 && !g.moving);
    assert(pellets(&g) == 7 && (game_audio(&g) & SOUND(SFX_FIRE)));
    game_steer(&g, NORTH);
    advance(&g, 100);
    assert(g.hero.y < 216 && g.moving);
    game_steer(&g, STILL);
    assert(!g.moving && g.hero.face == NORTH);
    game_press(&g, KEY_OK);
    assert(g.phase == PAUSED);
    start(&g);
    game_sensor(&g, false);
    assert(g.phase == PAUSED && !g.motion && g.motion_lost);
    game_sensor(&g, true);
    start(&g);
    assert(!g.motion && !g.motion_lost);
}

// No injected state. The default route must actually reach and use the hammer.
static void opening(void)
{
    for (unsigned seed = 1; seed <= 8; ++seed) {
        game_t g;
        game_init(&g, seed, 0);
        start(&g);
        assert(g.gift.kind == HAMMER && g.gift.x == 80 && g.gift.y == 128);
        for (int i = 0; i < 150 && !g.orbit; ++i) game_advance(&g, 20);
        assert(g.phase == PLAY && g.orbit && g.lives == 3 && g.score >= 50);
        assert(game_audio(&g) & SOUND(SFX_PICKUP));
        advance(&g, 900);
        assert(g.orbit && (game_audio(&g) & SOUND(SFX_SMASH)));
    }
}

// Isolate one interaction at a time without unrelated spawns or auto-fire.
static game_t arena(void)
{
    game_t g;
    game_init(&g, 42, 100);
    start(&g);
    memset(g.map, 0, sizeof(g.map));
    g.hero.x = 80;
    g.hero.y = 160;
    g.moving = false;
    g.hero.wait = g.next = 30000;
    g.guard = g.gift.time = 0;
    return g;
}

static void hit(game_t *g, int x, int y, bool hostile)
{
    g->shots[0] = (shot_t){x * 64, y * 64, 0, hostile ? 64 : -64, 10, hostile};
    game_advance(g, 10);
}

static void pickup(game_t *g, power_t power)
{
    unsigned score = g->score;
    g->gift = (gift_t){g->hero.x, g->hero.y, power, 50};
    game_advance(g, 10);
    assert(!g->gift.time && g->score == score + 50);
    assert(game_audio(g) & SOUND(SFX_PICKUP));
}

static void collisions(void)
{
    game_t g = arena();
    g.map[8][6] = BRICK;
    hit(&g, 52, 68, false);
    assert(g.map[8][6] == EMPTY && (game_audio(&g) & SOUND(SFX_BRICK)));
    g.map[8][6] = STEEL;
    hit(&g, 52, 68, false);
    assert(g.map[8][6] == STEEL && !g.shots[0].life);
    pickup(&g, STAR);
    assert(g.star == STAR_TICKS);
    hit(&g, 52, 68, true);
    assert(g.map[8][6] == STEEL);
    hit(&g, 52, 68, false);
    assert(g.map[8][6] == EMPTY);
    g.hero.wait = 1;
    game_advance(&g, 10);
    assert(pellets(&g) == 9);

    g = arena();
    // A solid wall stops movement without blocking a turn.
    g.map[18][10] = STEEL;
    game_press(&g, KEY_OK);
    advance(&g, 300);
    assert(g.hero.y >= 159);
    game_press(&g, KEY_DOWN);
    advance(&g, 300);
    assert(g.hero.x > 80);

    g = arena();
    hit(&g, g.hero.x, g.hero.y, true);
    assert(g.lives == 2 && g.guard && (game_audio(&g) & SOUND(SFX_HURT)));
    hit(&g, g.hero.x, g.hero.y, true);
    assert(g.lives == 2);
    pickup(&g, REPAIR);
    assert(g.lives == 3 && g.guard > 210);
    pickup(&g, REPAIR);
    assert(g.lives == 3);
    g.lives = 1;
    g.guard = 0;
    hit(&g, g.hero.x, g.hero.y, true);
    assert(g.phase == IMPACT && !g.lives && !g.lost_base && !g.personal_best);
    assert(g.best == 100 && (game_audio(&g) & SOUND(SFX_LOST)));
    game_press(&g, KEY_OK);
    assert(g.phase == IMPACT);
    advance(&g, 600);
    assert(g.phase == RESULTS && !g.won);

    g = arena();
    g.score = 350;
    hit(&g, BASE_X, BASE_Y, false);
    assert(g.phase == PLAY && !g.shots[0].life);
    hit(&g, BASE_X, BASE_Y, true);
    assert(g.phase == IMPACT && g.lost_base && g.lives == 3);
    assert(g.personal_best && g.best == 350);
    advance(&g, 600);
    assert(g.phase == RESULTS);
    game_press(&g, KEY_DOWN);
    start(&g);
    assert(!g.score && g.best == 350 && g.muted && !g.personal_best && !g.lost_base);
}

static void powers(void)
{
    game_t g = arena();
    g.bots[0] = (cart_t){.x=40, .y=40, .face=EAST, .kind=3, .hp=3, .wait=12, .think=99};
    g.created = 1;
    pickup(&g, CLOCK);
    assert(g.ice == ICE_TICKS);
    hit(&g, 40, 40, false);
    assert(g.bots[0].hp == 2 && !g.down);
    hit(&g, g.hero.x, g.hero.y, true);
    advance(&g, 3000);
    assert(g.bots[0].x == 40 && g.bots[0].wait == 12 && g.shots[0].life == 10);
    assert(g.lives == 3);
    advance(&g, g.ice * 10);
    assert(!g.ice && g.lives == 2 && g.bots[0].wait < 12);

    g = arena();
    pickup(&g, HAMMER);
    assert(g.orbit == ORBIT_TICKS - 1);
    g.map[11][10] = STEEL;
    g.bots[0] = (cart_t){.x=152, .y=160, .face=EAST, .kind=3, .hp=3, .wait=100, .think=200};
    g.created = 1;
    advance(&g, 1000);
    assert(!g.bots[0].hp && g.down == 1 && g.score == 400);
    assert(g.map[11][10] == EMPTY && (game_audio(&g) & SOUND(SFX_SMASH)));
    hit(&g, g.ball_x, g.ball_y, true);
    assert(!g.shots[0].life && g.lives == 3);
    game_press(&g, HOLD_OK);
    int left = g.orbit;
    advance(&g, 420);
    assert(g.orbit == left);
    start(&g);
    game_press(&g, KEY_OK);
    advance(&g, left * 10);
    assert(!g.orbit);
}

static void campaign(void)
{
    game_t g;
    game_init(&g, 111, 100);
    for (int wave = 1; wave <= WAVES; ++wave) {
        start(&g);
        assert(g.wave == wave && !g.down && !g.created && !g.elapsed);
        if (wave == 1) g.lives = 2;
        assert(g.lives == 2 && !g.orbit && !g.ice && !g.star);
        // Stage only the last enemy. The real collision must advance the campaign.
        g.created = FLEET;
        g.down = FLEET - 1;
        g.bots[0] = (cart_t){.x=112, .y=8, .kind=1, .hp=1, .face=SOUTH, .wait=80, .think=90};
        g.star = 20;
        unsigned score = g.score;
        hit(&g, 112, 8, false);
        assert(g.down == FLEET && g.score == score + 600);
        assert(game_audio(&g) & SOUND(SFX_CLEAR));
        if (wave < WAVES) assert(g.phase == CLEAR && !g.won);
    }
    assert(g.phase == RESULTS && g.won && g.personal_best);
    assert(g.best == 600 * WAVES && g.score == g.best);
    start(&g);
    assert(!g.won && g.wave == 1 && g.lives == 3 && !g.score && g.best == 600 * WAVES);
}

static void stress(void)
{
    // The first volley hits a full pool. It must recover once those slots expire.
    game_t full = arena();
    for (int i = 0; i < MAX_SHOTS; ++i)
        full.shots[i] = (shot_t){.x=32*64, .y=32*64, .vx=64, .life=1};
    full.hero.wait = 1;
    game_advance(&full, 10);
    assert(!pellets(&full));
    advance(&full, 150);
    assert(pellets(&full) == 7);

    for (unsigned seed = 1; seed <= 12; ++seed) {
        game_t g;
        game_init(&g, seed * 7919, 0);
        game_sensor(&g, seed % 2);
        start(&g);
        for (int i = 0; i < 5000; ++i) {
            if (g.phase == RESULTS || g.phase == CLEAR) start(&g);
            if (i % 23 == 0 && g.phase == PLAY) {
                if (g.motion) game_steer(&g, g.seed % (WEST + 1));
                else game_press(&g, (control_t)(g.seed % 3));
            }
            game_advance(&g, i % 71 == 0 ? 230 : 13 + i % 29);
            assert(g.fraction < 10 && g.lives >= 0 && g.lives <= 3);
            assert(g.hero.x >= 8 && g.hero.x <= FIELD - 8);
            assert(g.hero.y >= 8 && g.hero.y <= FIELD - 8);
            assert(g.hero.face >= NORTH && g.hero.face <= WEST);
            assert(g.fx_next >= 0 && g.fx_next < MAX_FX);
            int active = 0;
            for (int j = 0; j < MAX_BOTS; ++j) {
                const cart_t *b = &g.bots[j];
                if (!b->hp) continue;
                ++active;
                assert(b->x >= 8 && b->x <= FIELD - 8 && b->y >= 8 && b->y <= FIELD - 8);
                assert(b->face >= NORTH && b->face <= WEST);
            }
            assert(active + g.down == g.created && g.created <= FLEET);
            assert(active <= g.wave + 2);
            assert(!(game_audio(&g) & ~(CUE_STOP - 1u)));
        }
    }
}

int main(void)
{
    controls();
    tilt();
    opening();
    collisions();
    powers();
    campaign();
    stress();
    puts("Orbit Guard: controls, opening, powers, collisions, waves and 60000 stress frames PASS");
    return 0;
}
