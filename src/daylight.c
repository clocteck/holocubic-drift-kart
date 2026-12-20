#include "tracks.h"
#define PAN 1024
#define SKY_LINES(h) (((h)*44/100+3)&~3)
#define SKY_ROWS SKY_LINES(H)
#define TAU 6.283185307f

/* Everything except the camera offset is baked once when the track loads.
   Heights are specified in the original 144-line camera projection. */
static uint16_t panorama[SKY_LINES(S3R_MAX_HEIGHT)][PAN] __attribute__((aligned(16)));
static int sky_width;
static unsigned noise(unsigned n){
    n=(n^(n>>16))*0x7feb352du;
    n=(n^(n>>15))*0x846ca68bu;
    return n^(n>>16);
}
static int sat(int v){return v<0?0:v>256?256:v;}
static int abs_i(int v){return v<0?-v:v;}
static float terrain(int x,int period,unsigned seed){
    x&=PAN-1;
    unsigned i=x/period;
    float u=(x%period)/(float)period;
    float a=(int)(noise(i+seed)&255)-128;
    float b=(int)(noise((i+1)%(PAN/period)+seed)&255)-128;
    return (a+(b-a)*u)*(1.f/128);
}
static float ridge(int x){
    unsigned s=course_id*619u;
    return 10.f*terrain(x,64,s)+4.5f*terrain(x,16,s+353u)
           +2.2f*terrain(x,8,s+151u)+.97f*terrain(x,2,s+291u);
}
/* Small uncorrelated offsets keep the low-contrast sky gradient continuous
   after RGB565 quantisation. Only the loader writes the panorama. */
static uint16_t dither(unsigned c,unsigned n){
    unsigned r=(c>>16)+(n&7),g=((c>>8)&255)+((n>>4)&3),b=(c&255)+((n>>8)&7);
    return ((r>255?255:r)>>3<<11)|((g>255?255:g)>>2<<5)|((b>255?255:b)>>3);
}
typedef struct { int base, cloud, sun, radius; unsigned top,shade; } Weather;
static const Weather weather[THEMES]={
    {40,  6,21,5,0xfff9e8,0xadaeb4},  /* marine haze */
    {39,  4,13,4,0xfffbed,0x9daab3},  /* sunlit fields */
    {28,  7,12,4,0xf8fcff,0xb5c3d5},  /* blowing snow */
    {32, 11,20,5,0xffe4c6,0xb59788},  /* dust */
    {35,  9,23,5,0xffe4cc,0xba9ca4},  /* sunrise */
    {32, 14,20,0,0xc7908d,0x313751},  /* evening port */
    {34,  5,23,6,0xe89169,0x54444b},  /* volcanic ash */
    {30,  1,18,4,0xf2f1dc,0x93acac},  /* morning mist */
    {37, 48,15,0,0,0},                /* orbital night */
    {30, 48,15,3,0,0}                 /* polar night */
};
/* A skyline with two depths of glass towers. Keep window groups aligned
   with each individual facade. Empty lots expose the far bank. */
