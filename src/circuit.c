#include "tracks.h"
#define TAU 6.283185307f
#define N 960
static float lap_m,inv_step,step_m;
static const uint16_t lengths[THEMES]={1210,1440,1600,1940,2270,2620,2980,3440,4090,5120};
/* Original scenery placement and road segment density use this design scale. */
static const uint16_t design_m[THEMES]={810,960,1080,1300,1520,1760,2000,2300,2730,3440};
float course_scale;

static const CourseTheme themes[THEMES]={
    {"LAGOON LOOP",  0xed974e,0x5d6468,0xbf5540,0xd8c49c,0x35788a,0x417aab,0xffe0b0,0x4a7174,0xc5d4d3,0},
    {"CLOVER FIELDS",0xbace6f,0x636264,0x508064,0x83944f,0x9b9a52,0x5380a7,0xeee6ca,0x647d65,0xd1d9cd,0},
    {"FROSTLINE",    0x7dc7ea,0x64727d,0x3c7098,0xe0ebee,0xafc4d0,0x44688e,0xe8f0ed,0x52677b,0xcbd9df,0},
    {"RED MESA",     0xeba157,0x71635b,0xae5033,0xbf8658,0xb56b48,0x647e99,0xf5ce96,0x985e4a,0xe2ba94,0},
    {"SAKURA HILL",  0xe7929e,0x696369,0xb05660,0x8f9463,0x727b5a,0x858aa8,0xffcfb5,0x746d81,0xe4c8c1,0},
    {"NEON QUAY",    0x62cee1,0x343d4c,0xce746f,0x464d5d,0x21384d,0x0a1932,0xd38a7a,0x243448,0x64748b,1005},
    {"EMBER RIDGE",  0xf08b45,0x554b4a,0xbd5b33,0x62493c,0x613c34,0x342f40,0xf49456,0x623e3a,0xc38361,0},
    {"JADE VALLEY",  0x75c799,0x535e5c,0x608d63,0x59794d,0x446553,0x517888,0xe6e8cf,0x395e57,0xb0c8bd,0},
    {"ORBIT STATION",0xa69acb,0x505360,0x857693,0x635f68,0x464651,0x070c18,0x575a77,0x42404e,0x686b7e,2520},
    {"AURORA PASS",  0x68d6bc,0x3e5264,0x3b9694,0x95aec2,0x264661,0x08162f,0x488095,0x31475e,0x6c93a7,889}
};
const CourseTheme *theme=themes;
int course_id;
static V route[N+1];
static float yaw[N+1],half_width[N+1];
static uint8_t dots[96][2];

static int valid(int id){return (unsigned)id<THEMES?id:0;}
const char *track_name(int id){return themes[valid(id)].name;}
unsigned track_color(int id){return themes[valid(id)].accent;}
int track_length(int id){return lengths[valid(id)];}
int track_level(int id){int i=valid(id);return i<3?1:i<7?2:3;}
void track_map(int i,int *x,int *y){
    if((unsigned)i>=96)i=0;
    *x=dots[i][0];*y=dots[i][1];
}
/* Each entry specifies the start and end of a bend in decimetres and
   its signed turn in hundredths of a degree. Gaps between bends are
   straights. The ten plans use the same metre scale as the road physics. */
