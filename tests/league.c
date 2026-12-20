#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "game.c"
#include "race_pad.h"
#include "stopwatch.h"
Target target;
static uint16_t tiles[16][1024];
void showroom(void){}
static void click(int key){
    if(game_tick((Input){key,key,0,1},42)<0)exit(3);
}
static int compare(int track,int reckless,int car,int dt){
    watch_reset();
    for(int i=0;i<14;i++)game_restore(i,0);
    game_restore(2,track);game_restore(0,car);
    game_init();click(PAD_A);click(PAD_A);click(PAD_A);
    for(int k=0;k<12 && race.screen==UI_LOADING;k++)click(0);
    if(race.screen!=UI_RACE)return 4;
    unsigned slide=0,nitro=0;
    for(int k=0;k<7000;k++){
        Input in={0,0,0,1};
        if(race.screen==UI_RACE)race_pad(&in,dt,reckless);
        if(game_tick(in,dt)<0)return 1;
        if(race.screen==UI_RACE && fabsf(race.drift)>.15f)slide+=dt;
        if(race.screen==UI_RACE && race.boost>.10f)nitro+=dt;
        if(watch_step(dt))break;
    }
    printf("%d,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d\n",track,car,reckless,race.laps,times[0],times[1],times[2],times[3],mistakes,hits,contact_frames,slide,nitro,race.place);
    return !(times[0] && times[1] && times[2] && times[3]);
}
int main(int argc,char**argv){
    int car=argc>1?atoi(argv[1]):0,dt=argc>2?atoi(argv[2]):42;
    if(s3r_set_resolution(KART_WIDTH,KART_HEIGHT)||s3r_init(tiles,0))return 1;
    puts("track,car,error_run,laps,player,ai1,ai2,ai3,mistakes,hits,contact_frames,drift_ms,boost_ms,place");
    for(int i=0;i<NTRACK;i++)for(int j=0;j<=2;j++)if(compare(i,j,car,dt))return 2;
    return 0;
}
