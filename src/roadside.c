/* Track furniture. Local X runs across the road, Z follows the lap.
   All foundations and sign edges stay outside the painted shoulders. */
#include "tracks.h"

enum {
    STEEL=0x657582, ZINC=0xb6c4c9, NIGHT=0x273843, RUBBER=0x242937,
    IVORY=0xf2efda, AMBER=0xffbc26, TANGERINE=0xf26722, SEA=0x186e81,
    RED=0xce3535, DENIM=0x234568, SKY=0x4fa9bc
};
static float station;
static V here(float x,float y,float z){return road_pt(station+z,x,y);}
static void face(float x,float y,float z,float w,float h,unsigned c){
    quad(here(x-w,y,z),here(x+w,y,z),here(x+w,y+h,z),here(x-w,y+h,z),c);
}
/* Closed boxes with their ends square to the circuit, including the
   pitched support beams that hold the luminaires and canopy. */
static void beam(float a,float y,float b,float top,float z,float r,float h,unsigned c){
    V l=here(a,y,z-r),u=here(b,top,z-r),v=here(b,top,z+r),w=here(a,y,z+r);
    V L=here(a,y+h,z-r),U=here(b,top+h,z-r),T=here(b,top+h,z+r),W0=here(a,y+h,z+r);
    quad(l,u,U,L,c);quad(u,v,T,U,c);quad(v,w,W0,T,c);quad(w,l,L,W0,c);
    quad(L,U,T,W0,c);quad(l,w,v,u,c);
}
static void block(float x,float y,float z,float w,float h,float r,unsigned c){
    beam(x-w,y,x+w,y,z,r,h,c);
}
/* Tapered bollards share one short-distance group across the lane. */
static void upright(float x,int left){
    V a[2],b[2],c[2],d[2];
    for(int i=0;i<2;i++){
        float y=i?1.15f:-.07f,r=i?.123f:.16f;
        a[i]=here(x-r,y,-r);b[i]=here(x+r,y,-r);
        c[i]=here(x+r,y,r);d[i]=here(x-r,y,r);
    }
    quad(a[0],b[0],b[1],a[1],NIGHT);
    quad(b[0],c[0],c[1],b[1],STEEL);
    quad(c[0],d[0],d[1],c[1],NIGHT);
    quad(d[0],a[0],a[1],d[1],STEEL);
    quad(a[1],b[1],c[1],d[1],IVORY);
    face(x,.8f,-.176f,.115f,.24f,left?AMBER:0xff6340);
}
static void chevron(float x,int dir){
    for(int j=-1;j<=1;j+=2){
        float y=1.9f+j*.495f;
        quad(here(x-dir*.43f,y,-.18f),here(x-dir*.02f,y,-.18f),
             here(x+dir*.45f,1.9f,-.18f),here(x+dir*.04f,1.9f,-.18f),RUBBER);
    }
}
static void turn(int signed_distance){
    int dir=signed_distance>0?1:-1;
    station=(float)(dir*signed_distance);
    float x= -dir*(road_width(station)+2.48f);
    group(80);
    face(x,-.06f,0,.105f,1.48f,ZINC);
    face(x,1.15f,-.12f,1.29f,1.5f,NIGHT);
    face(x,1.21f,-.14f,1.23f,1.38f,IVORY);
    face(x,1.28f,-.16f,1.15f,1.24f,AMBER);
    chevron(x-.54f,dir);chevron(x+.54f,dir);
}
/* Yellow gates signal a taper before the rails start closing in. The
   black silhouettes mirror the centre lines of a narrowing carriageway. */
