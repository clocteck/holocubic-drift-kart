#include "vista.h"
#include "vista_far.h"
#include "districts.h"

/* A circuit stores the complete list of world-space instances, with their
   own transforms. The visible sector shares the engine's transient arena
   with track furniture. No face indices are truncated to fit a long lap. */
enum { LOCAL_TYPES=10, DISTRICTS=4, KINDS=LOCAL_TYPES+DISTRICTS, PLOTS=960,
       VCAP=960, FCAP=1080, LOW_V=112, LOW_T=112, SAMPLES=1280 };
enum { NEAR_LOD=0, FAR_LOD=KINDS, MID_LOD=2*KINDS, RIDGE_LOD=3*KINDS };
typedef struct {
    Vertex *v;Face *f;uint16_t *color;
    S3R_Model id;int nv,nt;float height;
} Mesh;
typedef struct {S3R_Transform matrix;int kind;} Plot;
/* The medium mesh is the unadorned prefix of the near mesh. The distant
   silhouette has independent topology, so only it needs another buffer. */
static Vertex points[KINDS][VCAP+LOW_V];
static Face elements[KINDS][FCAP+LOW_T];
static uint16_t pigment[KINDS][FCAP+LOW_T];
static Vertex terrain_v[DISTRICTS][192];
static Face terrain_f[DISTRICTS][240];
static uint16_t terrain_c[DISTRICTS][240];
static Mesh model[KINDS*4],*build;
static Vertex horizon_v[KINDS][24];
static Face horizon_f[KINDS][32];
static uint16_t horizon_c[KINDS][32];
static int vertex_limit,face_limit;
static Plot plots[PLOTS];
static struct {float x,z,w;} road[SAMPLES];
static int count,faces_on_lap,failed,nroad,budget,slots;
static float spacing;
int vp(float x,float y,float z){
    if(build->nv>=vertex_limit){failed=1;return 0;}
    int i=build->nv++;
    build->v[i]=(Vertex){x,y,z,0,0};return i;
}
void vf(int a,int b,int c,unsigned rgb){
    if(build->nt>=face_limit){failed=1;return;}
    int i=build->nt++;
    build->color[i]=to565(rgb);
    build->f[i]=(Face){a,b,c,15};
}
void vq(int a,int b,int c,int d,unsigned rgb){vf(a,b,c,rgb);vf(c,d,a,rgb);}
int vista_faces(void){return faces_on_lap;}
int vista_instances(void){return count;}

static int clear_site(V v,float radius){
    /* Check adjacent roads as well as the local hairpin. The extra
       clearance covers the chord sag between four-metre samples. */
    for(int i=0;i<nroad;i++){
        float dx=road[i].x-v.x;
        if(dx< -11.f-radius || dx>11.f+radius)continue;
        float dz=road[i].z-v.z,r=road[i].w+radius+.55f;
        if(dx*dx+dz*dz<r*r)return 0;
    }
    return 1;
}
static void bind_model(Mesh *m){
    S3R_Mesh mesh={m->v,m->nv,m->f,m->nt,m->color};
    if(!failed && !(m->id=s3r_model_create(&mesh)))failed=1;
}
static int landmark(int k){return k==1 || k==2 || k==5 || k==6 || k==9 || k>=LOCAL_TYPES;}
static int small_plot(int k){return k==0 || k==3 || k==7;}
/* Eight distinct neighbourhoods along each lap. Each string is a small
   weighted palette of model identifiers. A long view towards the water,
   fields or glacier is deliberately kept clear on one side of the road. */
static const char district[THEMES][8][7]={
    {"000337","223500","003778","773887","000237","035677","443207","737000"},
    {"037737","025037","555389","007003","337773","887590","220703","035937"},
    {"203070","555208","237320","330722","008370","022337","670290","052008"},
    {"203073","835173","226633","377300","032227","333880","620020","503237"},
    {"007030","887300","000770","002570","533670","222330","037070","935078"},
    {"257277","008337","732575","227650","370880","495537","727270","025557"},
    {"203060","562974","333737","035766","062302","299075","937705","202637"},
    {"003722","703300","336902","000207","337373","058207","870635","202330"},
    {"058237","539477","000037","773002","257766","669526","337087","052807"},
    {"003777","023600","377373","568332","236620","370030","700227","653385"}
};
static const unsigned open_bank[THEMES]={0xb5,0x51,0x28,0x28,0x48,0x32,0x44,0x31,0x4c,0x55};
static int open_side(float d){
    int sector=((int)(d*8/track_length(course_id)))&7;
    if(!(open_bank[course_id]&(1u<<sector)))return 0;
    if(course_id==LAGOON || course_id==NEON)return -1;
    return sector&2?1:-1;
}
/* Reserve the outline of large structures beyond the old sightline.
   The edge follows the tallest existing vertices in successive Z slices.
   The two flanks meet at the crest; the open bottom is below the ground. */
