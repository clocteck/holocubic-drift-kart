/* Every control goes through the actual game_tick. Only the route and
   non-physics scene setup are test fixtures. Use an empty time trial, so
   comparisons are unaffected by the side fences or the three opponents. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kart.h"
/* Reuse Lagoon Loop's production tangents and positions for the final
   scenario. Route construction stays intact, only collision width changes. */
#define road_heading map_heading
#define road_pt map_pt
#define road_width map_width
#define circuit_init scene_init
#include "circuit.c"
#undef road_heading
#undef road_pt
#undef road_width
#undef circuit_init
void scenery(void){}
void roadside(void){}
void tunnel(void){}
void tunnel_trim(void){}
void daylight_init(void){}
static float curvature,curve_start;
static int real_map;
void showroom(void){}
float road_width(float d){(void)d;return 250;}
float road_heading(float d){return real_map?map_heading(d):d>curve_start?curvature*(d-curve_start):0;}
V road_pt(float d,float x,float y){
    if(real_map)return map_pt(d,x,y);
    if(!curvature || d<=curve_start)return pt(x,y,d);
    float a=road_heading(d),r=1/curvature;
    return pt(r-(r-x)*cosf(a),y,curve_start+(r-x)*sinf(a));
}
int circuit_init(void){return 0;}
int details_init(void){return 0;}
void details_draw(float d){(void)d;}
void daylight_pan(float yaw){(void)yaw;}
void effects_reset(void){}

