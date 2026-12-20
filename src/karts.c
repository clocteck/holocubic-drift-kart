#include "kart.h"

/* Model space: +Z nose, +Y up. Keep immutable topology across frames,
   with separate meshes for inspection, racing and the three opponents. */
enum { COMET, MANTA, BADGER, VORTEX, MOCHI };
enum { BODY, SHADE, LIP, WHITE, TIRE, RUBBER, INK, STEEL, RED, GLASS, ICE, FIRE, GOLD,
       SHADOW, HELM, BAND, BRAKE, PEARL, ACCENT, VISOR, MATERIALS };
enum { LIGHT_STEPS=8, NC=MATERIALS*LIGHT_STEPS };
enum { FIXED, LEFT, RIGHT, HEAD, JET };
enum { SHOW, RACE_MESH, AI, FAR_MESH, DISTANT };
enum { LENS_RACE=24, LENS_SHOW=40 };
#define TAU 6.283185307f
#define NODES 11264
#define FACES 19456
#define MAX_PARTS 48
typedef struct {V p; unsigned bone;} Node;
typedef struct {float x,z,dx,dz;} Footprint;
typedef struct {
    int start,faces,nv,nt,body_v,body_t;
    int parts;
    uint16_t lens[2];
    uint16_t cut_v[MAX_PARTS],cut_t[MAX_PARTS];
    Footprint span[MAX_PARTS];
} Model;
static Model models[11];
static Node store[NODES],*nodes;
static Face indices[FACES],*local_faces;
/* The showroom has a bitmap backdrop, so it owns the unused beginning
   of the static vertex arena until circuit_init. The transformed car at
   the end never overlaps this source. Only the race cars persist. */
typedef struct {Node v[SHOW_V]; Face f[SHOW_T];} StudioMesh;
_Static_assert(sizeof(StudioMesh)<=(MAX_VERTS-SHOW_V)*sizeof(Vertex),"studio source overlaps draw buffer");
_Static_assert(_Alignof(StudioMesh)<=_Alignof(Vertex),"studio alignment");
static StudioMesh *studio(void){return (StudioMesh *)(void *)verts;}
static Node *mesh_nodes(const Model *m){return m==models?studio()->v:store+m->start;}
static Face *mesh_faces(const Model *m){return m==models?studio()->f:indices+m->faces;}
static uint16_t paint[4][NC];
static int nv,nt,level,prev_lod[4],cached_lod[4],style,selected,finish;
static int node_limit,face_limit,overflow,brake_lit;
static unsigned bone;
static const char *const names[]={"COMET","MANTA","BADGER","VORTEX","MOCHI"};
static const char *const paints[]={"BLAZE","CHERRY","SOLAR","LIME","MINT","AZURE","VIOLET","BLOSSOM","PEARL","GRAPHITE"};
/* Albedo, side, lit shoulder, specular line, contrasting trim. */
static const unsigned colors[10][5]={
    {0xff6619,0xb52e0c,0xff9d26,0xffda85,0x49f7fa},
    {0xf42442,0x870927,0xff5266,0xffb29d,0xffd43d},
    {0xffcf18,0xb86a09,0xffe34c,0xfff6aa,0x18cef8},
    {0x9ede18,0x3f8108,0xbfff4e,0xebffa8,0xff6a37},
    {0x0edeb7,0x007574,0x55ffd3,0xcbfff0,0xffdf46},
    {0x1675ff,0x182fa0,0x3eacff,0x99e2ff,0xffdb2c},
    {0x9650ff,0x4b1eb0,0xc285ff,0xf6befd,0x26ffca},
    {0xff62a8,0xb21d66,0xff95cf,0xffdaea,0x53ffda},
    {0xf0f5ff,0x818ea9,0xf9fcff,0xffffff,0xff435c},
    {0x354358,0x121928,0x556984,0x92a9cc,0xffb11a}
};
unsigned kart_color(int p){return colors[(unsigned)p%10][0];}
const char *kart_name(int i){return names[(unsigned)i%5];}
const char *paint_name(int i){return paints[(unsigned)i%10];}
void kart_config(int car,int p){selected=(unsigned)car%5;finish=(unsigned)p%10;}
static uint16_t rgb(unsigned v){return ((v>>8)&0xf800)|((v>>5)&0x7e0)|((v>>3)&31);}
static int node(float x,float y,float z){
    if(nv>=node_limit){overflow=1;return 0;}
    nodes[nv]=(Node){pt(x,y,z),bone};return nv++;
}
static void facet(int a,int b,int c,int m){
    if(nt>=face_limit){overflow=1;return;}
    local_faces[nt++]=(Face){a,b,c,m};
}
static void panel(int a,int b,int c,int d,int m){
    facet(a,b,c,m);facet(a,c,d,m);
}
/* A pair of X/Y sections supports tapered bodywork and swept aero foils. */
static void sweep(float x,float y,float z,float w,float h,
                  float X,float Y,float Z,float B,float Ht,int top,int side){
    int a=nv;
    for(int i=0;i<4;i++)node(x+(i&1?w:-w),y+(i&2?h:-h),z);
    for(int i=0;i<4;i++)node(X+(i&1?B:-B),Y+(i&2?Ht:-Ht),Z);
    panel(a,a+1,a+3,a+2,side);panel(a+4,a+6,a+7,a+5,side);
    panel(a,a+2,a+6,a+4,side);panel(a+1,a+5,a+7,a+3,side);
    panel(a+2,a+3,a+7,a+6,top);panel(a,a+4,a+5,a+1,INK);
}
static void block(float x,float y,float z,float w,float h,float l,int top,int side){
    sweep(x,y,z-l,w,h,x,y,z+l,w,h,top,side);
}
/* Longitudinal profile = z, half-width, sill, shoulder, roof. Subsample the
   body spline independently of the wheel rings. The section crowns the hood
   between a narrow shoulder highlight and a recessed lower chine. */
