#include "kart.h"
#include "platform.h"
#include "vista.h"

/* Use the same camera, inverse depth and RGB565 layout as SoftGPU.
   The effects read Z16 but never change the depth seen by the next layer. */
typedef struct { float x,y,q; } Screen;
static inline float magnitude(float x){return x<0?-x:x;}
static inline float unit(float x){return x<0?0:x>1?1:x;}
static inline int small(int a,int b){return a<b?a:b;}
static inline int large(int a,int b){return a>b?a:b;}
static inline uint16_t *depth_row(int y){
    return target.depth[y/24]+(y%24)*W;
}
static inline void mix(uint16_t *dst,unsigned rgb,unsigned a){
    unsigned old=*dst,mask=0x07e0f81fu;
    old=(old|(old<<16))&mask;
    rgb=(rgb|(rgb<<16))&mask;
    unsigned c=((rgb*a+old*(32-a))>>5)&mask;
    *dst=(uint16_t)(c|(c>>16));
}
static Screen project(float x,float y,float z){
    float dx=x-view.x,dz=z-view.z,h=view.y-y,d=dx*view.s+dz*view.c;
    float depth=d*view.up+h*view.forward;
    if(depth<=.5f)return (Screen){0,0,0};
    float inv=1.f/depth,f=S3R_FOCAL*inv;
    return (Screen){W*.5f+(dx*view.c-dz*view.s)*f,
                    H*.5f+(h*view.up-d*view.forward)*f,32767.f*inv};
}

/* Transform the selected kart's contact patches once, at deposition time.
   Keep them in world space, so the marks stay put as the camera turns. */
enum { TRAIL=24, FADE_MS=950 };
typedef struct {
    float x,z,ax,az,ink;
    uint32_t time;
    int joins;
} Mark;
static Mark trail[TRAIL];
static int count,head,rolling;
typedef struct {V p;float tx,tz,inward,speed,heat;uint32_t born;} Shower;
static Shower burst;
static float previous_hit;
void effects_reset(void){
    count=head=rolling=0;
    burst.heat=previous_hit=0;
}

static void remember(const Car *p,float c,float s,float slip,uint32_t now){
    if(count && now-trail[head].time>FADE_MS)count=head=rolling=0;
    if(!rolling && !slip)return;
    V rear=kart_rear_contact();
    float x=p->x+rear.z*s,z=p->z+rear.z*c;
    Mark old=trail[head];
    float dx=x-old.x,dz=z-old.z;
    /* Never bridge a reset, teleport, long stall or separate drifts. */
    int join=rolling && now-old.time<=130 && dx*dx+dz*dz<16.f;
    if(!join || dx*dx+dz*dz>.018f){
        head=(head+1)%TRAIL;
        if(count<TRAIL)count++;
    }else join=old.joins;
    trail[head]=(Mark){x,z,rear.x*c,-rear.x*s,slip*18.f,now,join};
    rolling=slip>0;
}
static void rubber(uint16_t *dst,Screen a,Screen b,float ink0,float ink1,
                   float q0,float dq){
    if(a.y>b.y){Screen t=a;a=b;b=t;float k=ink0;ink0=ink1;ink1=k;}
    int start=large(0,(int)(a.y+.5f)),end=small(H,(int)(b.y+.5f));
    if(start>=end)return;
    float inv=1.f/(b.y-a.y),t=(start+.5f-a.y)*inv;
    for(int y=start;y<end;y++,t+=inv){
        float center=a.x+(b.x-a.x)*t;
        float q=q0+y*dq;
        /* A 16 cm contact strip widens under perspective. Compare against
           the actual ground plane at the pixel centre, not the axle depth.
           Allow thin painted markings but reject the chassis and its shadow. */
        float radius=.08f*S3R_FOCAL*(1.f/32767.f)*q;
        float opacity=ink0+(ink1-ink0)*t;
        if(q<1 || opacity<1)continue;
        int x0=large(0,(int)(center-radius-.5f));
        int x1=small(W,(int)(center+radius+1.f));
        uint16_t *depth=depth_row(y);
        int floor_q=(int)q;
        for(int x=x0;x<x1;x++){
            int delta=(int)depth[x]-floor_q;
            if(delta< -21 || delta>floor_q/84+6)continue;
            float d=magnitude(x+.5f-center);
            int alpha=(int)(opacity*unit(radius+.5f-d)+.5f);
            if(d<.48f)alpha=alpha*3/4;
            if(alpha)mix(dst+y*W+x,0x0842,alpha);
        }
    }
}
static void tire_tracks(uint16_t *dst,uint32_t now){
    if(count<2 || view.y<.1f)return;
    float scale=32767.f/view.y,dq=scale*view.up/S3R_FOCAL;
    float q0=scale*view.forward+(.5f-.5f*H)*dq;
    for(int side=-1;side<=1;side+=2){
        Screen prev={0};
        float opacity=0;
        int join=0,index=head;
        for(int i=0;i<count;i++){
            const Mark *m=trail+index;
            unsigned age=now-m->time;
            if(age>=FADE_MS)break;
            Screen foot=project(m->x+side*m->ax,0,m->z+side*m->az);
            float strength=m->ink*(1.f-age*(1.f/FADE_MS));
            if(join && prev.q && foot.q)rubber(dst,prev,foot,opacity,strength,q0,dq);
            /* The chase camera moves forward faster than the marks. */
            if(!foot.q || (prev.y>=H && foot.y>=H))break;
            prev=foot;opacity=strength;join=m->joins;
            if(--index<0)index=TRAIL-1;
        }
    }
}

