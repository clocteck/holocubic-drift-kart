/* Black-box test: no writes to race or any private game state. */
#include "kart.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
static uint16_t atlas[TEX_COUNT][1024];
void showroom(void){}
Target target;
static int trace,frames,mode,laps,tickno,back_cross,forward_cross,wall_hits,fail_count,keep_x;
static float unwrapped,angle,max_progress,min_progress,prev_progress;
static unsigned last_input;
static float min_degrees=1.e4f,max_degrees=-1.e4f,forward_error;
#define REQUIRE(c) do{if(!(c)){fprintf(stderr,"FAILED %s line %d track=%d car=%d tick=%d time=%u lap=%d screen=%d yaw=%.3f d=%.3f lane=%.3f speed=%.3f\n",#c,__LINE__,race.track_id,race.car_id,tickno,race.elapsed,race.lap,race.screen,angle,unwrapped,race.indicator,race.speed);return 1;}}while(0)
static float degrees(float a){
    float b=a*(180.f/3.14159265f);
    while(b>180)b-=360;
    while(b< -180)b+=360;
    return b;
}
static int tick(unsigned input){
    float yaw=race.car[0].yaw;
    int rc=game_tick((Input){input,input&~last_input,0,1},40);
    last_input=input;
    tickno++;
    REQUIRE(rc>=0 && race.screen==UI_RACE && race.lap==1 && race.phase!=1);
    REQUIRE(race.laptime[0]==0&&race.laptime[1]==0&&race.laptime[2]==0);
    REQUIRE(!race.best&&!race.record&&!game_save(4+race.track_id));
    REQUIRE(race.elapsed==(unsigned)tickno*40 && race.progress>=0 && race.progress<=1);
    REQUIRE(isfinite(race.speed)&&isfinite(race.indicator)&&isfinite(race.car[0].yaw));
    REQUIRE(fabsf(race.indicator)<=race.half_width-.849f);
    angle+=degrees(race.car[0].yaw-yaw);
    float d=race.progress-prev_progress;
    if(d>.5f){d-=1;back_cross++;REQUIRE(race.backwards);}
    if(d<-.5f){d+=1;forward_cross++;REQUIRE(!race.backwards);}
    prev_progress=race.progress;
    unwrapped+=d*race.metres;
    REQUIRE(fabsf(unwrapped)<100 && fabsf(d*race.metres)<2);
    REQUIRE(fabsf(race.lap_progress*race.metres-fmaxf(0,unwrapped))<.005f);
    if(unwrapped<min_progress)min_progress=unwrapped;
    if(unwrapped>max_progress)max_progress=unwrapped;
    if(race.contact)wall_hits++;
    if(trace)printf("%3d %d elapsed=%u deg=%7.2f m=%6.2f lane=%5.2f speed=%5.2f rev=%d cross=%d/%d lap=%d\n",
        tickno,input,race.elapsed,angle,unwrapped,race.indicator,race.speed,race.backwards,back_cross,forward_cross,race.lap);
    return 0;
}
static int hold(unsigned pad,int count){
    for(int i=0;i<count;i++)if(tick(pad))return 1;
    return 0;
}
static int run(int track,int car,int side){
    for(int i=0;i<14;i++)game_restore(i,0);
    game_restore(0,car);game_restore(2,track);game_restore(3,laps==3);
    game_init();
    REQUIRE(race.screen==UI_TITLE);
    if(mode)REQUIRE(game_tick((Input){PAD_DOWN,PAD_DOWN,0,1},40)>=0);
    for(int j=0;j<3;j++)REQUIRE(game_tick((Input){PAD_A,PAD_A,0,1},40)>=0);
    REQUIRE(race.screen==UI_LOADING&&race.mode==mode);
    for(int j=0;j<12&&race.screen==UI_LOADING;j++)REQUIRE(game_tick((Input){0},40)>=0);
    REQUIRE(race.screen==UI_RACE && race.car_id==car && race.track_id==track &&
            race.laps==(laps==1 && track<3?2:laps));
    REQUIRE(race.metres==track_length(track) && !race.elapsed);
    for(int j=0;j<75;j++)REQUIRE(game_tick((Input){0,0,0,1},40)==0);
    REQUIRE(!race.count && !race.elapsed && race.speed==0 && race.progress==0);
    last_input=tickno=back_cross=forward_cross=wall_hits=0;
    unwrapped=angle=max_progress=min_progress=prev_progress=0;
    unsigned buttons=PAD_A|PAD_X|(side<0?PAD_LEFT:PAD_RIGHT);
    if(hold(buttons,frames))return 1;
    float release=side*angle;
    if(hold(keep_x?PAD_A|PAD_X:PAD_A,11))return 1;
    float turn=side*angle;
    if(turn<min_degrees)min_degrees=turn;
    if(turn>max_degrees)max_degrees=turn;
    REQUIRE(turn>=160 && turn<=200 && race.backwards && max_progress>.25f);
    REQUIRE(!wall_hits && back_cross==1 && forward_cross==0 && unwrapped<-.25f);
    if(hold(PAD_B,13))return 1;
    REQUIRE(!race.speed && min_progress< -1 && back_cross==1 && !forward_cross);
    if(hold(buttons,frames))return 1;
    if(hold(keep_x?PAD_A|PAD_X:PAD_A,25))return 1;
    float error=fabsf(angle*side-360);
    if(error>forward_error)forward_error=error;
    REQUIRE(!race.backwards && back_cross==1 && forward_cross==1 && unwrapped>.25f);
    REQUIRE(!wall_hits && error<35);
    printf("OK track=%d car=%d side=%d release=%.2f turn=%.2f final=%.2f max=%.3f min=%.3f end=%.3f current_lap=%d crossings=%d/%d walls=%d\n",
           track,car,side,release,turn,side*angle,max_progress,min_progress,unwrapped,race.lap,back_cross,forward_cross,wall_hits);
    return 0;
}
int main(int argc,char **argv){
    frames=argc>1?atoi(argv[1]):26;
    int cars=argc>2?atoi(argv[2]):5,tracks=argc>3?atoi(argv[3]):10;
    mode=argc>4?atoi(argv[4]):0;
    laps=argc>5?atoi(argv[5]):3;
    trace=argc>6?atoi(argv[6]):0;
    keep_x=argc>7?atoi(argv[7]):0;
    REQUIRE(frames>=10&&frames<=50&&cars>0&&cars<=NCARS&&tracks>0&&tracks<=NTRACK);
    REQUIRE((mode==0||mode==1)&&(laps==1||laps==3));
    REQUIRE(!s3r_set_resolution(KART_WIDTH,KART_HEIGHT));REQUIRE(!s3r_init(atlas,0xefff));
    for(int i=0;i<tracks;i++)for(int j=0;j<cars;j++)for(int s=-1;s<=1;s+=2)fail_count+=run(i,j,s);
    printf("RESULT mode=%d laps=%d turn_ms=%d cases=%d failures=%d turn_range=%.2f..%.2f max_return_error=%.2f\n",
        mode,laps,40*frames,2*cars*tracks,fail_count,min_degrees,max_degrees,forward_error);
    return !!fail_count;
}