typedef struct {float z,w,b,m,t;} Section;
static float curve4(float a,float b,float c,float d,float u){
    return b+.5f*u*(c-a+u*(2*a-5*b+4*c-d+u*(3*(b-c)+d-a)));
}
static void shell(float x,const Section *shape,int count){
    static const float width[6]={.80f,.96f,1.f,.97f,.855f,.61f};
    static const float rise[6]={0,.47f,1,.42f,.82f,1};
    static const int profile[3][6]={{0,1,2,3,4,5},{0,2,4,5},{0,2,5}};
    static const int enamel[]={BAND,SHADE,BODY,LIP,PEARL};
    int pod=x!=0,low=level>=AI;
    int smooth=level==SHOW&&!pod;
    int half=low?3:pod?4:smooth?11:6,ring=half*2;
    int steps=low?(level==AI?2:1):pod?(level==SHOW?6:2):level==SHOW?6:3;
    int first=nv,intervals=(count-1)*steps;
    for(int i=0;i<=intervals;i++){
        int k=i==intervals?count-2:i/steps;
        float u=(float)(i-k*steps)/steps;
        Section a=shape[k?k-1:0],b=shape[k],c=shape[k+1],d=shape[k+2<count?k+2:count-1];
        float z=b.z+(c.z-b.z)*u;
        float w=curve4(a.w,b.w,c.w,d.w,u),bottom=curve4(a.b,b.b,c.b,d.b,u);
        float mid=curve4(a.m,b.m,c.m,d.m,u),roof=curve4(a.t,b.t,c.t,d.t,u);
        int base=nv;
        for(int j=0;j<half;j++){
            int e=profile[low?2:pod?1:0][smooth?j/2:j];
            float y=e<=2?bottom+rise[e]*(mid-bottom):mid+rise[e]*(roof-mid);
            float lateral=width[e];
            if(smooth && (j&1)){
                /* Rounded sill, shoulder, crease, and bonnet crown. */
                static const float shoulder[]={.897f,.991f,.994f,.919f,.753f};
                static const float height[]={.187f,.745f,.236f,.683f,.935f};
                lateral=shoulder[e];
                y=e<2?bottom+height[e]*(mid-bottom):mid+height[e]*(roof-mid);
            }
            node(x-w*lateral,y,z);node(x+w*lateral,y,z);
        }
        if(!i)continue;
        for(int side=0;side<2;side++)for(int j=0;j<half-1;j++){
            int q=base+2*j+side;
            int mat=low?(j?LIP:SHADE):enamel[profile[pod][smooth?j/2:j]];
            if(smooth && j==9)mat=BODY;
            if(smooth && j==7)mat=PEARL;
            if(side && mat==PEARL)mat=LIP;
            panel(q-ring,q+2-ring,q+2,q,mat);
        }
        panel(base-ring,base+1-ring,base+1,base,INK);
        int t=base+ring-2;panel(t-ring,t+1-ring,t+1,t,BODY);
    }
    for(int i=0;i<2;i++)for(int j=0;j<half-1;j++){
        int q=first+i*ring*intervals+2*j;
        panel(q,q+1,q+3,q+2,j<half/2?SHADE:BODY);
    }
}
/* Three-dimensional diagonal axle links and articulated sleeves. */
static void strut(V a,V b,float radius,int n,int mat,int lit){
    V v=pt(b.x-a.x,b.y-a.y,b.z-a.z);
    float len2=v.x*v.x+v.y*v.y+v.z*v.z;
    union {float f;uint32_t u;} inv={len2};
    inv.u=0x5f3759dfu-(inv.u>>1);
    float f=inv.f*(1.5f-.5f*len2*inv.f*inv.f);
    v=pt(v.x*f,v.y*f,v.z*f);
    V r=(v.y<-.75f||v.y>.75f)?pt(0,-v.z,v.y):pt(v.z,0,-v.x);
    V q=pt(v.y*r.z-v.z*r.y,v.z*r.x-v.x*r.z,v.x*r.y-v.y*r.x);
    int start=nv;
    for(int i=0;i<n;i++){
        float angle=i*TAU/n,t=rsin(angle)*radius,h=rcos(angle)*radius;
        V p=pt(t*r.x+h*q.x,t*r.y+h*q.y,t*r.z+h*q.z);
        node(a.x+p.x,a.y+p.y,a.z+p.z);node(b.x+p.x,b.y+p.y,b.z+p.z);
    }
    int root=node(a.x,a.y,a.z),tip=node(b.x,b.y,b.z);
    for(int i=0;i<n;i++){
        int a0=start+2*i,b0=start+2*((i+1)%n);
        panel(a0,b0,b0+1,a0+1,i<n/4?lit:mat);
        facet(root,a0,b0,mat);facet(tip,b0+1,a0+1,lit);
    }
}
static float axle(int model){return model==BADGER?.84f:.77f;}
static float front_z(void){return style==MOCHI?.68f:.82f;}
static float rear_z(int model){return model==MOCHI?-.70f:-.79f;}
V kart_rear_contact(void){return pt(axle(selected),0,rear_z(selected));}
/* From axle boss to tire shoulder, radiused sidewall, inset barrel and
   brake rotor. Each LOD samples that same silhouette at its own stations. */
