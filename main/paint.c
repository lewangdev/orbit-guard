// Direct ST7789 rendering. Pixels already use the display's wire byte order.
#include "paint.h"
#include "bsp_display_rounding.h"
#include <stdlib.h>
#include <string.h>
#include "orbit_sprites.inc"
#include "orbit_hero.inc"
typedef struct {int w,h;const uint8_t *a;} caption_t;
#if defined(ORBIT_EN) && ORBIT_EN
#include "letters_en.inc"
enum { ENGLISH=1 };
#else
#include "letters.inc"
enum { ENGLISH=0 };
#endif

#define RGB(c) (uint16_t)((((c)>>16)&0xf8) | (((c)>>13)&7) | (((c)<<3)&0xe000) | (((c)<<5)&0x1f00))
#define INK RGB(0x080f1d)
#define BLACK RGB(0x030713)
#define PANEL RGB(0x15233e)
#define EDGE RGB(0x364c71)
#define WHITE RGB(0xfff4d8)
#define GOLD RGB(0xffbe38)
#define JADE RGB(0x45faca)
#define SKY RGB(0x70dcff)
#define STEELBLUE RGB(0xaac4e6)
#define PINK RGB(0xff506b)
enum { W=SCENE_W,H=SCENE_H,X=8,Y=44,END=Y+FIELD };
typedef struct { uint16_t *pixels;int y0,y1,l,t,r,b; } band;
static inline int mn(int a,int b) {return a<b?a:b;}
static inline int mx(int a,int b) {return a>b?a:b;}
static inline bool in_y(band p,int y,int h) {return y<p.b && y+h>p.t;}
static inline uint16_t *at(band p,int x,int y) { return p.pixels+(y-p.y0)*W+x; }
static inline void dot(band p,int x,int y,uint16_t c) {
    if (y>=p.t && y<p.b && x>=p.l && x<p.r) *at(p,x,y)=c;
}
static void rect(band p,int x,int y,int w,int h,uint16_t c) {
    int l=mx(x,p.l),r=mn(x+w,p.r),b=mn(y+h,p.b);
    if (l>=r) return;
    for (int j=mx(y,p.t);j<b;++j) {
        uint16_t *d=at(p,l,j);
        for (int i=l;i<r;++i) *d++=c;
    }
}
static void panel(band p,int x,int y,int w,int h,uint16_t c) {
    rect(p,x+3,y,w-6,h,c);rect(p,x+1,y+1,w-2,h-2,c);rect(p,x,y+3,w,h-6,c);
}
static uint16_t tint(uint16_t a,uint16_t b,int weight) {
    unsigned c=__builtin_bswap16(a),d=__builtin_bswap16(b);
    unsigned rb=((c&0xf81f)*(32-weight)+(d&0xf81f)*weight)>>5;
    unsigned g=((c&0x07e0)*(32-weight)+(d&0x07e0)*weight)>>5;
    return __builtin_bswap16((rb&0xf81f)|(g&0x07e0));
}
static void sprite(band p,const uint16_t *pix,int w,int h,int cx,int cy,int dir,int zoom) {
    int x=cx-w*zoom/2,y=cy-h*zoom/2;
    if (!in_y(p,y,h*zoom)) return;
    int y1=mn(y+h*zoom,p.b),x1=mn(x+w*zoom,p.r);
    for (int j=mx(y,p.t);j<y1;j++) {
        int v=zoom==1?j-y:(j-y)/zoom;
        for (int i=mx(x,p.l);i<x1;i++) {
            int u=zoom==1?i-x:(i-x)/zoom;
            int k=dir==EAST?(h-1-u)*w+v:dir==SOUTH?(h-1-v)*w+w-1-u:
                  dir==WEST?u*w+w-1-v:v*w+u;
            uint16_t c=pix[k];
            if (c) *at(p,i,j)=c;
        }
    }
}
static void text(band p,const caption_t *m,int cx,int top,uint16_t c) {
    int ox=cx-m->w/2;
    if (!in_y(p,top,m->h)) return;
    for (int j=mx(top,p.t);j<mn(top+m->h,p.b);++j) {
        int i=(j-top)*m->w;
        for (int x=ox;x<ox+m->w;x++,i++) {
            unsigned a=(m->a[i>>2]>>((i&3)*2))&3;
            if (!a || x<p.l || x>=p.r) continue;
            uint16_t *dest=at(p,x,j);
            *dest=a==3?c:tint(*dest,c,a*11);
        }
    }
}
static const uint8_t digits[][7]={
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,6,8,16,31},
    {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},
    {6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12}
};
static void num(band p,unsigned n,int right,int y,int places,int size,uint16_t c) {
    if (!in_y(p,y,7*size)) return;
    while (places-->0) {
        unsigned d=n%10; n/=10;
        right-=size*5;
        for (int j=0;j<7;j++) for (int i=0;i<5;i++)
            if (digits[d][j]&(16>>i)) rect(p,right+size*i,y+size*j,size,size,c);
        right-=size;
    }
}
static void cross(band p,int x,int y,int r,uint16_t c) {
    rect(p,x-r,y,r*2+1,1,c);
    rect(p,x,y-r,1,r*2+1,c);
    if (r>=4) rect(p,x-1,y-1,3,3,WHITE);
}
static void battery(band p,int b) {
    if (b<0) return;
    rect(p,199,14,20,10,STEELBLUE);rect(p,219,17,2,4,STEELBLUE);
    rect(p,201,16,16,6,INK);
    rect(p,202,17,mn(b,100)*14/100,4,b<=15?PINK:JADE);
}
static void chain(band p,int x,int y,int endx,int endy,int radius) {
    int u=endx-x,v=endy-y;
    int links=mx(abs(u),abs(v))/5;
    for (int i=1;i<links;i++) {
        int a=x+u*i/links,b=y+v*i/links;
        if (abs(a-endx)<radius && abs(b-endy)<radius) continue;
        rect(p,a-2,b-2,6,6,BLACK);rect(p,a-2,b-2,5,5,EDGE);
        rect(p,a-2,b-2,i%2?5:3,3,i%2?SKY:STEELBLUE);
        rect(p,a-1,b-2,2,1,WHITE);
    }
}
static void button(band p,const caption_t *label,int top) {
    panel(p,44,top+3,152,32,RGB(0x9b382c));
    panel(p,44,top,152,31,GOLD);
    rect(p,48,top,144,2,RGB(0xffeb94));
    text(p,label,120,top+(ENGLISH?(32-label->h)/2:6),INK);
    for (int i=-4;i<=4;i++) {
        rect(p,59,top+15+i,6-abs(i),1,INK);
        rect(p,175+abs(i),top+15+i,6-abs(i),1,INK);
    }
}
static void modes(band p,const game_t *g,int top) {
    for (int j=0;j<2;j++) {
        int x=23+105*j;
        uint16_t color=j?GOLD:JADE;
        panel(p,x,top,18,18,color);
        int d=j?-1:1;
        rect(p,x+8,top+4,2,10,INK);
        for (int i=0;i<5;i++) rect(p,x+8-i,top+9+d*(i-5),2+i*2,1,INK);
    }
    int y=top+(ENGLISH?3:2);
    text(p,g->motion?&txt_tilt:&txt_keys,ENGLISH?77:76,y,WHITE);
    text(p,g->muted?&txt_mute:&txt_audio,ENGLISH?181:175,y,WHITE);
}
static void logo(band p) {
    const caption_t *m=&txt_logo;
    if (!in_y(p,46,60)) return;
    // Thick offset shadow, copper extrusion, rim and a warm two-tone face.
    for (int pass=0;pass<4;pass++) {
        for (int v=0;v<m->h;++v) {
            int y=49+v+(pass==0?4:pass==1?3:0);
            if (y<p.t-3 || y>=p.b+6) continue;
            uint16_t c=pass==0?BLACK:pass==1?RGB(0xb73234):pass==2?RGB(0x841e28):
                v<22?tint(WHITE,RGB(0xffdd68),v):tint(GOLD,RGB(0xff6023),v-19);
            for (int u=0;u<m->w;u++) {
                int k=v*m->w+u;
                if (((m->a[k>>2]>>((k&3)*2))&3)<2) continue;
                int x=120-m->w/2+u+(23-v)/4;
                if (!pass) rect(p,x-3,y-6,7,10,c);
                else if (pass==1) rect(p,x-1,y-1,3,3,c);
                else dot(p,x,y+(pass==2?1:0),c);
            }
        }
    }
    cross(p,ENGLISH?23:36,55,5,WHITE);cross(p,ENGLISH?218:203,85,4,WHITE);
}
static void skyline(band p) {
    for (int y=p.t;y<mn(p.b,201);y++) {
        uint16_t c=y<50?tint(INK,RGB(0x1e2155),y*32/50):y<112?
            tint(RGB(0x1e2155),RGB(0x773e80),(y-50)/2):tint(RGB(0x773e80),RGB(0xff7845),mn(32,(y-112)/2));
        rect(p,0,y,W,1,c);
        int t=y-148;
        if (abs(t)<54 && (y<132 || (y-132)%8>=(y-130)/13)) {
            int half=0; while (half*half+t*t<54*54) ++half;
            rect(p,124-half,y,half*2,1,tint(RGB(0xffeb86),RGB(0xff5746),mn(32,(y-94)/3)));
        }
    }
    for (int i=0;i<59;i++) {
        unsigned n=(i+4u)*235638229u;
        int x=n%240,y=(n/287)%134;
        if (i%13==0) cross(p,x,y,2,SKY);
        else dot(p,x,y,i%3?WHITE:STEELBLUE);
    }
    for (int layer=0;layer<2;layer++) for (int i=0;i<19;i++) {
        int x=14*i-layer*7;
        int top=109+((i*347+layer*319)%34)+mn(x,240-x)/4+layer*17;
        uint16_t col=layer?RGB(0x211e46):RGB(0x543267);
        rect(p,x,top,12+layer*2,192-top,col);
        rect(p,x+3,top-4,6,4,col);
        if (!(i%3)) rect(p,x+4,top-13,1,12,col);
        for (int j=top+4;j<188;j+=7) {
            for (int k=0;k<3;k++) if (((i*53+j+9*k)%5)<2)
                rect(p,x+2+k*4,j,2,3,layer?RGB(0xb3647d):RGB(0xf59271));
        }
    }
    rect(p,0,181,W,24,INK);
    for (int i=0;i<30;i++) for (int j=0;j<2;j++)
        sprite(p,pix_brick,8,8,4+8*i,186+8*j,NORTH,1);
    rect(p,0,181,W,2,GOLD);
    rect(p,0,195,W,5,RGB(0x411d37));
    rect(p,0,198,W,3,BLACK);
}
static void title(band p,const scene_t *s) {
    const game_t *g=&s->g;
    rect(p,0,0,W,H,INK);
    if (p.t<201) {
        skyline(p);
        int bob=orbit_sin(g->t)/110;
        int x=184+orbit_sin(g->t+64)/42,y=142+bob*3;
        chain(p,94,154,x,y,21);
        sprite(p,pix_ball[g->t/16%2],30,30,x,y,NORTH,2);
        rect(p,36,182,101,5,BLACK);
        sprite(p,pix_hero,108,72,86,150+bob/2,NORTH,1);
        sprite(p,pix_core,18,18,32,19,NORTH,1);
        num(p,g->best,116,12,6,2,GOLD);
        text(p,&txt_brand,120,32,WHITE);
        for (int j=0;j<3;j++) {
            rect(p,40+5*j,33+3*j,18-5*j,2,SKY);
            rect(p,182,33+3*j,18-5*j,2,SKY);
        }
        logo(p);
        battery(p,s->battery);
    }
    if (p.b>201) {
        modes(p,g,210);
        text(p,g->motion?&txt_tilt_help:&txt_keys_help,120,235,STEELBLUE);
        button(p,&txt_start,257);
        text(p,&txt_defend,120,296,STEELBLUE);
    }
}
static bool threatened(const game_t *g) {
    for (int i=0;i<MAX_SHOTS;i++) {
        const shot_t *a=&g->shots[i];
        if (!a->life || !a->hostile) continue;
        int x=a->x/64-BASE_X, y=a->y/64-BASE_Y;
        if ((abs(x)<8 && y<0 && y>-88 && a->vy>0) ||
            (abs(y)<8 && abs(x)<80 && x*a->vx<0)) return true;
    }
    return false;
}
static void hud(band p,const scene_t *s) {
    const game_t *g=&s->g;
    if (p.t<44) {
        rect(p,0,0,W,44,INK);
        rect(p,17,13,2,15,STEELBLUE);
        for (int i=0;i<9;i++) rect(p,19,13+i,12-abs(i-4)*2,1,GOLD);
        num(p,g->wave,56,13,2,2,GOLD);
        rect(p,62,12,1,16,EDGE);
        sprite(p,pix_cart[2][0],18,18,79,20,SOUTH,1);
        num(p,FLEET-g->down,116,13,2,2,WHITE);
        rect(p,122,12,1,16,EDGE);
        num(p,g->score,190,13,5,2,JADE);
        battery(p,s->battery);
    }
    rect(p,4,38,232,236,EDGE);
    rect(p,5,40,230,232,RGB(0x203351));
    rect(p,6,42,228,228,BLACK);
    for (int i=0;i<2;i++) {
        int y=i?271:39;
        for (int j=0;j<7;j++) {
            rect(p,7+j*6,y,3,2,GOLD);
            rect(p,229-j*6,y,3,2,GOLD);
        }
        rect(p,53,y,134,1,RGB(0x466083));
    }
    if (p.b<=274) return;
    rect(p,0,274,W,H-274,INK);
    static const uint8_t heart[]={54,127,127,62,28,8};
    for (int n=0;n<3;n++) {
        for (int i=0;i<6;i++) for (int k=0;k<7;k++)
            if (heart[i]&(1<<k)) rect(p,14+18*n+k*2,281+i*2,2,2,n<g->lives?PINK:EDGE);
        if (n<g->lives) rect(p,16+18*n,283,4,2,WHITE);
    }
    int type=g->orbit?HAMMER:g->ice?CLOCK:g->star?STAR:g->guard?REPAIR:-1;
    int amount=g->orbit?g->orbit*76/ORBIT_TICKS:g->ice?g->ice*76/ICE_TICKS:g->star?g->star*76/STAR_TICKS:
               g->guard?mn(76,g->guard*76/200):76;
    const caption_t *m=g->orbit?&txt_orb:g->ice?&txt_ice:g->star?&txt_rapid:g->guard?&txt_shield:&txt_burst;
    uint16_t color=g->orbit?JADE:g->ice?SKY:g->star?GOLD:g->guard?PINK:SKY;
    if (type>=0) sprite(p,pix_drop[type],16,16,83,287,NORTH,1);
    else for (int i=0;i<3;i++) rect(p,78+4*i,284+abs(i-1)*2,2,5,color);
    text(p,m,121,ENGLISH?282:280,color);
    rect(p,150,284,76,6,EDGE);rect(p,150,284,amount,6,color);
    for (int i=1;i<8;i++) rect(p,150+i*10-3,284,1,6,INK);
    if (threatened(g) && g->phase==PLAY) {
        text(p,&txt_danger,120,ENGLISH?302:300,g->t%28<14?PINK:GOLD);
        int half=txt_danger.w/2+11;
        for (int i=-1;i<=1;i+=2) {
            rect(p,119+i*half,301,3,7,PINK);
            rect(p,119+i*half,310,3,2,PINK);
        }
    } else text(p,g->motion?&txt_tilt_run:&txt_key_run,120,ENGLISH?299:300,STEELBLUE);
}
static void corners(band p,int x,int y,int radius,uint16_t c) {
    for (int a=-1;a<=1;a+=2) for (int b=-1;b<=1;b+=2) {
        int l=x+a*radius,t=y+b*radius;
        rect(p,l-(a==1?4:0),t,5,1,c);
        rect(p,l,t-(b==1?4:0),1,5,c);
    }
}
static void cart(band p,const cart_t *c,unsigned t,bool moves,bool frozen) {
    int x=X+c->x,y=Y+c->y;
    if (!c->hp || !in_y(p,y-14,29)) return;
    if (c->spawn) {
        int k=3+(c->spawn/2)%8;
        corners(p,x,y,11,SKY);
        cross(p,x,y,k,WHITE);cross(p,x,y,k/2,GOLD);
        return;
    }
    rect(p,x-8,y+3,17,8,BLACK);
    sprite(p,pix_cart[c->kind][moves?(t/6)&1:0],18,18,x,y,c->face,1);
    if (frozen) corners(p,x,y,10,SKY);
}
static void effects(band p,const game_t *g) {
    for (int i=0;i<MAX_FX;i++) {
        const burst_t *f=g->fx+i;
        int x=X+f->x,y=Y+f->y;
        if (!f->life || !in_y(p,y-30,61)) continue;
        int power=f->kind==BURST || f->kind==CRUSH || f->kind==RING;
        int age=(power?26:f->kind==GLINT?10:16)-f->life;
        int spokes=f->kind==CRUSH?5:power?9:f->kind==GLINT?5:6;
        uint16_t c=f->kind==RING?JADE:f->kind==GLINT?RGB(0xff9bb9):f->kind==CRUSH?SKY:GOLD;
        if (f->kind==CRUSH && f->life>13) cross(p,x,y,3,SKY);
        if (f->life>3 && f->kind!=RING && f->kind!=CRUSH) {
            int r=power?mn(f->life/2,age+5):f->life/3;
            rect(p,x-r,y-1,r*2+1,3,c);
            rect(p,x-1,y-r,3,r*2+1,c);
            if (power && age<12) panel(p,x-5,y-5,11,11,f->kind==BURST?PINK:c);
            cross(p,x,y,mn(6,r),WHITE);
        }
        for (int j=0;j<spokes;j++) {
            int a=(j*256/spokes+i*63)&255;
            int r=2+age*(j%3+2)/4;
            int u=x+r*orbit_sin(a+64)/256, v=y+r*orbit_sin(a)/256;
            int size=f->life>14?3:f->life>5?2:1;
            rect(p,u,v,size,size,j%2?c:f->kind==CHIPS?PINK:WHITE);
        }
    }
}
static void battlefield(band p,const game_t *g) {
    p.t=mx(p.t,Y); p.b=mn(p.b,END);
    p.l=X;p.r=X+FIELD;
    if (p.t>=p.b) return;
    rect(p,X,Y,FIELD,FIELD,RGB(0x080f1d));
    for (int j=(p.t-Y)/8;j<=(p.b-1-Y)/8;j++) {
        for (int i=0;i<GRID;i++) {
            int x=X+8*i,y=Y+8*j;
            if (g->map[j][i]) {
                const uint16_t *src=g->map[j][i]==STEEL?pix_steel:pix_brick;
                for (int k=mx(y,p.t);k<mn(p.b,y+8);k++) memcpy(at(p,x,k),src+8*(k-y),16);
            } else if (!((i|j)&1)) {
                dot(p,x,y,RGB(0x213149)); dot(p,x+1,y,RGB(0x17243a));
                dot(p,x,y+1,RGB(0x17243a));
            }
        }
    }
    if (!g->lost_base) sprite(p,pix_core,18,18,X+BASE_X,Y+BASE_Y,NORTH,1);
    const gift_t *gift=&g->gift;
    if (gift->time && (gift->time>180 || (g->t%22)<14)) {
        int x=X+gift->x,y=Y+gift->y+orbit_sin(g->t*2)/159;
        corners(p,x,y,10+(int)(g->t/16%2),JADE);
        sprite(p,pix_drop[gift->kind],16,16,x,y,NORTH,1);
    }
    for (int i=0;i<MAX_SHOTS;i++) {
        const shot_t *a=&g->shots[i];
        if (!a->life) continue;
        int x=X+a->x/64,y=Y+a->y/64;
        if (!in_y(p,y-4,9)) continue;
        if (a->hostile) {
            rect(p,x-2,y-2,5,5,PINK);rect(p,x-1,y-1,3,3,WHITE);
        } else {
            rect(p,x-1-a->vx/64,y-1-a->vy/64,2,2,RGB(0x556c9d));
            rect(p,x-1,y-1,3,3,g->star?GOLD:STEELBLUE);
            rect(p,x-1,y-1,2,2,WHITE);
        }
    }
    for (int i=0;i<MAX_BOTS;i++) cart(p,&g->bots[i],g->t,!g->ice,g->ice!=0);
    int hx=X+g->hero.x,hy=Y+g->hero.y;
    int bx=X+g->ball_x,by=Y+g->ball_y;
    if (g->orbit) chain(p,hx,hy,bx,by,11);
    if (g->lives) {
        cart(p,&g->hero,g->t,g->moving,false);
        if (g->guard && (g->t%24)<17) corners(p,hx,hy,11,JADE);
        if (!g->moving) {
            static const int v[]={0,0,1,0,-1},w[]={0,-1,0,1,0};
            rect(p,hx+v[g->hero.face]*11-1,hy+w[g->hero.face]*11-1,3,3,GOLD);
        }
    }
    if (g->orbit) {
        for (int k=1;k<=5;k++) {
            int a=g->ball_dir-k*4;
            int r=72;
            if (g->orbit>ORBIT_TICKS-20 || g->orbit<20) break;
            int x=hx+orbit_sin(a+64)*r/256,y=hy+orbit_sin(a)*r/256;
            rect(p,x-1,y-1,5-k,5-k,tint(SKY,INK,k*5));
        }
        sprite(p,pix_ball[g->t/8%2],30,30,bx,by,NORTH,1);
    }
    effects(p,g);
}
static void overlay(band p,const game_t *g) {
    if (g->phase==PLAY || g->phase==IMPACT) return;
    if (g->phase==READY) {
        panel(p,20,120,200,72,BLACK);
        panel(p,21,121,198,70,EDGE);
        panel(p,22,122,196,68,PANEL);
        text(p,g->calibrated?&txt_go:&txt_hold,120,131,g->calibrated?GOLD:WHITE);
        text(p,!g->calibrated?&txt_holding:g->motion?&txt_ready_tilt:&txt_ready_keys,120,161,STEELBLUE);
        rect(p,40,182,160,2,EDGE);
        rect(p,40,182,g->calibrated?(int)(g->age%71)*160/70:24,2,JADE);
        return;
    }
    bool pause=g->phase==PAUSED, clear=g->phase==CLEAR;
    uint16_t col=pause?SKY:clear||g->won?GOLD:PINK;
    for (int j=mx(p.t,Y);j<mn(p.b,END);j++)
        for(int x=X+(j&1);x<X+FIELD;x+=2) *at(p,x,j)=BLACK;
    panel(p,14,62,212,195,BLACK);
    panel(p,16,64,208,189,col);
    panel(p,18,66,204,185,PANEL);
    const caption_t *head=pause?&txt_pause:clear?&txt_cleared:g->won?&txt_win:g->lost_base?&txt_fall:&txt_down;
    text(p,head,120,76,col);
    rect(p,31,105,178,1,EDGE);
    if (pause || clear) {
        text(p,g->motion_lost?&txt_busy:g->motion?&txt_ready_tilt:&txt_ready_keys,120,116,WHITE);
        modes(p,g,148);
    } else {
        text(p,&txt_score,68,ENGLISH?117:115,STEELBLUE);
        num(p,g->score,183,115,5,2,WHITE);
        text(p,g->personal_best?&txt_new:&txt_best,68,ENGLISH?147:145,g->personal_best?GOLD:STEELBLUE);
        num(p,g->best,183,145,5,2,GOLD);
    }
    button(p,pause?&txt_more:clear?&txt_next:&txt_retry,180);
    text(p,&txt_back,120,226,STEELBLUE);
}
void scene_prepare(scene_t *s,const game_t *g,int battery_percent) {
    s->g=*g;s->battery=battery_percent;
}
void scene_draw(const scene_t *s,uint16_t *out,int y,int rows) {
    band p={out,y,y+rows,0,y,W,y+rows};
    if (s->g.phase==TITLE) title(p,s);
    else {
        rect(p,0,y,W,rows,INK);
        hud(p,s);
        battlefield(p,&s->g);
        overlay(p,&s->g);
    }
    for (int i=y;i<y+rows;i++) {
        if (i>=30 && i<H-30) continue;
        int32_t l,r;
        if (bsp_display_rounded_row_span(i,W,H,30,&l,&r)) {
            memset(at(p,0,i),0,l*2);
            memset(at(p,r+1,i),0,(W-r-1)*2);
        }
    }
}