enum { MS=40 };
static const float DEG=57.2957795f;
static FILE *csv;
static int failed,total,id,side,index_in_case,compare_left;
static float previous_angle,steer_error,yaw_error,offset_error,skid_error;
static const char *label;
#define REQUIRE(e) do{if(!(e)){fprintf(stderr,"error:%d %s car=%d case=%s elapsed=%u\n",__LINE__,#e,id,label,race.elapsed);exit(2);}}while(0)
#ifdef BEFORE_CHANGE
/* The pre-change code has no skid, throttle or brake telemetry. */
#define SKID (0.f)
#define GAS (0.f)
#define BRAKE (0.f)
#define TEST(e) ((void)(e))
#else
#define SKID (race.skid)
#define GAS (race.throttle)
#define BRAKE (race.brake)
#define TEST(e) do{total++;if(!(e)){printf("FAIL: %s %s side=%d line=%d %s\n",kart_name(id),label,side,__LINE__,#e);failed++;}}while(0)
#endif
typedef struct {float speed,steer,skid,drift,yaw,path,lane,lat,slip,world,road;} Point;
static Point right[512];
static void input(unsigned held,unsigned pressed,int stick){
    REQUIRE(game_tick((Input){held,pressed,stick,1},MS)>=0);
}
static void key(unsigned p){input(p,p,0);}
static void begin(const char *name,int direction,float kmh){
    label=name;side=direction;index_in_case=0;compare_left=direction<0;
    curvature=curve_start=0;
    game_restore(0,id);game_restore(3,0);game_init();
    key(PAD_DOWN);key(PAD_A);key(PAD_A);key(PAD_A);
    for(int i=0;i<20&&race.screen==UI_LOADING;i++)key(0);
    REQUIRE(race.mode==MODE_TIME && race.screen==UI_RACE && race.car_id==id);
    for(int i=0;i<100&&race.count;i++)key(0);
    REQUIRE(!race.count && race.elapsed==0 && race.speed==0);
    for(int i=0;i<200 && race.speed<kmh;i++)input(PAD_A,0,0);
    REQUIRE(race.speed>=kmh && (real_map || race.indicator==0));
    previous_angle=road_heading(race.progress*race.metres);
}
static Point step(const char *phase,int direction,int stick,unsigned buttons){
    unsigned held=buttons;
    if(direction)held|=direction*side>0?PAD_RIGHT:PAD_LEFT;
    float prevX=race.car[0].x,prevZ=race.car[0].z,prevLane=race.indicator;
    input(held,0,side*stick);
    REQUIRE(race.screen==UI_RACE && !race.contact && race.wall_hit==0);
    REQUIRE(isfinite(race.speed) && isfinite(race.indicator) && isfinite(race.car[0].yaw));
    REQUIRE(fabsf(SKID)<=1.0001f && fabsf(race.drift)<=1.0001f);
    REQUIRE(GAS>=0 && GAS<=1 && BRAKE>=0 && BRAKE<=1);
    float road=road_heading(race.progress*race.metres);
    float dx=race.car[0].x-prevX,dz=race.car[0].z-prevZ;
    float course=dx*dx+dz*dz>1.e-8f?atan2f(dx,dz):road;
    float path=side*(course-.5f*(previous_angle+road))*DEG;
    float yaw=side*(race.car[0].yaw-road)*DEG;
    previous_angle=road;
    Point p={race.speed,race.car[0].steer*side,SKID*side,race.drift*side,yaw,path,
        race.indicator*side,(race.indicator-prevLane)*side*(1000.f/MS),yaw-path,race.car[0].yaw*side*DEG,road*side*DEG};
    REQUIRE(index_in_case<512);
    if(compare_left){
        const Point *r=right+index_in_case;
        steer_error=fmaxf(steer_error,fabsf(r->steer-p.steer));
        yaw_error=fmaxf(yaw_error,fabsf(r->yaw-p.yaw));
        offset_error=fmaxf(offset_error,fabsf(r->lane-p.lane));
        skid_error=fmaxf(skid_error,fabsf(r->skid-p.skid));
    }else right[index_in_case]=p;
    index_in_case++;
    fprintf(csv,"%s,%s,%s,%d,%d,%u,%d,%d,%.5f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.5f,%.5f,%.6f,%.6f\n",
            kart_name(id),label,phase,side,index_in_case*MS,race.elapsed,direction*side,stick*side,
            race.speed,p.steer*side,p.skid*side,p.drift*side,p.yaw*side,p.path*side,
            p.slip*side,p.lane*side,p.lat*side,GAS,BRAKE,p.world*side,p.road*side);
    return p;
}
static Point hold(const char *phase,int n,int direction,int stick,unsigned buttons){
    Point p={0};for(int i=0;i<n;i++)p=step(phase,direction,stick,buttons);return p;
}
static void show(const char *action,Point p){
    if(side<0)return;
    printf("%-7s %-10s %-13s %4dms kmh=%6.2f steer=%6.3f skid=%6.3f drift=%6.3f body=%6.2f path=%6.2f slip=%6.2f lane=%6.2f lat_mps=%6.2f\n",
        kart_name(id),label,action,index_in_case*MS,p.speed,p.steer,p.skid,p.drift,p.yaw,p.path,p.slip,p.lane,p.lat);
}
static Point same_input(int sign,int high){
    begin(high?"high":"low",sign,high?145.f:14.f);
    Point p=hold("turn",10,1,0,PAD_A);
    show("turn",p);
    TEST(p.steer>.4f && p.drift==0 && p.lane>0);
    return p;
}
static void turn_in(int sign,int boost,int drift){
    begin(boost?(drift?"boost-x":"boost"):(drift?"flat-x":"flat"),sign,145);
    for(int i=0;i<25;i++)input(PAD_A,0,0);
    if(boost){
        input(PAD_A|PAD_Y,PAD_Y,0);
        for(int i=1;i<25;i++)input(PAD_A,0,0);
    }
    float initial=race.speed;
    Point p={0};
    float minlane=0,mincourse=0;
    for(int i=0;i<15;i++){
        p=step("turn",1,0,PAD_A|(drift?PAD_X:0));
        minlane=fminf(minlane,p.lane);mincourse=fminf(mincourse,p.path);
    }
    if(sign>0)printf("entry %s %s speed=%.2f min_lane=%.3fm min_path=%.2fdeg lane600=%.3fm\n",
                     kart_name(id),label,initial,minlane,mincourse,p.lane);
    TEST(minlane>=-.001f && mincourse>=-.05f && p.lane>0);
}
static void slow_turn(int sign){
    begin("ramp",sign,145);
    Point p={0};
    for(int k=1;k<=25;k++){
        float prior=p.steer;
        p=step("ramp",0,k*40,PAD_A);
        TEST(p.steer>=prior-.001f);
        if(k==5||k==15||k==25)show("ramp",p);
    }
    TEST(p.steer>.8f && p.skid>0 && !p.drift);
    Point lock=hold("hold",25,0,1000,PAD_A);
    show("hold",lock);
    TEST(lock.steer>=p.steer-.02f && lock.skid>0 && lock.lane>p.lane);
    Point relaxed=hold("release",25,0,0,PAD_A);
    show("released",relaxed);
    TEST(fabsf(relaxed.steer)<.02f && relaxed.lane>lock.lane && relaxed.world>1);
}
static void reverse(int sign){
    begin("reverse",sign,145);
    Point before=hold("turn",10,1,0,PAD_A);
    show("held",before);
    Point p=hold("release",25,0,0,PAD_A);
    show("released",p);
    TEST(fabsf(p.steer)<.02f && p.world>1 && p.lane>before.lane);
    Point settled=hold("release",20,0,0,PAD_A);
    TEST(fabsf(settled.world-p.world)<1);
    int correction=0;
    while(p.world>1 && correction<50){
        p=step("counter",-1,0,PAD_A);correction++;
    }
    show("counter",p);
    TEST(correction>0 && p.world<=1 && p.steer<0);
    p=hold("opposite",15,-1,0,PAD_A);show("opposite",p);
    TEST(p.steer<-.3f && p.world<0 && p.lat<0);
}
static void drifting(int sign){
    begin("drift",sign,145);
    Point p=hold("enter",16,1,0,PAD_A|PAD_X);show("enter",p);
    TEST(p.drift>.2f && p.skid>.2f);
    Point release=hold("release",25,0,0,PAD_A|PAD_X);show("released",release);
    TEST(fabsf(release.steer)<.02f && release.drift>.2f && release.skid>.2f && release.lane>p.lane && release.lat>0);
    Point counter=hold("counter",25,-1,0,PAD_A|PAD_X);show("counter",counter);
    TEST(counter.steer<-.3f && counter.skid<0 && counter.drift<0);
    Point exit=hold("exit",16,0,0,PAD_A);show("exit",exit);
    TEST(fabsf(exit.drift)<fabsf(counter.drift) && fabsf(exit.steer)<.02f);
    TEST(fabsf(exit.skid)>.35f);
    Point final=hold("recover",86,0,0,PAD_A);show("recover",final);
    TEST(fabsf(final.drift)<.005f && fabsf(final.skid)<.05f);
}
/* A brief correction must not flip the car. Keep X held while alternating
   two successive turns. Measure the actual tyre slip as well as intent. */