static void wheel(int s,int front){
    static const float span[]={-1,-.96f,-.82f,-.56f,.54f,.79f,.94f,1.0f,1.017f,1.06f,1.014f,.84f,.866f};
    static const float radius[]={.65f,.86f,.969f,1.f,1.f,.976f,.91f,.81f,.67f,.64f,.57f,.536f,.235f};
    static const unsigned char samples[4][13]={
        {0,1,2,3,4,5,6,7,8,9,10,11,12},{0,1,3,4,6,8,9,10,12},{1,3,4,7,9,12},{1,3,5,8}};
    static const int tones[]={INK,TIRE,RUBBER,TIRE,RUBBER,TIRE,RUBBER,TIRE,STEEL,ACCENT,BAND,GLASS};
    int n=level==SHOW?64:level==RACE_MESH?28:level==AI?16:12;
    int layers=level==SHOW?13:level==RACE_MESH?9:level==AI?6:4;
    float r=style==BADGER?.398f:style==MOCHI?.304f:front?.30f:.346f;
    float z=front?front_z():rear_z(style),x=axle(style),w=style==BADGER?.214f:front?.145f:.188f;
    bone=front?(s<0?LEFT:RIGHT):FIXED;
    int start=nv;
    for(int k=0;k<layers;k++){
        int j=samples[level][k];
        for(int i=0;i<n;i++){
            float a=(i+(j==4?.27f:0.f))*TAU/n;
            float R=r*radius[j];
            if(style==BADGER && j>=2 && j<=5 && (i&3)<2)R*=.94f;
            node(s*(x+w*span[j]),r+rcos(a)*R,z+rsin(a)*R);
        }
    }
    int cap=node(s*(x-w*.83f),r,z),hub=node(s*(x+1.094f*w),r,z);
    for(int i=0;i<n;i++){
        int a=start+i,b=start+(i+1)%n;
        facet(cap,a,b,INK);
        for(int k=0;k<layers-1;k++,a+=n,b+=n){
            int j=samples[level][k],color=tones[j];
            if(j==3||j==5)color=(i&1)?TIRE:RUBBER;
            if(j==8)color=style==MOCHI?WHITE:ACCENT;
            if(j==10 && level==RACE_MESH)color=i%4==0?STEEL:GLASS;
            panel(a,b,b+n,a+n,color);
        }
        facet(hub,a,b,level>=AI?(i%3?TIRE:STEEL):i&1?STEEL:WHITE);
    }
    if(level<AI){
        /* Six swept metal blades. Roots are recessed in the hub and the
           outer ends meet the lip instead of lying on the rotor face. */
        for(int j=0;j<6;j++){
            int a=nv;
            for(int i=0;i<8;i++){
                float angle=j*TAU/6+(i&4?.16f:0.f)+(i&2?.13f:-.13f);
                float R=r*(i&4?.573f:.126f);
                float side=(i&4?1.024f:1.058f)+(i&1?.05f:-.05f);
                node(s*(x+w*side),r+rcos(angle)*R,z+rsin(angle)*R);
            }
            panel(a,a+1,a+3,a+2,STEEL);panel(a+4,a+6,a+7,a+5,GLASS);
            panel(a,a+2,a+6,a+4,INK);panel(a+1,a+5,a+7,a+3,j&1?STEEL:WHITE);
            panel(a+2,a+3,a+7,a+6,GLASS);panel(a,a+4,a+5,a+1,BAND);
        }
    }
    if(level<AI){
        /* A raised two-tone centre lock covers the roots of the spokes.
           It steers with the axle rather than with the static body. */
        int segments=level==SHOW?16:8,first=nv;
        for(int k=0;k<2;k++)for(int j=0;j<segments;j++){
            float u=(j+.5f)*TAU/segments,R=r*(k?.116f:.197f);
            node(s*(x+w*(k?1.193f:1.023f)),r+rcos(u)*R,z+rsin(u)*R);
        }
        int pin=node(s*(x+w*1.232f),r,z);
        for(int j=0;j<segments;j++){
            int a=first+j,b=first+(j+1)%segments;
            panel(a,b,b+segments,a+segments,j<segments/2?BAND:GLASS);
            facet(pin,a+segments,b+segments,style==BADGER?GOLD:ACCENT);
        }
    }
    bone=FIXED;
}
static void helmet(void){
    static const float height[]={.90f,.968f,1.02f,1.075f,1.122f,1.165f,1.254f,1.349f,1.402f,1.445f,1.519f,1.581f,1.615f};
    static const float radius[]={.272f,.338f,.378f,.401f,.418f,.431f,.437f,.427f,.414f,.394f,.329f,.227f,.128f};
    static const unsigned char profile[4][13]={{0,1,2,3,4,5,6,7,8,9,10,11,12},
        {0,2,3,5,6,8,10,11},{0,3,5,8,10},{1,5,9}};
    int n=level==SHOW?56:level==RACE_MESH?32:level==AI?18:14;
    int layers=level==SHOW?13:level==RACE_MESH?8:level==AI?5:3;
    bone=HEAD;
    int start=nv;
    for(int k=0;k<layers;k++)for(int j=0;j<n;j++){
        int t=profile[level][k];float a=(j-.5f)*TAU/n;
        float f=-rcos(a);
        float lens=(f>0&&t>=5&&t<=7)?1.11f:1.f;
        node(radius[t]*rsin(a),height[t],-.11f+radius[t]*f*lens);
    }
    int crown=node(0,1.63f,-.11f),base=node(0,.90f,-.11f);
    for(int j=0;j<n;j++){
        int a=start+j,b=start+(j+1)%n;
        facet(base,a,b,INK);
        for(int k=0;k<layers-1;k++,a+=n,b+=n){
            int t=profile[level][k],m=t<2?BAND:t==3?WHITE:HELM;
            if(t>=5 && t<=7 && j>=n/4 && j<=3*n/4){
                int u=j-n/4;
                m=u==1?VISOR:u==2?GLASS:t==7?BAND:INK;
                if(t>=6 && u==2)m=ICE;
            }else if(t>=4){
                int stripe=j<n/2?j:n-j;
                if(stripe==0 || j==n/2)m=WHITE;
                else if(stripe==1 || stripe==2)m=SHADE;
                else if(t==6||t==7)m=BODY;
            }
            panel(a,b,b+n,a+n,m);
        }
        facet(crown,a,b,j==0||j==n/2?WHITE:HELM);
    }
    if(level<AI){
        int seg=level==SHOW?20:10;
        for(int s=-1;s<=1;s+=2){
            int a=nv;
            for(int k=0;k<2;k++)for(int i=0;i<seg;i++){
                float u=i*TAU/seg,r=k?.066f:.095f;
                node(s*(k?.465f:.426f),1.238f+r*rsin(u),-.105f+r*rcos(u));
            }
            int disk=node(.467f*s,1.238f,-.105f);
            for(int i=0;i<seg;i++){
                int x=a+i,y=a+(i+1)%seg;
                panel(x,y,y+seg,x+seg,i<seg/2?WHITE:STEEL);
                facet(x+seg,y+seg,disk,BAND);
            }
        }
    }
    if(level==SHOW)block(0,1.467f,-.447f,.253f,.023f,.051f,WHITE,BAND);
    bone=FIXED;
}
/* Radial instrument faces, headlamps, turbine lips and a separate inset. */
static void bezel(float x,float y,float z,float r,int front,int rim,int core,int n){
    int start=nv;
    for(int k=0;k<2;k++)for(int j=0;j<n;j++){
        float a=j*TAU/n,R=k?r*.74f:r;
        node(x+R*rsin(a),y+R*rcos(a),z+k*front*.024f);
    }
    int center=node(x,y,z+front*.028f);
    for(int j=0;j<n;j++){
        int a=start+j,b=start+(j+1)%n;
        panel(a,b,b+n,a+n,j==0||j==n-1?WHITE:rim);
        facet(center,a+n,b+n,core);
    }
}
static void lamp(float x,float y,float z,float r,int front,int rim,int core){
    bezel(x,y,z,r,front,rim,core,level==SHOW?32:12);
}
static void tip(float x,float z){
    int a=nv;
    for(int i=0;i<6;i++)node(x+.094f*rsin(i*TAU/6),.347f+.094f*rcos(i*TAU/6),z);
    bone=JET;int end=node(x,.347f,-2.26f);bone=FIXED;
    for(int i=0;i<6;i++)facet(a+i,a+(i+1)%6,end,i==0||i==5?WHITE:i==1||i==4?ICE:FIRE);
}
/* Curved outer arches and their pinstriped rims. */
static void arch(int s,int front){
    float z=front?front_z():rear_z(style),r=style==MOCHI?.356f:.405f;
    int n=level==SHOW?24:style==MOCHI?16:14;
    static const float section[]={.513f,.542f,.606f,.916f,.976f,1.011f};
    static const float inset[]={.075f,.024f,0,.004f,.031f,.094f};
    static const int mats[]={SHADE,LIP,BODY,PEARL,SHADE};
    for(int i=0;i<=n;i++){
        float a=-1.18f+2.36f*i/n;
        for(int j=0;j<6;j++){
            float R=r-inset[j];
            node(s*section[j],.32f+rcos(a)*R,z+rsin(a)*R);
        }
        if(i)for(int j=0;j<5;j++){
            int q=nv-12+j;
            panel(q,q+1,q+7,q+6,j==2 && i<n/4?SHADE:mats[j]);
        }
    }
}
static void chassis(void){
    static const Section comet[]={
        {-1.12f,.47f,.18f,.45f,.55f},{-.36f,.54f,.17f,.52f,.68f},
        {.39f,.42f,.16f,.49f,.62f},{1.27f,.192f,.18f,.30f,.394f}};
    static const Section manta[]={
        {-1.22f,.76f,.185f,.421f,.585f},{-.8f,.82f,.18f,.622f,.78f},
        {.2f,.64f,.138f,.55f,.68f},{.8f,.76f,.125f,.451f,.60f},
        {1.34f,.443f,.134f,.256f,.325f}};
    static const Section badger[]={
        {-1.14f,.643f,.285f,.563f,.64f},{-.518f,.644f,.26f,.658f,.761f},
        {.55f,.511f,.248f,.619f,.744f},{1.131f,.524f,.278f,.598f,.698f}};
    static const Section vortex[]={
        {-1.20f,.34f,.199f,.53f,.62f},{-.28f,.484f,.173f,.513f,.718f},
        {.47f,.351f,.155f,.481f,.635f},{1.378f,.069f,.211f,.28f,.364f}};
    static const Section mochi[]={
        {-1.087f,.35f,.22f,.398f,.51f},{-.926f,.63f,.18f,.581f,.675f},
        {-.61f,.695f,.158f,.573f,.728f},{.52f,.661f,.141f,.568f,.70f},
        {.948f,.594f,.169f,.505f,.632f},{1.109f,.382f,.26f,.462f,.533f}};
    if(style==COMET)shell(0,comet,4);
    if(style==MANTA)shell(0,manta,5);
    if(style==BADGER)shell(0,badger,4);
    if(style==VORTEX)shell(0,vortex,4);
    if(style==MOCHI)shell(0,mochi,6);
    /* Short wheelbase, rear transaxle, cockpit and steering yoke. */
    block(0,style==BADGER?.34f:.215f,0,.575f,.066f,.98f,BAND,INK);
    block(0,.78f,-.31f,.345f,.214f,.161f,BAND,INK);
    block(0,.815f,-.02f,.29f,.146f,.246f,BODY,BAND);
    block(0,.849f,.338f,.245f,.044f,.046f,STEEL,INK);
    block(0,.271f,-1.131f,.578f,.093f,.114f,STEEL,TIRE);
    if(style==COMET){
        /* Two-plane wing and narrow striped snout. */
        sweep(0,.967f,-1.232f,.861f,.037f,0,.848f,-.941f,.753f,.036f,LIP,SHADE);
        block(0,.86f,-1.072f,.751f,.031f,.114f,BAND,BODY);
        sweep(0,.641f,.371f,.099f,.012f,0,.412f,1.269f,.055f,.013f,WHITE,WHITE);
        block(0,.215f,1.236f,.869f,.047f,.129f,BODY,INK);
        block(0,.553f,-1.134f,.257f,.051f,.038f,RED,BRAKE);
        if(level==SHOW)for(int j=-2;j<=2;j++)block(.080f*j,.677f,-.707f,.018f,.051f,.17f,STEEL,GLASS);
    }else if(style==MANTA){
        /* Low cantilever tail and continuous LED bar. */
        block(0,.472f,-1.241f,.706f,.091f,.039f,GLASS,INK);
        block(0,.494f,-1.292f,.65f,.028f,.013f,WHITE,RED);
        block(0,.302f,1.337f,.467f,.042f,.038f,GLASS,INK);
        block(0,.335f,1.383f,.394f,.017f,.011f,ICE,ICE);
        sweep(0,.691f,.201f,.180f,.008f,0,.616f,.8f,.063f,.009f,BAND,INK);
    }else if(style==BADGER){
        /* Overhead light rack, radiator, bull bars and winch. */
        block(0,1.245f,-.658f,.548f,.055f,.069f,BAND,INK);
        block(0,.465f,1.142f,.422f,.138f,.041f,STEEL,INK);
        block(0,.289f,1.21f,.721f,.082f,.076f,STEEL,BAND);
        block(0,.481f,-1.157f,.581f,.121f,.061f,TIRE,INK);
        for(int i=-1;i<=1;i++)block(.151f*i,.481f,-1.233f,.046f,.11f,.028f,ACCENT,ACCENT);
        if(level==SHOW){
            for(int i=-2;i<=2;i++)block(.096f*i,.496f,1.19f,.023f,.099f,.016f,RUBBER,STEEL);
            block(0,.72f,.906f,.215f,.056f,.116f,BAND,GLASS);
        }
    }else if(style==VORTEX){
        /* Swept central spine and splitter. */
        sweep(0,.64f,.429f,.087f,.025f,0,.374f,1.359f,.038f,.019f,ACCENT,PEARL);
        sweep(0,.187f,.703f,.594f,.036f,0,.187f,1.307f,.257f,.026f,GLASS,BAND);
        sweep(0,.855f,-1.356f,.206f,.054f,0,.769f,-.653f,.273f,.073f,BODY,SHADE);
        block(0,.591f,-1.209f,.253f,.06f,.037f,RED,BRAKE);
    }else{
        /* Ivory bumpers, cooling grille and twin rally stripes. */
        block(0,.297f,1.102f,.655f,.048f,.061f,WHITE,STEEL);
        block(0,.274f,-1.113f,.646f,.041f,.064f,WHITE,STEEL);
        block(0,.421f,1.125f,.235f,.079f,.017f,STEEL,INK);
        block(0,.433f,-1.097f,.21f,.071f,.024f,GOLD,GOLD);
        if(level==SHOW)for(int i=-1;i<=1;i++)block(0,.422f+i*.046f,1.153f,.212f,.01f,.012f,STEEL,STEEL);
    }
}
static void fairing(int s){
    if(style==COMET){
        sweep(s*.514f,.333f,-.563f,.042f,.106f,s*.62f,.378f,.362f,.19f,.178f,LIP,BODY);
        block(s*.388f,.709f,-1.047f,.031f,.205f,.083f,STEEL,INK);
        sweep(s*.849f,.95f,-1.274f,.029f,.151f,s*.849f,.869f,-.91f,.029f,.053f,ACCENT,BODY);
        block(s*.804f,.304f,1.238f,.048f,.127f,.129f,ACCENT,SHADE);
        block(s*.464f,.513f,-1.125f,.093f,.062f,.045f,RED,RED);
        if(level==SHOW){
            block(s*.668f,.267f,1.297f,.084f,.033f,.054f,WHITE,ICE);
            sweep(s*.299f,.378f,1.073f,.037f,.029f,s*.691f,.305f,1.272f,.046f,.025f,LIP,BODY);
            sweep(s*.825f,.971f,-1.253f,.012f,.067f,s*.825f,.924f,-1.12f,.012f,.056f,WHITE,WHITE);
            for(int i=0;i<3;i++)block(s*.699f,.507f,.25f-i*.109f,.058f,.025f,.022f,GLASS,INK);
        }
    }else if(style==MANTA){
        arch(s,0);arch(s,1);
        sweep(s*.818f,.421f,-.562f,.145f,.194f,s*.743f,.312f,.575f,.129f,.151f,BODY,SHADE);
        sweep(s*.966f,.337f,-.554f,.018f,.043f,s*.87f,.225f,.555f,.014f,.025f,ICE,ICE);
        sweep(s*.896f,.803f,-1.32f,.214f,.035f,s*.599f,.731f,-.541f,.154f,.051f,LIP,BODY);
        sweep(s*.78f,.573f,.84f,.149f,.04f,s*.51f,.331f,1.283f,.126f,.026f,ICE,WHITE);
        sweep(s*.301f,.806f,-.86f,.072f,.015f,s*.446f,.618f,-1.198f,.032f,.022f,GLASS,BAND);
        if(level==SHOW){
            sweep(s*.388f,.641f,.716f,.062f,.016f,s*.281f,.412f,1.194f,.032f,.011f,WHITE,ICE);
            for(int i=0;i<3;i++)block(s*.604f,.337f,-1.226f+i*.044f,.063f,.034f,.013f,GLASS,TIRE);
        }
    }else if(style==BADGER){
        sweep(s*.486f,1.228f,-.668f,.045f,.05f,s*.525f,.69f,-.341f,.051f,.063f,STEEL,BAND);
        sweep(s*.518f,.674f,-1.083f,.04f,.057f,s*.486f,1.214f,-.671f,.043f,.05f,STEEL,BAND);
        block(s*.717f,.348f,0,.107f,.086f,.364f,STEEL,TIRE);
        block(s*.466f,.509f,-1.233f,.073f,.088f,.027f,BRAKE,RED);
        lamp(s*.39f,.643f,1.16f,.132f,1,STEEL,GOLD);
        if(level==SHOW){
            for(int j=0;j<2;j++)lamp(s*(.196f+.195f*j),1.292f,-.585f,.086f,1,STEEL,WHITE);
            for(int j=0;j<2;j++)sweep(s*.83f,.853f,(j?front_z():rear_z(style))-.32f,.218f,.043f,
                 s*.83f,.882f,(j?front_z():rear_z(style))+.318f,.175f,.04f,LIP,SHADE);
        }
    }else if(style==VORTEX){
        static const Section pod[]={{-1.34f,.239f,.41f,.741f,.89f},{-.68f,.311f,.336f,.764f,.95f},
            {.317f,.207f,.278f,.539f,.644f},{1.089f,.045f,.295f,.346f,.398f}};
        shell(.605f*s,pod,4);
        sweep(s*.917f,1.104f,-1.376f,.033f,.309f,s*.716f,.724f,-.277f,.028f,.108f,PEARL,BODY);
        sweep(s*.916f,1.348f,-1.386f,.041f,.069f,s*.824f,1.091f,-.903f,.044f,.021f,ACCENT,ACCENT);
        lamp(.614f*s,.652f,-1.38f,.234f,-1,GLASS,ICE);
        if(level==SHOW){
            sweep(.56f*s,.662f,.323f,.056f,.017f,.626f*s,.441f,.947f,.029f,.013f,WHITE,ICE);
            lamp(.614f*s,.652f,-1.426f,.123f,-1,FIRE,WHITE);
            for(int i=0;i<3;i++)block(s*.892f,.679f,-.591f+i*.141f,.034f,.109f,.034f,STEEL,BAND);
        }
    }else{
        arch(s,0);arch(s,1);
        block(s*.781f,.349f,-.005f,.127f,.099f,.449f,LIP,SHADE);
        sweep(.123f*s,.713f,.478f,.046f,.01f,.123f*s,.642f,.949f,.046f,.012f,WHITE,WHITE);
        sweep(.123f*s,.691f,-.926f,.046f,.01f,.123f*s,.742f,-.603f,.046f,.012f,WHITE,WHITE);
        lamp(.439f*s,.517f,1.069f,.145f,1,WHITE,GOLD);
        lamp(.474f*s,.495f,-1.035f,.101f,-1,STEEL,RED);
        if(level==SHOW){
            block(.826f*s,.58f,.151f,.091f,.097f,.183f,WHITE,WHITE);
            lamp(.242f*s,.492f,1.117f,.047f,1,GLASS,ICE);
        }
    }
}
/* Opponents retain the characteristic silhouette and brake lights. */
static void opponent(void){
    /* Slim versions still carry the line's silhouette at a 10-pixel width. */
    static const Section bodies[5][4]={
        {{-1.12f,.49f,.18f,.45f,.55f},{-.36f,.54f,.17f,.52f,.68f},{.39f,.42f,.16f,.49f,.62f},{1.27f,.192f,.18f,.30f,.394f}},
        {{-1.22f,.76f,.185f,.421f,.585f},{-.8f,.82f,.18f,.622f,.78f},{.2f,.64f,.138f,.55f,.68f},{1.34f,.443f,.134f,.256f,.325f}},
        {{-1.14f,.643f,.285f,.563f,.64f},{-.518f,.644f,.26f,.658f,.761f},{.55f,.511f,.248f,.619f,.744f},{1.131f,.524f,.278f,.598f,.698f}},
        {{-1.20f,.34f,.199f,.53f,.62f},{-.28f,.484f,.173f,.513f,.718f},{.47f,.351f,.155f,.481f,.635f},{1.378f,.069f,.211f,.28f,.364f}},
        {{-1.087f,.39f,.22f,.398f,.51f},{-.61f,.695f,.158f,.573f,.728f},{.52f,.661f,.141f,.568f,.70f},{1.109f,.382f,.26f,.462f,.533f}}
    };
    shell(0,bodies[style],4);
    block(0,.796f,-.06f,.32f,.235f,.324f,BODY,BAND);
    if(style==COMET)block(0,.903f,-1.015f,.823f,.075f,.15f,LIP,BODY);
    if(style==BADGER)block(0,1.221f,-.67f,.544f,.064f,.071f,STEEL,BAND);
    if(style==MANTA)block(0,.698f,-.93f,.912f,.057f,.255f,LIP,BODY);
    /* Rear-facing triangular motif embossed on the seat back. */
    int badge=nv;
    node(-.15f,.895f,-.390f);node(.15f,.895f,-.390f);node(0,.763f,-.390f);
    facet(badge,badge+1,badge+2,ACCENT);
    for(int s=-1;s<=1;s+=2){
        if(style==VORTEX)sweep(.87f*s,.991f,-1.29f,.087f,.33f,.57f*s,.413f,.455f,.208f,.18f,LIP,BODY);
        if(style==MOCHI)block(.693f*s,.544f,-.15f,.177f,.113f,.826f,LIP,BODY);
        sweep(.53f*s,.361f,-.405f,.167f,.103f,.63f*s,.366f,.397f,.162f,.149f,LIP,BODY);
        if(style==VORTEX||style==MOCHI){
            float x=style==VORTEX?.82f:.63f,y=style==VORTEX?.956f:.538f;
            float z=style==VORTEX?-1.296f:-.983f;
            int a=nv;
            for(int j=0;j<9;j++){
                float u=j*TAU/9;node(x*s+.112f*rsin(u),y+.112f*rcos(u),z);
            }
            int hub=node(x*s,y,z-.044f);
            for(int j=0;j<9;j++)facet(hub,a+j,a+(j+1)%9,style==VORTEX?ICE:RED);
        }
        if(level==AI){
            block(.481f*s,.519f,-1.162f,.117f,.06f,.076f,RED,RED);
            block(.431f*s,.622f,-.835f,.044f,style==BADGER?.596f:.269f,.047f,STEEL,BAND);
        }
    }
    if(level==AI){
        block(0,.247f,-1.13f,.608f,.079f,.087f,GLASS,BAND);
        block(0,.191f,1.128f,.677f,.045f,.123f,BODY,BAND);
    }
}
static void nozzle(int s){
    /* Outer cone, rolled titanium lip and a recessed dark throat. */
    static const float radius[]={.115f,.153f,.151f,.139f,.108f,.097f,.083f};
    static const float rear[]={-1.05f,-1.185f,-1.259f,-1.323f,-1.327f,-1.311f,-1.239f};
    static const int fast[]={0,1,3,4,6};
    int n=level==SHOW?40:20,layers=level==SHOW?7:5,start=nv;
    for(int k=0;k<layers;k++)for(int i=0;i<n;i++){
        int j=level==SHOW?k:fast[k];
        float a=i*TAU/n;
        node(.312f*s+radius[j]*rsin(a),.347f+radius[j]*rcos(a),rear[j]);
    }
    int end=node(.312f*s,.347f,-1.206f);
    for(int i=0;i<n;i++){
        int a=start+i,b=start+(i+1)%n;
        for(int k=0;k<layers-1;k++,a+=n,b+=n){
            int j=level==SHOW?k:fast[k];
            int metal=j==3?(i<n/4||i>=3*n/4?WHITE:STEEL):j==2?FIRE:j>=4?BAND:j?GLASS:TIRE;
            panel(a,b,b+n,a+n,metal);
        }
        facet(a,b,end,INK);
    }
}
/* From the recess in the rear fascia out to the domed red lens. */
static void tail_lamp(Model *m,int s){
    static const struct {float x,y,z,w,h,rake;} rear[]={
        {.475f,.658f,-1.218f,.179f,.063f,.024f},
        {.497f,.607f,-1.292f,.211f,.048f,.054f},
        {.435f,.668f,-1.217f,.131f,.067f,.006f},
        {.171f,.693f,-1.289f,.128f,.044f,.051f},
        {.354f,.619f,-1.048f,.113f,.064f,.013f}
    };
    static const float radius[]={.89f,1,.89f,.69f},offset[]={.202f,.048f,.012f,0};
    int n=level==SHOW?LENS_SHOW:LENS_RACE,root=nv;
    for(int k=0;k<4;k++)for(int j=0;j<n;j++){
        float u=j*TAU/n,rx=rsin(u)*radius[k],ry=rcos(u)*radius[k];
        node(s*(rear[style].x+rear[style].w*rx),
             rear[style].y+rear[style].h*ry+rear[style].rake*rx,
             rear[style].z+offset[k]+.026f*rx*rx);
    }
    for(int k=0;k<3;k++)for(int j=0;j<n;j++){
        int a=root+k*n+j,b=root+k*n+(j+1)%n;
        int mat=k==0?BAND:k==1?(j<n/4||j>=3*n/4?STEEL:INK):BRAKE;
        panel(a,b,b+n,a+n,mat);
    }
    int center=node(s*rear[style].x,rear[style].y,rear[style].z-.025f);
    m->lens[s>0]=nt;
    for(int j=0;j<n;j++)facet(center,root+3*n+j,root+3*n+(j+1)%n,RED);
}
static void steering_ring(void){
    int n=level==SHOW?48:20,t=level==SHOW?10:6;
    int start=nv;
    for(int i=0;i<n;i++)for(int j=0;j<t;j++){
        float a=TAU*i/n,u=TAU*j/t,r=.176f+.028f*rsin(u);
        node(1.221f*r*rsin(a),.834f+r*rcos(a),.366f+.28f*r*rcos(a)+.028f*rcos(u));
    }
    for(int i=0;i<n;i++)for(int j=0;j<t;j++){
        int a=start+t*i,b=start+t*((i+1)%n);
        panel(a+j,a+(j+1)%t,b+(j+1)%t,b+j,i==0||i==n-1?ACCENT:j==0?GLASS:TIRE);
    }
    for(int s=-1;s<=1;s+=2)
        strut(pt(0,.832f,.367f),pt(s*.194f,.859f,.37f),.021f,level==SHOW?12:6,BAND,STEEL);
    strut(pt(0,.813f,.365f),pt(0,.667f,.321f),.022f,level==SHOW?12:6,INK,STEEL);
    bezel(0,.835f,.335f,.07f,-1,STEEL,GOLD,level==SHOW?24:10);
}
static void linkage(int s){
    int n=level==SHOW?16:9;
    V elbow=pt(.376f*s,.753f,.119f);
    strut(pt(.254f*s,.873f,-.135f),elbow,.102f,n,BODY,LIP);
    strut(elbow,pt(.231f*s,.853f,.342f),.081f,n,BAND,BODY);
    block(s*.231f,.851f,.323f,.075f,.071f,.082f,WHITE,STEEL);
    nozzle(s);
    for(int j=0;j<2;j++){
        float z=j?front_z():rear_z(style);
        strut(pt(s*.694f,.324f,z-.06f),pt(s*.422f,.188f,z+.069f),.062f,
              level==SHOW?20:10,GLASS,STEEL);
    }
    int fins=level==SHOW?3:2;
    for(int i=0;i<fins;i++)sweep(s*(.082f+i*.183f),.161f,-1.29f,.018f,.071f,
        s*(.082f+i*.132f),.19f,-.971f,.021f,.035f,STEEL,BAND);
    if(level==SHOW){
        strut(pt(.328f*s,.599f,.131f),pt(.453f*s,.746f,.213f),.038f,6,GLASS,STEEL);
        block(s*.443f,.742f,.207f,.054f,.046f,.048f,GLASS,BAND);
        block(s*.495f,.787f,.235f,.077f,.045f,.043f,LIP,BODY);
    }
}
/* The silhouette and rear lighting remain identifiable from the chase camera. */
static void trim(int s){
    int high=level==SHOW;
    if(style==COMET){
        strut(pt(.386f*s,.449f,.545f),pt(.68f*s,.32f,.832f),.043f,high?9:7,BAND,STEEL);
        block(.692f*s,.924f,-1.229f,.097f,.022f,.027f,WHITE,ACCENT);
        if(high){
            strut(pt(.41f*s,.55f,-.779f),pt(.744f*s,.343f,-.828f),.055f,9,RED,ACCENT);
            bezel(.469f*s,.516f,-1.184f,.073f,-1,BRAKE,RED,14);
            block(.25f*s,.892f,-1.22f,.056f,.027f,.041f,WHITE,BAND);
        }
    }else if(style==MANTA){
        bezel(.529f*s,.465f,-1.305f,.071f,-1,RED,WHITE,high?16:10);
        for(int i=0;i<(high?4:2);i++){
            float x=.098f+i*(high?.064f:.152f);
            sweep(x*s,.649f,-1.171f,.023f,.018f,x*s,.788f,-.913f,.018f,.019f,BAND,GLASS);
        }
        if(high)strut(pt(.709f*s,.586f,-1.126f),pt(.858f*s,.78f,-1.234f),.037f,9,STEEL,ICE);
    }else if(style==BADGER){
        strut(pt(.194f*s,.603f,-1.137f),pt(.584f*s,.755f,-.747f),.039f,high?12:10,STEEL,BAND);
        bezel(.459f*s,.513f,-1.269f,.089f,-1,BAND,RED,high?18:10);
        if(high){
            for(int j=0;j<2;j++){
                float z=j?front_z():rear_z(style);
                strut(pt(.697f*s,.384f,z),pt(.572f*s,.788f,z-.17f),.059f,12,ACCENT,STEEL);
            }
            for(int j=0;j<3;j++)block(.711f*s,.44f,-.21f+j*.187f,.114f,.029f,.046f,BAND,GLASS);
        }
    }else if(style==VORTEX){
        bezel(.575f*s,.434f,.906f,.089f,1,BAND,ICE,high?14:10);
        if(high)for(int j=0;j<4;j++){
            float x=(.593f+j*.047f)*s;
            sweep(x,.921f,-1.104f,.014f,.025f,x,.967f,-.641f,.019f,.044f,STEEL,BAND);
        }
        else strut(pt(.435f*s,.559f,-1.115f),pt(.799f*s,.872f,-1.227f),.036f,7,BAND,BODY);
    }else{
        strut(pt(.569f*s,.33f,-.529f),pt(.571f*s,.339f,-1.159f),.044f,high?12:9,WHITE,STEEL);
        block(s*.581f,.35f,-1.091f,.059f,.118f,.052f,WHITE,STEEL);
        if(high){
            strut(pt(.97f*s,.321f,-.36f),pt(.97f*s,.321f,.341f),.043f,12,STEEL,WHITE);
            bezel(.069f*s,.427f,-1.124f,.041f,-1,WHITE,BAND,18);
            for(int i=0;i<3;i++)block(.912f*s,.458f,-.127f+i*.109f,.016f,.056f,.021f,STEEL,BAND);
        }
    }
}
static void end_part(Model *m,int end){
    int k=m->parts,first=k?m->cut_v[k-1]:0;
    if(nv==first)return;
    if(k>=MAX_PARTS || nv-first>1024){overflow=1;return;}
    if(level<AI && !overflow){
        float x0=3,x1=-3,z0=3,z1=-3;
        for(int i=first;i<nv;i++){
            const Node *n=nodes+i;
            float x=n->p.x,z=n->p.z;
            /* Include the full animated joint range, not just the rest pose. */
            if(n->bone==LEFT || n->bone==RIGHT){
                float dx=x-(n->bone==LEFT?-axle(style):axle(style));
                float dz=z-front_z();
                float radius2=dx*dx+dz*dz;
                float radius=radius2<.16f?.40f:.51f;
                float pivot=n->bone==LEFT?-axle(style):axle(style);
                if(pivot-radius<x0)x0=pivot-radius;
                if(pivot+radius>x1)x1=pivot+radius;
                if(front_z()-radius<z0)z0=front_z()-radius;
                if(front_z()+radius>z1)z1=front_z()+radius;
                continue;
            }
            float reach=n->bone==HEAD?.103f:n->bone==JET?.18f:0.f;
            if(x-reach<x0)x0=x-reach;
            if(x+reach>x1)x1=x+reach;
            if(z<z0)z0=z;
            if(z>z1)z1=z;
        }
        m->span[k]=(Footprint){(x0+x1)*.5f,(z0+z1)*.5f,(x1-x0)*.5f,(z1-z0)*.5f};
    }
    m->cut_v[k]=nv;m->cut_t[k]=end;
    m->parts++;
}
/* Preserve triangle order, material offsets and moving joints. At load
   time, only copy a shared boundary vertex when the next 208-point
   projection window needs it. No index remapping runs during a race. */