typedef struct {uint16_t begin,end; int16_t sweep;} Bend;
static const Bend bends[]={
    /* Lagoon bay and breakwater */
    {672,1850,9000},{2794,3346,4214},{5165,5792,4786},{6433,7611,9000},
    {7678,8424,5696},{8549,9710,-8866},{9798,10213,3170},{10250,11428,9000},
    /* Three clover lobes */
    {589,1073,-3386},{2394,3919,10650},{4199,5487,9000},{5516,6804,-9000},
    {6813,8101,9000},{8110,9398,9000},{9407,10695,-9000},{10723,12011,9000},
    {12275,13811,10736},
    /* Glacier steps */
    {1166,2234,9000},{2938,4006,9000},{4156,5583,-12026},{5964,6323,3026},
    {6626,7694,9000},{8893,9961,9000},{10291,10909,5205},{11125,12122,-8397},
    {13045,13424,3192},{13766,14834,9000},
    /* Mesa crag and inlet */
    {1479,1808,3929},{2902,3327,5071},{4906,5877,11591},{6387,7358,-11591},
    {8894,9648,9000},{10736,11490,9000},{12132,12495,4336},{13020,13868,-10124},
    {15562,16214,7786},{17334,17921,7002},
    /* Sakura fan */
    {745,1389,9000},{2192,2836,-9000},{3945,4589,9000},{6445,6767,4500},
    {7551,8260,9916},{9551,10261,-9916},{11094,11657,-7869},{12567,13452,12369},
    {14763,15407,9000},{18065,18403,4729},{19680,20247,-7930},{21082,21955,12201},
    /* Quay piers */
    {2508,3105,9000},{6316,6913,9000},{7326,7923,9000},{9645,10241,-9000},
    {10519,11116,-9000},{11710,12307,9000},{12855,13452,9000},{14542,15139,-9000},
    {15552,16149,-9000},{18368,18964,9000},{19287,19884,9000},{23095,23692,9000},
    /* Ridge sawtooth */
    {1297,1556,4243},{4141,4896,12362},{5745,6527,-12808},{9119,9437,5203},
    {10352,11037,11225},{12472,13377,-14815},{15320,15817,8146},{17006,17621,10074},
    {20954,21160,3369},{23121,23498,-6170},{25056,25433,6170},{27954,28503,9001},
    /* Valley switchbacks */
    {1929,3249,9000},{5425,5778,3482},{6751,7030,-3482},{8282,8711,9000},
    {8721,9150,9000},{12308,12889,-9000},{13021,13602,-9000},{17594,18023,9000},
    {18033,18462,9000},{23247,23749,-9000},{23894,24460,-9000},{26678,27058,4948},
    {27623,28444,11753},{29390,29863,4519},{30892,31281,-3480},{32442,33492,9260},
    /* Four station spokes */
    {797,977,-2244},{2524,3138,-5494},{5446,5600,-1262},{7010,7411,9000},
    {7435,7836,9000},{9213,9431,-1779},{11736,12409,-6029},{15625,15733,-1192},
    {17800,18201,9000},{18225,18626,9000},{20669,20823,-1641},{24069,24777,-6058},
    {28092,28238,-1302},{29573,29973,9000},{29998,30399,9000},{31752,31861,-916},
    {35232,35800,-5089},{37475,37715,-2995},{39277,39678,9000},{39702,40103,9001},
    /* Pass and glacier shelf */
    {2424,3759,9000},{4325,4777,5631},{5561,5984,-5631},{6919,7357,-5019},
    {8278,8672,5019},{10372,11629,9000},{12635,13232,9000},{14029,14516,9000},
    {14828,15362,-9000},{15779,16266,-9000},{17293,17733,9000},{19824,20193,-9000},
    {20222,20591,-9000},{25178,25571,9000},{25587,25979,9000},{31493,31917,-9000},
    {32398,32854,-9000},{34507,34787,6156},{35507,36002,-9158},{37870,38038,3002},
    {39204,39573,9000},{39619,39988,9000},{40483,40918,-4888},{42743,43010,3333},
    {43722,44084,5180},{45280,45714,-5648},{46998,47442,6522},{48305,48776,4501},
};
static const uint8_t plan[THEMES+1]={0,8,17,27,37,49,61,73,89,109,137};

/* Integrate a linear curvature ramp over the five metres on each side
   of a tangent point. The eased entry and exit preserve the exact sweep.
   Successive ramps can overlap on the connecting leg of a hairpin. */
