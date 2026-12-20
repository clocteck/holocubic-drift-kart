/* Host-only RGB565 capture. Link to the matching SoftGPU desktop sources.
   Writes 320x240 little-endian frames in the order printed to stdout. */
#include "platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
Target target;
static uint16_t atlas[16][1024];
static _Alignas(16) uint16_t fb[KART_WIDTH*KART_HEIGHT],z[KART_WIDTH*KART_HEIGHT];
static _Alignas(16) uint16_t output[320*240];
static _Alignas(16) uint16_t reference[320*240];
static uintptr_t worker[2][STREAM_BYTES/sizeof(uintptr_t)];
static FILE *file;
static int count;
static void step(unsigned key){
    if(game_tick((Input){key,key,0,1},40)<0)exit(2);
}
static void scene(void){
    game_prepare(&target);
    prepare_stream(&target);target.nt=MAX_TRIS;
    stream_draw(0);stream_draw(1);finish_counts();
    if(race.screen==UI_RACE||race.screen==UI_RESULTS)effects(fb);
}
static void snap(const char *name){
    if(race.screen==UI_TITLE||race.screen==UI_GARAGE||race.screen==UI_RACE||race.screen==UI_RESULTS)scene();
    /* Match the board's DMA slice size when compositing the HUD. */
    const int rows=KART_DMA_ROWS;
    if(s3r_scale_rows(reference,fb,s3r_get_resolution(),0,240))exit(3);
    kart_hud(reference,0,240,&race);
    for(int y=0;y<240;y+=rows){
        uint16_t *p=output+320*y;
        if(s3r_scale_rows(p,fb,s3r_get_resolution(),y,rows))exit(3);
        kart_hud(p,y,rows,&race);
    }
    if(memcmp(output,reference,sizeof output)){
        fprintf(stderr,"LCD strip mismatch on %s (%d rows)\n",name,rows);
        exit(6);
    }
    printf("%02d %s %s %s speed %.1f kmh, time %u\n",count++,name,kart_name(race.car_id),track_name(race.track_id),race.speed,race.elapsed);
    if(fwrite(output,sizeof output,1,file)!=1)exit(4);
}
static void reset(int track,int car,int paint){
    game_restore(0,car);game_restore(1,paint);game_restore(2,track);game_restore(3,0);
    game_init();step(0);
}
static void start(void){
    step(PAD_DOWN);step(PAD_DOWN);step(PAD_A);step(PAD_A);step(PAD_A);
    for(int i=0;i<3;i++)step(0);
}
int main(int argc,char**argv){
    if((argc!=2 && (argc!=3 || strcmp(argv[2],"en"))) || !(file=fopen(argv[1],"wb")))return 1;
    kart_set_english(argc==3);
    if(s3r_set_resolution(KART_WIDTH,KART_HEIGHT)||s3r_init(atlas,0)||s3r_target_init(&target,fb,sizeof fb,z,sizeof z,worker[0],worker[1],sizeof worker[0]))return 2;
    reset(0,0,0);snap("title");step(PAD_A);snap("garage");step(PAD_A);snap("circuit");
    step(PAD_B);step(PAD_B);step(PAD_UP);step(PAD_A);snap("help");
    reset(0,0,0);start();snap("countdown");
    int drift=0,boost=0;
    while(race.screen==UI_RACE && race.elapsed<135000){
        step(0);
        if(race.screen==UI_RACE)scene();
        if(!drift && race.speed>60 && (race.drift>.52f||race.drift<-.52f)){
            drift=1;snap("drift");step(PAD_START);snap("pause");step(PAD_START);
        }
        if(!boost && race.boost>.94f){boost=1;snap("boost");}
    }
    if(race.screen!=UI_RESULTS)return 5;
    while(race.timer<RESULTS_READY_MS)step(0);
    snap("results");
    for(int i=0;i<5;i++){
        reset(0,i,i*2);step(PAD_A);snap("car");
    }
    for(int i=0;i<10;i++){
        reset(i,i%5,(i+1)%10);start();
        unsigned ms=i==5?25000:i==8?57500:i==9?20600:5500;
        while(race.elapsed<ms && race.screen==UI_RACE){
            step(0);
            if(race.elapsed+1000>=ms)scene();
        }
        snap("race");
    }
    /* Exercise long translations and the strip boundaries of both flags. */
    reset(8,4,6);race.pad=0;snap("offline");
    step(PAD_DOWN);step(PAD_A);step(PAD_A);snap("orbit");
    step(PAD_A);snap("loading");
    for(int i=0;i<3;i++)step(0);
    race.phase=2;race.count=0;race.backwards=1;snap("wrong");
    race.pad=0;race.screen=UI_PAUSE;snap("disconnected");
    race.screen=UI_RESULTS;race.timer=RESULTS_READY_MS;race.elapsed=123456;
    race.record=1;race.best=76543;snap("record");
    race.timer=100;race.phase=1;race.backwards=0;snap("finish");
    race.timer=885;snap("fade");
    for(int i=0;i<NTRACK;i++){
        reset(i,i%NCARS,i%NPAINT);step(PAD_A);step(PAD_A);snap("route");
    }
    return fclose(file);
}