static void silhouette(int k){
    Mesh *m=model+k;
    /* At 70 m these roadside props are only a few pixels wide. Keep
       the theme colour and the height, but free room for foreground LOD. */
    if(small_plot(k)){
        int ice=course_id==FROST||course_id==AURORA;
        int town=course_id==ORBIT||course_id==NEON;
        float h=m->height;
        if(town || (course_id==LAGOON && k==7)){
            slab(0,-.5f,0,1.1f,h+.5f,1.28f,blend(theme->ridge,theme->fog,89));
        }else if(course_id==LAGOON && k==0){
            slab(0,-.5f,0,.18f,h-.45f,.18f,0x826043);
            peak_lod(0,h-1.23f,0,1.82f,1.24f,0x677e4e);
        }else{
            unsigned col=course_id==MESA?0xb57650:course_id==EMBER?0x774337:
                         ice?0x65808c:course_id==SAKURA && !k?0xc08993:0x4e7148;
            if(k==0 && (course_id==SAKURA||course_id==CLOVER)){
                slab(0,-.6f,0,.25f,h*.61f,.25f,0x604530);
                peak_lod(0,h*.41f,0,2.03f,h*.59f,col);
                peak_lod(-.6f,h*.5f,.5f,1.42f,h*.46f,blend(col,0xffdfba,44));
            }else{
                peak_lod(0,-.55f,0,1.73f,h+.55f,col);
                peak_lod(.67f,-.55f,-.65f,1.22f,h*.63f+.55f,blend(col,theme->fog,45));
            }
        }
        return;
    }
    int big=k>=LOCAL_TYPES;
    int n=big?5:3;
    float span=big?11.8f:3.1f;
    unsigned shade=blend(theme->ridge,theme->fog,71);
    unsigned lit=blend(shade,theme->horizon,48);
    for(int i=0;i<=n;i++){
        float z=span*(i*2.f/n-1.f);
        float top=.08f,x=0;
        for(int j=0;j<m->nv;j++){
            Vertex v=m->v[j];
            if(terrain_abs(z-v.z)<=span*1.25f/n && v.y>top){top=v.y;x=v.x;}
        }
        float w=big?8.f:2.9f;
        if(!big && top<.36f*m->height)top=.36f*m->height;
        if(x>=w)x=w-.15f;
        if(x<=-w)x=.15f-w;
        int p=vp(-w,-.53f,z);vp(x,top,z);vp(w,-.53f,z);
        if(i){
            vq(p-3,p-2,p+1,p,i&1?shade:lit);
            vq(p-2,p-1,p+2,p+1,shade);
        }
    }
}
/* Road-oriented tiles are placed once per lap and tested against every
   branch of the circuit. On a tight bend prefer the outside of the arc. */
