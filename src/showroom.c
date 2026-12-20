#include "kart.h"

/* Fixed 192 x 144 artwork, painted once on entering the showroom.
   The 3D car and interface are separate and may animate over it. */
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("Os")
#endif
enum { SX=192, SY=144, SUN_X=145, SUN_Y=30, WATER=60 };
static inline int absi(int n){return n<0?-n:n;}
static inline int clampi(int n,int max){return n<0?0:n>max?max:n;}
static inline uint16_t rgb(unsigned v){
    return ((v>>8)&0xf800)|((v>>5)&0x7e0)|((v>>3)&31);
}
static unsigned blend(unsigned a,unsigned b,unsigned weight){
    unsigned redblue=((a&0xff00ff)*(256-weight)+(b&0xff00ff)*weight)&0xff00ff00;
    unsigned green=((a&0xff00)*(256-weight)+(b&0xff00)*weight)&0xff0000;
    return (redblue|green)>>8;
}
static void dot(int x,int y,unsigned c){
    if((unsigned)x<SX && (unsigned)y<SY)s3r_background[y][x]=rgb(c);
}
static void span(int x,int y,int n,unsigned c){
    if((unsigned)y>=SY)return;
    int end=clampi(x+n,SX);
    for(int i=x<0?0:x;i<end;i++)s3r_background[y][i]=rgb(c);
}
static void line(int x,int y,int u,int v,unsigned c){
    int dx=absi(u-x),dy=-absi(v-y),sx=u>x?1:-1,sy=v>y?1:-1,err=dx+dy;
    for(;;){
        dot(x,y,c);
        if(x==u && y==v)break;
        int t=2*err;
        if(t>=dy){err+=dy;x+=sx;}
        if(t<=dx){err+=dx;y+=sy;}
    }
}
static unsigned noise(unsigned a){
    a=(a^(a>>15))*0x2c1b3c6du;
    return a^(a>>16);
}

