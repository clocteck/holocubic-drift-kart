#pragma once
#include "tracks.h"

/* One landmark on a long tangent of each circuit. All dimensions in metres.
   Towers stand beyond the widest point in the whole segment. The independent
   groups allow the far end of a gallery to leave the view behind the car. */
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
static float arch_centre,arch_edge;
static V arch_pt(float x,float y,float z){return road_pt(arch_centre+z,x,y);}
static unsigned arch_shadow(unsigned c){return blend(c,0x192235,84);}
static unsigned arch_light(unsigned c){return blend(c,0xffeed6,39);}
static void arch_skin(V *a,V *b,unsigned color,int ends){
    for(int i=0;i<4;i++){
        int j=(i+1)&3;
        unsigned c=i==0?arch_shadow(color):i==2?arch_light(color):
                   i==1?color:blend(color,0x1a2432,41);
        quad(a[i],b[i],b[j],a[j],c);
    }
    if(ends){
        quad(a[0],a[1],a[2],a[3],color);
        quad(b[0],b[1],b[2],b[3],arch_shadow(color));
    }
}
static void arch_box(float x,float y,float z,float w,float h,float depth,unsigned c){
    V a[4],b[4];
    for(int k=0;k<4;k++){
        float u=x+(k==1||k==2?w:-w),v=y+(k<2?0:h);
        a[k]=arch_pt(u,v,z-depth);b[k]=arch_pt(u,v,z+depth);
    }
    arch_skin(a,b,c,1);
}
/* Open ends seat inside adjoining girders. Use a transverse section on
   the largest component so vertical braces and taut stays do not flatten. */
static void arch_rod(float x,float y,float z,float X,float Y,float Z,float r,unsigned c){
    float u=(X-x)*(X-x),v=(Y-y)*(Y-y),w=(Z-z)*(Z-z);
    int axis=u>v&&u>w?0:v>w?1:2;
    V a[4],b[4];
    for(int k=0;k<4;k++){
        float p=k==1||k==2?r:-r,q=k<2?-r:r;
        float dx=axis? p:0,dy=axis==1?0:axis==0?p:q,dz=axis==2?0:q;
        a[k]=arch_pt(x+dx,y+dy,z+dz);
        b[k]=arch_pt(X+dx,Y+dy,Z+dz);
    }
    arch_skin(a,b,c,0);
}

