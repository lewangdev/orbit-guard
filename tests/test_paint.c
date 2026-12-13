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

#if defined(ORBIT_EN) && ORBIT_EN
typedef struct { int w,h; const uint8_t *a; } caption_t;
#include "letters_en.inc"

static unsigned alpha(const caption_t *m,int k) {
    return (m->a[k/4] >> (2*(k%4))) & 3;
}

// Match the entire nontransparent mask to the rendered ink in a flat slot.
// Locate it by its first pixel so harmless alignment changes still pass.
// Slot edges exclude adjacent icons, numbers, rules and panel borders.
static uint16_t label(const char *name,const caption_t *m,int l,int t,int r,int b) {
    uint16_t bg=full[t][l];
    int count=0,dx=0,dy=0;
    for (int y=t;y<b;y++) for (int x=l;x<r;x++) {
        if (full[y][x]==bg) continue;
        if (!count) { dx=x; dy=y; }
        count++;
    }
    int ink=0;
    uint16_t colors[4]={0};
    for (int k=0;k<m->w*m->h;k++) {
        unsigned a=alpha(m,k);
        if (!a) continue;
        if (!ink) { dx-=k%m->w; dy-=k/m->w; }
        ink++;
        int x=dx+k%m->w,y=dy+k/m->w;
        if (x<l+2 || x>=r-2 || y<=t || y>=b-1 || full[y][x]==bg ||
            (colors[a] && colors[a]!=full[y][x])) {
            fprintf(stderr,"%s clipped, obscured or too close to edge at %d,%d\n",name,x,y);
            assert(0);
        }
        colors[a]=full[y][x];
    }
    if (!ink || ink!=count || !colors[3]) {
        fprintf(stderr,"%s: expected %d ink pixels, got %d\n",name,ink,count);
        assert(0);
    }
    return colors[3];
}
#define LABEL(m,...) label(#m,(m),__VA_ARGS__)

static void render(game_t *g,phase_t phase) {
    scene_t s;
    g->phase=phase;
    scene_prepare(&s,g,100);
    scene_draw(&s,full[0],0,SCENE_H);
}
// The title has a gradient behind the brand and a slanted gradient logo.
// Every solid face pixel (including decorative glints) has full RGB565 red.
static void title_art(void) {
    const caption_t *art[]={&txt_brand,&txt_logo};
    for (int i=0;i<2;i++) {
        const caption_t *m=art[i];
        int ink=0;
        for (int k=0;k<m->w*m->h;k++) {
            if (alpha(m,k)<(i?2u:3u)) continue;
            int row=k/m->w;
            int x=120-m->w/2+k%m->w+(i?(23-row)/4:0);
            int y=(i?49:32)+row;
            if (i) assert(x>=7 && x<233 && y<102); // room for the raised shadow
            else assert(x>=60 && x<180 && y<45); // between the two wing marks
            assert((full[y][x]&0xf8)==0xf8);
            ink++;
        }
        assert(ink>0);
    }
}
static void menu(const game_t *g,int y) {
    LABEL(g->motion?&txt_tilt:&txt_keys,41,y-1,128,y+19);
    LABEL(g->muted?&txt_mute:&txt_audio,146,y-1,222,y+19);
}
static void english_layouts(void) {
    game_t g;
    game_init(&g,7919,88888);
    g.score=88888;
    for (int mode=0;mode<2;mode++) for (int muted=0;muted<2;muted++) {
        g.motion=mode;
        g.muted=muted;
        const caption_t *help=mode?&txt_ready_tilt:&txt_ready_keys;
        render(&g,TITLE);
        title_art();
        menu(&g,210);
        LABEL(mode?&txt_tilt_help:&txt_keys_help,8,229,232,257);
        LABEL(&txt_start,65,259,175,288);
        LABEL(&txt_defend,12,292,228,313);

        g.calibrated=true;
        render(&g,READY);
        LABEL(&txt_go,22,125,218,157);
        LABEL(help,22,157,218,182);
        render(&g,PLAY);
        LABEL(mode?&txt_tilt_run:&txt_key_run,14,297,226,314);
        for (int clear=0;clear<2;clear++) {
            render(&g,clear?CLEAR:PAUSED);
            LABEL(clear?&txt_cleared:&txt_pause,18,70,222,105);
            LABEL(help,18,106,222,145);
            menu(&g,148);
            LABEL(clear?&txt_next:&txt_more,65,182,175,211);
            LABEL(&txt_back,18,215,222,245);
        }
    }

    g.calibrated=false;
    render(&g,READY);
    LABEL(&txt_hold,22,125,218,157);
    LABEL(&txt_holding,22,157,218,182);
    g.motion=false;
    g.motion_lost=true;
    render(&g,PAUSED);
    LABEL(&txt_busy,18,106,222,145);

    const caption_t *heads[]={&txt_fall,&txt_down,&txt_win};
    for (int i=0;i<3;i++) {
        g.lost_base=i==0;
        g.won=i==2;
        g.personal_best=i!=1;
        render(&g,RESULTS);
        LABEL(heads[i],18,70,222,105);
        LABEL(&txt_score,18,106,125,138);
        LABEL(g.personal_best?&txt_new:&txt_best,18,138,125,177);
        LABEL(&txt_retry,65,182,175,211);
        LABEL(&txt_back,18,215,222,245);
    }

    game_init(&g,7919,88888);
    const caption_t *powers[]={&txt_burst,&txt_orb,&txt_ice,&txt_rapid,&txt_shield};
    for (int i=0;i<5;i++) {
        g.orbit=i==1; g.ice=i==2; g.star=i==3; g.guard=i==4;
        render(&g,PLAY);
        LABEL(powers[i],91,275,150,298);
    }
    g.shots[0]=(shot_t){BASE_X*64,(BASE_Y-2)*64,0,64,3,true};
    render(&g,PLAY);
    uint16_t warning=LABEL(&txt_danger,66,297,174,315);
    g.t=14;
    render(&g,PLAY);
    uint16_t flash=LABEL(&txt_danger,66,297,174,315);
    assert(warning!=flash);
    render(&g,IMPACT);
    LABEL(&txt_key_run,14,297,226,314);
}
#endif

int main(int argc,char **argv) {
#if defined(ORBIT_EN) && ORBIT_EN
    english_layouts();
#endif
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
