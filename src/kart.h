#pragma once
#include "softgpu.h"

#ifndef KART_WIDTH
#define KART_WIDTH 256
#endif
/* Each 30-row display buffer also holds one Z band and one 32x32 tile. */
enum { KART_HEIGHT=KART_WIDTH*3/4, KART_DMA_ROWS=KART_WIDTH==256?5:10 };

enum { UI_TITLE, UI_GARAGE, UI_TRACK, UI_HELP, UI_LOADING, UI_RACE, UI_PAUSE, UI_RESULTS };
enum { MODE_RACE, MODE_TIME, MODE_DEMO };
enum { PAD_UP=1,PAD_DOWN=2,PAD_LEFT=4,PAD_RIGHT=8,PAD_A=16,PAD_B=32,PAD_X=64,PAD_Y=128,
       PAD_L=256,PAD_R=512,PAD_LT=1024,PAD_RT=2048,PAD_BACK=4096,PAD_START=8192,
       PAD_GONE=65536,PAD_KEY=131072 };
enum { NTRACK=10, NCARS=5, NPAINT=10, FPS=24, FRAME_US=(1000000+FPS-1)/FPS };
enum { FINISH_HOLD_MS=430, RESULTS_READY_MS=1500, FINISH_ROLL_MS=2600 };
/* Share the same visibility and LOD distances with the desktop tests. */
static inline void track_batches(void){s3r_batches(0,1.815f,1.10f,222.f,16.f);}
/* The showroom and race never coexist. Reserve only the meshes used
   during a race so the remaining transient arena can draw the scenery. */
enum { SHOW_V=24576, SHOW_T=44032, PLAYER_V=6144, PLAYER_T=9344, RIVAL_V=1536, RIVAL_T=2048,
       RACERS_V=PLAYER_V+3*RIVAL_V, RACERS_T=PLAYER_T+3*RIVAL_T };
typedef struct {float x,y,z,yaw,steer,boost,drift,dist;} Car;
typedef struct { unsigned held,pressed; int stick; int connected; } Input;
typedef struct {
    Car car[4];
    float speed,drift,boost,charge,progress;
    int lap,place,phase,count;
    uint32_t elapsed;
    int screen,car_id,paint_id,track_id,mode,cursor,pad;
    uint32_t timer,laptime[3],previous_best,best;
    float turn,flash,energy,indicator,half_width,narrow;
    float wall_hit,wall_slide; /* signed side, magnitude 0..1 */
    float skid,throttle,brake;
    float lap_progress;
    int backwards;
    int record,contact,laps,metres;
    uint8_t mx[96],my[96];
} Race;
extern Race race;
/* Integrate a 0.48x to 0x speed ramp. The stopwatch stays at the line. */
static inline float finish_ms(void){
    if(race.screen!=UI_RESULTS)return 0;
    float t=race.timer<FINISH_ROLL_MS?race.timer:FINISH_ROLL_MS;
    return .48f*t*(1.f-t*(.5f/FINISH_ROLL_MS));
}
/* Select before starting the LCD worker. Defaults to Chinese. */
void kart_set_english(int enabled);
void kart_hud(uint16_t *dst,int y0,int rows,const Race *r);
void karts_build(void);
V kart_rear_contact(void);
void karts_move(const Race *r);
int kart_model_faces(void);
int kart_model_vertices(void);
void kart_config(int car,int paint);
unsigned kart_color(int paint);
const char *kart_name(int car);
const char *paint_name(int paint);
void scenery(void);
void roadside(void);
void track_select(int id);
V road_pt(float distance,float lateral,float height);
float road_heading(float d);
float road_width(float d);
int details_init(void);
void details_draw(float d);
void daylight_pan(float yaw);
const char *track_name(int id);
unsigned track_color(int id);
int track_level(int id);
int track_length(int id);
void track_map(int i,int *x,int *y);
int circuit_init(void);
void effects_reset(void);
void effects(uint16_t *buffer);
void draw_view_pair(void);
void game_init(void);
int game_tick(Input in,unsigned dt);
void game_prepare(Target *t);
int game_save(int key);
void game_restore(int key,int value);
int car_stat(int id,int kind);
