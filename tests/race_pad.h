#pragma once
#include "kart.h"
/* Temporary QA controller. Only public telemetry is read. Call just before
   game_tick in UI_RACE; the start countdown resets the driver. */
static float rp_abs(float x){return x<0?-x:x;}
static float rp_bend(float d){return (road_heading(d+5)-road_heading(d-5))*.1f;}
static unsigned mistakes;
static void race_pad(Input *in,unsigned dt,int reckless){
    static unsigned last,prior,next_bump,bump_end,correct_at;
    static float jets[96];
    static int njets,next_jet;
    static float px,pz;
    static int slide,bump,side;
    const Car *p=&race.car[0];
    unsigned now=race.elapsed;
    if(!now || race.count || now<last){
        last=prior=0;px=p->x;pz=p->z;slide=bump=0;side=1;
        next_bump=5600;bump_end=correct_at=0;
        if(!reckless)njets=0;
        next_jet=0;mistakes=0;
    }
    float d=race.progress*race.metres,v=race.speed/3.6f;
    float dx=p->x-px,dz=p->z-pz,norm=v*(now-last)*.001f;
    float ahead=v*.29f;
    float yaw=road_heading(d+ahead);
    float err=norm>.1f?(rsin(yaw)*dz-rcos(yaw)*dx)/norm:rsin(yaw-p->yaw);
    float k=rp_bend(d+v*.16f),k2=rp_bend(d+v*.55f),k3=rp_bend(d+v);
    float curve=rp_abs(k);
    if(rp_abs(k2)>curve)curve=rp_abs(k2);
    if(rp_abs(k3)>curve)curve=rp_abs(k3);
    float goal=curve>.040f?27.f:curve>.031f?32.f:curve>.020f?36.f:curve>.0115f?39.f:54.f;
    if(reckless && !bump && now>=next_bump && v>23.f && curve<.02f){
        bump=1;mistakes++;side=-side;bump_end=now+1400;next_bump=now+7000;
    }
    if(bump && !correct_at && (race.wall_slide || race.wall_hit))
        correct_at=now+(reckless==2?350:0);
    if(bump && (now>=bump_end || (correct_at && now>=correct_at)))bump=correct_at=0;
    if(!slide && rp_abs(k)>.0125f && k*k2>0 && v>16.f && rp_abs(race.drift)<.2f)
        slide=k>0?1:-1;
    if(slide && (k*slide<.007f || v<12.f || bump || race.contact))slide=0;
    unsigned b=v<goal?PAD_A:v>goal+1.5f?PAD_B:0;
    err-=race.indicator*.064f;
    float turn=err/(.29f*1.40f);
    if(slide){
        b|=PAD_X;
        turn=(err/(.29f*2.02f)-.34f*race.drift)/(1-.44f*rp_abs(race.drift));
        if(rp_abs(race.drift)<.14f && turn*slide<.24f)turn=slide*.24f;
    }
    if(bump){b=PAD_A;turn=(reckless==2?1.f:.62f)*side;}
    /* Repeat the clean lap's boost presses at matching positions. */
    float at=(race.lap-1)*race.metres+d;
    if(!reckless && v>22.f && curve<.0065f && race.charge>.56f){
        b|=PAD_Y;
        if(!(prior&PAD_Y) && njets<96)jets[njets++]=at;
    }
    if(reckless && next_jet<njets && at>=jets[next_jet]){b|=PAD_Y;next_jet++;}
    if(race.backwards){b=PAD_B|PAD_X;turn=rsin(road_heading(d)-p->yaw)>0?1:-1;}
    int stick=(int)(turn*1000.f);
    in->held=b;in->pressed=b&~prior;in->stick=stick>1000?1000:stick< -1000?-1000:stick;in->connected=1;
    last=now;prior=b;px=p->x;pz=p->z;(void)dt;
}