static void district_site(Plot *p,float d,int tile,unsigned seed,float stride){
    if(inside_tunnel(d))return;
    float bend=road_heading(d+15)-road_heading(d-15);
    int side=bend>.38f?-1:bend<-.38f?1:((tile&1)?1:-1);
    int open=open_side(d);
    int k=LOCAL_TYPES+(int)((seed>>13)%DISTRICTS);
    float sx=.79f+((seed>>9)&7)*.042f;
    float sz=stride*(1.f/12.f);
    if(sz<.64f)sz=.64f;
    if(sz>1.65f)sz=1.65f;
    for(int pass=0;pass<4;pass++){
        float x=35.f+((seed>>21)&7)*1.58f+(pass>=2?13.f:0.f);
        int bank=(pass&1)?-side:side;
        if(bank==open)x+=16.f;
        V v=road_pt(d,bank*x,0);
        float radius=10.f*sx+10.f*sz;
        if(!clear_site(v,radius))continue;
        S3R_Transform t=S3R_TRANSFORM_IDENTITY;
        t.x=v.x;t.z=v.z;
        t.ry=road_heading(d)+(bank<0?3.14159265f:0);
        float section=d/track_length(course_id);
        float mass=.84f+.27f*rsin(section*18.85f+course_id);
        t.sx=sx;t.sz=sz;t.sy=mass*(.71f+((seed>>4)&7)*.084f);
        if(open==bank)t.sy*=.34f;
        if(course_id==LAGOON && bank<0){t.sy*=.53f;t.y=-.82f;}
        p->kind=k;p->matrix=t;count++;faces_on_lap+=model[k].nt;
        return;
    }
}
int vista_init(void){
    failed=count=faces_on_lap=0;
    budget=2450;
    for(int k=0;k<KINDS;k++){
        build=model+k;
        *build=(Mesh){.v=points[k],.f=elements[k],.color=pigment[k]};
        vertex_limit=VCAP;face_limit=FCAP;
        if(k<LOCAL_TYPES){
            vista_make(k);
            model[k+MID_LOD]=*build;
            vista_upgrade(k);
        }else build_district(k-LOCAL_TYPES,0);
        for(int v=0;v<build->nv;v++)
            if(build->v[v].y>build->height)build->height=build->v[v].y;
        bind_model(build);
        if(k>=LOCAL_TYPES){
            int j=k-LOCAL_TYPES;
            build=model+k+MID_LOD;
            *build=(Mesh){.v=terrain_v[j],.f=terrain_f[j],.color=terrain_c[j]};
            vertex_limit=192;face_limit=240;
            build_district(j,1);
        }
        bind_model(model+k+MID_LOD);
        build=model+k+FAR_LOD;
        *build=(Mesh){.v=points[k]+VCAP,.f=elements[k]+FCAP,.color=pigment[k]+FCAP};
        vertex_limit=LOW_V;face_limit=LOW_T;
        if(k>=LOCAL_TYPES)build_district(k-LOCAL_TYPES,2);
        else if(k<8)vista_far(k);
        else vista_make(k+LOCAL_TYPES);
        bind_model(build);
        if(landmark(k)||small_plot(k)){
            build=model+k+RIDGE_LOD;
            *build=(Mesh){.v=horizon_v[k],.f=horizon_f[k],.color=horizon_c[k]};
            vertex_limit=24;face_limit=32;
            silhouette(k);
            bind_model(build);
        }
        if(failed)return -1;
    }
    int length=track_length(course_id);
    nroad=(length+3)/4;
    if(nroad>SAMPLES)return -1;
    for(int i=0;i<nroad;i++){
        float d=i*(float)length/nroad;V a=road_pt(d,0,0);
        road[i].x=a.x;road[i].z=a.z;road[i].w=road_width(d);
    }
    static const int sites[THEMES]={525,518,513,530,514,523,518,522,520,530};
    int major=158;
    float previous[LOCAL_TYPES];
    for(int j=0;j<LOCAL_TYPES;j++)previous[j]=-100;
    slots=sites[course_id]+major;
    if(slots>PLOTS)return -1;
    spacing=length/(float)slots;
    for(int i=0;i<slots;i++){
        unsigned q=(i+course_id*179u)*2654435761u;q^=q>>16;
        float d=spacing*(i+.30f+.025f*((q>>7)&15));
        Plot *p=plots+i;p->kind=-1;
        int tile=(i*major)/slots;
        if(tile!=((i+1)*major)/slots){
            district_site(p,d,tile,q,length/(float)major);
            continue;
        }
        if(d<21 || d>length-21 || inside_tunnel(d-7) || inside_tunnel(d+7))continue;
        int sector=(int)(d*8/length)&7;
        int kind=district[course_id][sector][(q>>12)%6]-'0';
        int side=(i&1)?1:-1;
        int clear=open_side(d);
        if(side==clear && (q&3))side=-side;
        /* Rare focal objects never form a row of identical towers. */
        if((kind==1||kind==4||kind==5||kind==6||kind>=8) &&
           d-previous[kind]<(kind==5?38.f:73.f))kind=(q&8)?3:7;
        float bend=road_heading(d+8)-road_heading(d-8);
        if(side==clear && landmark(kind))kind=3;
        int middle=kind==1 || kind==5 || kind==9;
        int far=kind==2 || kind==6;
        if(side*bend>(far?.25f:middle?.38f:.56f))side=-side;
        float w=road_width(d);
        for(int pass=0;pass<3;pass++){
            float x=far?((side*bend>.135f?25.f:32.f)+((q>>20)&7)*1.56f):
                    middle?21.3f+((q>>18)&7)*1.45f:w+5.35f+((q>>15)&7)*1.03f;
            if(side==clear)x+=11.f;
            if(pass==2)x=w+4.2f;
            V origin=road_pt(d,side*x,0);
            float scale=.64f+((q>>11)&7)*.05f;
            if(clear_site(origin,scale*(far||middle?5.35f:2.1f))){
                S3R_Transform t=S3R_TRANSFORM_IDENTITY;
                t.x=origin.x;t.z=origin.z;
                t.ry=road_heading(d)+(side<0?3.14159265f:0)+((int)(q&15)-8)*.043f;
                t.sx=t.sz=scale;t.sy=.60f+((q>>4)&7)*.096f;
                if(side==clear)t.sy*=.64f;
                previous[kind]=d;
                p->kind=kind;p->matrix=t;
                count++;faces_on_lap+=model[kind].nt;break;
            }
            side=-side;
            if(pass==1){kind=(q&1)?3:7;far=middle=0;}
        }
    }
    return 0;
}
/* Cool down quickly on an expensive corner and bring back detail in
   smaller steps. A slow frame must not erase the whole skyline. */