static float ease_bend(float x){
    if(x<=-5.f)return 0;
    if(x>=5.f)return x;
    return (x+5.f)*(x+5.f)*.05f;
}
static void plan_headings(void){
    int next=plan[course_id],last=plan[course_id+1],turned=0;
    for(int i=0;i<N;i++){
        float d=i*step_m;
        while(next<last && d>=.1f*bends[next].end+5.f)turned+=bends[next++].sweep;
        float angle=turned;
        for(int j=next;j<last;j++){
            const Bend *b=bends+j;
            float s=.1f*b->begin,e=.1f*b->end;
            if(d<=s-5.f)break;
            angle+=b->sweep*(ease_bend(d-s)-ease_bend(d-e))/(e-s);
        }
        yaw[i]=angle*(TAU/36000.f);
    }
    yaw[N]=TAU;
}
/* Each choke has a constant-width racing section and eased tapers. This
   table is shared by geometry, vehicle collision and the opponent lines. */
static float smooth(float t){
    return t<=0?0:t>=1?1:t*t*(3.f-2.f*t);
}
static float width_sample(float d){
    static const uint8_t count[THEMES]={3,4,4,5,6,7,8,9,11,12};
    static const float width[THEMES]={7.f,6.9f,6.8f,6.55f,6.4f,6.25f,6.1f,5.8f,5.65f,5.5f};
    float interval=lap_m/count[course_id];
    int zone=(int)(d/interval);
    float offset=d-(zone+.5f)*interval;
    if(offset<0)offset=-offset;
    /* Widen the straights between tapers. Keep grid and portals 16.4 m wide. */
    float blend_width=smooth((110.f+10.f*(zone%3)-offset)/65.f);
    float wide=smooth((offset-126.f)/38.f)*smooth((d-24.f)/50.f)*smooth((lap_m-d-24.f)/50.f);
    float change=1.f;
    if(theme->tunnel_start){
        float t=d-theme->tunnel_start-32;
        if(t<0)t=-t;
        change=smooth((t-47.f)/52.f);
    }
    float tight=width[course_id]+(zone%3)*.22f;
    return 8.2f+change*(1.2f*wide-(8.2f-tight)*blend_width);
}
float road_width(float d){
    while(d<0)d+=lap_m;
    while(d>=lap_m)d-=lap_m;
    float f=d*inv_step;
    if(f>=N)return half_width[N];
    int i=(int)f;
    return half_width[i]+(half_width[i+1]-half_width[i])*(f-i);
}


void track_select(int id){
    course_id=valid(id);
    theme=themes+course_id;
    lap_m=lengths[course_id];
    course_scale=lap_m/design_m[course_id];
    step_m=lap_m/N;
    inv_step=N/lap_m;
    plan_headings();
    for(int i=0;i<N;i++)half_width[i]=width_sample(i*step_m);
    half_width[N]=half_width[0];
    route[0]=pt(0,0,0);
    for(int i=0;i<N;i++){
        float a=(yaw[i]+yaw[i+1])*.5f;
        float delta=yaw[i+1]-yaw[i];
        /* Convert the arc length to chord length. At the sharpest apex
           delta < 0.32 radians, so the next term is less than 0.000006. */
        float chord=step_m*(1.f-delta*delta*(1.f/24.f));
        route[i+1]=pt(route[i].x+chord*rsin(a),0,route[i].z+chord*rcos(a));
    }
    float dx=route[N].x/N,dz=route[N].z/N;
    float minx=0,maxx=0,minz=0,maxz=0;
    for(int i=1;i<N;i++){
        float x=route[i].x-=dx*i,z=route[i].z-=dz*i;
        if(x<minx)minx=x;
        if(x>maxx)maxx=x;
        if(z<minz)minz=z;
        if(z>maxz)maxz=z;
    }
    route[N]=route[0];
    float w=maxx-minx,h=maxz-minz,scale=100.f/(w>h?w:h);
    for(int i=0;i<96;i++){
        dots[i][0]=(uint8_t)(50.5f+(route[i*(N/96)].x-(minx+maxx)*.5f)*scale);
        dots[i][1]=(uint8_t)(50.5f-(route[i*(N/96)].z-(minz+maxz)*.5f)*scale);
    }
}
float road_heading(float d){
    float turn=0;
    while(d<0){d+=lap_m;turn-=TAU;}
    while(d>=lap_m){d-=lap_m;turn+=TAU;}
    float f=d*inv_step;
    if(f>=N)return turn+TAU;
    int i=(int)f;
    return turn+yaw[i]+(yaw[i+1]-yaw[i])*(f-i);
}
V road_pt(float d,float x,float y){
    while(d<0)d+=lap_m;
    while(d>=lap_m)d-=lap_m;
    float f=d*inv_step;
    if(f>=N)f=0;
    int i=(int)f;
    float r=f-i,delta=yaw[i+1]-yaw[i],a=yaw[i]+delta*r;
    /* Correct the chord sag at sub-sample positions. The tangent and
       normal stay continuous for drifting cars between road stations. */
    float sag=.5f*r*(r-1.f)*delta*step_m;
    float along=sag*(r-.5f)*delta*(2.f/3.f);
    float c=rcos(a),s=rsin(a);
    return pt(route[i].x+(route[i+1].x-route[i].x)*r+(x+sag)*c+along*s,y,
              route[i].z+(route[i+1].z-route[i].z)*r-(x+sag)*s+along*c);
}
/* All surface shading is baked at track load. The four corners wrap at
   32 texels so adjacent tiles share a continuous low-frequency field. */