static void transfer(int sign,int stick){
    unsigned gas=PAD_A|PAD_X;
    begin(stick?"analog-s":"dpad-s",sign,136);
    hold("enter",13,1,0,gas);
    Point p=hold("tap",3,-1,0,gas);
    TEST(p.drift>.5f && p.skid>.5f);
    p=hold("hold",6,1,0,gas);
    float slowest=p.speed,maxStep=0;
    int crosses[2]={0,0};
    for(int j=0;j<2;j++){
        int dir=j?1:-1;
        for(int i=1;i<=23;i++){
            Point prev=p;
            p=step(j?"return":"link",stick?0:dir,dir*stick,gas);
            float dy=fabsf(p.world-prev.world);
            if(dy>180)dy=360-dy;
            if(dy>maxStep)maxStep=dy;
            if(p.speed<slowest)slowest=p.speed;
            if(!crosses[j] && p.skid*dir>0)crosses[j]=i*MS;
        }
        TEST(crosses[j]>=240 && crosses[j]<=680);
        TEST(dir*p.drift>.7f && dir*p.skid>.7f);
    }
    TEST(maxStep<12.f && slowest>127.f);
    if(sign>0)printf("%s %s slip_zero_ms=%d/%d min_kmh=%.1f max_yaw_step=%.2f\n",
                     kart_name(id),label,crosses[0],crosses[1],slowest,maxStep);
}
static void braking(int sign){
    begin("brake",sign,145);
    Point p=hold("drift",14,1,0,PAD_RT|PAD_R);show("drift",p);
    TEST(p.drift>.2f && GAS>.5f && !BRAKE);
    p=hold("brake",12,0,0,PAD_LT);show("brake",p);
    TEST(BRAKE>.5f && GAS<.5f && p.speed<130);
    p=hold("stop",65,0,0,PAD_LT);show("stop",p);
    TEST(!p.speed && fabsf(p.skid)<.001f && fabsf(p.drift)<.001f);
    Point still=hold("still",25,0,0,0);
    TEST(!still.speed && fabsf(still.lane-p.lane)<.001f && !BRAKE);
    hold("restart",40,-1,0,PAD_A|PAD_X);
    key(PAD_START);REQUIRE(race.screen==UI_PAUSE);
    key(PAD_DOWN);key(PAD_A);
    TEST(race.screen==UI_RACE && !race.elapsed && !race.speed && !race.indicator && !race.car[0].steer);
    TEST(!SKID && !race.drift && !GAS && !BRAKE);
}
static void bend(int sign,int real,int coast){
    real_map=real;
    begin(real?(coast?"lagoon-off":"lagoon"):(coast?"curve-off":"curve"),sign,real?92:145);
    curve_start=race.progress*race.metres;
    curvature=sign/120.f;
    Point p=hold("bend",8,0,450,PAD_A);show("bend",p);
    Point a=hold("unwind",12,0,0,coast?0:PAD_A);
    Point b=hold("coast",25,0,0,coast?0:PAD_A);show("released",b);
    TEST(p.steer>0 && fabsf(b.steer)<.02f);
    TEST(fabsf(b.road-a.road)>1 && fabsf(b.world-a.world)<1.f);
    TEST(coast ? GAS<.01f && b.speed<a.speed : GAS>.95f);
    if(sign>0)printf("%s: wheel=%.3f->%.3f world_deg=%.2f->%.2f->%.2f road_deg=%.2f->%.2f->%.2f\n",
                     label,p.steer,b.steer,p.world,a.world,b.world,p.road,a.road,b.road);
    real_map=0;
}
int main(int argc,char **argv){
    REQUIRE(argc==2);csv=fopen(argv[1],"w");REQUIRE(csv);
    fprintf(csv,"car,case,phase,side,case_ms,elapsed_ms,dpad,stick,kmh,steer,skid,drift,body_deg,path_deg,slip_deg,lane_m,lateral_mps,throttle,brake,world_deg,road_deg\n");
    puts("40 ms game_tick, 250 m half-width, straight and R120 bend. Body and motion angles relative to track.");
    for(id=0;id<NCARS;id++){
        Point low=same_input(1,0);same_input(-1,0);
        Point high=same_input(1,1);same_input(-1,1);
        /* At high speed the body turns well ahead of its velocity vector.
           Compare physical slip and travel direction, since weak-grip cars
           can move less sideways at turn-in even at higher speed. */
        TEST(high.skid>low.skid && high.slip>low.slip && high.path<low.path);
        for(int b=0;b<=1;b++)for(int d=0;d<=1;d++){
            turn_in(1,b,d);turn_in(-1,b,d);
        }
        slow_turn(1);slow_turn(-1);
        reverse(1);reverse(-1);
        drifting(1);drifting(-1);
        transfer(1,0);transfer(-1,0);
        transfer(1,700);transfer(-1,700);
        braking(1);braking(-1);
        for(int coast=0;coast<2;coast++){
            bend(1,0,coast);bend(-1,0,coast);bend(1,1,coast);
        }
    }
    printf("symmetry max steer=%.7f skid=%.7f yaw_deg=%.7f lateral_m=%.7f\n",steer_error,skid_error,yaw_error,offset_error);
    TEST(steer_error<.0001f && skid_error<.0001f && yaw_error<.005f && offset_error<.005f);
    REQUIRE(!fclose(csv));
    printf("checks=%d failures=%d\n",total,failed);
    return failed!=0;
}