static void part(Model *m){
    enum { WINDOW=208, STAGING=512 };
    int k=m->parts,first=k?m->cut_v[k-1]:0;
    if(level==SHOW||nv-first<=WINDOW){end_part(m,nt);return;}
    if(overflow||nv-first>STAGING){overflow=1;return;}
    static Node source[STAGING];
    static uint16_t map[STAGING];
    for(int j=first;j<nv;j++){source[j-first]=nodes[j];map[j-first]=0;}
    int begin=first,last=nv;
    nv=first;
    for(int j=k?m->cut_t[k-1]:0;j<nt;j++){
        Face *f=local_faces+j;
        int a=f->a-first,b=f->b-first,c=f->c-first;
        if(a<0||b<0||c<0||a>=last-first||b>=last-first||c>=last-first){
            overflow=1;return;
        }
        int need=(map[a]<=begin)+(map[b]<=begin)+(map[c]<=begin);
        if(nv-begin+need>WINDOW){end_part(m,j);begin=nv;}
        if(nv+3>node_limit){overflow=1;return;}
        if(map[a]<=begin){nodes[nv]=source[a];map[a]=++nv;}
        if(map[b]<=begin){nodes[nv]=source[b];map[b]=++nv;}
        if(map[c]<=begin){nodes[nv]=source[c];map[c]=++nv;}
        f->a=map[a]-1;f->b=map[b]-1;f->c=map[c]-1;
    }
    end_part(m,nt);
}
#include "coachwork.h"

