/* Native LCD overlay. All coordinates are screen-relative. Only write to
   this DMA slice, never to an adjacent slice or the source render target. */
#include "kart.h"

#define RGB(r,g,b) ((((r)&248)<<8)|(((g)&252)<<3)|((b)>>3))
enum {
    NAVY=RGB(11,26,52), INK=RGB(6,15,34), BLUE=RGB(22,60,94),
    CYAN=RGB(64,245,255), ICE=RGB(186,235,249), WHITE=0xffff,
    GOLD=RGB(255,216,45), ORANGE=RGB(255,123,32), RED=RGB(255,67,70)
};
typedef struct { uint16_t *dst; int y0,y1; } Panel;

#include "captions.h"
static int english;
void kart_set_english(int enabled){english=enabled!=0;}
static void ink(Panel *p,int x,int y,const Caption *t,unsigned c);

/* Five-column display alphabet. Each byte is one row, MSB on the left. */
static const uint8_t glyph[][7]={
    {14,27,27,27,27,27,14},{6,14,6,6,6,6,15},
    {30,3,3,14,24,24,31},{30,3,3,14,3,3,30},
    {3,7,15,27,31,3,3},{31,24,24,30,3,3,30},
    {14,24,24,30,27,27,14},{31,3,3,6,6,12,12},
    {14,27,27,14,27,27,14},{14,27,27,15,3,3,14},
    {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},
    {15,16,16,16,16,16,15},{30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
    {15,16,16,23,17,17,15},{17,17,17,31,17,17,17},
    {31,4,4,4,4,4,31},{7,2,2,2,2,18,12},
    {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},
    {14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14},{17,17,17,17,10,10,4},
    {17,17,17,21,21,27,17},{17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
    {1,1,2,4,8,16,16},{0,4,4,0,4,4,0},{0,0,0,0,0,6,6},
    {0,0,0,0,0,0,0}
};

static inline int clampi(int a,int lo,int hi){return a<lo?lo:(a>hi?hi:a);}
static inline int high(int a,int b){return a>b?a:b;}
static inline int low(int a,int b){return a<b?a:b;}
static inline void line(Panel *p,int x,int end,int y,unsigned c){
    if(y<p->y0 || y>=p->y1)return;
    x=high(0,x);end=low(320,end);
    uint16_t *d=p->dst+(y-p->y0)*320;
    for(;x<end;x++)d[x]=(uint16_t)c;
}
/* Parallelogram with a six-pixel bevel per 24 display rows. */
static void plate(Panel *p,int x,int y,int w,int h,unsigned c){
    for(int j=high(y,p->y0);j<low(y+h,p->y1);j++){
        int a=x+(y+h-1-j)/4;
        line(p,a,a+w,j,c);
    }
}
static void label(Panel *p,int x,int y,const char *s,int scale,unsigned c){
    int h=7*scale,first=high(y,p->y0),end=low(y+h,p->y1);
    if(first>=end)return;
    for(;*s;s++,x+=6*scale){
        unsigned a=(unsigned char)*s;
        int n=a>='0'&&a<='9'?a-'0':a>='A'&&a<='Z'?a-'A'+10:
              a=='/'?36:a==':'?37:a=='.'?38:39;
        for(int j=first;j<end;j++){
            unsigned bits=glyph[n][(j-y)/scale];
            int u=x+(y+h-1-j)/5;
            for(int k=0;k<5;k++,u+=scale)
                if(bits&(16u>>k))line(p,u,u+scale,j,c);
        }
    }
}
static void flags(Panel *p,int x,int y,int w,int h,int unit){
    for(int j=high(y,p->y0);j<low(y+h,p->y1);j++){
        int start=x+(y+h-1-j)/4;
        for(int i=0;i<w;i+=unit)
            line(p,start+i,start+low(i+unit,w),j,((j-y)/unit+i/unit)&1?NAVY:WHITE);
    }
}
static void top(Panel *p,const Race *r){
    int rank=clampi(r->place,1,4),lap=clampi(r->lap,1,3);
    unsigned accent=rank==1?GOLD:CYAN;
    char pos[]={(char)('0'+rank),0},round[]={(char)('0'+lap),'/', (char)('0'+r->laps),0};
    if(r->mode!=MODE_TIME){
    plate(p,4,6,60,30,INK);
    plate(p,5,5,59,29,NAVY);
    plate(p,5,5,4,29,accent);
    plate(p,10,5,23,29,BLUE);
    flags(p,39,8,24,6,3);
    label(p,13,9,pos,3,INK);label(p,12,8,pos,3,accent);
    label(p,35,17,"/4",2,WHITE);
    plate(p,5,33,28,2,accent);

    }else{
        plate(p,5,6,61,23,INK);
        if(english)label(p,10,14,"TIME TRIAL",1,CYAN);
        else ink(p,11,10,&Z_TIMER,CYAN);
    }
    plate(p,242,5,68,21,INK);
    plate(p,243,5,67,19,NAVY);
    plate(p,243,5,3,19,CYAN);
    if(english)label(p,250,11,"LAP",1,CYAN);
    else ink(p,253,9,&Z_LAP,CYAN);
    label(p,273,7,round,2,WHITE);
    unsigned t=r->elapsed/10u,ss=(t/100u)%60u,mm=(t/6000u)%100u;
    char clock[]={(char)('0'+mm/10u),(char)('0'+mm%10u),':',
        (char)('0'+ss/10u),(char)('0'+ss%10u),'.',
        (char)('0'+t/10u%10u),(char)('0'+t%10u),0};
    plate(p,251,25,58,12,INK);
    label(p,256,27,clock,1,ICE);
}
static void speedo(Panel *p,const Race *r){
    int v=clampi((int)(r->speed+.5f),0,999);
    char digits[]={(char)(v>=100?'0'+v/100:' '),(char)(v>=10?'0'+v/10%10:' '),
                   (char)('0'+v%10),0};
    unsigned hot=r->boost>.001f;
    plate(p,218,195,89,32,INK);
    plate(p,219,194,88,31,NAVY);
    plate(p,223,194,84,2,hot?GOLD:CYAN);
    label(p,225,198,digits,3,INK);
    label(p,224,197,digits,3,hot?GOLD:WHITE);
    label(p,279,204,"KM/H",1,ICE);
    for(int i=0;i<3;i++)plate(p,282+i*7,215,4,5,hot?ORANGE:CYAN);
    /* Active boost shows remaining duration. Otherwise show charge. */
    int level=clampi((int)((hot?r->energy:r->charge)*66.f+.5f),0,66);
    plate(p,219,223,88,12,INK);
    for(int i=0;i<11;i++){
        int x=237+6*i,n=clampi(level-6*i,0,5);
        plate(p,x,225,5,7,BLUE);
        if(n)plate(p,x,225,n,7,hot?(i<7?ORANGE:GOLD):(i<8?CYAN:GOLD));
    }
    line(p,256,257,224,WHITE);line(p,256,257,233,WHITE);
    /* Two-tone flame, including a separate, smaller tongue. */
    static const uint16_t shape[11]={2,6,14,30,62,190,254,255,127,62,28};
    for(int j=high(p->y0,223);j<low(p->y1,234);j++){
        int b=j-223;
        for(int i=0;i<8;i++)if(shape[b]&(128>>i)){
            int x=224+i+(10-b)/4;
            line(p,x,x+1,j,b>=6&&i>=3&&i<=5?WHITE:(hot?ORANGE:GOLD));
        }
    }
}
static void course(Panel *p,const Race *r){
    int done=clampi((int)(70.f*r->lap_progress+.5f),0,70);
    float drift=r->skid;
    if(drift<0.f)drift=-drift;
    if(drift>.08f){
        unsigned c=drift>.7f?GOLD:CYAN;
        plate(p,9,203,62,15,INK);
        int sliding=r->drift>.08f || r->drift<-.08f;
        if(english)label(p,14,207,sliding?"DRIFT":"SLIP",1,c);
        else ink(p,16,204,sliding?&Z_HDRIFT:&Z_SLIP,c);
        for(int k=0;k<3;k++){
            for(int j=high(206,p->y0);j<low(215,p->y1);j++){
                int a=j<210?j-206:214-j;
                int x=47+k*7+(r->skid<0?4-a:a);
                line(p,x,x+3,j,drift*3.f>k?c:BLUE);
            }
        }
    }
    plate(p,4,220,87,15,INK);
    plate(p,9,226,70,3,BLUE);
    if(done)plate(p,9,226,done,3,CYAN);
    flags(p,80,222,9,9,3);
    plate(p,8+done,223,3,9,GOLD);
}
static void event(Panel *p,const Race *r){
    char n[]={(char)('0'+clampi(r->count,0,3)),0};
    int finish=r->phase==1;
    if(!english && (finish || !r->count)){
        const Caption *t=finish?&Z_FLAG:&Z_LAUNCH;
        int x=160-t->w/2,y=finish?72:68;
        plate(p,x-24,y-4,t->w+46,33,INK);
        flags(p,x-18,y+3,12,20,4);flags(p,x+t->w+7,y+3,12,20,4);
        ink(p,x,y,t,finish?GOLD:CYAN);
        return;
    }
    const char *text=finish?"FINISH":(r->count>0?n:"GO");
    int scale=finish?3:4;
    int w=((finish?6:r->count>0?1:2)*6-1)*scale;
    int x=160-w/2-2,y=finish?75:68;
    if(finish){
        plate(p,x-23,y-5,w+46,32,INK);
        flags(p,x-19,y+1,12,20,4);flags(p,x+w+6,y+1,12,20,4);
    }
    label(p,x-2,y,text,scale,INK);label(p,x+2,y,text,scale,INK);
    label(p,x,y-2,text,scale,INK);label(p,x,y+3,text,scale,INK);
    label(p,x,y,text,scale,(finish||r->count>0)?GOLD:CYAN);
}

static const Caption *const tracks[]={&Z_MAP0,&Z_MAP1,&Z_MAP2,&Z_MAP3,&Z_MAP4,&Z_MAP5,&Z_MAP6,&Z_MAP7,&Z_MAP8,&Z_MAP9};
static const Caption *const cars[]={&Z_CAR0,&Z_CAR1,&Z_CAR2,&Z_CAR3,&Z_CAR4};
static const Caption *const paints[]={&Z_PAINT0,&Z_PAINT1,&Z_PAINT2,&Z_PAINT3,&Z_PAINT4,
                                      &Z_PAINT5,&Z_PAINT6,&Z_PAINT7,&Z_PAINT8,&Z_PAINT9};
static const Caption *const modes[]={&Z_RIVAL,&Z_TIMER,&Z_AUTO};
static unsigned to16(unsigned v){return ((v>>8)&0xf800)|((v>>5)&0x7e0)|((v>>3)&31);}
static unsigned mix(unsigned a,unsigned b,int t){
    if(t>=15)return b;
    unsigned u=((a|(a<<16))&0x7e0f81f)*(16-t);
    unsigned v=((b|(b<<16))&0x7e0f81f)*t;
    unsigned c=((u+v)>>4)&0x7e0f81f;
    return (c|(c>>16))&65535;
}
static void stamp(Panel *p,int x,int y,int w,int h,const uint8_t *data,unsigned c){
    for(int j=high(y,p->y0);j<low(p->y1,y+h);j++){
        unsigned base=(j-y)*w;
        uint16_t *out=p->dst+(j-p->y0)*320;
        for(int i=high(0,-x);i<low(w,320-x);i++){
            unsigned a=data[(base+i)>>1];
            a=(base+i)&1?a&15:a>>4;
            if(a)out[x+i]=mix(out[x+i],c,a);
        }
    }
}
static int latin_width(const char *s,int large){
    const Letter *font=large?letters16:letters13;
    int w=0;
    for(;*s;s++)w+=font[(unsigned char)*s].advance;
    return w;
}
/* All Latin strings are fixed ASCII from the game or tools/labels.py. */
static void latin(Panel *p,int x,int y,const char *s,int large,unsigned c){
    if(y>=p->y1 || y+20<=p->y0)return;
    const Letter *font=large?letters16:letters13;
    const uint8_t *atlas=large?latin16:latin13;
    for(;*s;s++){
        const Letter *g=font+(unsigned char)*s;
        stamp(p,x+g->x,y+g->y,g->w,g->h,atlas+g->offset,c);
        x+=g->advance;
    }
}
static int caption_width(const Caption *t){
    return english && t->en?latin_width(t->en,t->size>=16):t->w;
}
static void ink(Panel *p,int x,int y,const Caption *t,unsigned c){
    if(english && t->en){
        latin(p,x,y+(t->size>=20?1:-1),t->en,t->size>=16,c);
    }else stamp(p,x,y,t->w,t->h,t->a,c);
}
static void centered(Panel *p,int y,const Caption *t,unsigned c){
    ink(p,160-caption_width(t)/2,y,t,c);
}
static void track_title(Panel *p,int id,int y,unsigned c){
    if(english){
        const char *name=track_name(id);
        latin(p,160-latin_width(name,1)/2,y,name,1,c);
    }else centered(p,y,tracks[id],c);
}
static void dim(Panel *p,int k){
    int n=320*(p->y1-p->y0);
    for(int i=0;i<n;i++)p->dst[i]=mix(p->dst[i],INK,k);
}
static void block2(Panel *p,int x,int y,int w,int h,unsigned c){
    for(int j=high(y,p->y0);j<low(y+h,p->y1);j++)line(p,x,x+w,j,c);
}
static void digit2(char *a,int n){
    a[0]='0'+n/10%10;a[1]='0'+n%10;
}
static void timecode(Panel *p,int x,int y,unsigned ms,int size,unsigned color){
    char a[]="00:00.00";digit2(a,ms/60000);digit2(a+3,ms/1000%60);digit2(a+6,ms/10%100);
    label(p,x,y,a,size,color);
}
static void keycap(Panel *p,int x,int y,const char *k,unsigned c){
    int w=k[1]?(k[2]?37:18):13;
    block2(p,x,y,w,13,c);label(p,x+(w==13?4:3),y+3,k,1,INK);
}
static void hint(Panel *p,const Caption *ok,const Caption *action){
    block2(p,0,218,320,22,INK);
    line(p,0,320,218,BLUE);
    for(int j=0;j<9;j++){
        int d=j<5?4-j:j-4;
        line(p,8+d,11+d,225+j,CYAN);
        line(p,24-d,27-d,225+j,CYAN);
    }
    ink(p,34,222,action,ICE);
    keycap(p,191,223,"B",ORANGE);ink(p,209,222,&Z_BACK,WHITE);
    keycap(p,249,223,"A",CYAN);ink(p,267,222,ok,WHITE);
}
static void choice(Panel *p,int x,int y,int w,const Caption *t,int active){
    plate(p,x-1,y+2,w+2,24,INK);
    plate(p,x,y,w,23,active?GOLD:NAVY);
    plate(p,x,y,3,23,active?ORANGE:BLUE);
    ink(p,x+18,y+3,t,active?INK:WHITE);
    if(active)for(int j=0;j<9;j++){
        int q=j>4?8-j:j;
        line(p,x+w-16+q,x+w-12+q,y+7+j,INK);
    }
}
static void header(Panel *p,const Caption *name,const char *tag){
    plate(p,-12,0,142,36,INK);
    plate(p,122,0,6,36,ORANGE);plate(p,131,0,3,36,GOLD);
    ink(p,12,7,name,WHITE);
    plate(p,223,8,105,18,INK);
    label(p,238,13,tag,1,CYAN);
}
static void title(Panel *p,const Race *r){
    /* Stacked racing wordmark with a slanted shadow and checkered flag. */
    flags(p,15,9,32,8,4);ink(p,56,5,&Z_TITLE,GOLD);
    plate(p,-12,25,145,28,INK);
    plate(p,-16,54,146,35,INK);
    label(p,14,27,"DRIFT",4,BLUE);
    label(p,12,24,"DRIFT",4,WHITE);
    label(p,11,57,"KART",5,RED);
    label(p,10,53,"KART",5,GOLD);
    plate(p,134,50,22,3,GOLD);plate(p,131,56,16,3,ORANGE);
    line(p,9,102,94,ORANGE);line(p,9,90,95,RED);
    const Caption *items[]={&Z_M_RACE,&Z_M_TIME,&Z_M_DEMO,&Z_M_HELP};
    for(int i=0;i<4;i++)choice(p,10,102+i*28,english?130:107,items[i],r->cursor==i);
    plate(p,169,201,160,20,INK);
    block2(p,181,208,6,6,r->pad?CYAN:GOLD);ink(p,194,203,r->pad?&Z_PAD:&Z_NOCON,ICE);
    block2(p,0,221,320,19,INK);
    label(p,11,227,"DRIFT KART  /  GP",1,ICE);
    keycap(p,140,224,"A",CYAN);ink(p,158,223,&Z_OK,WHITE);
    keycap(p,233,224,"BACK",ORANGE);ink(p,277,223,&Z_EXIT,WHITE);
}
static void garage(Panel *p,const Race *r){
    int id=r->car_id,shade=r->paint_id;
    header(p,&Z_GARAGE,"01  /  GARAGE");
    plate(p,-9,47,123,101,INK);
    label(p,11,53,"0",1,CYAN);char n[]="1 / 05";n[0]+=id;
    label(p,17,53,n,1,CYAN);label(p,11,english?74:66,kart_name(id),2,WHITE);
    if(!english)ink(p,12,84,cars[id],GOLD);
    const Caption *props[]={&Z_SPD,&Z_ACC,&Z_GRIP};
    for(int i=0;i<3;i++){
        ink(p,10,100+i*15,props[i],ICE);
        int v=car_stat(id,i);
        for(int j=0;j<10;j++)plate(p,42+j*6,104+i*15,5,7,j>=v?BLUE:i==0?ORANGE:i==1?GOLD:CYAN);
    }
    plate(p,-12,154,125,22,NAVY);
    ink(p,9,158,&Z_DYE,WHITE);
    if(english)label(p,50,162,paint_name(shade),1,ICE);
    else ink(p,43,158,paints[shade],ICE);
    block2(p,0,181,320,36,INK);
    for(int i=0;i<NPAINT;i++){
        int x=12+i*30;
        if(i==shade)plate(p,x-3,185,27,26,WHITE);
        plate(p,x-1,187,23,22,NAVY);
        plate(p,x,188,21,20,to16(kart_color(i)));
    }
    hint(p,&Z_NEXT,&Z_CHANGE);ink(p,english?80:105,222,&Z_PAINT,GOLD);
}
static void route(Panel *p,const Race *r,int x,int y,int size,int th,unsigned col){
    /* Draw connected line segments with rounded joins, clipped to this LCD strip. */
    if(p->y1<=y-th || p->y0>=y+size+th+1)return;
    for(int i=0;i<96;i++){
        int j=i==95?0:i+1;
        int a=y+(r->my[i]*size+50)/100,b=y+(r->my[j]*size+50)/100;
        if(high(a,b)+th<p->y0||low(a,b)-th>=p->y1)continue;
        int u=x+(r->mx[i]*size+50)/100,v=x+(r->mx[j]*size+50)/100;
        int dy=b-a,dx=v-u,steps=high(dy<0?-dy:dy,dx<0?-dx:dx);
        if(!steps)steps=1;
        for(int k=0;k<steps;k++){
            int xx=u+dx*k/steps,yy=a+dy*k/steps;
            block2(p,xx-th,yy-th,2*th+1,2*th+1,col);
        }
    }
}
/* The same 96 equally spaced stations drive the preview and the live
   marker. Interpolate to avoid jumping a whole station on long courses. */
static int map_position(const uint8_t *axis,int size,int phase){
    int i=phase>>8,t=phase&255;
    int next=i==95?0:i+1;
    return ((axis[i]*(256-t)+axis[next]*t)*size+12800)/25600;
}
static void select_screen(Panel *p,const Race *r){
    int id=r->track_id,diff=track_level(id);
    unsigned accent=to16(track_color(id));
    dim(p,11);
    header(p,&Z_TRACK,"02  /  SELECT");
    block2(p,8,47,149,161,NAVY);
    for(int i=0;i<9;i++){
        line(p,11,154,53+18*i,BLUE);
        block2(p,13+17*i,50,1,153,BLUE);
    }
    int pen=diff==3?1:2;
    route(p,r,21,59,120,pen+2,INK);
    route(p,r,21,59,120,pen,accent);
    int phase=(r->timer%(96*48))*256/48;
    int x=21+map_position(r->mx,120,phase),y=59+map_position(r->my,120,phase);
    block2(p,x-4,y-4,9,9,INK);block2(p,x-2,y-2,5,5,WHITE);
    flags(p,17+r->mx[0]*120/100,52+r->my[0]*120/100,12,6,3);
    ink(p,17,189,modes[r->mode],WHITE);
    char lap[]="1";lap[0]='0'+r->laps;
    if(english){
        label(p,100,189,lap,2,GOLD);
        latin(p,115,188,r->laps==1?"Lap":"Laps",0,WHITE);
    }else{label(p,119,189,lap,2,GOLD);ink(p,134,189,&Z_LAP,WHITE);}
    char n[]="00 / 10";digit2(n,id+1);
    label(p,171,49,n,2,WHITE);
    if(english){
        const char *name=track_name(id);
        latin(p,170,78,name,latin_width(name,1)<=144,accent);
    }else{
        ink(p,170,71,tracks[id],accent);label(p,171,97,track_name(id),1,ICE);
    }
    line(p,170,310,111,BLUE);
    char dist[]="0000";digit2(dist,r->metres/100);digit2(dist+2,r->metres);
    label(p,171,119,dist+(r->metres<1000),2,WHITE);
    ink(p,222,119,&Z_METRE,ICE);
    const Caption *level=diff==1?&Z_L1:diff==2?&Z_L2:&Z_L3;
    ink(p,307-caption_width(level),119,level,diff==1?CYAN:diff==2?GOLD:ORANGE);
    for(int i=0;i<3;i++)plate(p,170+45*i,140,42,5,i<diff?accent:BLUE);
    ink(p,170,156,&Z_BEST,ICE);
    if(r->best)timecode(p,170,177,r->best,2,WHITE);
    else ink(p,170,177,&Z_NO,ICE);
    for(int i=0;i<10;i++)plate(p,170+14*i,204,11,4,id==i?accent:BLUE);
    hint(p,&Z_GO,&Z_LINE);keycap(p,113,223,"X",GOLD);ink(p,132,222,&Z_LAPS,ICE);
}
static void help(Panel *p){
    dim(p,13);header(p,&Z_HELP,"HOW  TO  PLAY");
    const Caption *captions[]={&Z_LEFT,&Z_DRIVE,&Z_STOP,&Z_DRIFT,&Z_BOOST,&Z_HALT};
    const char *buttons[]={"L","A","B","X","Y","START"};
    for(int i=0;i<6;i++){
        int y=47+24*i;
        plate(p,21,y,274,21,i&1?NAVY:BLUE);
        keycap(p,33,y+4,buttons[i],i==4?CYAN:GOLD);
        ink(p,89,y+3,captions[i],WHITE);
        if(i>=1&&i<=4)label(p,262,y+7,i==1?"RT":i==2?"LT":i==3?"RB":"LB",1,ICE);
    }
    centered(p,196,&Z_TIP,GOLD);
    block2(p,0,218,320,22,INK);
    keycap(p,132,222,"B",ORANGE);ink(p,151,222,&Z_BACK,WHITE);
}
static void overlay(Panel *p,const Race *r){
    dim(p,11);
    int done=r->screen==UI_RESULTS;
    if(!done){
        header(p,&Z_PAUSE,"PIT  /  PAUSE");
        track_title(p,r->track_id,53,GOLD);
        if(!r->pad)centered(p,192,&Z_RECONNECT,ICE);
    }else{
        header(p,&Z_FINISH,"FINISH  LINE");
        int time=r->mode==MODE_TIME;
        if(!time){
            char rank[]="1/4";rank[0]='0'+r->place;
            label(p,20,52,rank,3,r->place==1?GOLD:WHITE);
        }else ink(p,19,55,&Z_TIMER,GOLD);
        timecode(p,113,48,r->elapsed,3,WHITE);
        if(r->mode!=MODE_DEMO){
            ink(p,22,80,r->record?&Z_NEWBEST:&Z_BEST,GOLD);
            if(r->best)timecode(p,90,80,r->best,2,CYAN);
        }else ink(p,22,80,&Z_AUTO,ICE);
        if(r->laps>1)for(int i=0;i<r->laps;i++)
            timecode(p,(r->laps==2?70:20)+101*i,102,r->laptime[i],1,ICE);
    }
    const Caption *opts[]={done?&Z_REPLAY:&Z_RESUME,done?&Z_SELECT:&Z_RETRY,&Z_HOME};
    for(int i=0;i<3;i++)choice(p,86,(done?121:87)+i*30,144,opts[i],i==r->cursor);
    block2(p,0,218,320,22,INK);ink(p,18,222,&Z_UPDOWN,ICE);
    keycap(p,244,222,"A",CYAN);ink(p,265,222,&Z_OK,WHITE);
}
static void race_ui(Panel *p,const Race *r){
    if(p->y0<37)top(p,r);
    if(p->y1>194){speedo(p,r);course(p,r);}
    if(p->y1>221 && !r->count){
        int offset=(int)(r->car[0].steer*26);
        plate(p,125,222,68,12,INK);
        block2(p,132,227,57,2,BLUE);
        block2(p,159,224,2,8,ICE);
        if(offset)block2(p,160+low(offset,0),227,offset<0?-offset:offset,2,ORANGE);
        block2(p,158+offset,225,4,6,offset?GOLD:CYAN);
    }
    if(r->backwards){
        int w=caption_width(&Z_WRONG)+17;
        plate(p,158-w/2,24,w,19,RED);
        centered(p,26,&Z_WRONG,WHITE);
    }
    if(r->phase && p->y0<103 && p->y1>64)event(p,r);
    if(r->flash>.01f){
        int w=1+(int)(r->flash*6);
        block2(p,0,0,w,240,RED);block2(p,320-w,0,w,240,RED);
    }
    /* Leave three pixels around the route for the car marker. */
    if(p->y0<106&&p->y1>39){
        route(p,r,12,42,60,1,INK);
        route(p,r,12,42,60,0,WHITE);
        int phase=clampi((int)(r->progress*(96*256)),0,96*256-1);
        int x=12+map_position(r->mx,60,phase),y=42+map_position(r->my,60,phase);
        block2(p,x-3,y-3,7,7,INK);block2(p,x-2,y-2,5,5,GOLD);
    }
    if((r->turn>.45f || r->turn<-.45f) && p->y0<23){
        int side=r->turn>0?1:-1;
        unsigned c=r->turn>1.56f || r->turn< -1.56f ? RED:GOLD;
        plate(p,137,5,43,16,INK);
        for(int j=0;j<11;j++)for(int n=-1;n<=1;n++){
            int q=j>5?10-j:j,x=156+n*10+side*(q-2);
            line(p,x,x+5,7+j,n==0?WHITE:c);
        }
    }
    if(p->y0<22 && r->narrow<6.6f){
        plate(p,107,5,23,16,INK);
        for(int j=0;j<12;j++){
            int half=clampi(j-3,0,4)+2;
            line(p,119-half-2,119-half,j+7,ORANGE);
            line(p,119+half,121+half,j+7,ORANGE);
        }
    }
    if(r->boost>.05f){
        if(english)label(p,263,183,"NITRO",1,CYAN);
        else ink(p,264,178,&Z_NITRO,CYAN);
    }
    if(r->mode==MODE_DEMO && p->y0<54){
        plate(p,253,39,56,english?11:15,INK);
        if(english)label(p,266,41,"DEMO",1,GOLD);
        else ink(p,270,40,&Z_DEMO,GOLD);
    }
}
/* Fade the finish flag out, then ease the results up over the live camera.
   The LCD task only needs to retain two unmodified scanlines at a time. */
static void finish_ui(Panel *p,const Race *r){
    if(r->timer<=FINISH_HOLD_MS){race_ui(p,r);return;}
    if(r->timer>=RESULTS_READY_MS){overlay(p,r);return;}
    const int start=FINISH_HOLD_MS+(RESULTS_READY_MS-FINISH_HOLD_MS)/5;
    int flag=r->timer<(unsigned)start;
    int t=flag?256*(start-(int)r->timer)/(start-FINISH_HOLD_MS)
              :256*((int)r->timer-start)/(RESULTS_READY_MS-start);
    int ease=(t*t*(768-2*t)+32768)>>16;
    int alpha=(15*ease+128)>>8;
    if(!alpha)return;
    int offset=flag?0:((256-t)*(256-t)*52+32768)>>16;
    uint16_t scene[320*2];
    for(int y=p->y0;y<p->y1;y+=2){
        int rows=low(2,p->y1-y);
        uint16_t *out=p->dst+320*(y-p->y0);
        for(int i=0;i<320*rows;i++)scene[i]=out[i];
        Panel layer={out,y-offset,y-offset+rows};
        if(flag)race_ui(&layer,r);
        else overlay(&layer,r);
        for(int i=0;i<320*rows;i++)out[i]=mix(scene[i],out[i],alpha);
    }
}
void kart_hud(uint16_t *dst,int y0,int rows,const Race *r){
    if(!dst || !r || rows<=0 || y0<0 || y0>=240)return;
    Panel p={dst,y0,y0+low(rows,240-y0)};
    switch(r->screen){
        case UI_TITLE:title(&p,r);break;
        case UI_GARAGE:garage(&p,r);break;
        case UI_TRACK:select_screen(&p,r);break;
        case UI_HELP:help(&p);break;
        case UI_PAUSE:overlay(&p,r);break;
        case UI_RESULTS:finish_ui(&p,r);break;
        case UI_LOADING:
            dim(&p,12);flags(&p,121,73,78,12,6);
            centered(&p,102,&Z_WAIT,WHITE);
            track_title(&p,r->track_id,135,CYAN);break;
        default:race_ui(&p,r);break;
    }
}