static unsigned grain32(int x,int y){
    unsigned n=((x&31)+((y&31)<<5)+2459u*course_id+977u)*2654435761u;
    n=(n^(n>>16))*2246822519u;
    return n^(n>>13);
}
static unsigned tint(unsigned rgb,int light){
    if(light>255)light=255;
    if(light< -255)light=-255;
    return light>0?blend(rgb,0xf4f0e8,light):blend(rgb,0x0e1721,-light);
}
/* Periodic, non-square cells. The atlas wraps in both axes, even for
   alternate road slabs with mirrored UVs. Only used at course load. */
static int field(int x,int y,int w,int h){
    int dx=x&(w-1),dy=y&(h-1),u=x-dx,v=y-dy;
    int a=grain32(u,v)&63,b=grain32(u+w,v)&63;
    int c=grain32(u,v+h)&63,d=grain32(u+w,v+h)&63;
    return (((w-dx)*a+dx*b)*(h-dy)+((w-dx)*c+dx*d)*dy)/(w*h)-31;
}
static int positive(int v){return v>0?v:0;}
static unsigned asphalt(int x,int y,unsigned grain,int wash,int worn){
    unsigned body=theme->asphalt;
    int joints=field(x+3,y+9,4,8);
    int track=field(x+1,y+4,2,16);
    int grit=(int)(grain&15)+(int)((grain>>8)&15)-15;
    int light=grit+wash/2+track/4;
    /* Two polished tyres on a four-metre tile. The fractured boundary
       helps the tread fade into wet aggregate or packed snow. */
    int centre=x>15?31-x:x;
    int path=centre-9+joints/19;
    if(path<0)path=-path;
    int tread=positive(4-path);
    light-=tread*6;
    if((grain&127)==11)light-=40;
    if(((grain>>10)&63)==54)light+=12;
    if(course_id==FROST || course_id==AURORA){
        int slush=positive(path*4-4+wash+track/2);
        body=blend(body,course_id==FROST?0xd5e0e1:0x809eaf,slush);
        if(course_id==AURORA && track>5)body=blend(body,0x6eaeaf,track*2);
        light-=tread*2;
    }else if(course_id==NEON || course_id==JADE){
        /* Long reflections broken up across the direction of travel. */
        int water=field(x+2,y-3,2,8);
        int glint=positive(water+wash/2+track/2-5);
        int neon=course_id==NEON;
        unsigned reflected=neon?(centre==x?0x699bb4:0xd69c74):0xb6c7bc;
        int strength=neon?glint*2:glint;
        if((grain&7)==0)strength/=3;
        body=blend(body,reflected,strength);
        light=light/2-tread*4;
    }else if(course_id==ORBIT){
        /* Flush panels with paired fasteners and a dark drainage slot. */
        if(!y||!x)light-=81;
        else if(x==1||y==1)light+=18;
        if((y==3||y==29)&&(x==3||x==29))light+=42;
        if(x>=14&&x<18&&(y&3)==2)light-=46;
    }else{
        if(course_id==MESA||course_id==LAGOON)
            body=blend(body,course_id==MESA?0xc28c5e:0xd4b788,positive(11+wash/2+path*2));
        if(course_id==EMBER)body=blend(body,0x241e23,positive(wash+track));
        if(worn){
            int fracture=6+field(x+1,y,4,4)/8;
            if(x==fracture && y>7 && y<25)light-=66;
            if(y>5 && y<18 && x>16 && x<26)
                light-=x==17||y==6?47:19;
        }
    }
    return tint(body,light);
}
static unsigned verge(int x,int y,unsigned grain,int wash){
    unsigned earth=theme->ground;
    int gravel=(int)(grain&31)-18;
    int boundary=7+wash/8+(int)((grain>>8)&3);
    int root=field(x-9,y+1,2,4);
    if(course_id==CLOVER||course_id==JADE||course_id==SAKURA){
        unsigned shade=course_id==JADE?0x214636:0x465331;
        earth=blend(earth,shade,78+2*root);
        if(x<boundary)earth=blend(earth,0x977c59,160-8*x);
        else if((grain&7)==0)earth=blend(earth,0xc5c091,85);
        if(course_id==SAKURA && (grain&15)==4)earth=0xe1aca2;
        gravel+=root/2;
    }else if(course_id==FROST||course_id==AURORA){
        /* Meltwater at the heated verge, blue undersides on snowbanks. */
        int drift=boundary+root/9;
        if(x<drift)earth=blend(earth,0x334353,77+(drift-x)*10);
        if(x==drift)gravel+=43;
        gravel=gravel/2+root/4;
    }else if(course_id==NEON||course_id==ORBIT){
        gravel/=3;
        if(!(x&15)||!(y&15))gravel-=63;
        else if((x&15)==1||(y&15)==1)gravel+=19;
        if(x<4)earth=blend(earth,0x101c2d,(y&1)?146:41);
        if(course_id==NEON && x>4)earth=blend(earth,0x6397a8,positive(root+wash));
    }else{
        if(course_id==LAGOON)earth=blend(earth,0x9d8761,positive(root+14));
        if(course_id==MESA)earth=blend(earth,0xb3704b,positive(wash+root));
        if((grain&15)==2)gravel+=31;
        if((grain&31)==19)gravel-=56;
    }
    if(x<8)gravel-=(8-x)*9;
    return tint(earth,gravel+wash);
}
static unsigned landscape(int x,int y,unsigned grain,int wash){
    unsigned rim=theme->rim;
    if(course_id==LAGOON||course_id==NEON||course_id==AURORA){
        int chop=field(x,y,2,8),spark=positive(chop+wash/3-9);
        unsigned reflected=course_id==LAGOON?0xe3e6cd:course_id==NEON?0xbb937c:0x82c4c9;
        rim=blend(rim,reflected,spark*3);
        return tint(rim,(int)(grain&15)-8+chop/3+wash/2);
    }
    if(course_id==EMBER){
        int vein=(x+field(x,y,8,8)/7+y/4)&15;
        if(vein==3 && wash>0)return tint(0xc45e2e,wash);
        rim=blend(0x3d3133,rim,vein<6?170:89);
    }else if(course_id==CLOVER||course_id==JADE||course_id==SAKURA){
        rim=blend(theme->ground,0x434f30,96+2*wash);
        if(course_id==CLOVER && (x&7)==4)wash-=13;
    }else if(course_id==MESA){
        rim=blend(rim,0xe2b184,positive(wash*2+field(x,y,2,8)));
    }else if(course_id==FROST){
        rim=blend(rim,0xe7edee,104+wash*2);
    }else if(course_id==ORBIT && (!x||!(y&15)))wash-=67;
    return tint(rim,(int)(grain&31)-16+wash);
}
static void paint(void){
    for(int y=0;y<32;y++)for(int x=0;x<32;x++){
        int i=y*32+x;
        unsigned grain=grain32(x,y);
        int wash=(field(x,y,8,8)+field(x+6,y+7,4,4))/2;
        textures[0][i]=to565(asphalt(x,y,grain,wash,0));
        /* Reuse the second road tile for tunnel lighting on covered routes. */
        if(theme->tunnel_start){
            float dx=(x>15?x-15.5f:15.5f-x)-6.f,dy=y-15.5f;
            int glow=(int)(84.f-4*dx*dx-.44f*dy*dy);
            unsigned floor=blend(0x252b35,theme->accent,positive(glow+wash/2));
            textures[1][i]=to565(tint(floor,(int)(grain&15)-7+wash/3));
        }else textures[1][i]=to565(asphalt(31-x,y,grain32(x+13,y+9),wash,1));
        textures[3][i]=to565(landscape(x,y,grain,wash));
        textures[4][i]=to565(verge(x,y,grain,wash));
        textures[7][i]=to565(verge(x,31-y,grain32(x+17,y+9),-wash));
        int chip=positive((int)(grain&31)+wash/2);
        if((x==0||x==7) && (grain&2))chip+=71;
        if((grain&31)==19)chip+=67;
        textures[8][i]=to565(tint(0xe7e4d6,-chip));
        textures[9][i]=to565(tint(0xf5ba55,-chip));
        /* Galvanised rolled steel with bolted joints and amber reflectors. */
        int rib=y&15;
        int relief=(rib<6?rib*9:46-(rib-6)*10)-20;
        if(x==0||x==31)relief-=41;
        if((x==1||x==30)&&rib==6)relief+=68;
        unsigned metal=blend(0x707983,theme->accent,18);
        if(x>=13&&x<18&&y>12&&y<21){
            relief+=32;
            if(x>=14&&x<17&&y>13&&y<20)metal=0xe2a34d;
        }
        textures[5][i]=to565(tint(metal,relief+(int)(grain&7)));
        textures[6][i]=to565(tint(0xb87c38,relief));
    }
    s3r_environment(to565(theme->fog));
    daylight_init();
}