void vista_budget(unsigned us){
    if(us>38000){
        budget-=us>41667?580:180;
        if(budget<1660)budget=1660;
    }else if(us<34700 && budget<VISTA_MAX_TRIANGLES){
        budget+=92;
        if(budget>VISTA_MAX_TRIANGLES)budget=VISTA_MAX_TRIANGLES;
    }
}
void vista_draw(float d,int vertices,int triangles){
    int first=(int)(d/spacing);
    int dir=race.backwards?-1:1;
    /* Leave headroom for the player and the pack during a busy start. */
    int room=6050-view.submitted;
    if(room<1660)room=1660;
    if(triangles>room)triangles=room;
    if(triangles>budget)triangles=budget;
    int reach=1+(int)(VISTA_REACH/spacing);
    /* Reserve each visible landmark's silhouette before spending spare
       triangles on the closest models. Each site is submitted only once. */
    typedef struct {uint16_t index,level;} Candidate;
    Candidate list[3+(VISTA_REACH*PLOTS)/1200];
    int n=0,base_t=0,base_v=0;
    /* On the short courses, silhouettes must survive a packed starting
       grid. Simplify distant profiles before dropping entire landmarks. */
    int packed=triangles<2150 && spacing<2.6f;
    float horizon=packed?85.f:135.f;
    float verge=packed?48.f:69.f;
    for(int j=-1;j<=reach;j++){
        int i=(first+j*dir+slots)%slots;
        const Plot *p=plots+i;
        int k=p->kind;
        if(k<0)continue;
        float dx=p->matrix.x-view.x,dz=p->matrix.z-view.z;
        float depth=dx*view.s+dz*view.c,side=dx*view.c-dz*view.s;
        if(side<0)side=-side;
        int skyline=landmark(k),big=k>=LOCAL_TYPES;
        if(depth<(big?-15.f:-6.f) || side>.77f*depth+(big?22.f:skyline?10.f:4.f))continue;
        if(!skyline && depth>(packed?90.f:114.f))continue;
        if(depth>160.f && (k==5 || (k==1 && spacing<3)))continue;
        float near=(skyline?42.f:25.f)+spacing*1.9f;
        near*=.6f+.44f*p->matrix.sx;
        if(big)near=62.f;
        int level=depth<near?NEAR_LOD:depth<near+(big?35.f:17.f)?MID_LOD:
                  ((skyline && depth>horizon)||(small_plot(k) && depth>verge))?RIDGE_LOD:FAR_LOD;
        list[n++]=(Candidate){i,level};
        const Mesh *low=model+k+(level==RIDGE_LOD?RIDGE_LOD:FAR_LOD);
        base_t+=low->nt;
        base_v+=low->nv;
    }
    for(int j=0;j<n && triangles>=12;j++){
        const Plot *p=plots+list[j].index;
        const Mesh *base=model+p->kind,*low=base+(list[j].level==RIDGE_LOD?RIDGE_LOD:FAR_LOD);
        base_t-=low->nt;base_v-=low->nv;
        const Mesh *m=base+list[j].level;
        if(m==base && (m->nt+base_t>triangles || m->nv+base_v>vertices))m=base+MID_LOD;
        if(m->nt+base_t>triangles || m->nv+base_v>vertices)m=low;
        if(m->nv>vertices || m->nt>triangles || view.n>=1160)continue;
        int before=view.n;
        if(s3r_model_submit(m->id,&p->matrix))break;
        if(before!=view.n){vertices-=m->nv;triangles-=m->nt;}
    }
}