static void build_one(Model *m){
    m->parts=0;
    if(level==DISTANT){
        /* At 22 m, a two-metre-wide opponent spans about 15 pixels. */
        block(0,.398f,0,.594f,.205f,1.073f,LIP,BODY);
        block(0,.74f,-.09f,.343f,.194f,.268f,BODY,BAND);
        block(0,style==BADGER?1.211f:style==MOCHI?.704f:.908f,-1.f,
              style==MOCHI?.60f:.825f,.062f,.157f,LIP,BODY);
        oval(0,1.272f,-.11f,.428f,.373f,.432f,8,3,HELM,WHITE);
        for(int s=-1;s<=1;s+=2){
            block(.45f*s,.526f,-1.105f,.111f,.071f,.046f,RED,RED);
            for(int j=0;j<2;j++){
                float z=j?front_z():rear_z(style),x=axle(style);
                float r=style==BADGER?.39f:.336f;
                strut(pt(s*(x-.174f),r,z),pt(s*(x+.174f),r,z),r,8,TIRE,RUBBER);
            }
        }
        part(m);
    }else if(level<AI){
        chassis();part(m);
        helmet();part(m);
        steering_ring();part(m);
        cockpit(m);
        tail_aero(m);
    }else{
        opponent();helmet();part(m);
        pack_detail();part(m);
    }
    if(level!=DISTANT)for(int s=-1;s<=1;s+=2){
        for(int front=0;front<2;front++){
            wheel(s,front);
            part(m);
            if(level>=AI)continue;
            if(level==SHOW)shod(m,s,front);
            damper(s,front);part(m);
        }
        if(level>=AI)continue;
        fairing(s);part(m);
        linkage(s);part(m);
        trim(s);tail_lamp(m,s);part(m);
        coach_side(m,s);
    }
    m->body_t=nt;m->body_v=nv;
    tip(-.312f,-1.33f);tip(.312f,-1.33f);
    part(m);
    m->nv=nv;m->nt=nt;
}
int kart_model_faces(void){return models[1].body_t;}
int kart_model_vertices(void){return models[1].body_v;}
/* Fixed studio illumination in car space. A face stores one palette
   index, so turning the wheels or moving the driver needs no shading
   work in the game loop. Keep brake, marker and exhaust lamps emissive. */
