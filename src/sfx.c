#include "sfx.h"
#include "sfx_pcm.h"
SfxBank *sfx_bank;

/* The PC bakes the pressure and resonance into equal crank-angle loops.
   Only the playback cursor, load and mix coefficients change on the S3. */
enum { AIR, RUBBER, SKID, SCRAPE, JET, CHANNELS };
typedef struct {const int16_t *data; int remaining,gain;} Shot;
typedef struct {int level,delta;} Ramp;
static struct {
    Ramp mix[CHANNELS];
    Shot contact,button;
    int motor_pos,noise_pos,ramp,gear;
    int rpm,target_rpm,load,target_load,step,bank,blend;
    uint32_t control;
    int screen,cursor,car,paint,track,laps,count;
    float last_hit,last_flash;
    int previous,release,tail;
} s;

void sfx_reset(void){
    volatile unsigned char *p=(volatile unsigned char *)&s;
    for(unsigned i=0;i<sizeof s;i++)p[i]=0;
    s.screen=-1;
}
static float absf(float x){return x<0?-x:x;}
static float unit(float x){return x<0?0:x>1?1:x;}
static void play(Shot *voice,const int16_t *clip,int count,int gain){
    voice->data=clip;
    voice->remaining=count;
    voice->gain=gain;
}
#define PLAY(voice,clip,gain) play(&(voice),clip,sizeof(clip)/sizeof((clip)[0]),gain)

/* Level is Q20. A control update schedules an exact 16 ms linear ramp.
   Restarting partway through a ramp continues from the current level. */
static void level(int channel,float value){
    int target=(int)(value*4096.f+.5f);
    s.mix[channel].delta=target-(s.mix[channel].level>>8);
}

void sfx_update(const Race *r){
    int entering=s.screen!=UI_RACE;
    int finish=r->screen==UI_RESULTS && r->timer<RESULTS_READY_MS;
    int screen=finish?UI_RACE:r->screen;
    if(screen!=UI_RACE){
        if(!entering){
            s.release=s.previous;s.tail=160;
            s.contact.remaining=s.button.remaining=s.ramp=0;
            s.last_flash=s.last_hit=0;
        }
        if(s.screen>=0){
            if(s.screen!=r->screen)PLAY(s.button,sfx_bank->pcm_select,4096);
            else if(s.cursor!=r->cursor || s.car!=r->car_id || s.paint!=r->paint_id ||
                    s.track!=r->track_id || s.laps!=r->laps)PLAY(s.button,sfx_bank->pcm_click,4096);
        }
    }else{
        float v=unit(r->speed*.005f),gas=unit(r->throttle),brake=unit(r->brake);
        float skid=unit(absf(r->skid)),jet=unit(r->boost),roll=unit(v*7.f);
        float hit=absf(r->wall_hit);
        if(entering){
            for(int i=0;i<CHANNELS;i++)s.mix[i].level=0;
            s.motor_pos=s.noise_pos=s.contact.remaining=s.button.remaining=0;
            s.control=s.load=s.gear=0;
        }
        if(entering || s.count!=r->count){
            if(r->count>0)PLAY(s.button,sfx_bank->pcm_relay,4096);
            else if(!entering && s.count>0)PLAY(s.button,sfx_bank->pcm_start,4096);
        }
        if(!entering && (hit>absf(s.last_hit)+.025f || r->wall_hit*s.last_hit<0)){
            PLAY(s.contact,sfx_bank->pcm_barrier,908+(int)(unit(hit)*3188));
        }else if(!entering && r->flash>s.last_flash+.08f){
            PLAY(s.contact,sfx_bank->pcm_crash,908+(int)(unit(r->flash)*3188));
        }
        s.last_hit=r->wall_hit;
        s.last_flash=r->flash;

        /* An audio-only transmission. Hysteresis avoids hunting when speed
           hovers around a change. It never feeds back into vehicle physics. */
        static const int up[]={59,99,147};
        static const float ratio[]={80.f,48.f,33.5f,26.6f};
        float speed=v*200.f;
        while(s.gear<3 && speed>up[s.gear])s.gear++;
        while(s.gear>0 && speed<up[s.gear-1]-13)s.gear--;
        float rpm=1030.f+speed*ratio[s.gear]+gas*(930.f-570.f*v)
                   +skid*420.f+jet*260.f-brake*330.f;
        float fade=finish?1.f-(float)r->timer/RESULTS_READY_MS:1.f;
        rpm*=.48f+.52f*fade;
        if(rpm<ENGINE_BASE_RPM)rpm=ENGINE_BASE_RPM;
        if(rpm>6970.f)rpm=6970.f;
        s.target_rpm=(int)(rpm*64.f);
        if(entering)s.rpm=s.target_rpm;
        float load=.36f+gas*.47f+v*.085f+jet*.05f+skid*.025f;
        s.target_load=(int)(load*fade*65536.f);
        level(AIR,v*(.213f+.787f*v)*fade);
        float motion=roll*(skid*.784f+brake*.216f)*fade;
        float edge=unit(v*.65f+skid*.35f);
        level(RUBBER,motion*(1.f-edge));
        level(SKID,motion*edge);
        level(SCRAPE,unit(absf(r->wall_slide))*roll*fade);
        level(JET,jet*fade);
        s.ramp=256;
    }
    s.screen=screen;s.cursor=r->cursor;s.car=r->car_id;
    s.paint=r->paint_id;s.track=r->track_id;s.laps=r->laps;s.count=r->count;
}
static inline int shot(Shot *p){
    if(!p->remaining)return 0;
    p->remaining--;
    return (*p->data++*p->gain)>>12;
}
/* Update control values every 2 ms, independent of display rate and DMA
   chunk length. RPM falls more slowly than it rises on lift-off. */