/* Compact, radially faded billboard. No lookup table or alpha surface. */
static void puff(uint16_t *dst,Screen p,int r,unsigned color,int strength){
    if(!p.q || strength<=0)return;
    int x=(int)p.x,y=(int)p.y;
    int rr=r*r+1;
    for(int j=large(-r,-y);j<=small(r,H-1-y);j++){
        uint16_t *z=depth_row(y+j);
        for(int i=large(-r,-x);i<=small(r,W-1-x);i++){
            int d=rr-i*i-j*j;
            if(d<=0 || z[x+i]>(int)p.q)continue;
            int a=strength*d/rr;
            if(a)mix(dst+(y+j)*W+x+i,color,a);
        }
    }
}
static inline void spark(uint16_t *dst,int x,int y,int q,unsigned color,int strength){
    if((unsigned)x<(unsigned)W && (unsigned)y<(unsigned)H && depth_row(y)[x]<=q)
        mix(dst+y*W+x,color,strength);
}
static void friction(uint16_t *dst,int side,float slip,float charge,uint32_t now){
    const Mark *m=trail+head;
    float x=m->x+side*m->ax,z=m->z+side*m->az;
    for(int i=0;i<9;i++){
        unsigned seed=137u*i+(side>0?73u:29u);
        int smoke=i<3;
        float t=smoke?((now+seed)%386)*(1.f/386):((now+seed)%227)*(1.f/227);
        float back=.28f+t*(1.1f+(seed%8)*.099f);
        float lateral=side*(.08f+t*(.18f+(seed%5)*.095f))-t*race.skid*.18f;
        float height=smoke?.08f+t*.64f:.06f+t*(1.f-t)*(.56f+(seed%9)*.143f);
        Screen p=project(x+view.c*lateral-view.s*back,height,z-view.s*lateral-view.c*back);
        if(!p.q)continue;
        if(smoke){
            puff(dst,p,3+(int)(6*t),0xe71a,(int)(slip*(1.f-t)*14));
        }else{
            int u=(int)p.x,v=(int)p.y,q=(int)p.q;
            int a=small(32,(int)(slip*(44.f-36.f*t*t)));
            int charged=charge>.75f && (i&1);
            spark(dst,u-side,v-1,q,charged?0x05ff:0xfc23,a*3/4);
            spark(dst,u,v,q,charged?0xcfff:0xffb4,a);
            if(a>=16)spark(dst,u+side,v+1,q,charged?0x57ff:0xfe05,a*4/5);
        }
    }
}

/* The model supplies the opaque exhaust cones. Trace their projected axes
   to add a hot core and a short glowing wake beyond each moving tip. */
