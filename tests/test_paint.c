#include "paint.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint16_t full[320][240],lcd[320][240],strip[16*240];
static scene_t scenes[2];
static uint64_t changed;
static unsigned phases;
static void check(const game_t *g,int f,int battery) {
    const scene_t *old=f?&scenes[1-(f&1)]:NULL;
    scene_t *s=&scenes[f&1];
    scene_prepare(s,g,battery);
    phases|=1u<<g->phase;
    scene_draw(s,full[0],0,320);
    for (int y=0;y<320;y+=16) {
        region_t r;
        memset(strip,0xcd,sizeof strip);
        if (!scene_update(old,s,strip,y,16,&r)) continue;
        assert(r.x0>=0 && r.x1<=240 && r.x1>r.x0 && r.y0==y && r.y1==y+16);
        int w=r.x1-r.x0;
        changed+=w*16;
        for (int j=0;j<16;j++) memcpy(&lcd[y+j][r.x0],strip+j*w,w*2);
    }
    if (!memcmp(full,lcd,sizeof lcd)) return;
    for (int j=0;j<320;j++) for (int i=0;i<240;i++) if (full[j][i]!=lcd[j][i]) {
        fprintf(stderr,"Frame %d, phase %d: mismatch at %d,%d %04x != %04x\n",
                f,g->phase,i,j,lcd[j][i],full[j][i]);
        assert(0);
    }
}
int main(int argc,char **argv) {
    game_t g;
    game_init(&g,7919,1234);
    int frames=argc>1 && !strcmp(argv[1],"--stress")?7500:2450;
    for (int f=0;f<frames;f++) {
        if (f==45) game_sensor(&g,true);
        if (f==92 || f==95) game_press(&g,KEY_DOWN);
        if (f==100) game_press(&g,KEY_OK);
        if (f==650 || f==688) game_press(&g,KEY_OK);
        if (g.phase==READY && !g.calibrated && g.age>=30) game_calibrated(&g);
        if (g.phase==PLAY && g.wave==1 && f<1200) {
            int d=g.hero.y>16?NORTH:g.hero.x<=16?EAST:g.hero.x>=208?WEST:g.hero.face==WEST?WEST:EAST;
            game_steer(&g,d);
        }
        if (g.phase==CLEAR && g.age>45) game_press(&g,KEY_OK);
        if (g.phase==RESULTS && g.age>50) { game_sensor(&g,false); game_press(&g,KEY_OK); }
        if (g.phase==PLAY && f>=2310 && !(f%32)) game_press(&g,(control_t)(g.seed%3));
        if (f==1860 && g.phase==PLAY) {
            g.shots[0]=(shot_t){BASE_X*64,(BASE_Y-2)*64,0,64,3,true};
        }
        check(&g,f,f<33?-1:100-(f/73)%101);
        game_audio(&g); game_advance(&g,25);
    }
    printf("Render: %d frames, phases 0x%x, matched full pixels, %llu%% LCD payload, game %zu bytes\n",
         frames,phases,(unsigned long long)(100*changed/(240u*320u*frames)),sizeof(game_t));
    assert(phases==0x7f);
}
