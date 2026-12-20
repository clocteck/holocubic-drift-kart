#include "kart.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

Target target;
static uint16_t atlas[TEX_COUNT][1024];
enum { PIXELS=KART_WIDTH*KART_HEIGHT, GUARD=16 };
static _Alignas(16) uint16_t frame[PIXELS+GUARD],depth[PIXELS+GUARD];
static _Alignas(16) unsigned char work[2][STREAM_BYTES];
static int stride,draws,gas_only;
static const unsigned dt=40;
/* No title, showroom environment or HUD is required by this simulation. */
void showroom(void){}
#define CHECK(expr) do{if(!(expr)){fprintf(stderr,"check.c:%d: %s track=%d car=%d screen=%d elapsed=%u speed=%.2f nv=%d nt=%d storage=%d verts=%d groups=%d\n",__LINE__,#expr,race.track_id,race.car_id,race.screen,race.elapsed,race.speed,view.nv,view.nt,view.storage,view.stored_vertices,view.groups);exit(1);}}while(0)
static void step(Input input){
    int rc=game_tick(input,dt);CHECK(rc>=0);
    CHECK(isfinite(race.speed)&&isfinite(race.indicator)&&isfinite(race.boost));
    CHECK(race.speed>=0 && race.speed<=200.01f && race.boost>=0 && race.boost<=1);
    CHECK(race.charge>=0 && race.charge<=1 && (race.screen!=UI_RACE || fabsf(race.indicator)<=race.half_width-.849f));
}
static void press(unsigned key){step((Input){key,key,0,1});}
static void hold(unsigned key,int count){while(count--)step((Input){key,0,0,1});}
static void init(int car,int track,int laps){
    for(int i=0;i<14;i++)game_restore(i,0);
    game_restore(0,car);game_restore(2,track);game_restore(3,laps==3);
    game_init();CHECK(race.screen==UI_TITLE);
}
static void load_race(int mode){
    for(int k=0;k<mode;k++)press(PAD_DOWN);
    press(PAD_A);CHECK(race.screen==UI_GARAGE&&race.mode==mode);
    press(PAD_A);CHECK(race.screen==UI_TRACK);
    press(PAD_A);CHECK(race.screen==UI_LOADING);
    for(int j=0;j<12&&race.screen==UI_LOADING;j++)press(0);
    CHECK(race.screen==UI_RACE && race.count==3 && race.elapsed==0);
    CHECK(view.nv>0&&view.nt>0&&view.groups<=1188);
    CHECK(view.storage<=MAX_TRIS-RACERS_T && view.stored_vertices<=MAX_VERTS-RACERS_V);
}
static void countdown(void){
    hold(PAD_A,74);CHECK(race.count==1 && race.elapsed==0 && race.speed==0);
    hold(PAD_A,1);CHECK(!race.count && race.elapsed==0 && race.speed==0);
}
static void controls(void){
    init(0,0,1);press(PAD_UP);press(PAD_A);CHECK(race.screen==UI_HELP);
    press(PAD_B);CHECK(race.screen==UI_TITLE);
    press(PAD_A);press(PAD_LEFT);press(PAD_UP);
    CHECK(race.car_id==NCARS-1 && race.paint_id==NPAINT-1);
    press(PAD_A);CHECK(race.laps==2);
    press(PAD_X);CHECK(race.laps==3);press(PAD_X);CHECK(race.laps==2);
    press(PAD_LEFT);CHECK(race.laps==1);press(PAD_X);
    CHECK(race.track_id==NTRACK-1 && race.laps==3);
    press(PAD_B);CHECK(race.screen==UI_GARAGE);
    init(0,0,1);load_race(MODE_TIME);countdown();
    hold(0,15);CHECK(race.speed==0 && race.progress==0);
    hold(PAD_X|PAD_RIGHT,25);
    float degrees=fabsf(race.car[0].yaw)*57.29578f;
    CHECK(degrees>170 && degrees<=180.01f && race.progress==0 && race.speed==0 && race.indicator==0);
    hold(0,10);CHECK(!race.car[0].steer);
    hold(PAD_R|PAD_LEFT,25);
    CHECK(fabsf(race.car[0].yaw)<.01f && !race.speed);
    hold(0,10);
    printf("Pivot at rest: %.2f degrees in 1s, no displacement, opposite returned to %.2f degrees\n",
           degrees,race.car[0].yaw*57.29578f);
    V start=pt(race.car[0].x,0,race.car[0].z);
    hold(PAD_RT,36);
    CHECK(race.speed>35 && race.progress>0 && race.car[0].z>start.z+4);
    float speed=race.speed;
    press(PAD_Y);CHECK(race.charge==0 && race.energy>0);
    hold(PAD_A,16);CHECK(race.boost>.8f && race.speed>speed);
    float boosted=race.speed;
    press(PAD_START);CHECK(race.screen==UI_PAUSE);
    unsigned paused=race.elapsed;
    hold(PAD_A,25);CHECK(race.elapsed==paused && race.speed==boosted);
    press(PAD_B);CHECK(race.screen==UI_RACE && race.elapsed==paused);
    hold(PAD_A|PAD_LT,14);CHECK(race.speed<boosted-20 && race.energy==0);
    hold(PAD_B,50);CHECK(race.speed==0);
    hold(PAD_A|PAD_RIGHT|PAD_X,34);CHECK(race.drift>.5f && race.car[0].steer>.5f);
    float side=race.indicator;
    hold(PAD_A|PAD_LEFT,25);CHECK(race.indicator<side && race.car[0].steer<-.5f);
    hold(PAD_A|PAD_LEFT,60);CHECK(race.contact);
    press(PAD_GONE);CHECK(race.screen==UI_PAUSE);
    press(PAD_DOWN);press(PAD_A);
    CHECK(race.screen==UI_RACE && race.count==3 && !race.elapsed && !race.speed &&
          !race.progress && !race.contact && !race.boost && race.charge>.3f);
    press(PAD_START);press(PAD_UP);press(PAD_A);CHECK(race.screen==UI_TITLE);
    printf("PASS controls: menus, countdown, idle, throttle, boost, pause, resume, brake, drift, steering, wall, disconnect, retry, quit\n");
}
/* One controller for every circuit, no access to private physics state. */
static Input driver(void){
    if(gas_only)return (Input){PAD_A,0,0,1};
    float d=race.progress*race.metres;
    float k=(road_heading(d+10)-road_heading(d-3))/13.f;
    int drift=fabsf(k)>.008f;
    float steer=(k*10.1f-race.indicator*.145f)/(.31f+.195f*fabsf(race.drift));
    if(steer>1)steer=1;if(steer< -1)steer=-1;
    int boost=race.charge>=.73f && fabsf(k)<.012f && !race.count;
    return (Input){PAD_A|(drift?PAD_X:0),boost?PAD_Y:0,(int)(steer*1000.f),1};
}
static void render(int frame_index){
    game_prepare(&target);
    CHECK(view.visible>0 && view.submitted>0 && view.n<=1200 && !view.dropped);
    if(stride<=0 || frame_index%stride){CHECK(s3r_cancel_frame()==0);return;}
    prepare_stream(&target);target.nt=MAX_TRIS;stream_draw(0);stream_draw(1);
    Counts c=finish_counts();
    CHECK(!view.dropped && c.passed>0 && c.covered>0 && c.submitted==(unsigned)view.submitted);
    effects(frame);
    for(int k=PIXELS;k<PIXELS+GUARD;k++)CHECK(frame[k]==0xa55a && depth[k]==0xa55a);
    draws++;
}
static void drive(int track,int car,int laps,int mode){
    init(car,track,laps);load_race(mode);
    if(laps==1 && track<3)laps=2;
    CHECK(race.metres==track_length(track) && race.laps==laps && race.car_id==car);
    int elapsed=0,f=0,walls=0,boost=0,drift=0,peak=0,peakv=0;
    float speed=0,offset=0;
    unsigned long long total=0;
    render(0);
    countdown();
    while(race.screen==UI_RACE && f<15000){
        step(mode==MODE_DEMO?(Input){0}:driver());
        elapsed+=dt;CHECK(race.elapsed==(unsigned)elapsed);
        if(race.screen!=UI_RACE)break;
        CHECK(race.progress>=0 && race.progress<=1 && race.place>=1 && race.place<=4);
        if(mode==MODE_TIME)CHECK(race.place==1);
        render(++f);
        total+=view.submitted;
        if(view.submitted>peak)peak=view.submitted;
        if(view.visible>peakv)peakv=view.visible;
        if(race.speed>speed)speed=race.speed;
        if(fabsf(race.indicator)>offset)offset=fabsf(race.indicator);
        walls+=race.contact;boost+=race.boost>.05f;drift+=fabsf(race.drift)>.05f;
    }
    CHECK(race.screen==UI_RESULTS && race.lap==laps && race.progress==1);
    int sum=0,best=999999;
    for(int i=0;i<laps;i++){CHECK(race.laptime[i]>0);sum+=race.laptime[i];if((int)race.laptime[i]<best)best=race.laptime[i];}
    CHECK(sum==elapsed);
    CHECK(game_save(4+track)==(mode==MODE_DEMO?0:best));
    printf("%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.1f,%.2f,%d,%d,%d\n",
           track,track_name(track),race.metres,elapsed,race.place,view.nv,view.nt,view.stored_vertices,
           view.storage,view.groups,(int)(total/f),peak,peakv,f,speed,offset,walls,drift,boost);
    Car line=race.car[0];int rank=race.place;
    press(PAD_A);press(PAD_B);press(PAD_DOWN);
    CHECK(race.screen==UI_RESULTS && !race.cursor && race.elapsed==elapsed && race.place==rank);
    while(race.timer+dt<RESULTS_READY_MS)press(0);
    float dist=hypotf(race.car[0].x-line.x,race.car[0].z-line.z);
    CHECK(dist>1 && dist<32 && race.elapsed==elapsed && race.place==rank && race.laptime[laps-1]);
    press(PAD_A);
    CHECK(race.screen==UI_RACE && race.count==3 && race.lap==1 && race.elapsed==0 && !race.record);
    CHECK(race.best==(unsigned)(mode==MODE_DEMO?0:best));
}
int main(int argc,char **argv){
    setvbuf(stdout,NULL,_IONBF,0);
    stride=argc>1?atoi(argv[1]):1;
    gas_only=argc>5?atoi(argv[5]):0;
    int car=argc>2?atoi(argv[2]):0,laps=argc>3?atoi(argv[3]):1,mode=argc>4?atoi(argv[4]):0;
    CHECK(car>=0&&car<NCARS&&(laps==1||laps==3)&&mode>=0&&mode<=2);
    CHECK(!s3r_set_resolution(KART_WIDTH,KART_HEIGHT));CHECK(!s3r_init(atlas,0xefff));
    CHECK(!s3r_target_init(&target,frame,PIXELS*sizeof *frame,depth,PIXELS*sizeof *depth,work[0],work[1],STREAM_BYTES));
    CHECK(W==KART_WIDTH && H==KART_HEIGHT && S3R_BANDS*24==KART_HEIGHT);
    CHECK(240%KART_DMA_ROWS==0 && KART_DMA_ROWS*320*2+W*24*2+2048<=320*30*2);
    for(int i=0;i<S3R_BANDS;i++)CHECK(target.depth[i]==depth+i*24*KART_WIDTH);
    for(int k=PIXELS;k<PIXELS+GUARD;k++)frame[k]=depth[k]=0xa55a;
    controls();
    printf("dt=%ums renderer_stride=%d car=%s laps=%d mode=%d gas_only=%d\n",dt,stride,kart_name(car),laps,mode,gas_only);
    puts("id,track,metres,elapsed_ms,place,vertices,triangles,stored_v,stored_t,groups,avg_faces,max_faces,max_vertices,frames,max_kmh,lane_peak,wall_frames,drift_frames,boost_frames");
    for(int i=0;i<NTRACK;i++)drive(i,car,laps,mode);
    printf("PASS %d courses. Rendered frames: %d\n",NTRACK,draws);
    return 0;
}
