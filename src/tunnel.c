/* Four-metre ribs with a shared five-panel cross-section. The wall
   chevrons are inset from the shell so they stay readable around bends. */
#include "tracks.h"

/* Stretch the entire cross-section, including portal trim and lighting,
   with the tunnel lane. Longitudinal stations and heights stay fixed. */
static V tunnel_pt(float d,float x,float y) {
    return road_pt(d,x*(8.2f/6.5f),y);
}

static void strip(float a,float b,float x,float y,float u,float v,unsigned col) {
    quad(tunnel_pt(a,x,y),tunnel_pt(a,u,v),tunnel_pt(b,u,v),tunnel_pt(b,x,y),col);
}
static void arch(float d,float f,float w,float top,float eave,unsigned col) {
    float s=w-2.4f;
    strip(d,f,-s,top,s,top,col);
    for(int j=-1;j<=1;j+=2){
        strip(d,f,j*w,-.8f,j*w,eave,col);
        strip(d,f,j*w,eave,j*s,top,col);
    }
}
static void portal(float d,float outward) {
    group(140);
    float f=d+outward*1.1f;
    arch(d,f,9.1f,9.1f,5.9f,0x232e5e);
    arch(d,f,7.6f,7.5f,4.7f,0x434475);
    for(int j=-1;j<=1;j+=2){
        quad(tunnel_pt(f,7.6f*j,-.8f),tunnel_pt(f,9.1f*j,-.8f),
             tunnel_pt(f,9.1f*j,5.9f),tunnel_pt(f,7.6f*j,4.7f),theme->accent);
        quad(tunnel_pt(f,7.6f*j,4.7f),tunnel_pt(f,9.1f*j,5.9f),
             tunnel_pt(f,6.7f*j,9.1f),tunnel_pt(f,5.2f*j,7.5f),theme->edge);
    }
    quad(tunnel_pt(f,-5.2f,7.5f),tunnel_pt(f,5.2f,7.5f),
         tunnel_pt(f,6.7f,9.1f),tunnel_pt(f,-6.7f,9.1f),0x15214f);
    f+=outward*.06f;
    for(int j=-1;j<=1;j+=2){
        for(int k=0;k<4;k++){
            float y=.16f+k*1.14f;
            quad(tunnel_pt(f,7.62f*j,y),tunnel_pt(f,9.08f*j,y+.47f),
                 tunnel_pt(f,9.08f*j,y+1),tunnel_pt(f,7.62f*j,y+.53f),0x302444);
        }
        for(int k=0;k<3;k++){
            float x=1.5f+k*1.52f;
            V a=tunnel_pt(f,(x-.9f)*j,8.3f),b=tunnel_pt(f,(x-.15f)*j,8.3f);
            for(int t=-1;t<=1;t+=2)
                quad(a,b,tunnel_pt(f,(x+.75f)*j,8.3f+t*.57f),
                     tunnel_pt(f,x*j,8.3f+t*.57f),0x5effff);
        }
    }
}
void tunnel(void) {
    int start=theme->tunnel_start;if(!start)return; portal(start,-1);
    for(int i=0;i<16;i++){
        float d=start+4*i, end=d+4;
        group(90);
        unsigned accent=(i&2)?theme->edge:theme->accent;
        arch(d,end,7.6f,7.5f,4.7f,(i&1)?0x263160:0x313968);
        if(!(i&1)) arch(d,d+.35f,7.43f,7.32f,4.57f,0x546192);
        for(int j=-1;j<=1;j+=2){
            float x=j*7.34f;
            strip(d,end,x,.6f,x,.91f,accent);
            strip(d,end,x,4.12f,x,4.31f,0x5aefff);
            strip(d,end,4.9f*j,7.24f,4.6f*j,7.24f,accent);
            strip(d+.45f,end-.45f,2.6f*j,7.17f,1.36f*j,7.17f,0xfffbdc);
            for(int k=0;k<2;k++){
                float z=d+.37f+k*1.51f;
                V a=tunnel_pt(z+.78f,x,2.49f),b=tunnel_pt(z+1.35f,x,2.49f);
                for(int t=-1;t<=1;t+=2)
                    quad(a,b,tunnel_pt(z+.57f,x,2.49f+t*1.14f),
                         tunnel_pt(z,x,2.49f+t*1.14f),accent);
            }
        }
    }
    portal(start+64,1);
}

/* The trim is local to the tunnel. Short-range groups retain the coarse
   fluorescent strips in the distance, then reveal the frames and louvers. */
static void duct(float a,float b,int side,float x,float y,float radius){
    static const unsigned tones[8]={0x26344b,0x445779,0x93abbe,0x687c91,
                                    0x465979,0x29334c,0x192031,0x21283e};
    for(int k=0;k<8;k++){
        float t=k*.785398163f,u=(k+1)*.785398163f;
        strip(a,b,side*(x+radius*rcos(t)),y+radius*rsin(t),
              side*(x+radius*rcos(u)),y+radius*rsin(u),tones[k]);
    }
}
void tunnel_trim(void){
    if(!theme->tunnel_start)return;
    for(int i=0;i<16;i++){
        float a=theme->tunnel_start+4.f*i,b=a+4.f;
        group(50);
        for(int sign=-1;sign<=1;sign+=2){
            float x=7.23f*sign;
            /* Service kerb, kick plate and buried conduit. */
            strip(a,b,x,-.05f,x,.31f,0x151c33);
            strip(a,b,x,.31f,sign*7.58f,.35f,0x828db1);
            strip(a,b,x-.018f*sign,.22f,x-.018f*sign,.29f,(i&1)?0xf8ab36:0xe8f7ff);
            duct(a,b,sign,6.64f,5.05f,.16f);
            duct(a,b,sign,6.36f,5.48f,.12f);
            duct(a+.14f,a+.36f,sign,6.64f,5.05f,.203f);
            /* Recessed housings, reflected cyan along the lower rail. */
            strip(a+.22f,b-.22f,sign*1.22f,7.28f,sign*2.79f,7.28f,0x131c32);
            strip(a+.22f,b-.22f,sign*1.22f,7.28f,sign*1.33f,7.11f,0x88a1bc);
            strip(a+.22f,b-.22f,sign*2.79f,7.28f,sign*2.64f,7.11f,0x6a89a7);
            for(int k=0;k<3;k++){
                float d=a+.43f+1.52f*k;
                strip(d,d+.077f,sign*1.2f,7.09f,sign*2.79f,7.09f,0x344760);
            }
            for(int k=0;k<4;k++){
                float d=a+.2f+k;
                strip(d,d+.6f,sign*7.31f,1.1f,sign*7.31f,1.155f,0x6676b6);
            }
        }
        group(35);
        for(int sign=-1;sign<=1;sign+=2){
            float x=sign*7.30f;
            strip(a+.20f,a+2.44f,x,3.34f,x,4.00f,0x101828);
            for(int k=0;k<6;k++){
                float y=3.38f+.098f*k;
                strip(a+.26f,a+2.38f,x,y,sign*7.24f,y+.043f,0x8598bb);
            }
            strip(a+2.72f,a+3.61f,x,1.04f,x,1.78f,0x992f25);
            strip(a+2.78f,a+3.53f,sign*7.27f,1.12f,sign*7.27f,1.71f,0xe66b3b);
            strip(a+2.96f,a+3.36f,sign*7.25f,1.34f,sign*7.25f,1.52f,0xfff3bd);
        }
    }
}
