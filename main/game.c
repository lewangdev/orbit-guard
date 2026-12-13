// Simulation runs at 100 Hz independently of display latency. Positions are
// pixels, shot positions are Q10.6, timers are in 10 ms ticks unless noted.
#include "game.h"
#include "cues.h"
#include <stdlib.h>
#include <string.h>

static const int dx[]={0,0,1,0,-1},dy[]={0,-1,0,1,0};
static int clamp(int v,int lo,int hi) { return v<lo?lo:v>hi?hi:v; }
static unsigned roll(game_t *g,unsigned n) {
    unsigned x=g->seed;
    x^=x<<13; x^=x>>17; x^=x<<5;
    g->seed=x;
    return x%n;
}
int orbit_sin(unsigned phase) {
    static const int16_t quarter[]={
        0,6,13,19,25,31,38,44,50,56,62,68,74,80,86,92,
        98,104,109,115,121,126,132,137,142,147,152,157,162,167,172,177,
        181,185,190,194,198,202,206,209,213,216,220,223,226,229,231,234,
        237,239,241,243,245,247,248,250,251,252,253,254,255,255,256,256,256};
    int k=phase&63;
    return quarter[phase&64?64-k:k]*(phase&128?-1:1);
}
static void cue(game_t *g,unsigned n) { if (!g->muted) g->events|=1u<<n; }
unsigned game_audio(game_t *g) {
    unsigned out=g->events;
    g->events=0;
    return out;
}
static void effect(game_t *g,int x,int y,int kind) {
    g->fx[g->fx_next]=(burst_t){clamp(x,0,FIELD-1),clamp(y,0,FIELD-1),kind,kind==GLINT?10:kind==CHIPS?16:26};
    g->fx_next=(g->fx_next+1)%MAX_FX;
}
static void phase(game_t *g,phase_t p) {
    g->phase=p;
    g->age=0;
}
static void box(game_t *g,int x,int y,int w,int h,int tile) {
    for (int j=y;j<y+h;j++) for (int i=x;i<x+w;i++) g->map[j][i]=tile;
}
static void map_init(game_t *g) {
    memset(g->map,0,sizeof g->map);
    // Outermost corridors and all three entry pads are always open.
    for (int i=0;i<3;i++) {
        int x=2+4*i;
        for (int side=0;side<2;side++) {
            int c=side?GRID-2-x:x;
            if (g->wave==1) {
                box(g,c,2,2,i==2?7:9,BRICK);
                box(g,c,i==2?16:18,2,i==2?7:8,BRICK);
            } else if (g->wave==2) {
                box(g,c,3,2,6+i*2,BRICK);
                box(g,c,19-i,2,5,BRICK);
                box(g,c,6+i,2,1,STEEL);
                if (i!=1) box(g,c-1,14,4,2,BRICK);
            } else {
                box(g,c,3,2,21,BRICK);
                box(g,c,6+i*3,2,3,EMPTY);
                box(g,c,12+i,2,3,EMPTY);
                box(g,c,18-i*2,2,2,STEEL);
                if (i==1) box(g,c-2,8,6,2,BRICK);
            }
        }
    }
    if (g->wave==1) {
        box(g,13,6,2,2,STEEL);
        box(g,4,13,4,2,BRICK); box(g,20,13,4,2,BRICK);
        box(g,10,11,2,2,BRICK); box(g,16,11,2,2,BRICK);
        box(g,0,13,2,2,BRICK); box(g,26,13,2,2,BRICK);
        box(g,0,14,2,1,STEEL); box(g,26,14,2,1,STEEL);
        box(g,12,16,4,1,BRICK);
    } else {
        box(g,12,7,4,2,BRICK);
        box(g,12,15,4,2,BRICK);
        box(g,13,15,2,1,STEEL);
    }
    box(g,12,25,4,1,BRICK);
    box(g,12,26,1,2,BRICK); box(g,15,26,1,2,BRICK);
    box(g,9,24,2,4,EMPTY);
    box(g,9,15,2,2,EMPTY);
}
static void reset_hero(game_t *g) {
    g->hero=(cart_t){.x=80,.y=216,.face=NORTH,.hp=1};
    g->guard=200;
    g->moving=false;
    g->heading=STILL;
}
static void enter_wave(game_t *g,int wave) {
    g->wave=wave; g->down=g->created=g->next=g->spawn_idx=0;
    g->orbit=g->ice=g->star=g->elapsed=0;
    memset(g->bots,0,sizeof g->bots);
    memset(g->shots,0,sizeof g->shots);
    memset(g->fx,0,sizeof g->fx);
    map_init(g); reset_hero(g);
    g->gift=(gift_t){80,128,HAMMER,2400};
}
void game_init(game_t *g,uint32_t seed,uint32_t best) {
    *g=(game_t){.seed=seed?seed:1,.best=best,.lives=3};
    enter_wave(g,1);
    phase(g,TITLE);
}
static void fallback(game_t *g) {
    g->motion=false; g->motion_lost=true;
    g->moving=false; g->heading=STILL;
    phase(g,PAUSED);
    cue(g,SFX_PAUSE);
}
void game_sensor(game_t *g,bool ok) {
    g->sensor=ok;
    if (!ok && g->motion && (g->phase==PLAY || g->phase==READY)) fallback(g);
    if (!ok) g->motion=false;
    if (g->phase==TITLE && !g->chosen) g->motion=ok;
}
void game_calibrated(game_t *g) {
    if (g->phase==READY && !g->calibrated) {
        g->calibrated=true;
        g->age=0;
        cue(g,SFX_TICK);
    }
}
void game_steer(game_t *g,int d) {
    if (!g->motion || (g->phase!=READY && g->phase!=PLAY) || d<0 || d>WEST) return;
    g->heading=d;
    if (d) g->hero.face=d;
    g->moving=(d!=STILL);
}
static void reset_run(game_t *g) {
    bool chosen=g->chosen,mode=g->motion,sensor=g->sensor,mute=g->muted;
    game_init(g,g->seed,g->best);
    g->chosen=chosen; g->motion=mode; g->sensor=sensor; g->muted=mute;
}
void game_press(game_t *g,control_t key) {
    if (g->phase==PLAY) {
        if (key==HOLD_OK || (key==KEY_OK && g->motion)) {
            phase(g,PAUSED); cue(g,SFX_PAUSE); return;
        }
        if (key==KEY_OK) g->moving=!g->moving;
        else if (!g->motion || !g->moving) {
            int delta=key==KEY_UP?3:1;
            g->hero.face=1+((g->hero.face-1+delta)&3);
        }
        return;
    }
    if (g->phase==READY && key==HOLD_OK) { phase(g,PAUSED);return; }
    if (g->phase!=TITLE && g->phase!=PAUSED && g->phase!=RESULTS && g->phase!=CLEAR) return;
    if (key==KEY_UP) {
        if (g->sensor) { g->motion=!g->motion;g->chosen=true;g->motion_lost=false; }
        cue(g,SFX_TICK);
    } else if (key==KEY_DOWN) {
        g->muted=!g->muted;
        if (g->muted) g->events=CUE_STOP;
        else cue(g,SFX_TICK);
    } else if (key==HOLD_OK) {
        reset_run(g);cue(g,SFX_PAUSE);
    } else if (key==KEY_OK) {
        if (g->phase==CLEAR) enter_wave(g,g->wave+1);
        else if (g->phase!=PAUSED) reset_run(g);
        // A parked button-mode cart must stay parked after a pause.
        if (g->phase!=PAUSED || g->motion_lost) g->moving=!g->motion;
        if (g->motion) g->moving=false;
        g->heading=STILL;
        g->motion_lost=false;
        phase(g,READY);
        g->calibrated=!g->motion;
        if (g->calibrated) cue(g,SFX_TICK);
    }
}