static void lagoon_span(void){
    unsigned oxide=0xb74f39,stays=0x7e4638;
    float w=arch_edge;
    for(int j=-1;j<=1;j+=2){
        float z=j*27.f;
        group(-1);
        for(int s=-1;s<=1;s+=2){
            float x=w*s;
            arch_box(x,-.48f,z,1.08f,3.27f,2.04f,0x848487);
            arch_box(x,2.79f,z,.81f,18.87f,1.21f,oxide);
            arch_box(x,21.66f,z,.99f,.82f,1.42f,0xe09c5e);
            arch_rod(x,6.8f,z,x*.53f,10.08f,z,.39f,oxide);
            arch_rod(x,15.4f,z,x*.66f,19.89f,z,.38f,oxide);
            arch_rod(x,21.35f,z,x,1.1f,j*51.f,.165f,stays);
        }
        arch_box(0,9.74f,z,w,.91f,.77f,oxide);
        arch_box(0,19.39f,z,w,1.37f,.77f,oxide);
    }
    for(int side=-1;side<=1;side+=2){
        float x=w*side;
        group(-1);
        arch_box(x,-.45f,0,.57f,1.84f,51,0xbcb29e);
        for(int i=-7;i<7;i++){
            float a=i/7.f,b=(i+1)/7.f;
            float y=6.7f+14.65f*a*a,h=6.7f+14.65f*b*b;
            arch_rod(x,y,27*a,x,h,27*b,.178f,stays);
            if(i>-7)arch_rod(x,1.37f,27*a,x,y,27*a,.075f,stays);
        }
    }
}
static void clover_truss(void){
    float w=arch_edge;
    unsigned oak=0x795035;
    for(int i=0;i<=5;i++){
        float z=10.8f*(i-2.5f);
        group(-1);
        for(int j=-1;j<=1;j+=2){
            float x=w*j;
            arch_box(x,-.58f,z,.44f,8.04f,.53f,oak);
            arch_box(x,-.55f,z,.77f,1.84f,.74f,0x898175);
            arch_rod(x,4.14f,z,.58f*x,7.21f,z,.28f,0xaf8054);
            arch_rod(x,7.34f,z,0,10.59f,z,.24f,oak);
            if(i==5)continue;
            arch_rod(x,1.26f,z,x,7.23f,z+10.8f,.23f,0x936648);
            arch_rod(x,7.23f,z,x,1.26f,z+10.8f,.23f,0x66412e);
            float e=(w+1.14f)*j;
            quad(arch_pt(0,10.79f,z),arch_pt(e,7.31f,z),arch_pt(e,7.31f,z+10.8f),arch_pt(0,10.79f,z+10.8f),
                 j<0?0x554137:0x644f41);
            arch_box(e,7.09f,z+5.4f,.19f,.4f,5.4f,0x486150);
        }
        arch_box(0,6.98f,z,w+.32f,.48f,.33f,oak);
        arch_rod(0,7.4f,z,0,10.64f,z,.19f,0xc19b63);
    }
}
static void snow_gallery(void){
    float x=arch_edge;
    unsigned stone=0x718392;
    for(int i=0;i<9;i++){
        float z=8.f*(i-4);
        group(-1);
        arch_box(x,-.59f,z,.61f,8.79f,.68f,stone);
        arch_box(x,-.58f,z,.86f,1.86f,.92f,0x495767);
        arch_rod(x,4.49f,z,x-2.74f,7.29f,z,.46f,stone);
        arch_box(0,7.24f,z,x+1.08f,.93f,.69f,stone);
        arch_box(x-1.58f,7.04f,z,.83f,.21f,.28f,0xffcb82);
        if(i==8)break;
        arch_box(-x,-.58f,z+4,.68f,8.78f,4,0x576e80);
        arch_box(.21f,8.14f,z+4,x+1.47f,.58f,4,0xd5e5ea);
        /* An asymmetric wedge of compacted snow hangs over the open side. */
        float a=9.14f+.33f*(i%3),b=9.14f+.33f*((i+1)%3);
        V p[4],q[4];
        for(int k=0;k<4;k++){
            float u=k==1||k==2?x+1.49f:-x-1.21f;
            p[k]=arch_pt(u,k<2?8.71f:k==2?a:11.2f,z);
            q[k]=arch_pt(u,k<2?8.71f:k==2?b:11.2f,z+8);
        }
        arch_skin(p,q,0xe2edf2,i==0||i==7);
    }
}

/* A continuous series of irregular vault cross-sections. The short desert
   arch has exposed abutments, the glacial passage a blue folded interior. */
