/* Desktop straight-line test. Link the real game.c and karts.c. Substitute a
   level 10 km road with zero curvature and a stationary wall 2 m to the right of the settled approach line. No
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
static float width;
float road_width(float d){(void)d;return width;}
V road_pt(float d,float x,float y){return pt(x,y,d);}
int circuit_init(void){return 0;}
int details_init(void){return 0;}
void details_draw(float d){(void)d;}
void daylight_pan(float yaw){(void)yaw;}
void effects_reset(void){}

#define CHECK(e) do{if(!(e)){fprintf(stderr,"line %d failed: %s (car=%d t=%u km/h=%.3f charge=%.3f boost=%.3f)\n",__LINE__,#e,race.car_id,race.elapsed,race.speed,race.charge,race.boost);exit(2);}}while(0)
enum { STEP=40 };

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

typedef struct {float speed,yaw,cam;V car,eye;} Pose;
static Target tgt;
static uint16_t atlas[TEX_COUNT][1024];
static Pose frame(int kmh,int stick){
    CHECK(game_tick((Input){race.speed<kmh?PAD_A:0,0,stick,1},STEP)>=0);
    game_prepare(&tgt);
    Pose p={race.speed,race.car[0].yaw,atan2f(view.s,view.c),pt(race.car[0].x,race.car[0].y,race.car[0].z),pt(view.x,view.y,view.z)};
    CHECK(!s3r_cancel_frame());return p;
}
static float angle(float a){return fabsf(atan2f(sinf(a),cosf(a)))*57.29578f;}
static float length(V a,V b){return hypotf(hypotf(a.x-b.x,a.z-b.z),a.y-b.y);}
static V arm(Pose p){return pt(p.eye.x-p.car.x,p.eye.y-p.car.y,p.eye.z-p.car.z);}
static void hit(int kmh,int degrees){
    width=200;start(1);
    Pose p={0},impact={0};
    for(int i=0;i<160;i++)p=frame(kmh,0);
    for(int i=0;i<100 && p.yaw*57.29578f<degrees-1.1f;i++)p=frame(kmh,450);
    for(int i=0;i<38;i++)p=frame(kmh,0);
    /* Place the fixed wall ahead of the kart after the full run-up and
       steering recovery. No boost, throttle maintained, no further turns. */
    width=race.indicator+2.f+.85f;
    float after=0,heading=0,cam=0,body=0,eye=0,orbit=0;
    int n=0;
    for(int i=0;i<120 && n<15;i++){
        Pose a=p;p=frame(kmh,0);
        if(!n&&!race.wall_slide&&!race.wall_hit)continue;
        if(!n++){impact=a;after=p.speed;}
        heading=fmaxf(heading,angle(p.yaw-a.yaw));cam=fmaxf(cam,angle(p.cam-a.cam));
        body=fmaxf(body,length(p.car,a.car));eye=fmaxf(eye,length(p.eye,a.eye));
        orbit=fmaxf(orbit,length(arm(p),arm(a)));
    }
    CHECK(n==15 && after>0);
    if(degrees==90 && kmh==160)CHECK(after/impact.speed>.39f && after/impact.speed<.42f);
    printf("%d,%d,%.2f,%.2f,%.2f,%.2f,%.3f,%.3f,%.3f,%.2f\n",kmh,degrees,impact.speed,angle(impact.yaw),heading,cam,body,eye,orbit,after);
}
int main(void){
    CHECK(!s3r_set_resolution(KART_WIDTH,KART_HEIGHT));CHECK(!s3r_init(atlas,0xefff));
    puts("target_kmh,target_deg,actual_kmh,actual_deg,peak_yaw_deg,peak_cam_deg,peak_car_m,peak_eye_m,peak_arm_m,first_frame_kmh");
    for(int i=0;i<3;i++)for(int j=0;j<4;j++)hit((int[]){50,100,160}[i],(int[]){8,28,62,90}[j]);
    return 0;
}