/* Split points lie on the original chords. This keeps the painted edges,
   kerbs and verge watertight while halving affine distortion close up. */
static void pavement(float d,float e,float x,float y,int inside,int segment){
    V a=road_pt(d,-x,0),b=road_pt(d,x,0),c=road_pt(e,y,0),f=road_pt(e,-y,0);
    if(inside||e-d<5.f){
        mapped(a,b,c,f,inside,inside?1:(x+y)*.25f,1);
        return;
    }
    /* Break long spans on metre stations. Lay a tile every four metres
       across the road so tapers do not stretch the aggregate. */
    float t=((int)((d+e)*.5f+.5f)-d)/(e-d);
    V left=pt(a.x+(f.x-a.x)*t,0,a.z+(f.z-a.z)*t);
    V right=pt(b.x+(c.x-b.x)*t,0,b.z+(c.z-b.z)*t);
    unsigned salt=grain32(segment,segment/32);
    int patch=!theme->tunnel_start && (salt&3)==0;
    float v=e-d>10.f?2.f:1.f;
    float u=(x+y)*((salt&8)?-.25f:.25f);
    mapped(a,b,right,left,0,u,v);
    mapped(left,right,c,f,patch,u,(salt&16)?-v:v);
}


static void strip(float d,float e,float a,float b,float y,unsigned color){
    quad(road_pt(d,a,y),road_pt(d,b,y),road_pt(e,b,y),road_pt(e,a,y),color);
}
static void gantry(void){
    group(-1);
    for(int s=-1;s<=1;s+=2){
        V a=road_pt(0,9.74f*s,0);
        box(pt(a.x-.44f,0,a.z-.44f),pt(a.x+.44f,7,a.z+.44f),0x16325a);
        box(pt(a.x-.5f,1,a.z-.5f),pt(a.x+.5f,3,a.z+.5f),theme->accent);
    }
    for(int i=-10;i<10;i++)for(int j=0;j<2;j++){
        float x=i*.99f,h=5.6f+j*.74f;
        quad(road_pt(0,x,h),road_pt(0,x+.99f,h),road_pt(0,x+.99f,h+.74f),road_pt(0,x,h+.74f),
             (i+j)&1?0x111733:0xffffff);
    }
    quad(road_pt(0,-9.9f,7.08f),road_pt(0,9.9f,7.08f),road_pt(0,9.9f,7.6f),road_pt(0,-9.9f,7.6f),theme->accent);
    /* Geometry keeps the finish checks square even at the low chase
       camera angle, where a single wide affine texture would shear. */
    group(88);
    for(int row=0;row<2;row++)for(int i=-8;i<8;i++)
        strip(row,row+1,i*1.025f,(i+1)*1.025f,.027f,((i+row)&1)?0xffffff:0x172436);
}
/* Road, paint, kerb and barrier share the two exact station widths.
   No offset is derived from a previous segment or from the camera. */