static void rock_vault(int ice){
    enum { SECTIONS=12 };
    int spans=ice?10:7;
    float w=arch_edge,step=ice?7.8f:4.6f;
    V lower[2][SECTIONS+1],upper[2][SECTIONS+1];
    for(int i=0;i<=spans;i++){
        V *a=lower[i&1],*b=upper[i&1],*p=lower[(i+1)&1],*q=upper[(i+1)&1];
        float z=step*(i-spans*.5f);
        float h=ice?8.9f+.63f*(i%4):12.3f+.47f*(i%3);
        for(int j=0;j<=SECTIONS;j++){
            int s=j<=6?-1:1;
            float chip=((j*7+i*11)%13)*.074f;
            float t=(j-1)*.314159265f,u=rcos(t),v=rsin(t);
            float edge=(i==0?1:i==spans?-1:0)*chip;
            int col=j==0||j==SECTIONS;
            float x=col?s*(w+chip):-(w+.62f*chip)*u;
            float y=col?-.66f:5.13f+(h-5.f)*v+chip;
            float shoulder=ice?1.82f:4.95f;
            a[j]=arch_pt(x,y,z-edge);
            b[j]=arch_pt(x+s*shoulder*(1-.68f*v)+.57f*chip,col?-.68f:
                         y+shoulder*(1.17f+.46f*v)+chip,z+edge);
        }
        if(i==0)continue;
        group(-1);
        for(int j=0;j<SECTIONS;j++){
            int k=j+1;
            unsigned grain=((i*11+j*19)%7)*7;
            unsigned rim=ice?0x80adbb:0xb46843;
            unsigned body=ice?0x284e70:0x6f3c2c;
            if(ice && (j==4||j==7||j==9))body=0x417d91;
            if(!ice && (j==0||j==11))body=0x984d34;
            quad(p[j],p[k],a[k],a[j],blend(body,rim,grain));
            quad(q[j],q[k],b[k],b[j],blend(rim,0xffd2ad,grain));
            if(i==1)quad(p[j],q[j],q[k],p[k],blend(rim,0xf6d2ad,grain+14));
            if(i==spans)quad(a[j],b[j],b[k],a[k],blend(rim,0xbfe5f0,grain));
            if(ice && j>2&&j<9 && (i+3*j)%4==0){
                V tip=p[j];
                tip.y-=1.22f+grain*.034f;
                V lip=p[k];lip.y-=.07f;
                tri(p[j],lip,tip,0x67bec5);
                tri(a[j],p[j],tip,0x457e99);
                tri(a[j],lip,tip,0x345776);
            }
        }
        if(!ice)for(int s=-1;s<=1;s+=2){
            float x=(w+2.19f)*s;
            arch_rod(x,-.68f,z-step*.55f,x+s*2.1f,7.51f+(i%4),z-step*.32f,
                     1.33f,0x99452c);
            arch_box(s*(w+5.27f),2.38f,z-step*.5f,.88f,.63f,step*.5f,0xd48c56);
        }
    }
}


static void lacquer_walk(void){
    float w=arch_edge;
    unsigned red=0xa93e2a,dark=0x482b2b;
    for(int j=-1;j<=1;j+=2){
        float z=14.f*j;
        group(-1);
        for(int i=-1;i<=1;i+=2){
            float x=w*i;
            arch_box(x,-.61f,z,1.09f,2.47f,2.88f,0x73645f);
            for(int k=-1;k<=1;k+=2){
                float u=z+k*2.16f;
                arch_box(x,1.85f,u,.44f,5.97f,.46f,red);
                arch_box(x,6.84f,u,.77f,.71f,.79f,0xbd8351);
                arch_rod(x,4.91f,u,x*.6f,7.66f,u,.27f,red);
            }
            if(j<0)arch_box(x,7.31f,0,.54f,.91f,14,red);
        }
        arch_box(0,7.53f,z,w+1.21f,.81f,3.09f,dark);
        for(int k=-1;k<=1;k+=2){
            float u=z+k*2.92f;
            arch_box(0,8.34f,u,w+1.17f,.33f,.21f,red);
            arch_box(0,9.74f,u,w+1.21f,.2f,.23f,0x562e29);
            for(int i=-4;i<=4;i++)arch_box(w*.25f*i,8.64f,u,.14f,1.1f,.15f,red);
            arch_box(0,10.16f,u,w+1.37f,.55f,.64f,0x314140);
        }
        for(int k=-1;k<=1;k+=2){
            float x=k*(w+1.37f);
            arch_rod(x,10.43f,z+2.92f,x+k*2,11.11f,z+2.92f,.29f,0x334644);
            arch_rod(x,10.43f,z-2.92f,x+k*2,11.11f,z-2.92f,.29f,0x334644);
        }
    }
}
/* A single ship-to-shore gantry faces the water. The lifted container is
   above the vehicle clearance, leaving the road visible under its floor. */