static void exhaust_fx(uint16_t *dst,const Car *p,float c,float s,int side,
                       float boost,float charge,uint32_t now){
    float x=side*.312f;
    Screen nozzle=project(p->x+x*c-1.33f*s,p->y+.347f,p->z-x*s-1.33f*c);
    if(!nozzle.q)return;
    int pulse=(int)((now/9u)&31u);
    if(pulse>16)pulse=32-pulse;
    nozzle.q+=170;
    if(charge>0)puff(dst,nozzle,4,0x0dff,(int)(charge*(9+pulse)));
    if(boost<=.025f)return;
    float length=1.42f+.84f*boost;
    x+=.18f*race.skid;
    Screen tip=project(p->x+x*c-length*s,p->y+.347f,p->z-x*s-length*c);
    if(!tip.q)return;
    int heat=(int)(boost*(44-14*boost));
    puff(dst,nozzle,5,0x24ff,heat/2);
    float dx=tip.x-nozzle.x,dy=tip.y-nozzle.y;
    float extent=magnitude(dx)+magnitude(dy);
    int steps=small(40,large(2,(int)extent+1));
    float inv=1.f/steps;
    int extra=1+(int)(boost*(2+pulse*.18f));
    for(int i=0;i<steps+extra;i++){
        float f=i*inv;
        int u=(int)(nozzle.x+dx*f),v=(int)(nozzle.y+dy*f);
        int q=(int)(nozzle.q+(tip.q-nozzle.q)*f)+110;
        int a=i<steps?heat:heat*(steps+extra-i)/extra;
        spark(dst,u-1,v,q,0x04ff,a/2);
        spark(dst,u+1,v,q,0x04ff,a/2);
        spark(dst,u,v,q,i<steps?0xdfff:0x37ff,a);
    }
    tip.q+=150;
    puff(dst,tip,3,0x06ff,heat/2);
}
/* Draw only the last few pixels of motion. Inverse depth varies linearly
   along the projected segment, including when it passes behind the car. */