static void narrow_sign(int d){
    station=d;
    group(76);
    for(int j=-1;j<=1;j+=2){
        float x=j*(road_width(station)+1.91f);
        face(x,-.1f,0,.11f,1.77f,STEEL);
        face(x,1.11f,-.04f,.88f,2.08f,NIGHT);
        face(x,1.18f,-.08f,.81f,1.94f,AMBER);
        for(int s=-1;s<=1;s+=2){
            float u=x+s*.48f;
            face(u,1.38f,-.14f,.11f,.65f,NIGHT);
            quad(here(u-.11f,2.03f,-.14f),here(u+.11f,2.03f,-.14f),
                 here(u+.11f-s*.27f,2.85f,-.14f),here(u-.11f-s*.27f,2.85f,-.14f),NIGHT);
        }
    }
}
static void lamp(int signed_distance){
    int s=signed_distance<0?-1:1;
    station=(float)(s*signed_distance);
    float x=s*(road_width(station)+1.63f);
    group(73);
    block(x,-.08f,0,.29f,.8f,.28f,NIGHT);
    block(x,.72f,0,.11f,5.68f,.105f,STEEL);
    beam(x,6.15f,x-s*1.42f,6.78f,0,.11f,.19f,ZINC);
    block(x-s*1.64f,6.66f,0,.57f,.27f,.26f,NIGHT);
    float a=x-s*1.19f,b=x-s*2.08f;
    quad(here(a,6.64f,-.2f),here(b,6.64f,-.2f),here(b,6.64f,.2f),here(a,6.64f,.2f),0xffedb1);
}
static void lights(void){
    station=0;group(78);
    block(0,5.27f,-.24f,2.93f,.25f,.15f,ZINC);
    for(int s=-1;s<=1;s+=2)block(s*2.46f,5.28f,-.14f,.075f,.52f,.1f,STEEL);
    for(int i=-2;i<=2;i++){
        float x=i*1.12f;
        block(x,4.22f,-.28f,.48f,1.07f,.21f,NIGHT);
        V center=here(x,4.75f,-.57f);
        for(int j=0;j<8;j++){
            float a=j*.78539816f,b=((j+1)&7)*.78539816f;
            float u=rcos(a),v=rsin(a),q=rcos(b),t=rsin(b);
            V l=here(x+.315f*u,4.75f+.315f*v,-.54f);
            V r=here(x+.315f*q,4.75f+.315f*t,-.54f);
            quad(l,r,here(x+.42f*q,4.75f+.42f*t,-.5f),here(x+.42f*u,4.75f+.42f*v,-.5f),RUBBER);
            tri(center,l,r,j<4?0x87ffa2:0x20c56d);
        }
    }
}
/* Four stepped rows, a folded roof and a front handrail for each bay. */
static void stand(float d,int s,int bay){
    station=d;group(78);
    for(int j=0;j<4;j++){
        float x=s*(10.32f+.82f*j),y=.89f+.48f*j;
        block(x,-.08f,0,.41f,y+.08f,2.72f,0x9ba4a3);
        block(x,y,0,.325f,.21f,2.52f,(j+bay)&1?DENIM:SKY);
    }
    block(s*13.18f,-.08f,2.52f,.104f,5.48f,.104f,STEEL);
    beam(s*9.67f,4.85f,s*13.64f,5.32f,0,2.75f,.16f,IVORY);
    block(s*9.67f,4.61f,0,.079f,.39f,2.75f,bay&1?RED:SEA);
    block(s*9.85f,1.31f,0,.062f,.085f,2.75f,ZINC);
    block(s*9.85f,0,2.5f,.055f,1.31f,.055f,ZINC);
}
static void bunting(float d,int side){
    station=d;group(69);
    float x=side*9.93f;
    block(x,-.05f,0,.051f,4.16f,.052f,ZINC);
    for(int i=0;i<6;i++){
        float t=i/6.f,u=(i+1)/6.f;
        float a=3.92f-2.26f*t*(1-t),b=3.92f-2.26f*u*(1-u);
        V l=here(x,a,t*6),r=here(x,b,u*6);
        quad(l,r,here(x,b+.049f,u*6),here(x,a+.049f,t*6),STEEL);
        tri(l,r,here(x+side*.21f,(a+b)*.5f-.66f,t*6+.53f),i%3==0?RED:i%3==1?AMBER:SEA);
    }
}
void roadside(void){
    int length=track_length(course_id);
    /* Single reflectors on long straights. Leave the corners to the
       warning boards so silhouettes never compete with the arrows. */
    int step=length>2700?60:48;
    for(int d=48;d<length-32;d+=step){
        if(inside_tunnel(d))continue;
        float turn=road_heading(d+24)-road_heading(d-24);
        if(turn<-.17f || turn>.17f)continue;
        station=(float)d;group(57);
        int left=(d/step)&1;
        upright((left?-1:1)*(road_width(station)+.74f),left);
    }
    int next=32;
    for(int d=32;d<length-28;d+=4){
        if(inside_tunnel(d))continue;
        if(road_width(d-4)>=7.94f && road_width(d)<7.94f && !inside_tunnel(d-20))
            narrow_sign(d-20);
        if(d<next)continue;
        float bend=road_heading(d+15)-road_heading(d-15);
        if(bend>.31f || bend<-.26f) {
            turn(bend>0?d:-d);
            next=d+((bend>.74f || bend<-.74f)?18:36);
        }
    }
    /* Lamps belong to the boulevard, service yards and tunnel mouths.
       Wild sectors rely on the reflective edge paint and hazard signs. */
    if(course_id==NEON || course_id==ORBIT || course_id==AURORA){
        for(int i=1;i*64<length-24;i++){
            int d=i*64;
            int portal=d-theme->tunnel_start;
            int street=course_id==NEON && (d<430 || (d>1240 && d<1720) || d>2300);
            int apron=course_id==ORBIT && (d<340 || (d>2100 && d<2450));
            if(!inside_tunnel(d) && (street || apron || (portal>=-58 && portal<123)))
                lamp((i&1)?d:-d);
        }
    }
    lights();
    int remote=course_id==MESA || course_id==EMBER || course_id==JADE || course_id==AURORA;
    for(int j=0;j<(remote?2:3);j++){
        stand(4.f+5.5f*j,-1,j);
        stand(length-16.f+5.5f*j,1,j);
    }
    if(course_id==LAGOON || course_id==CLOVER || course_id==SAKURA){
        for(int i=0;i<3;i++){
            bunting(3.f+6*i,1);
            bunting(length-20.f+6*i,-1);
        }
        station=21;group(65);block(9.93f,-.05f,0,.051f,4.16f,.052f,ZINC);
        station=length-2;group(65);block(-9.93f,-.05f,0,.051f,4.16f,.052f,ZINC);
    }
}
