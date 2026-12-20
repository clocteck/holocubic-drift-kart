#include "kart.h"

Race race;
static int saved[14];
static float travelled,lane,body_yaw,steering,velocity,jet_time,boost_level;
/* Signed angle between the chassis and its velocity, in radians. */
static float slip_angle,cam_yaw,slide_turn,recoil,wall_turn,coast_time,counter_load;
static int drift_side;
static float cpu_d[4],cpu_lane[4],cpu_v[4],impact_cd;
static float wall_cd;
static unsigned start_ms,lap_start;
static int demo;
static float minf(float a,float b){return a<b?a:b;}
static float maxf(float a,float b){return a>b?a:b;}
static float absf(float x){return x<0?-x:x;}
static float clamp(float x,float a,float b){return minf(maxf(x,a),b);}
static float chase(float a,float b,float step){return a+clamp(b-a,-step,step);}
static float wrap_angle(float a){
    while(a>3.14159265f)a-=6.28318531f;
    while(a< -3.14159265f)a+=6.28318531f;
    return a;
}
static float curve(float d){return (road_heading(d+8)-road_heading(d-5))*(1.f/13.f);}
static int mod(int v,int n){return v<0?v+n:v>=n?v-n:v;}
static float wrapd(float s){float l=(float)race.metres;while(s>=l)s-=l;while(s<0)s+=l;return s;}
static int stat_id(int key){return __atomic_load_n(&saved[key],__ATOMIC_RELAXED);}
int game_save(int key){return (unsigned)key<14?stat_id(key):0;}
void game_restore(int key,int value){
    if((unsigned)key>=14 || value<0)return;
    if((key==0 && value>=NCARS) || (key==1 && value>=NPAINT) || (key==2 && value>=NTRACK) ||
       (key==3 && value>1) || (key>=4 && value>3600000))return;
    __atomic_store_n(&saved[key],value,__ATOMIC_RELAXED);
}
int car_stat(int id,int kind){
    /* Maximum speed, acceleration, grip. */
    static const uint8_t stats[5][3]={{7,7,7},{10,5,5},{6,6,10},{8,10,4},{5,8,9}};
    return stats[id][kind];
}
static void screen(int s){
    race.screen=s;race.timer=0;race.cursor=0;
}
static int standard_laps(void){return race.metres<=1600?2:1;}
static void select_track(void){
    int id=race.track_id;
    track_select(id);
    race.metres=track_length(id);
    race.laps=id==stat_id(2) && stat_id(3)?3:standard_laps();
    for(int i=0;i<96;i++){
        int x,y;track_map(i,&x,&y);
        race.mx[i]=(uint8_t)x;race.my[i]=(uint8_t)y;
    }
    race.best=stat_id(4+id);
}
static void select_car(void){
    kart_config(race.car_id,race.paint_id);
    karts_build();
}
void showroom(void);
static void menu(int s){
    screen(s);
    race.boost=race.drift=race.speed=race.skid=race.throttle=race.brake=0;
    s3r_environment(0xbfff);
    s3r_mesh_begin();s3r_mesh_end(0);
    select_car();
    select_track();
    showroom();
}
void game_init(void){
    race.car_id=stat_id(0);race.paint_id=stat_id(1);
    race.track_id=stat_id(2);
    race.mode=MODE_RACE;
    menu(UI_TITLE);
}
static void load(void){
    if(race.mode!=MODE_DEMO){
        game_restore(0,race.car_id);game_restore(1,race.paint_id);
        game_restore(2,race.track_id);game_restore(3,race.laps==3);
    }
    screen(UI_LOADING);
}
static void reset_race(void){
    screen(UI_RACE);demo=race.mode==MODE_DEMO;
    travelled=lane=slip_angle=steering=velocity=jet_time=boost_level=impact_cd=0;
    cam_yaw=body_yaw=road_heading(0);
    drift_side=0;
    slide_turn=recoil=wall_turn=coast_time=counter_load=0;
    race.skid=race.throttle=race.brake=race.lap_progress=0;
    race.backwards=0;
    wall_cd=race.wall_hit=race.wall_slide=0;
    start_ms=3000;lap_start=0;
    race.elapsed=race.record=race.contact=0;
    race.flash=race.turn=race.indicator=race.drift=race.boost=race.speed=race.progress=0;
    race.lap=1;race.count=3;race.place=race.mode==MODE_TIME?1:4;
    race.phase=2;race.charge=.4f;race.energy=0;
    race.previous_best=race.best=stat_id(4+race.track_id);
    for(int i=0;i<3;i++)race.laptime[i]=0;
    for(int i=1;i<4;i++){
        cpu_d[i]=3.7f*i;cpu_v[i]=0;
        cpu_lane[i]=i==1?-2.9f:i==2?2.7f:0;
    }
    effects_reset();
}
static void rival_step(int id,float dt,float t){
    float d=wrapd(cpu_d[id]);
    float k=curve(d+7.f);
    float width=road_width(d)-1.01f,approach=minf(width,road_width(d+10)-1.11f);
    /* Each layout has a different fraction of full-throttle running.
       Set a fixed pace for it, independent of the player's position. */
    static const float cruise[NTRACK]={41.45f,40.35f,41.25f,41.0f,40.30f,
                                      41.65f,41.70f,41.75f,40.5f,40.50f};
    float v=cruise[race.track_id]+.13f*(id-2)
        +1.15f*rsin(.56f*t+id*2.3f)-minf(12.f,absf(k)*275.f);
    float l=((id-2)*2.53f+1.25f*rsin(.022f*d+id*2.4f)+k*38.f)*(approach/5.4f);
    for(int j=1;j<4;j++){
        float ahead=cpu_d[j]-cpu_d[id];
        if(j==id || ahead<=0 || ahead>4.f || absf(cpu_lane[j]-cpu_lane[id])>1.85f)continue;
        l=cpu_lane[j]+(cpu_lane[j]<0?2.1f:-2.1f);
        if(ahead<2.8f)v=minf(v,cpu_v[j]*.92f);
    }
    if(absf(d-wrapd(travelled))<5.f && absf(cpu_lane[id]-lane)<1.95f)
        l=lane+(cpu_lane[id]<lane?-2.35f:2.35f);
    cpu_lane[id]=chase(cpu_lane[id],clamp(l,-approach,approach),dt*3.6f);
    cpu_v[id]=chase(cpu_v[id],v,dt*(v>cpu_v[id]?9.81f+.70f*id:16.f));
    cpu_d[id]+=dt*cpu_v[id];
    /* Compare progress modulo one lap so lapped vehicles still make contact. */
    float gap=cpu_d[id]-travelled;
    while(gap>race.metres*.5f)gap-=race.metres;
    while(gap< -race.metres*.5f)gap+=race.metres;
    float side=lane-cpu_lane[id];
    if(absf(gap)<2.28f && absf(side)<1.72f){
        float sign=side<0?-1.f:1.f;
        float push=minf((1.74f-absf(side))*.5f,dt*6.f);
        lane+=push*sign;cpu_lane[id]-=push*sign;
        if(impact_cd<=0){
            if(race.backwards)velocity*=.72f;
            else if(gap>0 && velocity>cpu_v[id])velocity-=minf(2.4f,(velocity-cpu_v[id])*.43f);
            race.flash=.45f;impact_cd=.4f;
        }
    }
    cpu_lane[id]=clamp(cpu_lane[id],-width,width);
}
/* Resolve the normal velocity relative to the taper. A glancing touch
   keeps the tangential speed. Only the initial blow gives a sharp kick. */