static void ribbon(float d,float e,int s,float x,float y,float a,float b,float h,unsigned color){
    quad(road_pt(d,s*(x+a),h),road_pt(d,s*(x+b),h),
         road_pt(e,s*(y+b),h),road_pt(e,s*(y+a),h),color);
}
static float margin(float d,int s){
    float k=s*(road_heading(d+4)-road_heading(d-4))*.125f;
    return k>.023f?.95f/k:42.f;
}
/* A concrete or basalt retaining bank with a sloping face and a weathered
   cap, set behind the crash rail. The elevation follows local curvature. */
static float bank_top(float d){
    float k=road_heading(d+6)-road_heading(d-6);
    if(k<0)k=-k;
    if(k>.48f)k=.48f;
    return .78f+k*1.65f;
}
static void outer_bank(float d,float e,float left,float right,int side,unsigned salt){
    int night=course_id==NEON || course_id==ORBIT;
    int stone=course_id==EMBER || course_id==MESA || course_id==JADE;
    unsigned rock=stone?blend(theme->ridge,0x524d4c,73):night?0x303c49:0x777a74;
    float h=bank_top(d),k=bank_top(e);
    V a=road_pt(d,side*(left+1.06f),-.06f),b=road_pt(e,side*(right+1.06f),-.06f);
    V c=road_pt(e,side*(right+1.43f),k),f=road_pt(d,side*(left+1.43f),h);
    quad(a,b,c,f,blend(rock,0x191f29,25+(salt&31)));
    quad(f,c,road_pt(e,side*(right+1.86f),k),road_pt(d,side*(left+1.86f),h),
         night?blend(theme->accent,0x353e52,125):blend(rock,0xe1d6b9,89));
}
static void course(void){
    int island=course_id==LAGOON || course_id==NEON || course_id==EMBER || course_id==AURORA;
    int pieces=(design_m[course_id]+9)/10*2;
    if(pieces>372)pieces=372;
    float span=lap_m/pieces;
    for(int i=0;i<pieces;i++){
        if(!(i%3))group(-1);
        float a=i*span,b=i+1==pieces?lap_m:(i+1)*span;
        float signed_bend=road_heading(b)-road_heading(a);
        float bend=signed_bend;
        if(bend<0)bend=-bend;
        /* Shorter chords in hairpins keep even the outside rail aligned. */
        int cuts=1+(int)(bend/.24f);
        if(cuts>4)cuts=4;
        float d=a;
        for(int k=0;k<cuts;k++){
            float e=k+1==cuts?b:a+(b-a)*(k+1)/cuts;
            float x=road_width(d),y=road_width(e);
            int inside=inside_tunnel((d+e)*.5f);
            pavement(d,e,x,y,inside,i+k);
            unsigned salt=grain32(i,k+i/32);
            if(!(i&1) && i && !k && x>6.2f){
                float end=d+(e-d)*.65f;
                mapped(road_pt(d,-.086f,.016f),road_pt(d,.086f,.016f),
                       road_pt(end,.086f,.016f),road_pt(end,-.086f,.016f),8,.25f,1);
            }
            for(int s=-1;s<=1;s+=2){
                int warning=x<6.9f || y<6.9f || bend>.17f;
                unsigned kerb=((i+k)&1)?(warning?0xc4462b:blend(theme->edge,0x665954,68)):0xdedbcf;
                if(!inside && s*signed_bend>.12f){
                    /* Inside kerbs have a raised crown and a falling outer
                       facet. Keep the inner toe at the painted road edge. */
                    V l=road_pt(d,s*(x+.31f),.14f),r=road_pt(e,s*(y+.31f),.14f);
                    quad(road_pt(d,s*(x+.07f),.084f),l,r,road_pt(e,s*(y+.07f),.084f),kerb);
                    quad(l,road_pt(d,s*(x+.65f),.03f),road_pt(e,s*(y+.65f),.03f),r,
                         blend(kerb,0x28272e,58));
                }else ribbon(d,e,s,x,y,.07f,.65f,.084f,kerb);
                quad(road_pt(d,s*(x-.14f),.009f),road_pt(d,s*(x+.07f),.084f),
                     road_pt(e,s*(y+.07f),.084f),road_pt(e,s*(y-.14f),.009f),blend(kerb,0x131a2d,42));
                unsigned marked=salt>>(s>0?12:3);
                if(!inside && !(marked&7)){
                    mapped(road_pt(d,s*(x-.47f),.017f),road_pt(d,s*(x-.28f),.017f),
                           road_pt(e,s*(y-.28f),.017f),road_pt(e,s*(y-.47f),.017f),
                           warning?9:8,.25f,2);
                }else{
                    unsigned paint=warning?0xffd137:inside?theme->accent:0xeae9df;
                    ribbon(d,e,s,x,y,-.47f,-.28f,.017f,blend(paint,0x414344,(marked&3)*8));
                }
                float shore=(island&&s<0)?12.25f:13.5f;
                mapped(road_pt(d,s*(x+.6f),-.04f),road_pt(d,s*shore,-.04f),
                     road_pt(e,s*shore,-.04f),road_pt(e,s*(y+.6f),-.04f),
                     (marked&4)?4:7,1,(marked&8)?2.f:-2.f);
                if(!inside && ((i/4)%4!=1 || island || x<8.15f || warning)){
                    float u=s*(x+.74f),v=s*(y+.74f);
                    V l=road_pt(d,u,-.05f),r=road_pt(e,v,-.05f);
                    V top_l=road_pt(d,u,.63f),top_r=road_pt(e,v,.63f);
                    if((course_id==NEON || course_id==ORBIT) && (i&3)<2)
                        quad(l,r,top_r,top_l,warning?0xb87a37:blend(0x343d54,theme->accent,89));
                    else mapped(l,r,top_r,top_l,warning && (i&1)?6:5,e-d>10.f?3.f:2.f,1);
                    ribbon(d,e,s,x,y,.74f,.98f,.63f,0xb8babb);
                    if(s*signed_bend<-.16f)outer_bank(d,e,x,y,s,salt);
                }
            }
            d=e;
        }
    }
    /* Undercut the near verge. Limit the inside edge to less than the
       local radius, otherwise the shoulder folds onto itself at an apex. */
    for(int i=0;i<pieces/2;i++){
        if(!(i%3))group(-1);
        float d=2*i*span,e=2*i+2==pieces?lap_m:(2*i+2)*span;
        for(int k=-1;k<=1;k+=2){
            float md=margin(d,k),me=margin(e,k);
            mapped(road_pt(d,k*10.75f,-.39f),road_pt(d,k*md,-.39f),
                   road_pt(e,k*me,-.39f),road_pt(e,k*10.75f,-.39f),3,3,1);
        }
    }
    gantry();
}

#include "landmarks.h"

int circuit_init(void){
    if(!lap_m)track_select(0);
    paint();
    s3r_mesh_begin();
    course();track_landmarks();scenery();tunnel();tunnel_trim();roadside();
    int bad=s3r_mesh_end(0);
    if(!bad){
        if(s3r_model_reserve_tail(RACERS_V,RACERS_T))return 1;
        if(s3r_set_perspective(8)!=S3R_OK || s3r_set_mipmaps(32767)!=S3R_OK ||
           s3r_set_shadows(1)!=S3R_OK)return 1;
    }
    return bad || view.storage>MAX_TRIS-RACERS_T || view.stored_vertices>MAX_VERTS-RACERS_V || view.groups>1188;
}