static void quay_crane(void){
    unsigned steel=0xc16746,shadow=0x37455c,edge=0xffbf7e;
    float w=arch_edge;
    for(int i=-1;i<=1;i+=2){
        float x=i*w;
        group(-1);
        for(int j=-1;j<=1;j+=2){
            float z=j*13.f;
            arch_box(x,-.45f,z,.88f,2.71f,3.47f,shadow);
            arch_rod(x,2.13f,z,x,15.42f,j*5.2f,.83f,steel);
            arch_rod(x,2.13f,z,x,14.85f,j*13.51f,.38f,steel);
            arch_rod(x,13.6f,z,x,15.21f,j*5.2f,.38f,steel);
        }
        arch_box(x,14.8f,0,1.06f,1.07f,16.3f,steel);
        arch_box(x,2.04f,0,.51f,.79f,13.31f,steel);
    }
    for(int j=-1;j<=1;j+=2){
        float z=j*3.f;
        group(-1);
        arch_box(-4,15.84f,z,w+12,.99f,.58f,steel);
        arch_box(-4,18.18f,z,w+12,.37f,.47f,edge);
        arch_box(w,16.77f,z,.59f,9.38f,.6f,steel);
        arch_rod(w,25.96f,z,-w-15.7f,18.41f,z,.17f,0x738697);
        arch_rod(w,25.96f,z,w+7.8f,18.41f,z,.18f,0x738697);
        for(int i=-6;i<6;i++){
            float u=(w+12)/6.f;
            arch_rod(i*u-4,i&1?16.81f:18.28f,z,(i+1)*u-4,i&1?18.28f:16.81f,z,.14f,steel);
        }
    }
    group(-1);
    arch_box(w,25.92f,0,.76f,.61f,3.69f,edge);
    arch_box(w+4.61f,12.87f,0,2.47f,2.97f,3.93f,shadow);
    arch_box(-w+1.61f,12.11f,0,1.76f,3.74f,2.51f,0x437891);
    arch_box(-w+1.61f,11.91f,0,1.95f,.59f,2.75f,edge);
    arch_box(-2.63f,14.99f,0,3.44f,1.22f,3.72f,shadow);
    arch_box(-2.63f,8.11f,0,3.39f,2.74f,1.63f,0x246071);
    for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
        arch_rod(-2.63f+i*2.89f,10.81f,j*1.41f,-2.63f+i*3.14f,15.17f,j*2.28f,.082f,0x717d8c);
        arch_box(-2.63f+i*3.26f,8.02f,j*1.61f,.16f,2.93f,.15f,0x82b0ae);
    }
}
static void forge_pipes(void){
    float w=arch_edge;
    unsigned metal=0x5e5453,fire=0xee873e;
    for(int i=-2;i<=2;i++){
        float z=i*16.f;
        group(-1);
        for(int j=-1;j<=1;j+=2){
            float x=w*j;
            arch_box(x,-.53f,z,.87f,2.34f,1.31f,0x443d3f);
            arch_box(x,1.81f,z,.46f,6.23f,.51f,metal);
            arch_rod(x,4.24f,z,x*.64f,7.57f,z,.31f,metal);
            if(i!=-2)arch_box(x,6.84f,z,.73f,.52f,.8f,fire);
            arch_box(x,8.08f,z,.44f,2.31f,.48f,metal);
        }
        arch_box(0,7.53f,z,w+.88f,.61f,.72f,0x514445);
        if(i==2)break;
        /* Insulated parallel pipes on the overhead rack. */
        for(int j=-1;j<=1;j+=2){
            float x=j*3.11f;
            for(int k=0;k<8;k++){
                float a=.78539816f*k,b=.78539816f*(k+1);
                float p=x+1.59f*rcos(a),h=9.71f+1.59f*rsin(a);
                float q=x+1.59f*rcos(b),y=9.71f+1.59f*rsin(b);
                quad(arch_pt(p,h,z),arch_pt(q,y,z),arch_pt(q,y,z+16),arch_pt(p,h,z+16),
                     k<4?0xb37752:k<6?0x6b4240:0x8c5650);
                if(i==-2)tri(arch_pt(x,9.71f,z),arch_pt(p,h,z),arch_pt(q,y,z),0x352932);
                if(i==1)tri(arch_pt(x,9.71f,z+16),arch_pt(p,h,z+16),arch_pt(q,y,z+16),0x352932);
            }
            arch_box(j*w,10.29f,z+8,.36f,.49f,8,fire);
            arch_rod(j*w,3.3f,z,j*w,10.36f,z+16,.23f,metal);
            arch_rod(j*w,10.36f,z,j*w,3.3f,z+16,.23f,metal);
        }
    }
}
/* A doubled arched aqueduct. Spring lines rise directly out of the
   abutments. Each arch has stone reveals on both approaches. */
