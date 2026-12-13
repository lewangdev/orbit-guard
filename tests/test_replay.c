// A full 3-wave replay driven entirely by public input at 40 fps.
#include "game.h"
#include <assert.h>
#include <stdio.h>

static int sweep(const game_t *g) {
    const int x=g->hero.x, y=g->hero.y;
    if (y > (g->wave==1 ? 16 : 38)) return NORTH;
    if (x<=16) return EAST;
    if (x>=208) return WEST;
    return g->hero.face==WEST ? WEST : EAST;
}

int main(void) {
    game_t g;
    game_init(&g,39595,0);
    game_sensor(&g,true);
    for(int wave=1;wave<=WAVES;wave++) {
        game_press(&g,KEY_OK);
        game_calibrated(&g);
        while(g.phase==READY) game_advance(&g,25);
        assert(g.phase==PLAY);
        for(int f=0;f<40*90 && g.phase==PLAY;f++) {
            game_steer(&g,sweep(&g));
            game_advance(&g,25);
            (void)game_audio(&g);
        }
        printf("wave %d lives %d time %.2f kills %d score %u won %d\n",
               g.wave,g.lives,g.elapsed*.01,g.down,g.score,g.won);
        assert(g.phase==CLEAR || g.won);
    }
    return !g.won;
}