static unsigned finish_color(unsigned a,int light){
    unsigned b=light<0?0x0b1321u:0xf4f8ffu;
    unsigned w=light<0?-light:light,v=256-w;
    unsigned rb=((a&0xff00ff)*v+(b&0xff00ff)*w)>>8;
    unsigned g=((a&0xff00)*v+(b&0xff00)*w)>>8;
    return (rb&0xff00ff)|(g&0xff00);
}
static void enamel(void){
    for(int i=0;i<nt;i++){
        Face *f=local_faces+i;
        int c=f->tex;
        if(c!=BODY && c!=HELM && c!=LIP && c!=SHADE && c!=WHITE && c!=STEEL)continue;
        V a=nodes[f->a].p,b=nodes[f->b].p,d=nodes[f->c].p;
        float x=b.x-a.x,y=b.y-a.y,z=b.z-a.z;
        float u=d.x-a.x,v=d.y-a.y,w=d.z-a.z;
        float nx=y*w-z*v,ny=z*u-x*w,nz=x*v-y*u;
        float q=nx*nx+ny*ny+nz*nz;
        union {float f;uint32_t bits;} inv={q};
        inv.bits=0x5f3759dfu-(inv.bits>>1);
        float factor=inv.f*(1.5f-.5f*q*inv.f*inv.f);
        /* Face winding varies between the left and right mirrored parts.
           Measure slope from the horizon, with a cool grazing reflection. */
        float light=(ny<0?-ny:ny)*factor;
        float side=(nx<0?-nx:nx)*factor;
        float value=light*5.3f+side*.65f+(a.x<0?.78f:0.f);
        int tone=value<.55f?2:value<1.46f?3:value<2.5f?4:value<3.45f?0:
                 value<4.55f?5:value<5.25f?6:5;
        if(c==HELM && a.y<1.15f)tone=1;
        if(c==STEEL && light>.82f)tone=7;
        f->tex=c+tone*MATERIALS;
    }
}
/* Reorder each original part into a chase-visible prefix followed by
   the remaining triangles. Use the as-yet unbuilt opponent slots for
   staging. The full part keeps every vertex and every triangle. */