static void jade_viaduct(void){
    float w=arch_edge;
    for(int j=-1;j<=1;j+=2){
        float z=j*14.f;
        group(-1);
        for(int i=-1;i<=1;i+=2){
            arch_box(i*(w+1.09f),-.6f,z,1.45f,6.42f,2.7f,0x68695b);
            arch_box(i*(w+1.09f),4.99f,z,1.74f,.73f,2.88f,0x9a9781);
            if(j<0)arch_box(i*(w+1.06f),11.88f,0,1.17f,.73f,14,0x565e50);
        }
        for(int i=0;i<14;i++){
            float a=i*.224399475f,b=(i+1)*.224399475f;
            V p[4],q[4];
            for(int k=0;k<4;k++){
                float depth=(k==0||k==3)?-2.56f:2.56f;
                float r=k<2?w:w+1.46f,h=k<2?5.62f:6.99f;
                p[k]=arch_pt(r*rcos(a),5.67f+h*rsin(a),z+depth);
                q[k]=arch_pt(r*rcos(b),5.67f+h*rsin(b),z+depth);
            }
            arch_skin(p,q,i%3?0x908b70:0xaba38b,0);
            for(int s=-1;s<=1;s+=2){
                float dz=z+s*2.46f;
                quad(arch_pt((w+1.41f)*rcos(a),5.67f+6.93f*rsin(a),dz),
                     arch_pt((w+1.41f)*rcos(b),5.67f+6.93f*rsin(b),dz),
                     arch_pt((w+1.41f)*rcos(b),13.02f,dz),
                     arch_pt((w+1.41f)*rcos(a),13.02f,dz),0x5b6053);
            }
        }
        arch_box(0,12.89f,z,w+4.12f,.89f,2.82f,0x6a7164);
        arch_box(0,13.78f,z,w+4.27f,.38f,3.06f,0x557856);
    }
}
static void orbital_dock(void){
    for(int j=0;j<6;j++){
        float z=(j-2.5f)*15.f,w=arch_edge+2.1f-.38f*j,h=13.2f-.94f*j;
        group(-1);
        for(int i=-1;i<=1;i+=2){
            float x=i*w,u=.51f*x;
            V a[4],b[4],p[4];
            for(int k=0;k<4;k++){
                float r=k<2?0:1.32f,side=k==0||k==3?-1.27f:1.27f;
                a[k]=arch_pt(x+i*r,-.55f,z+side);
                b[k]=arch_pt(x+i*r,h*.65f+.38f*r,z+side);
                p[k]=arch_pt(u+i*.39f*r,h+r,z+side);
            }
            arch_skin(a,b,0x697488,0);
            arch_skin(b,p,0xa8a9b8,0);
            arch_box(x+i*.63f,-.51f,z,1.05f,2.81f,1.71f,0x414c61);
            arch_box(x+i*.54f,2.29f,z,.79f,.49f,1.46f,0x90c8d7);
            arch_rod(x-i*.05f,h*.65f,z-1.24f,u,h,z-1.24f,.12f,0xb2e6fb);
            if(j<5)arch_rod(x+i*.82f,3.27f,z,x+i*.44f,3.27f,z+15,.21f,0x53647d);
        }
        arch_box(0,h,z,.51f*w+.47f,1.32f,1.27f,0x7a8598);
        arch_box(0,h-.24f,z,2.07f,.58f,1.48f,0x81cfe2);
    }
}
static void track_landmarks(void){
    static const uint16_t station[THEMES]={426,174,826,1460,553,2120,1965,1494,3333,2900};
    arch_centre=station[course_id];
    float width=0;
    for(int i=-52;i<=52;i++){
        float half=road_width(arch_centre+i);
        if(half>width)width=half;
    }
    arch_edge=width+1.89f;
    switch(course_id){
    case LAGOON:lagoon_span();break;
    case CLOVER:clover_truss();break;
    case FROST:snow_gallery();break;
    case MESA:rock_vault(0);break;
    case SAKURA:lacquer_walk();break;
    case NEON:quay_crane();break;
    case EMBER:forge_pipes();break;
    case JADE:jade_viaduct();break;
    case ORBIT:orbital_dock();break;
    case AURORA:rock_vault(1);break;
    }
}
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