static void sunset(void){
    static const unsigned gradient[]={0x211951,0x452386,0x863db0,0xe3579e,0xff846f,0xffcf75};
    static const unsigned char stars[][2]={{37,12},{53,21},{97,6},{104,19},{115,13},{153,3},{184,8},{91,27}};
    for(int y=0;y<WATER;y++){
        int k=y/12;
        unsigned sky=blend(gradient[k],gradient[k+1],(y%12)*256/12);
        for(int x=0;x<SX;x++){
            int d=(x-SUN_X)*(x-SUN_X)+(y-SUN_Y)*(y-SUN_Y);
            int halo=clampi(226-d/10,200);
            unsigned c=blend(sky,0xff955c,halo*halo/256);
            s3r_background[y][x]=rgb(c);
        }
    }
    /* Fine streaks of reflected light under the cloud banks. */
    for(int i=0;i<12;i++){
        unsigned n=noise(i+61);
        int x=28+n%165,y=20+(n>>9)%28,width=8+(n>>3)%21;
        unsigned c=y>35?0xf56e92:0x9a469b;
        span(x,y,width,c);span(x+6,y-1,width/3,c);
        span(x-4,y+1,width+10,y>35?0xff9c86:0xd966ab);
    }
    for(unsigned i=0;i<sizeof stars/sizeof stars[0];i++){
        int x=stars[i][0],y=stars[i][1];
        if(i==4 || i==7){
            span(x-1,y,3,0xb483f8);dot(x,y-1,0xb483f8);dot(x,y+1,0xb483f8);
        }
        dot(x,y,0xffebc7);
    }
    for(int j=-23;j<=23;j++){
        if(j==0 || j==5 || j==9 || j==10 || j==14 || j==15 || j==18 || j==19 || j==20)continue;
        unsigned c=j<0?blend(0xfff8b3,0xffd447,(23+j)*11):
                       blend(0xffd447,0xff8b4a,j*11);
        int w=0;
        while((w+1)*(w+1)+j*j<548)w++;
        span(SUN_X-w,SUN_Y+j,2*w+1,c);
    }
}
typedef struct {unsigned char x,y;} Peak;
static void ridge(const Peak *p,unsigned c){
    for(int x=0;x<SX;x++){
        if(x==p[1].x)p++;
        int top=p[0].y+((p[1].y-p[0].y)*(x-p[0].x))/(p[1].x-p[0].x);
        if(noise(x)%5==0)top++;
        for(int y=top;y<WATER;y++)dot(x,y,c);
    }
}
static void harbor(void){
    static const Peak rear[]={{0,41},{42,29},{58,39},{79,30},{94,43},{103,40},
        {109,45},{116,42},{136,55},{146,57},{156,54},{166,43},{174,46},{192,33}};
    static const Peak front[]={{0,48},{59,40},{78,48},{87,44},{104,52},{111,48},
        {133,56},{140,60},{156,60},{168,51},{174,53},{192,42}};
    ridge(rear,0xab507c);
    ridge(front,0x663d81);
    /* Layered waterfront blocks with warm west-facing edges. */
    for(int layer=0;layer<2;layer++){
        for(int x=38;x<SX;){
            unsigned n=noise(x+layer*191);
            int w=3+n%5,h=3+((n>>6)%(layer?8:16));
            if(x<136 || x>158){
                if(x>122 && x<=136)h=h/2;
                int top=WATER-h;
                unsigned c=layer?0x262251:0x51316c;
                for(int y=top;y<WATER;y++){
                    span(x,y,w,c);
                    dot(x+(x>145?0:w-1),y,layer?0x84406b:0xe06a78);
                    if((y-top)%3==1)for(int j=1;j<w-1;j+=2)
                        if(noise(x*193+y*59+j)%4==0)dot(x+j,y,layer?0xffad69:0xf47b8d);
                }
                if(h>12){
                    span(x+1,top-1,w-2,c);
                    line(x+w/2,top-1,x+w/2,top-4,c);dot(x+w/2,top-4,0xffaf8c);
                }
            }
            x+=w+(n>>20)%3;
        }
    }
    for(int y=WATER;y<75;y++){
        int j=y-WATER;
        unsigned sea=blend(0xca6799,0x383384,j*17);
        for(int x=0;x<SX;x++){
            int glint=clampi(235-absi(x-SUN_X)*7-j*3,235);
            dot(x,y,blend(sea,0xff935c,glint));
        }
        for(int i=0;i<21;i++){
            unsigned n=noise(j*489+i);
            int x=n%SX;
            span(x,y,1+(n>>9)%10,absi(x-SUN_X)<10?0xffcc73:(n&4?0x65377c:0xed8195));
        }
        span(SUN_X-5+(int)(noise(y)%6),y,10-j/2,j<8?0xffe398:0xff9e80);
    }
}
static void palm(int x,int y,int base,int scale,unsigned ink){
    int dx=base-x,h=75-y;
    for(int j=0;j<h;j++){
        int u=x+dx*j*(j+h)/(2*h*h);
        int w=1+((j+4)*scale)/(h*44);
        span(u-w/2,y+j,w,ink);
        if(j%5==0 && j>12)dot(u-w/2-1,y+j,ink);
    }
    /* Arched ribs with split, downward pointing leaflets. */
    static const signed char crown[][3]={
        {-22,2,6},{-17,-8,5},{-8,-14,3},{6,-16,3},{16,-11,4},
        {23,-2,5},{18,9,6},{9,15,4},{-6,12,2},{-16,12,6}
    };
    for(unsigned i=0;i<sizeof crown/sizeof crown[0];i++){
        int w=crown[i][0]*scale/100,rise=crown[i][1]*scale/100;
        int bend=crown[i][2]*scale/100,dir=w<0?-1:1;
        int a=x,b=y;
        for(int k=1;k<=16;k++){
            int u=x+w*k/16,v=y+rise*k/16-(bend*k*(16-k))/64;
            line(a,b,u,v,ink);
            int len=(7-absi(8-k)/2)*scale/135;
            if(k<14)line(a,b+1,u,v+1,ink);
            if(k<15 && k%3!=1)line(u,v,u+dir*(len/2),v+len,ink);
            a=u;b=v;
        }
    }
    span(x-2,y+2,5,ink);
}
static void concourse(void){
    span(0,73,SX,0xffbc79);span(0,74,SX,0x8a396e);
    for(int y=75;y<SY;y++){
        unsigned c=blend(0x4a326a,0x101634,(y-75)*255/68);
        if(y==79 || y==84 || y==93 || y==108 || y==132)c=0x643c81;
        span(0,y,SX,c);
    }
    /* Pavement joints and converging lane lights. */
    for(int i=-8;i<=8;i++){
        int x=122+45*i;
        line(122+7*i,75,x,143,0x553578);
        if(i==0 || (i&1)==0)continue;
        unsigned c=i<0?0xff6763:0x42daff;
        for(int k=0;k<4;k++){
            int a=80+5*k*k,b=a+3+4*k;
            int x0=122+7*i+(a-75)*38*i/68,x1=122+7*i+(b-75)*38*i/68;
            line(x0,a,x1,b,c);line(x0+1,a,x1+1,b,c);
        }
    }
    for(int x=2;x<SX;x+=18){
        span(x,74,9,0xff855e);span(x+1,74,6,0xffdc91);
        span(x+1,76,4,0xb05185);
    }
}
static void turntable(void){
    /* Nested ellipses form the near and far rims of a raised turntable. */
    for(int x=60;x<=188;x++){
        int u=absi(x-124),h=0;
        while((h*2+1)*(h*2+1)*64*64<=44*44*(64*64-u*u))h++;
        int top=99-h,bottom=99+h;
        for(int y=top;y<=bottom;y++){
            int r2=u*u+8*(y-99)*(y-99);
            int shade=clampi((r2-340)/12,256);
            unsigned c=blend(0x121632,0x443c69,shade);
            if(r2>=3060 && r2<3340)c=0x685488;
            dot(x,y,c);
        }
        dot(x,top,0xff9972);dot(x,top+1,0xd35a7d);
        dot(x,bottom-1,0x8d6fbc);
        dot(x,bottom,0xa8ecff);
        for(int y=bottom+1;y<=bottom+7;y++){
            unsigned c=0x161735;
            if(y==bottom+1)c=0x495b98;
            if(y==bottom+6)c=0x412d64;
            if(y==bottom+4 && ((u>33 && u<55)||u<23))c=0x18c3ff;
            dot(x,y,c);
        }
        if(u<49 && (u%9<5))dot(x,bottom+9,0x524a8b);
    }
}
void showroom(void){
    sunset();
    harbor();
    palm(165,44,171,55,0x392252);
    palm(87,40,78,68,0x352053);
    palm(180,24,190,104,0x161639);
    palm(67,19,51,114,0x191539);
    concourse();
    turntable();
    /* Darken the menu side while keeping the silhouette intact. */
    for(int x=0;x<91;x++){
        int gain=8+clampi((x-20)*24/71,24);
        for(int y=0;y<SY;y++){
            unsigned v=s3r_background[y][x];
            unsigned p=(v|(v<<16))&0x07e0f81f;
            p=((p*gain)>>5)&0x07e0f81f;
            s3r_background[y][x]=(uint16_t)(p|(p>>16));
        }
    }
    if(W!=SX)for(int y=H-1;y>=0;y--)
        for(int x=W-1;x>=0;x--)s3r_background[y][x]=s3r_background[y*SY/H][x*SX/W];
}