static void hot_line(uint16_t *dst,Screen tip,Screen tail,int alpha,int cool){
    if(!tip.q || !tail.q || alpha<1)return;
    float dx=tail.x-tip.x,dy=tail.y-tip.y;
    float span=magnitude(dx)>magnitude(dy)?magnitude(dx):magnitude(dy);
    int n=small(9,(int)(span+.5f));
    float step=span>9?1.f/span:n?1.f/n:0.f;
    for(int i=n;i>=0;i--){
        float t=i*step;
        unsigned color=i==0?(cool?0xff23:0xfffd):i*2<=n?0xff07:0xfb80;
        spark(dst,(int)(tip.x+dx*t),(int)(tip.y+dy*t),
              (int)(tip.q+(tail.q-tip.q)*t),color,alpha*(n+2-i)/(n+2));
    }
}
static Shower contact(float side,float heat){
    float dir=race.backwards?-1.f:1.f;
    float d=race.progress*race.metres+.53f*dir;
    float yaw=road_heading(d);
    /* The rail face is at width + .74 m, outside the raised kerb. */
    V p=road_pt(d,side*(road_width(d)+.55f),.42f);
    return (Shower){p,dir*rsin(yaw),dir*rcos(yaw),-dir*side,race.speed/3.6f,heat,race.elapsed};
}
static Screen ember(const Shower *s,float along,float in,float h){
    in*=s->inward;
    return project(s->p.x+s->tx*along+s->tz*in,h,s->p.z+s->tz*along-s->tx*in);
}
static void wall_sparks(uint16_t *dst){
    float hit=magnitude(race.wall_hit),rub=magnitude(race.wall_slide);
    int fresh=hit>.08f && (hit>magnitude(previous_hit)+.015f || previous_hit*race.wall_hit<0);
    previous_hit=race.wall_hit;
    if(fresh){
        burst=contact(race.wall_hit<0?-1:1,hit);
        Screen flash=ember(&burst,0,0,burst.p.y);
        puff(dst,flash,4+(int)(7*hit),0xfc41,18);
        puff(dst,flash,2+(int)(3*hit),0xfff2,32);
    }
    if(rub>.04f && race.speed>3){
        Shower s=contact(race.wall_slide<0?-1:1,rub);
        float speed=unit(s.speed*.025f);
        int lines=3+(int)(speed*rub*8);
        for(int i=0;i<lines;i++){
            float t=((s.born+137u*i)%173)*(1.f/173.f);
            float length=(.24f+speed*1.72f)*(.6f+(i%4)*.15f);
            float h=s.p.y+(i%5-2)*.14f*t-.26f*t*t;
            float in=t*(.06f+.065f*(i%4));
            Screen a=ember(&s,-t*length,in,h);
            Screen b=ember(&s,-(t+.12f+.22f*speed)*length,in+.026f,h-.056f);
            hot_line(dst,a,b,(int)(rub*(32-18*t)),i&1);
        }
    }
    if(!burst.heat)return;
    unsigned age=race.elapsed+(unsigned)finish_ms()-burst.born;
    if(age>740){burst.heat=0;return;}
    /* Deterministic ballistic fan. Each grain inherits a fraction of the
       speed along the barrier. One damped bounce, no per-grain storage. */
    unsigned seed=burst.born|1u;
    int grains=10+(int)(burst.heat*20);
    for(int i=0;i<grains;i++){
        seed=seed*1664525u+1013904223u;
        float t=(age+12+(seed>>28))*.001f;
        float land=.18f+((seed>>8)&255)*.00124f;
        float up=12.f*land-burst.p.y/land;
        float rebound=(24.f*land-up)*.36f;
        float end=land+rebound*(1.f/12);
        if(t>=end)continue;
        float vx=.48f+(seed&255)*.013f;
        float vz=burst.speed*(.56f+((seed>>16)&255)*.0014f)-1.8f;
        float dt=t<.021f?t:.021f;
        float u=t<land?t:t-land;
        if(dt>u)dt=u;
        float v=t<land?up:rebound;
        float y=(t<land?burst.p.y:0.f)+u*(v-12.f*u);
        float before=y-dt*(v-24.f*u+12.f*dt);
        Screen a=ember(&burst,vz*t,vx*t,y+.017f);
        Screen b=ember(&burst,vz*(t-dt),vx*(t-dt),before+.017f);
        int alpha=small(32,(int)((end-t)*166.f));
        hot_line(dst,a,b,alpha,t>=land);
    }
}
static void wind(uint16_t *dst,float boost,uint32_t now){
    int edge=(int)(boost*4+.5f);
    for(int x=0;x<edge;x++){
        int alpha=edge-x;
        for(int y=0;y<H;y++){
            mix(dst+y*W+x,0x4ebf,alpha);
            mix(dst+y*W+(W-1-x),0x4ebf,alpha);
        }
    }
    for(unsigned i=0;i<16;i++){
        int side=i&1?1:-1;
        unsigned phase=(now+19*i)%310;
        int a=(int)(boost*small(20,small(phase,310-phase)/3));
        if(!a)continue;
        int start=54+phase*48/310,slope=(int)((i*47)%119)-53,n=7+i%10;
        for(int j=0;j<n;j++){
            int reach=start+j;
            int x=W/2+side*reach*W/192,y=(55+slope*reach/96)*H/144;
            if((unsigned)x<(unsigned)W && (unsigned)y<(unsigned)H)
                mix(dst+y*W+x,i%3?0x9fff:0xf7ff,a*(j+1)/n);
        }
    }
}
void effects(uint16_t *buffer){
    const Car *p=race.car;
    vista_shadows(buffer,&target,race.progress*race.metres+finish_ms()*(race.speed/3600.f));
    float c=rcos(p->yaw),s=rsin(p->yaw);
    float slip=race.speed>8?unit((magnitude(race.skid)-.06f)*1.21f):0;
    float charge=unit((race.charge-.68f)*3.125f),boost=unit(race.boost);
    unsigned now=race.elapsed+(unsigned)finish_ms();
    remember(p,c,s,slip,now);
    tire_tracks(buffer,now);
    wall_sparks(buffer);
    for(int side=-1;side<=1;side+=2){
        if(slip)friction(buffer,side,slip,charge,now);
        if(boost || charge)exhaust_fx(buffer,p,c,s,side,boost,charge,now);
    }
    if(boost)wind(buffer,boost,now);
}