static unsigned topology(const Model *m){
    unsigned h=2166136261u;
    for(int i=0;i<m->body_t;i++){
        Face f=local_faces[i];
        h=(h^f.a)*16777619u;
        h=(h^f.b)*16777619u;
        h=(h^f.c)*16777619u;
    }
    return h;
}
#if !defined(KART_BAKE_MASKS)
static uint16_t chase_v[MAX_PARTS],chase_t[MAX_PARTS];
static int chase_valid;
static void prepare_chase(Model *m){
    chase_valid=0;
    if(m->body_t!=chase_count[style] || topology(m)!=chase_hash[style])return;
    int left=m->lens[0],right=m->lens[1];
    Node *source=nodes+m->nv;
    Face *copy=local_faces+m->nt;
    int a=0,b=0;
    for(int j=0;j<m->parts;j++){
        int end=m->cut_v[j],stop=m->cut_t[j];
        if(end-a>208 || m->nv+end-a>node_limit || m->nt+stop-b>face_limit)return;
        uint16_t map[208];
        for(int p=a;p<end;p++){source[p-a]=nodes[p];map[p-a]=0;}
        for(int p=b;p<stop;p++)copy[p-b]=local_faces[p];
        int v=a,t=b;
        for(int pass=1;pass>=0;pass--){
            for(int p=b;p<stop;p++){
                Face f=copy[p-b];
                int x=f.a-a,y=f.b-a,z=f.c-a;
                int keep=p>=m->body_t || (unsigned)(p-left)<LENS_RACE || (unsigned)(p-right)<LENS_RACE ||
                         ((chase_mask[style][p>>5]>>(p&31))&1);
                if(keep!=pass)continue;
                if(!map[x]){nodes[v]=source[x];map[x]=++v;}
                if(!map[y]){nodes[v]=source[y];map[y]=++v;}
                if(!map[z]){nodes[v]=source[z];map[z]=++v;}
                if(p==left)m->lens[0]=t;
                if(p==right)m->lens[1]=t;
                local_faces[t++]=(Face){map[x]-1,map[y]-1,map[z]-1,f.tex};
            }
            if(pass){chase_v[j]=v;chase_t[j]=t;}
        }
        a=end;b=stop;
    }
    chase_valid=1;
}
#endif

