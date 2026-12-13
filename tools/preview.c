// Host replay through public controls, using the firmware renderer and mixer.
#include "paint.h"
#include "cues.h"
#include <stdio.h>
#include <stdlib.h>
static uint16_t frame[SCENE_W*SCENE_H];
int main(int argc,char **argv) {
    int frames=argc>1?atoi(argv[1]):1180;
    FILE *audio=argc>2?fopen(argv[2],"wb"):NULL;
    if (argc>2 && !audio) return 1;
    game_t g;
    scene_t s;
    sfx_mixer_t mixer;
    sfx_init(&mixer);
    game_init(&g,7919,0);
    game_sensor(&g,true);
    int direction=NORTH;
    int last=-1;
    for (int f=0;f<frames;f++) {
        if (f==64) game_press(&g,KEY_OK);
        if (f==78) game_calibrated(&g);
        if (g.phase==PLAY) {
            // Hold the center, carve through both sides of the maze, then
            // sweep the entry lanes. This replay uses no game state edits.
            unsigned t=g.elapsed;
            if (g.wave==1 && t<668) {
                direction=t<45?STILL:t<125?NORTH:t<165?EAST:t<220?WEST:
                          t<301?NORTH:t<407?EAST:t<445?STILL:t<530?NORTH:WEST;
            } else {
                direction=g.hero.y>16?NORTH:g.hero.x<=16?EAST:g.hero.x>=208?WEST:
                          g.hero.face==WEST?WEST:EAST;
            }
            game_steer(&g,direction);
        } else if (g.phase==CLEAR && g.age>=160) {
            game_press(&g,KEY_OK);
            direction=NORTH;
        } else if (g.phase==READY && f>78 && g.age>=30) game_calibrated(&g);
        if (f%20==0 || last!=(int)g.phase) {
            fprintf(stderr,"%4d phase %d xy %3d %3d face %d lives %d wave %d down %d hammer %d score %u\n",
                    f,g.phase,g.hero.x,g.hero.y,g.hero.face,g.lives,g.wave,g.down,g.orbit,g.score);
            last=g.phase;
        }
        scene_prepare(&s,&g,85);
        scene_draw(&s,frame,0,SCENE_H);
        if (fwrite(frame,sizeof(frame),1,stdout)!=1) return 2;
        unsigned flags=game_audio(&g);
        if (audio) {
            int16_t pcm[SFX_RATE/40];
            cues_play(&mixer,flags);
            sfx_render(&mixer,pcm,SFX_RATE/40);
            if (fwrite(pcm,sizeof(pcm),1,audio)!=1) return 3;
        }
        game_advance(&g,25);
    }
    return audio && fclose(audio)?4:0;
}