static unsigned waterfront(unsigned sky,int x,int v,unsigned grain){
    int ix=(x+6)&(PAN-1);
    unsigned block=noise(ix>>4);
    int k=ix&15,w=8+(block&7),roof=14+(int)((block>>7)%28);
    int d=abs_i(2*k-w);
    if(d<3 && (block&128))roof-=4;
    if(v>30+(int)(noise(x>>3)&15)){
        sky=blend(0x435268,theme->horizon,52);
        if((grain&15)==0)sky=0xbc9f7b;
    }
    if(v>=roof && k<w){
        sky=k*3>w*2?0x213147:0x32445b;
        if(!(k%3))sky=blend(sky,0x101d32,64);
        if(k%3 && !((v-roof)&1) && (noise(ix/3+163*v)&7)<3)
            sky=(block&32)?0xc49d72:0x729ead;
        if(v==roof && k==w/2 && (block&4))sky=0xd9664a;
    }
    if(v>=43){
        sky=(v==46&&(grain&3)==0)?0xffb168:0x182638;
        if(v>=48)sky=blend(theme->rim,(block&16)?0x75bcd3:0xe8a468,
            (grain&31)+((k<3 || k>12)?((grain>>8)&63):0));
    }
    return sky;
}
void daylight_init(void){
    sky_width=W;
    const Weather *light=weather+course_id;
    int night=course_id==NEON||course_id==ORBIT||course_id==AURORA;
    int alpine=course_id==FROST||course_id==AURORA;
    unsigned seed=course_id*421u;
    unsigned stone=theme->ridge,horizon=theme->horizon;
    unsigned snow=night?0x99bdce:0xf0f2ec;
    int sun=sun_column();
    float unit=144.f/H;
    for(int x=0;x<PAN;x++){
        float crest=ridge(x),slope=ridge(x+3)-ridge(x-3);
        float near=45+ridge(x+379)*.53f+terrain(x,2,8)*1.15f;
        float mid=light->base+crest*(alpine?1.27f:.77f);
        float far=mid-3+ridge(x+101)*.63f;
        int distance=abs_i(x-sun);
        if(distance>PAN/2)distance=PAN-distance;
        float dx=distance*unit;
        float folds=terrain(x,4,181)+terrain(x,2,932)*.44f;
        int flank=sat(104+(int)(slope*21+folds*24));
        int cone=abs_i(((x+42)&255)-128);
        if(course_id==MESA){
            /* Resistant caprock over a softer slope. */
            float cap=terrain(x,32,713)*10+terrain(x,8,930)*5;
            mid=cap< -2?23+crest*.27f:cap>2?37+crest*.37f:30+cap*3.5f+crest*.3f;
            far=26+ridge(x+182)*.63f;
        }else if(course_id==JADE){
            float k=terrain(x,32,992);
            mid=38-22*k*k+crest*.35f;
            far=27+ridge(x+24)*1.14f;
            near-=3;
        }else if(course_id==SAKURA||course_id==EMBER){
            float summit=(course_id==EMBER?11.f:13.f)+cone*.5f+crest*.18f;
            if(summit<mid)mid=summit;
        }else if(course_id==LAGOON){
            mid=46+crest*.65f;
            near=50+ridge(x+66)*.42f;
        }
        /* Two broken cloud decks. Their altitude, thickness and shadow
           vary along the azimuth; small gaps expose the sky below. */
        float billow=terrain(x,16,seed+49)*4+terrain(x,4,seed+987)*1.75f+folds;
        float mass=terrain(x,64,seed+85)*10+billow-light->cloud+5;
        float bottom=24+terrain(x,128,seed+22)*5+terrain(x,32,seed+66)*1.6f+folds;
        float cirrus=9+terrain(x,128,seed+37)*4+terrain(x,8,seed+713)*.84f;
        float veil=terrain(x,64,seed+844)*7+billow*.68f+2;
        float puff[10];
        for(int k=0;k<10;k++)
            puff[k]=terrain(x+k,16,seed+75*k)*3+terrain(x+2*k,4,seed+75*k+15)*2;
        float angle=x*(TAU/PAN);
        float sheet=17+9*rsin(4*angle)+4*rsin(11*angle)+terrain(x,16,9)*2;
        int ray=102+(int)(terrain(x,4,36)*42+terrain(x,2,93)*14+terrain(x,64,711)*43);
        int sunlit=(int)(75-1.4f*dx);
        for(int y=0;y<SKY_ROWS;y++){
            float v=y*unit,dy=v-light->sun,dist=dx*dx+dy*dy;
            unsigned grain=noise((unsigned)y*PAN+x);
            int g=(int)(grain&15)-7;
            int f=sat((int)(v*(night?2.42f:5.2f)+v*v*(night?.077f:.027f)));
            unsigned sky=blend(theme->zenith,horizon,f);
            if(dist<7600)sky=blend(sky,night?0x789ccc:0xffdfaa,(int)(32400.f/(210.f+dist)));
            if(dist<(float)(light->radius*light->radius))sky=night?0xd1e0e9:0xfff9dc;
            if(night && (grain&511)==0 && v<25)sky=blend(sky,0xe7efff,55+(grain>>25));
            if(course_id==ORBIT){
                /* Oblique planet limb and a dim, banded terminator. */
                if(dist<255){
                    float side=x<sun?dx:-dx;
                    int illumination=sat(104+(int)(-dy*13+side*17+dist*.18f));
                    int band=abs_i((int)(dy+side*.32f+folds*.66f+21));
                    unsigned clouds=blend(0x32669f,0xd9deda,sat(48+(int)(folds*32)+g*4+((band%5)<2?109:0)));
                    sky=blend(0x10182a,clouds,illumination);
                    if(dist>218)sky=blend(sky,0xb4dbf6,illumination);
                }
            }else if(course_id==AURORA){
                float h=sheet-v;
                if(h> -2 && h<17){
                    int strength=(int)(h<0?(h+2)*ray*.5f:(17-h)*ray*(1.f/17));
                    sky=blend(sky,h>11?0x786ba8:0x60deb1,strength);
                }
            }else{
                float offset=v-cirrus;
                int w=sat((int)(veil*14-offset*offset*8)+g);
                if(w)sky=blend(sky,light->top,w);
                float depth=bottom-v;
                int k=(int)(v*.25f);
                float billows=k<9?puff[k]+(puff[k+1]-puff[k])*(v*.25f-k):0;
                float density=(mass+billows-depth)*(depth+1.4f);
                if(depth> -1.4f && density>0){
                    int lit=sat(46+(int)(depth*15+folds*17-billows*11)+g+sat(sunlit));
                    unsigned cloud=blend(light->shade,light->top,lit);
                    sky=blend(sky,cloud,sat((int)(density*11)+g));
                }
            }
            if(course_id==NEON)sky=waterfront(sky,x,(int)v,grain);
            else{
                if(v>=far)sky=blend(stone,horizon,sat(157+(int)((v-far)*3)+g/2));
                if(v>=mid){
                    float cut=v-mid;
                    int side=sat(45+flank/3+(int)(cut*2)+g);
                    if(course_id==MESA)side=sat(side+((int)(cut+crest*.2f)&3)*8);
                    sky=blend(stone,horizon,side);
                    if(alpine||(course_id==SAKURA&&mid<28)){
                        float cap=(course_id==SAKURA?24:34)-v-cut*.75f+folds*4;
                        if(cap>0)sky=blend(blend(stone,horizon,96),snow,sat(flank+56+g));
                    }
                    if(course_id==EMBER&&mid<30){
                        int ray_x=(int)(cone-(v-11)*.49f+folds*3);
                        if(abs_i(ray_x)<1 && v<29)sky=0xe28144;
                        if(cut<2 && cone<4)sky=0xffb868;
                    }
                    if(course_id==JADE)sky=blend(sky,0xc2d1c4,sat((int)((v-30)*10)));
                }
                if(v>=near)sky=blend(stone,theme->rim,sat(44+(int)((v-near)*5)+2*g));
                if(course_id==LAGOON&&v>48){
                    int glint=dx<16?(grain>>25):0;
                    sky=blend(theme->rim,0xffefd2,sat(29+g*2+glint));
                }else if(v>=52)sky=blend(theme->rim,stone,64);
            }
            panorama[y][x]=dither(sky,grain>>10);
        }
    }
}
void daylight_pan(float yaw){
    if(sky_width!=W)daylight_init();
    int off=((int)(yaw*(PAN/TAU)+PAN*2)-W/2)&(PAN-1);
    s3r_set_panorama(&panorama[0][0],PAN,SKY_ROWS,off,to565(theme->rim));
}