// Conservative per-band dirty range. Include both the old and new position,
// and every tile removed since the previous frame, so no debris is left behind.
typedef struct { int l,r,y,b; } dirty_t;
static inline void mark(dirty_t *m,int x,int y,int r) {
    if (y+r<m->y || y-r>=m->b) return;
    if (m->l>x-r) m->l=x-r;
    if (m->r<x+r+1) m->r=x+r+1;
}
static void changed(dirty_t *m,const game_t *g) {
    mark(m,g->hero.x,g->hero.y,14);
    if (g->orbit) mark(m,g->hero.x,g->hero.y,90);
    if (g->gift.time) mark(m,g->gift.x,g->gift.y,14);
    for (int i=0;i<MAX_BOTS;i++) {
        const cart_t *a=&g->bots[i];
        if (a->hp) mark(m,a->x,a->y,14);
    }
    for (int i=0;i<MAX_SHOTS;i++) {
        const shot_t *a=&g->shots[i];
        if (a->life) mark(m,a->x/64,a->y/64,4);
    }
    for (int i=0;i<MAX_FX;i++) {
        const burst_t *f=&g->fx[i];
        if (f->life) mark(m,f->x,f->y,29);
    }
}
bool scene_update(const scene_t *old,const scene_t *s,uint16_t *out,int y,int rows,region_t *r) {
    int l=0,end=W;
    const game_t *g=&s->g;
    if (old && old->g.phase==g->phase && old->battery==s->battery &&
        old->g.motion==g->motion && old->g.muted==g->muted && old->g.sensor==g->sensor &&
        old->g.wave==g->wave && old->g.best==g->best) {
        const game_t *a=&old->g;
        if (g->phase==PLAY || g->phase==IMPACT) {
            if (y+rows<=Y && g->score==a->score && g->down==a->down) return false;
            if (y>=END && a->guard==g->guard && a->lives==g->lives && a->orbit==g->orbit &&
                a->ice==g->ice && a->star==g->star && !threatened(a) && !threatened(g)) return false;
            if (y>=Y && y+rows<=END) {
                dirty_t d={FIELD,0,y-Y,y+rows-Y};
                changed(&d,a);changed(&d,g);
                for (int k=d.y/8;k<=(d.b-1)/8;k++) {
                    if (!memcmp(a->map[k],g->map[k],GRID)) continue;
                    for (int i=0;i<GRID;i++) if (a->map[k][i]!=g->map[k][i]) {
                        d.l=mn(d.l,i*8);d.r=mx(d.r,8*i+8);
                    }
                }
                l=X+mx(0,d.l);end=X+mn(FIELD,d.r);
                if (l>=end) return false;
            }
        } else if (g->phase==TITLE) {
            if (y>=198 || y+rows<=102 || (g->t/16==a->t/16 &&
                orbit_sin(g->t)/110==orbit_sin(a->t)/110 &&
                orbit_sin(g->t+64)/42==orbit_sin(a->t+64)/42)) return false;
        } else if (g->phase==READY) {
            if (y>=192 || y+rows<=120) return false;
        } else return false;
    }
    scene_draw(s,out,y,rows);
    int width=end-l;
    if (width<W) for (int j=0;j<rows;j++)
        memmove(out+j*width,out+j*W+l,(size_t)width*2);
    *r=(region_t){l,y,end,y+rows};
    return true;
}