static void wall_step(float old_edge,float dt){
    float d=wrapd(travelled),edge=road_width(d)-.85f;
    float side=lane<0?-1.f:1.f;
    wall_cd=maxf(0,wall_cd-dt);
    race.wall_hit=chase(race.wall_hit,0,dt*3.3f);
    race.wall_slide=chase(race.wall_slide,0,dt*5.f);
    race.contact=absf(lane)>=edge-.06f;
    if(absf(lane)<edge)return;
    lane=side*edge;
    float tangent=road_heading(d),rel=body_yaw-slip_angle-tangent;
    float closing=(velocity*rsin(rel)+recoil)*side-(edge-old_edge)/dt;
    if(closing<=0 || velocity<.1f)return;
    float incidence=clamp(closing/velocity,0,1);
    float hit=clamp((closing-2.f)/22.f,0,1);
    if(hit>0 && (wall_cd<=0 || race.wall_hit*side<0)){
        /* Lose normal speed immediately. Keep the yaw and camera continuous.
           The rebound is an impulse in m/s, never a position offset. */
        velocity*=1.f-minf(.60f,incidence*(.078f+.55f*hit));
        recoil=-side*minf(velocity*.8f,minf(10.f,closing*.9f));
        race.wall_hit=side*hit;
        race.flash=maxf(race.flash,hit*.48f);
        wall_cd=.44f;
    }
    /* The rail exerts a bounded yaw torque only while sliding along it.
       Let slow, locked handbrake turns continue through perpendicular. */
    float sign=rcos(rel)<0?-1.f:1.f;
    if(velocity>7.f || absf(steering)<.5f){
        float away=-side*sign;
        wall_turn=away*minf(2.6f,incidence*7.8f+.22f);
    }
    race.wall_slide=side*clamp(velocity*.019f+hit*.4f,0,1);
    /* Continuous rubbing uses drag per second, independent of FPS. */
    float pressure=clamp(side*sign*steering,0,1);
    velocity=maxf(0,velocity-dt*(.75f+velocity*(.027f+.51f*pressure)));
}
static void tick_physics(Input in,float dt,int trigger){
    float d=wrapd(travelled),k=curve(d),ka=absf(k);
    int id=race.car_id;
    float grip=.76f+.034f*car_stat(id,2);
    int gas=(in.held&(PAD_A|PAD_RT))!=0;
    int brake=(in.held&(PAD_B|PAD_LT))!=0;
    float turn=(in.held&PAD_LEFT)?-1.f:(in.held&PAD_RIGHT)?1.f:clamp(in.stick/1000.f,-1,1);
    int slide=(in.held&(PAD_X|PAD_R))!=0;
    /* Steering changes the world heading. Neither the centreline nor the
       camera supplies torque. A low-speed handbrake turn fits a narrow road. */
    int pivot=!demo && slide && absf(turn)>.76f && velocity<7.5f;
    int stationary=pivot && (!gas || brake);
    float rate=minf(velocity*.36f,1.68f-.007f*velocity);
    if(demo)slide=ka>.008f && velocity>8.f;
    float lock=clamp((absf(turn)-.57f)/.43f,0,1);
    float full_lock=lock*lock*(3-2*lock);
    rate*=grip*(slide?1.42f+(demo?0:.34f*full_lock):1.f);
    if(pivot)rate=stationary?3.50f:minf(3.65f,velocity*.89f);
    if(demo){
        gas=1;brake=0;
        float upcoming=curve(d+18);
        float aim=wrap_angle(road_heading(d+velocity*.36f)-body_yaw+slip_angle);
        turn=clamp((aim-lane*.074f)/maxf(.12f,rate*.36f),-1,1);
        trigger=race.charge>.78f && ka<.008f && absf(upcoming)<.014f;
        if((absf(upcoming)>.036f || ka>.042f) && velocity>31.f)brake=1;
    }
    if(brake)gas=0;
    race.throttle=gas;race.brake=brake;
    steering=chase(steering,turn,dt*(absf(turn)<.04f?9.f:turn*steering<0?11.f:5.1f)*grip);
    float intent=0;
    int hand=!demo && !pivot && velocity>7.f;
    if(hand && slide && !drift_side && absf(turn)>.15f)drift_side=turn>0?1:-1;
    if(!hand)drift_side=0;
    /* Countersteer unwinds the old slide before a new drift can start.
       The driver has authority during both sustained drift and lift-off. */
    float opposite=hand && drift_side?maxf(0,-turn*drift_side):0;
    /* The front wheels respond first. Rear traction builds over roughly
       a quarter second, so a brief correction can hold a long slide. */
    counter_load=drift_side?chase(counter_load,opposite,dt*(opposite>counter_load?3.6f:6.5f)):0;
    /* A tap balances a slide. A committed change of lock transfers load
       across the rear axle while the drift button stays held. Change the
       target only: tyre slip, yaw and camera all keep their momentum. */
    if(slide && opposite>.54f && counter_load>=.54f && steering*drift_side<-.24f){
        drift_side=-drift_side;
        counter_load=opposite=0;
    }
    int changing=hand && slide && drift_side*slip_angle<0;
    float counter=counter_load;
    if(slide && velocity>(pivot?1.8f:7.f)){
        if(hand && drift_side){
            float lean=maxf(0,turn*drift_side);
            intent=drift_side*clamp(.90f+.18f*lean-.98f*counter,0,1);
        }else if(absf(steering)>.12f)intent=clamp(steering*1.85f,-1,1);
    }
    /* The rear axle stays unloaded briefly after the handbrake comes off.
       Grip returns faster at low speed. Countersteering works immediately
       throughout the coast and does not wait for a fixed delay. */
    int coasting=hand && drift_side && !slide;
    coast_time=coasting?minf(1.f,coast_time+dt):0;
    float transition=intent*race.drift<0?5.4f:intent?4.1f:velocity<7?7.f:1.65f;
    if(hand){
        float fast=clamp((velocity-12.f)/26.f,0,1);
        float ramp=coast_time*coast_time*(3-2*coast_time);
        float settle=.47f+.41f*(1-fast)-.38f*fast*(1-ramp)+.68f*brake;
        transition=absf(intent)>absf(race.drift)?4.35f:
                   (coasting?settle:.41f)+counter*1.05f;
        if(changing)transition=4.3f-.52f*fast;
    }
    race.drift=chase(race.drift,intent,dt*transition);
    float drift=absf(race.drift);
    /* Grip falls off with lateral load. On release the tyres gradually
       catch the chassis, leaving its heading unchanged. */
    float load=velocity*velocity*absf(steering)*.00074f/grip;
    float natural=clamp((load-(brake?.25f:.39f))*.83f,0,.66f);
    /* A larger slip angle swings the tail out. Turn rate above governs
       the radius separately so a light correction won't spin the kart. */
    float target_slip=race.drift*(hand?.91f:.45f);
    if(!changing && opposite<.05f && counter<.05f)target_slip+=.45f*(1-drift)*(steering<0?-natural:natural);
    float old_slip=slip_angle;
    float recovery=target_slip*slip_angle<0?9.f:absf(target_slip)>absf(slip_angle)?7.f:4.4f;
    if(hand && drift_side)recovery=(absf(target_slip)>absf(slip_angle)?8.f:coasting?3.6f:4.2f)+counter*2.8f;
    if(changing)recovery=7.5f;
    slip_angle+=(target_slip-slip_angle)*minf(1.f,dt*recovery);
    /* At breakaway the rear can lose grip, but the velocity cannot
       instantly swing against the turn. */
    if(!demo && !drift_side && absf(slip_angle)>absf(old_slip) && steering*slip_angle>0)
        slip_angle=chase(old_slip,slip_angle,.86f*absf(steering)*rate*dt);
    if(hand && drift_side){
        float unwind=(coasting?.50f:.68f)+counter*.85f+brake*.70f;
        float max_rate=changing?3.05f:absf(target_slip)>absf(old_slip)?2.35f:unwind;
        slip_angle=chase(old_slip,slip_angle,dt*max_rate);
        if(!intent && !drift && absf(slip_angle)<.052f)drift_side=0;
    }
    if(velocity<7)slip_angle=clamp(slip_angle,-velocity*.067f,velocity*.067f);
    if(absf(slip_angle)<.0008f && !target_slip)slip_angle=0;
    if(trigger && race.charge>=.30f && jet_time<=0 && velocity>3 && !brake){
        jet_time=.95f+race.charge*1.45f;
        race.charge=0;
    }
    if(brake)jet_time=0;
    float goal=jet_time>0?minf(1.f,jet_time*2.2f):0;
    boost_level=chase(boost_level,goal,dt*(boost_level<goal?1.52f:1.9f));
    race.boost=boost_level*boost_level*(3-2*boost_level);
    jet_time=maxf(0,jet_time-dt);
    race.energy=jet_time*(1/2.4f);
    if(jet_time<=0 && velocity>7.f && !race.contact)
        race.charge=minf(1,race.charge+dt*(.015f+drift*(coasting?.105f:.285f)));
    float top=(136.f+2.f*car_stat(id,0))*(1.f/3.6f);
    /* Reduce ordinary corner scrub while drifting. Even a full slide costs
       less than 4% of the straight-line top speed on a clean line. */
    /* The axle remains unloaded while slip changes sign. Avoid a brief
       patch of full cornering drag between two linked slides. */
    float slide_load=changing?maxf(.58f,maxf(drift,minf(1.f,absf(slip_angle)*1.55f))):drift;
    float scrub=minf(3.7f,natural*4.f+absf(steering)*1.3f)*(1-.81f*slide_load)+.21f*slide_load;
    float target=top-scrub+race.boost*(40.f/3.6f);
    if(pivot)target=4.15f;
    float rise=6.7f+car_stat(id,1)*.64f+race.boost*3.1f;
    velocity=chase(velocity,gas?target:0,dt*(brake?24.f:!gas?6.2f:target>velocity?rise:8.2f));
    if(!velocity)slip_angle=race.drift=recoil=slide_turn=wall_turn=0;
    /* The demonstration driver anticipates the change in rear slip. */
    float correction=demo?slip_angle-old_slip:0;
    float spin=steering*rate;
    if(hand){
        /* Keep travelling on an arc after releasing the button. Modulate
           that arc with the stick without flipping the rear on a tap. */
        float carry=slide?.34f:(.20f-.08f*coast_time)*(brake?.3f:1.f);
        float aim=drift_side && !changing?race.drift*carry*(1-clamp(counter*1.6f,0,1)):0;
        slide_turn=chase(slide_turn,aim,dt*(counter>0?1.65f:coasting?.66f:2.4f));
        float steer_gain=1.f-.44f*drift;
        if(changing)steer_gain*=1.f-.55f*minf(1.f,absf(slip_angle)*1.25f);
        else if(drift_side && steering*drift_side<0)steer_gain*=1.f-.63f*drift;
        spin=rate*(steering*steer_gain+slide_turn);
        if(drift_side){
            float delta=slip_angle-old_slip;
            /* The tail swings around the direction of motion. Release
               blends the two headings. Opposite lock arrests the slide. */
            correction=delta*(changing || absf(slip_angle)>absf(old_slip)?1.f:.84f+.16f*counter);
        }
    }else slide_turn=0;
    if(wall_turn*spin<0)spin*=1-clamp(absf(wall_turn)*.62f,0,1);
    float yaw_step=spin*dt+correction+wall_turn*dt;
    float max_step=dt*(hand && drift_side?5.1f:3.85f);
    body_yaw=wrap_angle(body_yaw+clamp(yaw_step,-max_step,max_step));
    wall_turn=chase(wall_turn,0,dt*19.f);
    float rel=body_yaw-slip_angle-road_heading(d);
    float forward=velocity*rcos(rel);
    float ds=forward*dt/clamp(1-lane*k,.55f,1.45f);
    float mid=body_yaw-slip_angle-road_heading(d+.5f*ds);
    lane+=(velocity*rsin(mid)+recoil)*dt;
    recoil=chase(recoil,0,dt*46.f);
    float old_edge=road_width(d)-.85f;
    travelled+=velocity*dt*rcos(mid)/clamp(1-lane*k,.55f,1.45f);
    race.backwards=velocity>1 && forward<-.2f*velocity;
    impact_cd=maxf(0,impact_cd-dt);race.flash=maxf(0,race.flash-dt*3.8f);
    if(race.mode!=MODE_TIME)for(int i=1;i<=3;i++)rival_step(i,dt,race.elapsed*.001f);
    wall_step(old_edge,dt);
    race.skid=clamp(slip_angle*(1.f/.45f),-1.f,1.f);
    float follow_error=wrap_angle(body_yaw-.89f*slip_angle-cam_yaw);
    float limit=velocity<8?4.2f:2.32f+drift*.58f;
    cam_yaw=wrap_angle(cam_yaw+dt*clamp(follow_error*(velocity<8?18.f:12.f),-limit,limit));
}
static void place_cars(void){
    float d=wrapd(travelled);
    race.place=1;race.speed=velocity*3.6f;
    race.progress=d/race.metres;
    race.lap_progress=clamp(travelled/race.metres-(race.lap-1),0,1);
    float dir=race.backwards?-1.f:1.f;
    race.turn=clamp(dir*curve(d+dir*(15.f+.43f*velocity))*48.f,-3,3);
    race.half_width=road_width(d);
    race.narrow=minf(race.half_width,minf(road_width(d+dir*22),road_width(d+dir*44)));
    race.indicator=lane;
    for(int i=0;i<4;i++){
        float gap=i?cpu_d[i]-travelled:0;
        if(i && race.mode!=MODE_TIME && gap>0)race.place++;
        while(gap>race.metres*.5f)gap-=race.metres;
        while(gap< -race.metres*.5f)gap+=race.metres;
        float u=wrapd(d+gap);
        V v=road_pt(u,i?cpu_lane[i]:lane,.043f);
        float dr=i?clamp(curve(u)*19,-.56f,.56f):race.skid;
        float angle=i?road_heading(u)+dr*.415f:body_yaw;
        race.car[i]=(Car){v.x,v.y+.003f*rsin(u*2.f),v.z,angle,i?dr:steering,i?0:race.boost,dr,gap};
    }
}
/* Only animate the poses after crossing. The race clock, standings, best
   laps and simulation distances are final, even as rivals coast past. */