static inline void motor_control(void){
    int delta=s.target_rpm-s.rpm;
    s.rpm+=delta*(delta>0?17:10)>>10;
    s.load+=((s.target_load-s.load)*31)>>10;
    int pos=((s.rpm-ENGINE_BASE_RPM*64)*64)/ENGINE_STEP_RPM;
    s.bank=pos>>12;
    s.blend=pos&4095;
    s.step=(s.rpm*1024)/(60*SFX_RATE*ENGINE_REVS/ENGINE_N);
}
static inline int sample(const int16_t *data,int a,int b,int frac){
    return data[a]+(((data[b]-data[a])*frac)>>12);
}
static inline int engine_sample(void){
    if(!(s.control++ & 31))motor_control();
    int m=s.motor_pos>>16,f=(s.motor_pos>>4)&4095;
    int next=m+1==ENGINE_N?0:m+1;
    int a=sample(sfx_bank->pcm_engine[s.bank],m,next,f);
    int b=sample(sfx_bank->pcm_engine[s.bank+1],m,next,f);
    s.motor_pos+=s.step;
    if(s.motor_pos>=ENGINE_N*65536)s.motor_pos-=ENGINE_N*65536;
    return a+(((b-a)*s.blend)>>12);
}
static inline int loops(void){
    if(s.ramp){
        for(int i=0;i<CHANNELS;i++)s.mix[i].level+=s.mix[i].delta;
        s.ramp--;
    }
    int n=s.noise_pos;
    if(++s.noise_pos==NOISE_N)s.noise_pos=0;
    int motor=engine_sample();
    int mix=motor*(s.load>>4);
    mix+=sfx_bank->pcm_air[n]*(s.mix[AIR].level>>8);
    mix+=sfx_bank->pcm_rubber[n]*(s.mix[RUBBER].level>>8);
    mix+=sfx_bank->pcm_skid[n]*(s.mix[SKID].level>>8);
    mix+=sfx_bank->pcm_scrape[n]*(s.mix[SCRAPE].level>>8);
    mix+=sfx_bank->pcm_jet[n]*(s.mix[JET].level>>8);
    return mix>>12;
}
void sfx_render(int16_t *dst,int count){
    for(int i=0;i<count;i++){
        int v=s.screen==UI_RACE?loops()+shot(&s.contact):0;
        v+=shot(&s.button);
        if(s.tail)v+=s.release*--s.tail/160;
        if(v>21000)v=21000;
        if(v< -21000)v=-21000;
        s.previous=v;
        dst[i]=(int16_t)v;
    }
}
