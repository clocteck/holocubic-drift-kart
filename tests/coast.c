/* Desktop straight-line test. Link the real game.c and karts.c. Substitute a
   level 10 km road with zero curvature and a fixed half-width of 250 m. No
   scenery, HUD, physical controller, rendering or other cars. All input goes
   through game_tick() in time trial mode. Never set Race fields directly. */
#include <kart.h>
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
float road_width(float d){(void)d;return 250.f;}
V road_pt(float d,float x,float y){return pt(x,y,d);}
int circuit_init(void){return 0;}
int details_init(void){return 0;}
void details_draw(float d){(void)d;}
void daylight_pan(float yaw){(void)yaw;}
void effects_reset(void){}

#define CHECK(e) do{if(!(e)){fprintf(stderr,"line %d failed: %s (car=%d t=%u km/h=%.3f charge=%.3f boost=%.3f)\n",__LINE__,#e,race.car_id,race.elapsed,race.speed,race.charge,race.boost);exit(2);}}while(0)
enum { STEP=10 };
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
    for(int i=0;i<320 && race.count;i++)tick(PAD_A,0);
    CHECK(!race.count && race.speed==0 && !race.elapsed);
}

static float deg(float a){return atan2f(sinf(a),cosf(a))*57.29577951f;}
static float action(int drift,int stick){
    const Car *p=race.car;
    float x=p->x,z=p->z;
    CHECK(game_tick((Input){PAD_A|(drift?PAD_X:0),0,stick,1},STEP)>=0);
    CHECK(!race.contact && race.screen==UI_RACE);
    return deg(p->yaw-atan2f(p->x-x,p->z-z));
}
static void test(int counter){
    start(0);
    for(int t=0;race.speed<145.f;t++){CHECK(t<550);tick(PAD_A,0);}
    float speed=race.speed,a=0;
    for(int t=0;t<500;t+=STEP)a=action(1,1000);
    printf("%d,%.2f,%.2f",counter,speed,a);
    int catch_ms=0,flip_ms=0;
    float low=a,maxTurn=0,maxBody=0;
    /* Countersteer only until the kart and motion are within five degrees.
       Then centre the stick and let the actual physics settle. */
    for(int t=STEP;t<=3000;t+=STEP){
        float prev=a,yaw=race.car[0].yaw;
        a=action(0,catch_ms?0:-counter);
        low=fminf(low,a);
        maxTurn=fmaxf(maxTurn,fabsf(a-prev));
        maxBody=fmaxf(maxBody,fabsf(deg(race.car[0].yaw-yaw)));
        if(!catch_ms&&fabsf(a)<=5.f)catch_ms=t;
        if(!flip_ms&&a< -1.f)flip_ms=t;
        if(t==40||t==200||t==500||t==1000||t==1500)printf(",%.2f",a);
    }
    printf(",%d,%d,%.2f,%.2f,%.2f\n",catch_ms,flip_ms,low,maxTurn,maxBody);
}
int main(void){
    puts("counter,speed,release,ms40,ms200,ms500,ms1000,ms1500,to5_ms,opposite_ms,min_angle,max_slip_step,max_yaw_step");
    test(0);test(500);test(1000);
    return 0;
}
