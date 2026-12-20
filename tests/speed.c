/* Desktop straight-line test. Link the real game.c and karts.c. Substitute a
   level 10 km road with zero curvature and a fixed half-width of 6.5 m. No
   scenery, HUD, physical controller, rendering or other cars. All input goes
   through game_tick() in time trial mode. Never set Race fields directly. */
#include "kart.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

void showroom(void){}
void track_select(int id){(void)id;}
int track_length(int id){(void)id;return 10000;}
int track_level(int id){(void)id;return 1;}
void track_map(int i,int *x,int *y){*x=50;*y=i;}
float road_heading(float d){(void)d;return 0;}
float road_width(float d){(void)d;return 6.5f;}
V road_pt(float d,float x,float y){return pt(x,y,d);}
int circuit_init(void){return 0;}
int details_init(void){return 0;}
void details_draw(float d){(void)d;}
void daylight_pan(float yaw){(void)yaw;}
void effects_reset(void){}

#define CHECK(e) do{if(!(e)){fprintf(stderr,"line %d failed: %s (car=%d t=%u km/h=%.3f charge=%.3f boost=%.3f)\n",__LINE__,#e,race.car_id,race.elapsed,race.speed,race.charge,race.boost);exit(2);}}while(0)
enum { STEP=40 };
static FILE *trace;
static void tick(unsigned held,unsigned pressed){
    Input in={held,pressed,0,1};
    CHECK(game_tick(in,STEP)>=0);
}
static void press(unsigned key){tick(key,key);}
static void start(int id){
    game_restore(0,id);game_restore(3,0);
    game_init();CHECK(race.screen==UI_TITLE);
    press(PAD_DOWN);press(PAD_A);press(PAD_A);press(PAD_A);
    for(int i=0;i<50&&race.screen==UI_LOADING;i++)tick(0,0);
    CHECK(race.mode==MODE_TIME && race.car_id==id && race.screen==UI_RACE);
    for(int i=0;i<100 && race.count;i++)tick(PAD_A,0);
    CHECK(!race.count && race.speed==0 && !race.elapsed);
}
static void accelerate(int trigger,const char *phase,int t){
    float lastZ=race.car[0].z,lastV=race.speed;
    tick(PAD_A|(trigger?PAD_Y:0),trigger?PAD_Y:0);
    CHECK(race.screen==UI_RACE && !race.contact && !race.drift && !race.indicator);
    CHECK(isfinite(race.speed)&&race.speed>=0&&race.boost>=0&&race.boost<=1);
    /* Distance from the actual world-space kart, independent of HUD speed.
       Quantization tolerance accommodates single-precision positions. */
    float measured=(race.car[0].z-lastZ)*(3600.f/STEP);
    CHECK(measured>=fminf(lastV,race.speed)-.12f && measured<=fmaxf(lastV,race.speed)+.12f);
    fprintf(trace,"%s,%s,%d,%u,%.6f,%.5f,%.6f,%.6f,%.6f\n",kart_name(race.car_id),phase,t,
            race.elapsed,race.speed,measured,race.charge,race.boost,race.energy);
}
typedef struct {float peak,up,down,first; int rise_ms,decay_ms;} Sweep;
static Sweep nitro(float normal,const char *name){
    Sweep m={0};
    float charge=race.charge,old=normal;
    int descending=0;
    CHECK(charge>=.3f && race.boost==0);
    for(int t=STEP;t<=8000;t+=STEP){
        accelerate(t==STEP,name,t);
        float speed=race.speed,delta=speed-old;
        if(t==STEP){m.first=speed;CHECK(race.charge==0 && race.boost>0 && race.boost<1);}
        if(delta>m.up)m.up=delta;
        if(-delta>m.down)m.down=-delta;
        if(delta<-.001f)descending=1;
        if(descending)CHECK(delta<.001f);
        if(speed>m.peak){m.peak=speed;m.rise_ms=t;}
        if(descending && speed<=normal+.01f && !race.boost){m.decay_ms=t;break;}
        old=speed;
    }
    printf("%-9s %-9s charge=%5.1f%% normal=%6.2f first=%6.2f peak=%6.2f peak_ms=%4d reset_ms=%4d max_delta=+%.2f/-%.2f\n",
           kart_name(race.car_id),name,charge*100,normal,m.first,m.peak,m.rise_ms,m.decay_ms,m.up,m.down);
    CHECK(m.peak>normal+1 && m.rise_ms>STEP && m.decay_ms>m.rise_ms);
    CHECK(m.first<m.peak && m.up<(m.peak-normal)*.25f && m.down<(m.peak-normal)*.25f);
    return m;
}
typedef struct {float loss,hit,slide,flash,after,grind;} Wall;
static Wall wall(int id,int stick,int drift,int side){
    start(id);
    for(int i=0;i<160;i++)tick(PAD_A,0);
    int t=0;
    float before=0;
    Input turn={PAD_A|(drift?PAD_X:0),0,side*stick,1};
    do{
        before=race.speed;
        /* A brief nudge sets a shallow heading. A sustained input now
           continues to rotate the chassis, even at small stick deflection. */
        CHECK(game_tick(stick==100 && t>=4?(Input){PAD_A,0,0,1}:turn,STEP)>=0);
        CHECK(++t<300);
    }while(!race.wall_slide);
    CHECK(side*race.wall_slide>0 && side*race.wall_hit>=0);
    CHECK(side*race.indicator>5.f && side*race.indicator<=5.651f);
    Wall w={before-race.speed,side*race.wall_hit,side*race.wall_slide,race.flash,race.speed,0};
    int kicks=w.hit>0;
    for(int i=0;i<25;i++){
        float hit=race.wall_hit*side;
        CHECK(game_tick(turn,STEP)>=0);
        CHECK(fabsf(race.indicator)<=5.651f && race.speed>=0);
        if(race.wall_hit*side>hit+.02f)kicks++;
    }
    w.grind=race.speed;
    for(int i=0;i<15;i++)CHECK(game_tick((Input){PAD_A,0,-side*500,1},STEP)>=0);
    CHECK(!race.wall_hit && !race.wall_slide && !race.contact);
    if(side>0)printf("wall %s stick=%4d drift=%d before=%.2f after=%.2f loss=%.2f hit=%.3f slide=%.3f flash=%.3f +1s=%.2f kicks=%d\n",
                     kart_name(id),stick,drift,before,w.after,w.loss,w.hit,w.slide,w.flash,w.grind,kicks);
    return w;
}
static void collisions(int id){
    float last=-.01f;
    for(int i=0;i<4;i++){
        int stick=(int[]){100,500,1000,1000}[i];
        Wall a=wall(id,stick,i==3,1),b=wall(id,stick,i==3,-1);
        CHECK(fabsf(a.loss-b.loss)<.01f && fabsf(a.hit-b.hit)<.001f && fabsf(a.grind-b.grind)<.01f);
        CHECK(a.loss>last && a.hit>=0 && a.hit<=1 && a.slide>0 && a.slide<=1);
        if(!i)CHECK(!a.hit && !a.flash);
        else CHECK(a.hit>0 && a.flash>0);
        last=a.loss;
    }
}
int main(int argc,char **argv){
    int baseline=argc>1&&!strcmp(argv[1],"baseline");
    setvbuf(stdout,NULL,_IONBF,0);
    trace=fopen(baseline?"baseline.csv":"speed.csv","w");CHECK(trace);
    fprintf(trace,"car,phase,phase_ms,race_ms,kmh,position_kmh,charge,boost,energy\n");
    puts("Desktop game_tick, straight 10 km fixture, time trial, 40 ms/frame, full throttle");
    int fastest=0;float top=0,jet=0;
    for(int i=0;i<NCARS;i++){
        start(i);int stable=0;
        while(stable<25){
            float old=race.speed;
            accelerate(0,"flat",race.elapsed+STEP);
            CHECK(race.elapsed<15000 && race.speed>=old && race.boost==0);
            stable=race.speed==old?stable+1:0;
        }
        float normal=race.speed;
        nitro(normal,"partial");
        for(int t=STEP;race.charge<1 && t<=90000;t+=STEP)accelerate(0,"recharge",t);
        CHECK(race.charge==1 && fabsf(race.speed-normal)<.01f);
        Sweep full=nitro(normal,"full");
        if(!baseline){
            float target=(float[]){150,156,148,152,146}[i];
            CHECK(fabsf(normal-target)<.01f && fabsf(full.peak-target-40)<.01f);
        }
        if(normal>top){top=normal;fastest=i;}
        if(full.peak>jet)jet=full.peak;
    }
    CHECK(!fclose(trace));
    printf("Fastest %s %.2f km/h. Max full boost %.2f km/h.\n",kart_name(fastest),top,jet);
    if(!baseline){
        CHECK(fabsf(top-156.f)<=2.f);CHECK(fabsf(jet-196.f)<=2.f);
        for(int i=0;i<NCARS;i++)collisions(i);
    }
    puts("PASS");
    return 0;
}
