#include "platform.h"
#include "vista.h"
static char *field(char *p,const char *s,unsigned v){
    while(*s)*p++=*s++;
    int i=0;char a[12];
    do{a[i++]='0'+v%10;v/=10;}while(v);
    while(i)*p++=a[--i];
    *p=0;return p;
}
typedef struct {uint32_t base,n,late,slow,total,worst,faces,drifts,boosts,peak10,scrapes,reverse,skids,min_dt,max_dt;} Pace;
static void stats(Pace *a,unsigned now){
    if(!a->n)return;
    char msg[300],*p=field(msg,"KRT PACE track=",race.track_id);
    unsigned us=now-a->base;
    p=field(p," frames=",a->n);
    p=field(p," wall_us=",us);
    p=field(p," draw_us=",a->total/a->n);
    p=field(p," max_us=",a->worst);
    p=field(p," over_budget=",a->late);
    p=field(p," over50=",a->slow);
    p=field(p," min_dt=",a->min_dt);
    p=field(p," max_dt=",a->max_dt);
    p=field(p," faces=",a->faces/a->n);
    p=field(p," drifts=",a->drifts);
    p=field(p," boost=",a->boosts);
    p=field(p," peak_kmh10=",a->peak10);
    p=field(p," wall_fx=",a->scrapes);
    p=field(p," reverse=",a->reverse);
    field(p," skid=",a->skids);
    log_line(msg);
    sound_report();
    *a=(Pace){0};
}
static void transition(void){
    char m[168],*p=field(m,"KRT UI screen=",race.screen);
    p=field(p," car=",race.car_id);
    p=field(p," paint=",race.paint_id);
    p=field(p," track=",race.track_id);
    p=field(p," mode=",race.mode);
    p=field(p," pad=",race.pad);
    p=field(p," laps=",race.laps);
    p=field(p," metres=",race.metres);
    field(p," race_ms=",race.elapsed);
    log_line(m);publish_screen(race.screen);
}
void race_loop(void){
    game_init();transition();
    unsigned deadline=usec(),last=deadline,next=0,consecutive=0;
    uint16_t *last_image=NULL;
    Pace pace={0};
    unsigned residue=500;
    int pad=-1,first_second=FPS;
    while(!cancelled){
        int left=(int)(deadline-usec());
        if(left>0){
            do{
                yield_ms((left+999)/1000);
                left=(int)(deadline-usec());
            }while(left>0 && !cancelled);
            consecutive=0;
        }
        else if(++consecutive==3){yield_ms(2);consecutive=0;}
        if(cancelled)break;
        uint32_t now=usec();
        /* Never catch up with a burst of short frames after an overrun. */
        deadline=now+FRAME_US;
        unsigned dt=now-last;
        if(pace.n){
            if(!pace.min_dt || dt<pace.min_dt)pace.min_dt=dt;
            if(dt>pace.max_dt)pace.max_dt=dt;
            pace.slow+=dt>50000;
        }
        unsigned elapsed=(dt+residue)/1000;
        residue=dt+residue-elapsed*1000;
        last=now;
        Input in=take_input();
        if(pad!=in.connected){pad=in.connected;log_line(pad?"KRT PAD connected":"KRT PAD offline");}
        int old=race.screen;
        int load=game_tick(in,elapsed);
        if(load<0){log_line("KRT ERROR track capacity");return;}
        if(load){
            select_textures(1);
            char model[192],*q=field(model,"KRT TRACK triangles=",view.nt+vista_faces());
            q=field(q," base=",view.nt);
            q=field(q," instances=",vista_instances());
            q=field(q," instance_faces=",vista_faces());
            q=field(q," storage=",view.storage);q=field(q," vertices=",view.nv);
            q=field(q," groups=",view.groups);field(q," kart_faces=",kart_model_faces());
            log_line(model);
            last=usec();deadline=last+FRAME_US;
        }
        if(old!=race.screen)transition();
        sound_frame();
        if(first_second && !--first_second)sound_report();
        int playing=race.screen==UI_RACE && !race.count;
        if(pace.n && (!playing || pace.n==200))stats(&pace,now);
        int rolling=race.screen==UI_RESULTS && race.timer<FINISH_ROLL_MS;
        if(race.screen==UI_RACE || rolling || race.screen==UI_TITLE || race.screen==UI_GARAGE || !last_image){
            target.color=frames[next];
            game_prepare(&target);
            draw_view_pair();
            if(race.screen==UI_RACE || rolling)effects(target.color);
            last_image=target.color;next^=1;
        }
        unsigned cost=usec()-now;
        wait_lcd();
        submit_lcd(last_image);
        /* The inspection mesh is much denser than the race mesh. Let the
           LCD transfer and the system run between idle turntable poses. */
        if(race.screen==UI_TITLE || race.screen==UI_GARAGE){
            unsigned interval=cost+cost/5;
            if(interval>FRAME_US)deadline=now+interval;
        }
        if(playing){
            unsigned busy=usec()-now;
            vista_budget(busy);
            /* In a dense pack, leave a short scheduler gap for audio and
               input. Never extend an already slow frame past 48 ms here. */
            if(busy>FRAME_US-3000 && busy<48000)
                deadline=now+(busy<45000?busy+3000:48000);
            Pace *a=&pace;
            if(!a->n)a->base=now;
            a->late+=cost>FRAME_US;
            if(cost>a->worst)a->worst=cost;
            a->n++;a->total+=cost;a->faces+=view.submitted;
            a->drifts+=race.drift>.2f || race.drift<-.2f;
            a->boosts+=race.boost>.1f;
            unsigned speed=(unsigned)(race.speed*10+.5f);
            if(speed>a->peak10)a->peak10=speed;
            a->scrapes+=race.wall_slide!=0;
            a->reverse+=race.backwards;
            a->skids+=race.skid>.12f || race.skid<-.12f;
        }
    }
}