typedef struct { float d,lane,v,angle; } FinishPose;
static FinishPose finish_pose[4];
static void roll_out(void){
    float t=finish_ms()*.001f,relax=1.f/(1.f+t*5.f);
    for(int i=0;i<(race.mode==MODE_TIME?1:4);i++){
        const FinishPose *p=finish_pose+i;
        float d=p->d+p->v*t,bound=road_width(d)-.85f;
        V pos=road_pt(d,clamp(p->lane,-bound,bound),.043f);
        Car *c=race.car+i;
        c->x=pos.x;c->z=pos.z;c->y=pos.y+.003f*rsin(d*2.f);
        c->yaw=road_heading(d)+p->angle*relax;
        c->dist=d-(finish_pose[0].d+finish_pose[0].v*t);
    }
    race.car[0].steer=steering*relax;
    race.skid=race.car[0].drift=clamp(slip_angle*(1.f/.45f),-1,1)*relax;
    race.car[0].boost=race.boost=boost_level*boost_level*(3-2*boost_level)*maxf(0,1-t*2);
    race.flash=race.wall_slide=race.wall_hit=0;
}
static void finish_lap(void){
    uint32_t time=race.elapsed-lap_start;
    race.laptime[race.lap-1]=time;
    if(!demo && (!race.best || time<race.best)){
        race.best=time;race.record=1;game_restore(4+race.track_id,time);
    }
    if(race.lap==race.laps){
        for(int i=0;i<(race.mode==MODE_TIME?1:4);i++){
            float d=wrapd(travelled)+race.car[i].dist;
            finish_pose[i]=(FinishPose){d,i?cpu_lane[i]:lane,i?cpu_v[i]:velocity,
                                        wrap_angle(race.car[i].yaw-road_heading(d))};
        }
        race.phase=1;race.progress=1;screen(UI_RESULTS);
    }else{lap_start=race.elapsed;race.lap++;}
}
static int drive_frame(Input in,unsigned ms){
    if(((in.pressed&PAD_START) || ((in.pressed&PAD_GONE)&&!demo)) && race.screen==UI_RACE){
        screen(UI_PAUSE);return 0;
    }
    if(start_ms){
        unsigned step=ms<start_ms?ms:start_ms;
        start_ms-=step;ms-=step;
        race.count=(int)((start_ms+999)/1000);
    }
    race.elapsed+=ms;
    race.phase=start_ms||race.elapsed<700?2:0;
    int trigger=(in.pressed&(PAD_Y|PAD_L))!=0;
    while(ms){
        unsigned step=ms>10?10:ms;
        tick_physics(in,step*.001f,trigger);ms-=step;trigger=0;
    }
    place_cars();
    if(travelled>=race.lap*race.metres)finish_lap();
    return 0;
}
static int next_choice(int a,unsigned keys,int n){
    int delta=(keys&PAD_UP)?-1:(keys&PAD_DOWN)?1:0;
    return mod(a+delta,n);
}
int game_tick(Input in,unsigned dt){
    race.pad=in.connected;
    if(dt>160)dt=160;
    race.timer+=dt;
    unsigned p=in.pressed;
    int accept=p&(PAD_A|PAD_START),back=p&PAD_B;
    int dx=(p&PAD_LEFT)?-1:(p&PAD_RIGHT)?1:0;
    int dy=(p&PAD_UP)?-1:(p&PAD_DOWN)?1:0;
    switch(race.screen){
    case UI_TITLE:
        race.cursor=next_choice(race.cursor,p,4);
        if(accept){
            if(race.cursor==3)screen(UI_HELP);
            else{race.mode=race.cursor;screen(UI_GARAGE);}
        }
        break;
    case UI_HELP:
        if(accept||back)screen(UI_TITLE);
        break;
    case UI_GARAGE:
        if(back){screen(UI_TITLE);race.cursor=race.mode;break;}
        if(dx||dy){
            race.car_id=mod(race.car_id+dx,NCARS);
            race.paint_id=mod(race.paint_id+dy,NPAINT);
            select_car();
        }
        if(accept)screen(UI_TRACK);
        break;
    case UI_TRACK:
        if(back){screen(UI_GARAGE);break;}
        if(dx){race.track_id=mod(race.track_id+dx,NTRACK);select_track();}
        if(dy||p&PAD_X)race.laps=race.laps==3?standard_laps():3;
        if(accept)load();
        break;
    case UI_LOADING:
        if(race.timer<120)break;
        /* Menu selection already built all race cars. Loading the track
           replaces the inspection mesh in the shared vertex array. */
        if(circuit_init() || details_init())return -1;
        reset_race();
        place_cars();return 1;
    case UI_RACE:return drive_frame(in,dt);
    case UI_PAUSE:
        race.cursor=next_choice(race.cursor,p,3);
        if(back||p&PAD_START){screen(UI_RACE);break;}
        if(accept){
            if(!race.cursor)screen(UI_RACE);
            else if(race.cursor==1){reset_race();place_cars();}
            else menu(UI_TITLE);
        }
        break;
    case UI_RESULTS:
        if(race.timer-dt<FINISH_ROLL_MS)roll_out();
        if(race.timer<RESULTS_READY_MS)break;
        race.cursor=next_choice(race.cursor,p,3);
        if(back){menu(UI_TITLE);break;}
        if(accept){
            if(!race.cursor){reset_race();place_cars();}
            else if(race.cursor==1)menu(UI_TRACK);
            else menu(UI_TITLE);
        }
        break;
    }
    return 0;
}
void game_prepare(Target *t){
    if(race.screen==UI_RACE || race.screen==UI_RESULTS){
        float d=wrapd(travelled),film=finish_ms()*.001f;
        float kick=race.wall_hit*rsin(race.elapsed*.057f);
        float yaw=cam_yaw+.005f*kick;
        if(race.screen==UI_RESULTS){
            float error=wrap_angle(cam_yaw-road_heading(d));
            d+=finish_pose[0].v*film;
            yaw=road_heading(d)+error/(1.f+film*5.f);
        }
        /* Dolly back about the chassis centre. Match the height change
           to the sightline without changing the track's focal length. */
        float follow=5.79f+.75f*race.boost+.22f*absf(race.drift)+film*1.8f;
        Car *p=&race.car[0];
        daylight_pan(yaw);
        s3r_camera(p->x-follow*rsin(yaw),2.84f+.016f*rsin(race.elapsed*.009f)+race.flash*.036f+.024f*kick,
                   p->z-follow*rcos(yaw),yaw,.168f);
        track_batches();
        s3r_light(t,.7f+.32f*rsin(d*.009f));
        details_draw(d);
    }else{
        float angle=2.52f+.18f*rsin(race.timer*.001f);
        if(race.screen==UI_GARAGE)angle=2.44f+race.timer*.00072f;
        race.car[0]=(Car){0,0,0,angle,-.3f,0,0,0};
        if(race.screen==UI_GARAGE)s3r_camera(-1.01f,1.89f,-4.22f,0,.303f);
        else s3r_camera(-.91f,1.89f,-3.94f,0,.28f);
        s3r_batches(1,1,1,100,6);
        s3r_light(t,.7f);
    }
    karts_move(&race);
}