void karts_build(void){
    static const unsigned base[MATERIALS]={0,0,0,0xfafbf1,0x161821,0x292e40,0x080b1b,0x9caec1,
       0xff1238,0x273953,0x4ef7ff,0x2955ff,0xffdc74,0x171728,0,0x18213a,0x8b071c,0,0,0x407db1};
    static const int gain[LIGHT_STEPS]={0,-112,-82,-61,-31,15,46,94};
    for(int i=0;i<4;i++){
        const unsigned *c=colors[(finish+3*i)%10];
        for(int j=0;j<MATERIALS;j++){
            unsigned albedo=j==BODY?c[0]:j==SHADE?c[1]:j==LIP?c[2]:j==PEARL?c[3]:
                            j==ACCENT||j==HELM?c[4]:base[j];
            for(int k=0;k<LIGHT_STEPS;k++)
                paint[i][k*MATERIALS+j]=rgb(finish_color(albedo,gain[k]));
        }
        prev_lod[i]=0;cached_lod[i]=-1;
    }
    int vc=0,fc=0;
    overflow=0;
    for(int i=0;i<11;i++){
        Model *m=&models[i];
        style=(selected+(i>=8?i-7:i/2))%5;level=i>=8?DISTANT:i<2?i:AI+(i&1);
        m->start=vc;m->faces=fc;
        nodes=mesh_nodes(m);local_faces=mesh_faces(m);
        node_limit=i?NODES-vc:SHOW_V;face_limit=i?FACES-fc:SHOW_T;
        nv=nt=bone=0;
        build_one(m);
        int room_v=level==SHOW?SHOW_V:i==1?PLAYER_V:RIVAL_V;
        int room_t=level==SHOW?SHOW_T:i==1?PLAYER_T:RIVAL_T;
        if(overflow || nv>room_v || nt>room_t){overflow=1;return;}
        if(level<AI)enamel();
#ifndef KART_BAKE_MASKS
        if(level==RACE_MESH)prepare_chase(m);
#endif
        if(i){vc+=nv;fc+=nt;}
    }
}
void karts_move(const Race *r){
    if(overflow){view.dropped++;return;}
    int show=r->screen==UI_GARAGE || r->screen==UI_TITLE || r->screen==UI_TRACK;
    int count=show || r->mode==MODE_TIME?1:4;
    for(int id=0;id<count;id++){
        const Car *car=&r->car[id];
        /* A negative gap is visible after a U-turn. Only the off-course
           sentinel is excluded here. Camera space decides visibility. */
        if(id && car->dist< -500.f)continue;
        /* Project a conservative box containing wheels, driver and flames.
           Drive LOD by camera depth and skip the other worker where possible. */
        float dx=car->x-view.x,dz=car->z-view.z;
        float front=dx*view.s+dz*view.c;
        float side=dx*view.c-dz*view.s,down=view.y-car->y-.84f;
        float cz=front*view.up+down*view.forward;
        float cy=down*view.up-front*view.forward;
        int jet=car->boost>.025f;
        float rad=jet?2.42f:1.83f;
        float low=cz-rad-.20f,high=cz+rad+.20f;
        if(high<.5f)continue;
        Bounds bounds={0,W,0,H,65535,0};
        if(low>.51f){
            float scale=S3R_FOCAL/low,far=S3R_FOCAL/high;
            float l=W*.5f+(side-rad)*(side<rad?scale:far);
            float u=W*.5f+(side+rad)*(side> -rad?scale:far);
            float ymin=cy-1.45f,ymax=cy+1.45f;
            float top=H*.5f+ymin*(ymin<0?scale:far),bot=H*.5f+ymax*(ymax>0?scale:far);
            if(u< -1 || l>W+1 || top>H+1 || bot< -1)continue;
            bounds.x0=l<1?0:(int)l-1;
            bounds.x1=u>W-2?W:(int)u+2;
            bounds.fast=l> -510.f && u<510.f && top> -510.f && bot<510.f;
        }
        int lod=show?0:1;
        if(id){
            if(cz>23.f || (prev_lod[id]==2 && cz>=21.f))prev_lod[id]=2;
            else if(cz>11.5f || (prev_lod[id]==2 && cz>=10.f))prev_lod[id]=1;
            else if(cz<10.0f)prev_lod[id]=0;
            lod=prev_lod[id]==2?7+id:id*2+prev_lod[id];
        }
        const Model *model=&models[lod];
        nodes=mesh_nodes(model);
        int n=jet?model->nv:model->body_v,m=jet?model->nt:model->body_t;
        int batches=model->parts;
        if(!jet && batches>1 && model->cut_v[batches-2]==n)batches--;
        /* Fixed slots keep the indices valid when other cars disappear or change LOD. */
        int v=show?MAX_VERTS-SHOW_V:MAX_VERTS-RACERS_V+(id?PLAYER_V+(id-1)*RIVAL_V:0);
        int t=show?MAX_TRIS-SHOW_T:MAX_TRIS-RACERS_T+(id?PLAYER_T+(id-1)*RIVAL_T:0);
        style=(selected+id)%5;
        if(view.n+batches>1200){view.dropped++;return;}
        if(cached_lod[id]!=lod){
            if(!id)brake_lit=0;
            if(show)for(int i=1;i<4;i++)cached_lod[i]=-1;
            /* The exhaust is a suffix, so its visibility only changes the range end. */
            local_faces=mesh_faces(model);
            for(int i=0;i<model->nt;i++){
                Face f=local_faces[i];
                faces[t+i]=(Face){v+f.a,v+f.b,v+f.c,15};
                face_colors[t+i]=paint[id][f.tex];
            }
            cached_lod[id]=lod;
        }
        if(!id && !show && brake_lit!=(r->brake>.1f)){
            brake_lit=r->brake>.1f;
            for(int j=0;j<2;j++)for(int q=0;q<LENS_RACE;q++)
                face_colors[t+model->lens[j]+q]=brake_lit?rgb(0xffb39a):paint[0][RED];
        }
        float c=rcos(car->yaw),s=rsin(car->yaw);
        /* The road mesh uses world y=0. Only the showroom has no Z
           surface, so its background explicitly serves as the floor. */
        unsigned sf=show?S3R_SHADOW_BACKDROP:0;
        s3r_shadow(&(S3R_Shadow){car->x,0,car->z,1.39f,1.97f,car->yaw,0,0,.031f,.68f,sf});
        if(!id||cz<18.f){
            for(int front_axle=0;front_axle<2;front_axle++)for(int hand=-1;hand<=1;hand+=2){
                float x=hand*axle(style),z=front_axle?front_z():rear_z(style);
                float angle=car->yaw+(front_axle?.36f*car->steer:0);
                s3r_shadow(&(S3R_Shadow){car->x+c*x+s*z,0,car->z+c*z-s*x,
                    style==BADGER?.43f:.37f,style==BADGER?.53f:.45f,angle,0,0,.028f,.77f,sf});
            }
        }
        float steer=.36f*car->steer,cs=rcos(steer),sn=rsin(steer);
        /* Express the two workers' dividing plane in car space. A part
           wholly to one side only needs to be projected on that core. */
        int split=!id && bounds.fast && bounds.x0<view.seam && bounds.x1>view.seam;
        float origin=0,along_x=0,along_z=0,margin=0;
        if(split){
            float k=(view.seam-W*.5f)/S3R_FOCAL;
            float cs0=c*view.c+s*view.s,sn0=s*view.c-c*view.s;
            origin=side-k*cz;
            along_x=cs0+k*view.up*sn0;along_z=sn0-k*view.up*cs0;
            float pitch=k*view.forward;
            margin=(pitch<0?-pitch:pitch)+.02f;
        }
        /* The normal chase path stays within a narrower envelope than
           the offline sweep. Restore the full mesh for a sideways drift,
           end-of-race dolly, close inspection, or an edited model. */
        int a=0,b=0;
#ifndef KART_BAKE_MASKS
        float rear=dx*s+dz*c;
        int chase=!id && r->screen==UI_RACE && chase_valid &&
                  rear>.848f*front && side>-.025f && side<.025f &&
                  front>5.72f && front<6.86f && down>1.93f && down<2.1f &&
                  view.forward>.164f && view.forward<.171f;
#endif
        for(int j=0;j<batches;j++){
            int av=model->cut_v[j],bt=model->cut_t[j];
            int end_v=av,end_t=bt;
#ifndef KART_BAKE_MASKS
            if(chase){
                end_v=chase_v[j];end_t=chase_t[j];
                n-=av-end_v;m-=bt-end_t;
                if(end_t==b){a=av;b=bt;continue;}
            }
#endif
            PackedXYZ *dst=(PackedXYZ *)(void *)(verts+v+a);
            for(int i=a;i<end_v;i++){
                V p=nodes[i].p;
                unsigned joint=nodes[i].bone;
                if(joint==LEFT || joint==RIGHT){
                    float pivot=joint==LEFT?-axle(style):axle(style),x=p.x-pivot,z=p.z-front_z();
                    p.x=pivot+x*cs+z*sn;p.z=front_z()+z*cs-x*sn;
                }else if(joint==HEAD){
                    p.x-=(.05f*car->steer+.086f*car->drift)*(p.y-.92f);
                }else if(joint==JET){
                    p.z=-1.42f-.84f*car->boost;
                    p.x+=.18f*car->drift;
                }
                dst[i-a]=(PackedXYZ){car->x+c*p.x+s*p.z,car->y+p.y,car->z+c*p.z-s*p.x};
            }
            Bounds clipped=bounds;
            if(split){
                const Footprint *p=model->span+j;
                float center=origin+p->x*along_x+p->z*along_z;
                float half=margin+p->dx*(along_x<0?-along_x:along_x)+p->dz*(along_z<0?-along_z:along_z);
                if(center>half)clipped.x0=view.seam;
                else if(center< -half)clipped.x1=view.seam;
            }
            view.boxes[view.n]=clipped;
            view.batches[view.n++]=(Range){v+a,v+end_v,t+b,t+end_t,1,0};
            a=av;b=bt;
        }
        view.visible+=n;view.submitted+=m;view.packed_verts+=n;
    }
}
