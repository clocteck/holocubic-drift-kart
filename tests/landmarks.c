/* Check the clearance under the main landmarks independently of the
   scenery and barriers. Probe all lanes, including nearby hairpins. */
#include <stdio.h>
#include <math.h>
#include "tracks.h"
Race race;
static uint16_t atlas[TEX_COUNT][1024];
enum { SAMPLES=21000 };
static V track[SAMPLES];
static float width[SAMPLES],gap;
static int n,bad;
static int nfaces;
static void probe(V p){
    if(p.y>=4.5f)return;
    for(int i=0;i<n;i++){
        float x=p.x-track[i].x,z=p.z-track[i].z;
        if(x*x+z*z>144.f)continue;
        float g=sqrtf(x*x+z*z)-width[i];
        if(g<gap)gap=g;
        if(g<.4f){bad=1;return;}
    }
}
static void test_tri(V a,V b,V c,unsigned rgb){
    float u=b.x-a.x,v=b.y-a.y,w=b.z-a.z,s=c.x-a.x,t=c.y-a.y,d=c.z-a.z;
    float x=v*d-w*t,y=w*s-u*d,z=u*t-v*s;
    if(x*x+y*y+z*z<1e-12f){printf("bad face %d\n",nfaces); bad=1;}
    nfaces++;
    if(a.y<4.5f||b.y<4.5f||c.y<4.5f){
        for(int i=0;i<=6;i++)for(int j=0;j<=6-i;j++)
           probe(pt(a.x+(u*i+s*j)/6,a.y+(v*i+t*j)/6,a.z+(w*i+d*j)/6));
    }
}
static void watch_quad(V a,V b,V c,V d,unsigned rgb){
    test_tri(a,b,c,rgb);test_tri(a,c,d,rgb);quad(a,b,c,d,rgb);
}
static void watch_tri(V a,V b,V c,unsigned rgb){
    test_tri(a,b,c,rgb);tri(a,b,c,rgb);
}
#define quad watch_quad
#define tri watch_tri
#include "landmarks.h"
#undef quad
#undef tri

int main(void){
    int errors=0;
    if(s3r_set_resolution(KART_WIDTH,KART_HEIGHT)||s3r_init(atlas,0))return 3;
    for(int id=0;id<NTRACK;id++){
        track_select(id);
        n=track_length(id)*4;
        if(n>SAMPLES)return 4;
        for(int i=0;i<n;i++){track[i]=road_pt(i*.25f,0,0);width[i]=road_width(i*.25f);}
        nfaces=bad=0;gap=100.f;
        s3r_mesh_begin();
        track_landmarks();
        int rc=s3r_mesh_end(0);
        printf("id=%d centre=%.0f nfaces=%d clearance=%.2f error=%d status=%d\n",
               id,arch_centre,nfaces,gap,bad,rc);
        errors+=rc || bad || !nfaces;
    }
    return errors!=0;
}