/* Approximate a cast shadow by a soft ellipse on the road plane. The
   sun follows the panorama, including as the chase camera spins around.
   Intersect the ellipse with each scanline in metres, then test its
   pixels against the existing depth buffer so cars and walls stay lit. */
static void penumbra(uint16_t *pixels,Target *t,float x,float z,float sx,float sz,
                     float width,float reach,int strength){
    float a=width+reach;
    z+=reach*sz;x+=reach*sx;
    if(z+a<3.f || x-a>.77f*(z+a) || -x-a>.77f*(z+a))return;
    float f=S3R_FOCAL,up=view.up,down=view.forward,h=view.y;
    float back=z+a,front=z-a>1.f?z-a:1.f;
    int start=(int)(H*.5f+f*(h*up-back*down)/(back*up+h*down));
    int end=(int)(H*.5f+f*(h*up-front*down)/(front*up+h*down))+1;
    if(start<0)start=0;
    if(end>H)end=H;
    float zz=width*width*sx*sx+a*a*sz*sz;
    float slope=(a*a-width*width)*sx*sz/zz;
    float inv=zz/(a*a*width*width);
    for(int y=start;y<end;y++){
        float sy=(y+.5f-H*.5f)/f;
        float iz=(down+sy*up)/h;
        if(iz<=0)continue;
        float dy=(up-sy*down)/iz-z;
        float section=1.f-dy*dy/zz;
        if(section<=0)continue;
        float scale=f*iz,center=W*.5f+(x+slope*dy)*scale;
        int l=(int)(center-a*scale),r=(int)(center+a*scale)+1;
        if(l<0)l=0;
        if(r>W)r=W;
        if(l>=r)continue;
        uint16_t *depth=t->depth[y/24]+(y%24)*W;
        int lo=(int)(iz*28100)-3,hi=(int)(iz*33850)+3;
        /* Step a quadratic weight with integer additions in the inner loop. */
        float k=inv*strength*12288.f/(scale*scale),u=l+.5f-center;
        int value=(int)(section*strength*12288.f-k*u*u);
        int diff=(int)(-k*(2*u+1)),dd=(int)(-2*k-.5f);
        for(int col=l;col<r;col++,value+=diff,diff+=dd){
            if(value<8192 || depth[col]<lo || depth[col]>hi)continue;
            int shade=value>>13;
            if(shade>strength)shade=strength;
            uint16_t *dst=pixels+y*W+col;
            unsigned c=(*dst|((unsigned)*dst<<16))&0x07e0f81fu;
            c=((c*(32-shade))>>5)&0x07e0f81fu;
            *dst=(uint16_t)(c|(c>>16));
        }
    }
}
void vista_shadows(uint16_t *pixels,Target *t,float d){
    int night=course_id==NEON||course_id==AURORA||course_id==ORBIT;
    float angle=sun_column()*(6.28318531f/1024.f),x=-rsin(angle),z=-rcos(angle);
    float sx=x*view.c-z*view.s,sz=x*view.s+z*view.c;
    int first=(int)(d/spacing),dir=race.backwards?-1:1;
    int far=(int)(57.f/spacing)+1;
    static const float widths[]={1.86f,3.2f,3.7f,1.72f,1.19f,3.7f,3.95f,1.7f,1.5f,3.1f};
    for(int j=-(int)(18.f/spacing)-1;j<=far;j++){
        const Plot *p=plots+(first+j*dir+slots)%slots;
        int k=p->kind;
        if(k<0 || k>=LOCAL_TYPES)continue;
        float dx=p->matrix.x-view.x,dz=p->matrix.z-view.z;
        float depth=dx*view.s+dz*view.c;
        if(depth< -11 || depth>50)continue;
        float offset=dx*view.c-dz*view.s;
        float reach=model[k].height*p->matrix.sy*(night?.08f:.53f);
        int shade=night?5:9;
        if(depth>35)shade=(int)(shade*(50.f-depth)/15.f);
        if(shade)penumbra(pixels,t,offset,depth,sx,sz,widths[k]*p->matrix.sx,reach,shade);
    }
}