static bool close_to(int x,int y,int u,int v,int r) {
    return abs(x-u)<r && abs(y-v)<r;
}
static bool clear_at(const game_t *g,const cart_t *c,int x,int y) {
    if (x<8 || y<8 || x>FIELD-8 || y>FIELD-8 ||
        close_to(x,y,BASE_X,BASE_Y,15)) return false;
    for (int j=(y-7)/8;j<=(y+6)/8;j++)
        for (int i=(x-7)/8;i<=(x+6)/8;i++)
            if (g->map[j][i]!=EMPTY) return false;
    if (c!=&g->hero && close_to(x,y,g->hero.x,g->hero.y,15)) return false;
    for (int i=0;i<MAX_BOTS;i++) {
        const cart_t *b=g->bots+i;
        if (b!=c && b->hp && close_to(x,y,b->x,b->y,15)) return false;
    }
    return true;
}
static bool step(const game_t *g,cart_t *c) {
    int a=dx[c->face], b=dy[c->face];
    int x=c->x+a,y=c->y+b;
    if (!clear_at(g,c,x,y)) {
        // A narrow corridor should forgive slight misalignment on a turn.
        int side=a?y:x, shift=((side+4)/8)*8-side;
        if (!shift || abs(shift)>3) return false;
        int u=a?0:shift, v=a?shift:0;
        if (!clear_at(g,c,x+u,y+v) || !clear_at(g,c,c->x+u,c->y+v)) return false;
        c->x+=u;c->y+=v;
    } else { c->x=x;c->y=y; }
    return true;
}
static void blast(game_t *g,const cart_t *c,bool foe) {
    int speed=foe?49+g->wave*6:137;
    int radius=foe?0:g->star?4:3;
    int a=dx[c->face],b=dy[c->face], next=0;
    for (int j=0;j<=radius*2;j++) {
        int k=j%2?-(j+1)/2:j/2;
        while (next<MAX_SHOTS && g->shots[next].life) ++next;
        if (next==MAX_SHOTS) break;
        // The outer beads trail the center, giving each fan a curved front.
        int forward=speed-k*k;
        shot_t *p=&g->shots[next++];
        *p=(shot_t){(c->x+6*a-b*k)*64,(c->y+6*b+a*k)*64,
                    a*forward-b*k*14,b*forward+a*k*14,foe?255:117,foe};
    }
    if (!foe) cue(g,SFX_FIRE);
}
static void place_gift(game_t *g,int kind) {
    for (int tries=0;tries<36;tries++) {
        int x=8+16*roll(g,14),y=40+16*roll(g,10);
        if (clear_at(g,&g->hero,x,y) && !close_to(x,y,g->hero.x,g->hero.y,32)) {
            g->gift=(gift_t){x,y,kind,1600}; return;
        }
    }
}
static void collect(game_t *g) {
    gift_t *b=&g->gift;
    if (!b->time) return;
    if (!close_to(g->hero.x,g->hero.y,b->x,b->y,15)) { --b->time;return; }
    b->time=0;
    if (b->kind==HAMMER) {g->orbit=ORBIT_TICKS;g->ball_dir=192;}
    if (b->kind==STAR) g->star=STAR_TICKS;
    if (b->kind==CLOCK) g->ice=ICE_TICKS;
    if (b->kind==REPAIR) {
        if (g->lives<3) ++g->lives;
        g->guard=300;
    }
    effect(g,b->x,b->y,RING);
    cue(g,SFX_PICKUP); g->score+=50;
}
static void finish(game_t *g,bool base,bool won) {
    g->won=won;g->lost_base=base;
    g->personal_best=g->score>g->best;
    if (g->personal_best) g->best=g->score;
    cue(g,won?SFX_CLEAR:SFX_LOST);
    phase(g,won?RESULTS:IMPACT);
}
static void harm(game_t *g,cart_t *b,bool smash) {
    if (!b->hp || b->spawn) return;
    if (!smash && --b->hp) {effect(g,b->x,b->y,GLINT);cue(g,SFX_BRICK);return;}
    b->hp=0; ++g->down;
    g->score+=100*b->kind+(smash?50:0);
    effect(g,b->x,b->y,BURST);
    cue(g,smash?SFX_SMASH:SFX_POP);
    if ((b->kind==2 || !(g->down%4)) && !g->gift.time) {
        int kind=g->orbit?1+roll(g,3):HAMMER;
        place_gift(g,kind);
    }
}
static void smash(game_t *g) {
    if (!g->orbit) return;
    int r=clamp((ORBIT_TICKS-g->orbit+1)*4,6,72);
    if (g->orbit<18) r=g->orbit*4;
    g->ball_dir=(g->ball_dir+3)&255;
    int x=g->ball_x=g->hero.x+r*orbit_sin(g->ball_dir+64)/256;
    int y=g->ball_y=g->hero.y+r*orbit_sin(g->ball_dir)/256;
    bool hit=false;
    for (int j=clamp((y-14)/8,0,GRID-1);j<=clamp((y+14)/8,0,GRID-1);++j)
        for (int i=clamp((x-14)/8,0,GRID-1);i<=clamp((x+14)/8,0,GRID-1);++i) {
            int u=i*8+4-x, v=j*8+4-y;
            if (u*u+v*v>17*17 || g->map[j][i]==EMPTY) continue;
            g->map[j][i]=EMPTY; hit=true;
            effect(g,i*8+4,j*8+4,CRUSH);
        }
    for (int i=0;i<MAX_BOTS;i++) {
        cart_t *b=g->bots+i;
        if (close_to(x,y,b->x,b->y,19)) harm(g,b,true);
    }
    if (hit) cue(g,SFX_SMASH);
    --g->orbit;
}
static void collide(game_t *g,shot_t *p) {
    p->x+=p->vx; p->y+=p->vy;
    if (p->x<0 || p->y<0 || p->x>=FIELD*64 || p->y>=FIELD*64) {
        effect(g,clamp(p->x/64,2,FIELD-3),clamp(p->y/64,2,FIELD-3),GLINT);
        p->life=0;return;
    }
    int x=p->x/64,y=p->y/64;
    --p->life;
    if (p->hostile && g->orbit && close_to(x,y,g->ball_x,g->ball_y,14)) {
        effect(g,x,y,GLINT); p->life=0; return;
    }
    uint8_t *tile=&g->map[y/8][x/8];
    if (*tile) {
        bool breaks=*tile==BRICK || (!p->hostile && g->star);
        if (breaks) { *tile=EMPTY; cue(g,SFX_BRICK); }
        effect(g,x,y,breaks?CHIPS:GLINT);
        p->life=0; return;
    }
    if (close_to(x,y,BASE_X,BASE_Y,8)) {
        p->life=0;
        if (p->hostile) {
            effect(g,BASE_X,BASE_Y,BURST);
            finish(g,true,false);
        }
        return;
    }
    if (p->hostile) {
        if (!close_to(x,y,g->hero.x,g->hero.y,8)) return;
        p->life=0;
        if (g->guard) { effect(g,x,y,GLINT); return; }
        effect(g,x,y,BURST);
        if (--g->lives==0) {finish(g,false,false); return;}
        cue(g,SFX_HURT);
        g->guard=210;
        return;
    }
    for (int k=0;k<MAX_BOTS;k++) {
        cart_t *b=&g->bots[k];
        if (b->hp && !b->spawn && close_to(x,y,b->x,b->y,9)) {
            p->life=0;harm(g,b,false);return;
        }
    }
}
static void spawn(game_t *g) {
    if (g->created>=FLEET) return;
    if (g->next>0) {--g->next;return;}
    int slot=0;
    while (slot<MAX_BOTS && g->bots[slot].hp) ++slot;
    if (slot>=g->wave+2) return;
    static const int pads[]={112,216,8};
    for (int i=0;i<3;i++) {
        int x=pads[g->spawn_idx++%3];
        if (!clear_at(g,&g->bots[slot],x,8)) continue;
        int k=++g->created;
        int type=k%4==3?2:k%5==0?3:1;
        g->bots[slot]=(cart_t){.x=x,.y=8,.wait=46+roll(g,45),.think=68,
            .spawn=42,.face=SOUTH,.kind=type,.hp=type==3?3:1};
        g->next=(k<3?86:139)-g->wave*12;
        return;
    }
    g->next=12;
}
static void bot_turn(game_t *g,cart_t *b) {
    bool chase=roll(g,3)==0;
    int tx=chase?g->hero.x:BASE_X, ty=chase?g->hero.y:BASE_Y;
    int h=tx<b->x?WEST:EAST, v=ty<b->y?NORTH:SOUTH;
    bool vert=abs(ty-b->y)>abs(tx-b->x);
    int choices[]={vert?v:h,vert?h:v,1+(int)roll(g,4),NORTH,EAST,SOUTH,WEST};
    int start=roll(g,4)?0:2;
    for (int k=start;k<7;k++) {
        int d=choices[k];
        if (clear_at(g,b,b->x+dx[d],b->y+dy[d])) {
            b->face=d;return;
        }
    }
    b->face=choices[0];
}
static void enemy_tick(game_t *g,cart_t *b) {
    if (!b->hp) return;
    if (b->spawn) {--b->spawn;return;}
    if (--b->think<=0) {bot_turn(g,b);b->think=50+roll(g,85);}
    b->step+=19+g->wave*3+(b->kind==2?10:0);
    if (b->step>=100) {
        b->step-=100;
        if (!step(g,b)) {
            if (b->wait>18) b->wait=12;
            if (b->think>25) b->think=25;
        }
    }
    if (--b->wait<=0) {
        blast(g,b,true);
        b->wait=125+roll(g,77)-g->wave*11;
    }
}
static void play_tick(game_t *g) {
    ++g->elapsed;
    if (g->guard) --g->guard;
    if (g->star) --g->star;
    if (g->ice) --g->ice;
    cart_t *p=&g->hero;
    if (g->moving) {
        p->step+=63;
        if (p->step>=100) {p->step-=100;step(g,p);}
    }
    collect(g);
    smash(g);
    if (--p->wait<=0) {
        blast(g,p,false);
        p->wait=g->star?11:15;
    }
    if (!g->ice) {
        spawn(g);
        for (int k=0;k<MAX_BOTS;k++) enemy_tick(g,g->bots+k);
    }
    for (int i=0;i<MAX_SHOTS && g->phase==PLAY;i++) {
        shot_t *q=g->shots+i;
        if (q->life && (!q->hostile || !g->ice)) collide(g,q);
    }
    if (g->phase==PLAY && g->down==FLEET) {
        g->score+=500;
        if (g->wave==WAVES) finish(g,false,true);
        else { phase(g,CLEAR);cue(g,SFX_CLEAR); }
    }
}
static void tick(game_t *g) {
    ++g->age;
    if (g->phase==TITLE) {++g->t;return;}
    if (g->phase==READY) {
        if (!g->calibrated && g->age>=400) fallback(g);
        if (g->calibrated && g->age>=70) {
            phase(g,PLAY);cue(g,SFX_START);
        }
        return;
    }
    if (g->phase!=PLAY && g->phase!=IMPACT) return;
    ++g->t;
    for (int i=0;i<MAX_FX;i++) if (g->fx[i].life) --g->fx[i].life;
    if (g->phase==IMPACT) {
        if (g->age>=58) phase(g,RESULTS);
        return;
    }
    play_tick(g);
}
void game_advance(game_t *g,unsigned ms) {
    g->fraction+=ms>100?100:ms;
    while (g->fraction>=10) { g->fraction-=10;tick(g); }
}
