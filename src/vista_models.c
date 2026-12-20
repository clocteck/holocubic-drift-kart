/* Reusable, metre-scale meshes. Positive Z follows the road. Every template
   is detailed on both approaches, including when the circuit runs in reverse. */
#include "vista.h"
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("Os")
#endif

static unsigned shade(unsigned c,int value){return blend(c,0x151c2a,value);}
static unsigned sun(unsigned c,int value){return blend(c,0xffefd2,value);}

/* Hardware and timber. Top and bottom are included on raised parts. */
static void box_at(float x,float y,float z,float w,float h,float l,unsigned c){
    int a[8];
    for(int i=0;i<8;i++)
        a[i]=vp(x+(i&1?w:-w),y+(i&2?h:0),z+(i&4?l:-l));
    vq(a[0],a[1],a[3],a[2],c);
    vq(a[4],a[5],a[7],a[6],shade(c,28));
    vq(a[0],a[2],a[6],a[4],shade(c,48));
    vq(a[1],a[3],a[7],a[5],sun(c,19));
    vq(a[2],a[3],a[7],a[6],sun(c,43));
    if(y>0)vq(a[0],a[1],a[5],a[4],shade(c,103));
}
/* A truncated circular section with one upper lid. */
static void drum(float x,float y,float z,float low,float high,float h,int n,unsigned c){
    int a[12],b[12];
    for(int i=0;i<n;i++){
        float angle=i*(6.28318531f/n),u=rcos(angle),v=rsin(angle);
        a[i]=vp(x+u*low,y,z+v*low);
        b[i]=vp(x+u*high,y+h,z+v*high);
    }
    int lid=vp(x,y+h,z);
    for(int i=0;i<n;i++){
        int j=(i+1)%n;
        vq(a[i],a[j],b[j],b[i],shade(c,i*7));
        vf(b[i],b[j],lid,sun(c,29));
    }
}
/* A broken shoulder and offset apex create ridgelines and light-catching
   facets without introducing seams between the upper and lower surfaces. */
static void mass(float x,float y,float z,float r,float h,float tilt,int n,
                 unsigned body,unsigned cap){
    int a[12],b[12];
    int foot=vp(x,y<0?-.73f:y-.36f*h,z),summit=vp(x+tilt*r,y+h,z+.18f*r);
    for(int i=0;i<n;i++){
        float t=i*(6.28318531f/n)+tilt,u=rcos(t),v=rsin(t);
        float wobble=((i*7)%5)*.051f;
        float ledge=y<0?h*(.017f+.23f*wobble):y-h*wobble;
        a[i]=vp(x+u*r*(1-wobble),ledge,z+v*r*(1-wobble));
        b[i]=vp(x+(u*(.58f+wobble)+tilt*.32f)*r,y+h*(.46f+wobble),z+v*r*.67f);
    }
    for(int i=0;i<n;i++){
        int j=(i+1)%n;
        vf(foot,a[j],a[i],shade(body,89));
        vq(a[i],a[j],b[j],b[i],shade(body,(i*29)%63));
        vf(b[i],b[j],summit,i&1?cap:shade(cap,29));
    }
}
/* Solid diagonal timbers and inclined metalwork. Slice across the major
   axis so the cross section never collapses when a member is vertical. */
static void beam_between(V a,V b,float w,unsigned c,int ends){
    float x=b.x-a.x,y=b.y-a.y,z=b.z-a.z;
    x*=x;y*=y;z*=z;
    int axis=x>y&&x>z?0:y>z?1:2;
    int end[2][4];
    for(int j=0;j<2;j++){
        V p=j?b:a;
        for(int i=0;i<4;i++){
            float u=i==1||i==2?w:-w,v=i<2?-w:w;
            end[j][i]=vp(p.x+(axis==0?0:u),p.y+(axis==1?0:axis==0?u:v),p.z+(axis==2?0:v));
        }
    }
    for(int i=0;i<4;i++){
        int k=(i+1)&3;
        unsigned col=i==0?shade(c,78):i==1?sun(c,23):i==2?sun(c,54):shade(c,37);
        vq(end[0][i],end[1][i],end[1][k],end[0][k],col);
    }
    if(ends)for(int j=0;j<2;j++)vq(end[j][0],end[j][1],end[j][2],end[j][3],shade(c,31));
}
static void spar(V a,V b,float w,unsigned c){beam_between(a,b,w,c,1);}
/* Both ends are buried in posts or abut the next segment. Repeated
   caps here would overlay each other and shimmer at shallow angles. */
static void brace(V a,V b,float w,unsigned c){
    beam_between(a,b,w,c,0);
}

/* Flared hip roofs. On a pagoda the corners turn up and the hips tuck in
   before joining the crown. The dark underside is visible from the road. */
static void hip(float y,float r,float h,unsigned tile,unsigned trim,int upswept){
    int bottom[8],lip[8],waist[8],top=vp(0,y+h,0);
    for(int i=0;i<8;i++){
        float x=i<3?-r:i==3||i==7?0:r;
        float z=i==0||i==6||i==7?-r:i==1||i==5?0:r;
        float curl=upswept && !(i&1)?.13f*r:0;
        bottom[i]=vp(.76f*x,y-.17f*r,.76f*z);
        lip[i]=vp(x,y+curl,z);
        waist[i]=vp(.52f*x,y+.31f*h+.22f*curl,.52f*z);
    }
    for(int i=0;i<8;i++){
        int k=(i+1)&7;
        unsigned c=i<2?shade(tile,58):i<4?shade(tile,29):i<6?sun(tile,38):tile;
        vq(bottom[i],lip[i],lip[k],bottom[k],shade(trim,53));
        vq(lip[i],waist[i],waist[k],lip[k],sun(c,16));
        vf(waist[i],top,waist[k],c);
    }
}

/* Asymmetric slabs of exposed strata, ice and faulted spires. A deep
   cleft and a sloping upper shelf remain visible well beyond the verge. */
static void spur(float x,float z,float r,float h,float a,unsigned wall,unsigned top){
    int edge[3][7];
    for(int j=0;j<7;j++){
        float f=a+j*.8975979f,u=rcos(f),v=rsin(f);
        float tip=course_id==MESA?.77f:.32f+.12f*(j%3);
        edge[0][j]=vp(x+r*u,-.69f,z+.79f*r*v);
        edge[1][j]=vp(x+.87f*r*u,h*(.29f+.1f*(j%4)),z+.69f*r*v);
        edge[2][j]=vp(x+r*(tip*u-.23f),h*(course_id==MESA?.96f:.81f+.16f*u),z+r*(tip*v+.17f));
    }
    int crown=vp(x-.21f*r,h,z+.08f*r);
    for(int i=0;i<7;i++){
        int j=(i+1)%7;
        unsigned c=shade(wall,(31*i)%74);
        vq(edge[0][i],edge[0][j],edge[1][j],edge[1][i],shade(c,48));
        vq(edge[1][i],edge[1][j],edge[2][j],edge[2][i],i<3?c:sun(c,31));
        vf(edge[2][i],edge[2][j],crown,i<3?top:shade(top,43));
    }
}

/* Serrated branches and split-leaf fans. The ridge is above the tips on
   the inside of the bend, with paired sprays following the outer crease. */
static void spray(float x,float y,float z,float a,float len,float rise,float width,unsigned c){
    float u=rcos(a),v=rsin(a);
    int base=vp(x,y,z),tip=vp(x+len*u,y+rise,z+len*v);
    int ridge=vp(x+.52f*len*u,y+.59f*rise+width,z+.52f*len*v);
    for(int s=-1;s<=1;s+=2){
        float dw=s*width;
        int heel=vp(x+.24f*len*u-v*dw,y+.24f*rise,z+.24f*len*v+u*dw);
        int edge=vp(x+.53f*len*u-v*dw*.77f,y+.55f*rise,z+.53f*len*v+u*dw*.77f);
        int tooth=vp(x+.84f*len*u-v*dw,y+.72f*rise,z+.84f*len*v+u*dw);
        unsigned body=s>0?c:shade(c,54);
        vf(base,heel,ridge,body);
        vf(heel,edge,ridge,shade(body,18));
        vf(edge,tooth,ridge,body);
        vf(tooth,tip,ridge,sun(body,46));
    }
}

/* Drooping, ridged palm fronds. The fold creates two distinct lit faces. */
static void palm(void){
    drum(0,-.66f,0,.25f,.14f,5.3f,8,0x826043);
    for(int i=0;i<3;i++)drum(0,.63f+1.18f*i,0,.254f-.025f*i,.219f-.025f*i,.15f,6,0x624c38);
    int root=vp(0,4.6f,0);
    for(int i=0;i<11;i++){
        float a=.57119866f*i,u=rcos(a),v=rsin(a);
        float y=4.91f+(i%3)*.28f;
        int left=vp(.78f*u-.29f*v,y,.78f*v+.29f*u);
        int right=vp(.78f*u+.29f*v,y,.78f*v-.29f*u);
        int fold=vp(.9f*u,y+.175f,.9f*v);
        int tip=vp(1.82f*u,y-1.1f,1.82f*v);
        int lo=vp(1.44f*u-.17f*v,y-.66f,1.44f*v+.17f*u);
        int hi=vp(1.44f*u+.17f*v,y-.66f,1.44f*v-.17f*u);
        vf(root,left,fold,0x436341);vf(root,right,fold,0x688252);
        vf(left,fold,lo,0x526d42);vf(fold,hi,right,0x758d57);
        vf(lo,fold,tip,0x697d49);vf(fold,hi,tip,0x8e9b62);
    }
    for(int j=-1;j<=1;j+=2)
        mass(j*.19f,4.37f,.12f,.23f,.35f,.1f,5,0x825026,0xaaa05e);
}
static void orchard(int pink){
    drum(0,-.7f,0,.32f,.18f,4.35f,7,0x69503d);
    unsigned leaf=pink?0xbe8791:0x567444,light=pink?0xf3c3c4:0x859954;
    mass(0,3.59f,0,1.43f,2.42f,.16f,10,leaf,light);
    for(int i=0;i<4;i++){
        float a=.31f+1.5707963f*i,x=.89f*rcos(a),z=.89f*rsin(a);
        int l=vp(-.13f,1.85f,0),r=vp(.13f,1.85f,0),t=vp(x,3.35f,z);
        int k=vp(0,2.16f,.17f);
        vf(l,r,t,0x5d4837);vf(r,k,t,0x856354);vf(k,l,t,0x4b3930);
        mass(x,3.05f+i*.19f,z,.95f,1.22f+.18f*i,-.18f,7,
             shade(leaf,i*11),sun(light,7*i));
    }
}
static void conifer(float x,float z,float h,float r,int snow,int n){
    drum(x,-.69f,z,r*.145f,r*.1f,.67f*h,5,0x5c4338);
    for(int k=0;k<3;k++){
        float y=h*(.17f+k*.18f),w=r*(1-.19f*k);
        int tip=vp(x+.09f*w,y+h*(.39f+k*.04f),z);
        int foot=vp(x,y-.05f*h,z);
        unsigned color=snow?(k==0?0x31534f:k==1?0x5b777b:0xd6e2e2):
                            (k==0?0x264436:k==1?0x395f45:0x5e7951);
        int rim[12];
        for(int i=0;i<n;i++){
            float a=i*(6.28318531f/n)+.54f*k;
            float rr=w*(i&1?1.f:.79f);
            rim[i]=vp(x+rr*rcos(a),y-(i&1)*h*.046f,z+rr*rsin(a));
        }
        for(int i=0;i<n;i++){
            int j=(i+1)%n;
            vf(rim[i],rim[j],tip,shade(color,13*(i%4)));
            vf(rim[j],rim[i],foot,shade(color,92));
        }
    }
}
/* A lookout, a pump house on stilts or a silo, depending on local use. */
static void lookout(void){
    int arid=course_id==MESA||course_id==EMBER;
    int city=course_id==NEON||course_id==ORBIT;
    int snow=course_id==FROST||course_id==AURORA;
    unsigned steel=city?0x475066:arid?0x70504a:0x665342;
    unsigned paint=city?0xd1e2e9:arid?0xa66a50:0xe0c8a5;
    unsigned rail=city?theme->accent:snow?0xbd4b36:0x83513b;
    float h=city?12:arid?7:9;
    for(int j=-1;j<=1;j+=2){
        for(int i=-1;i<=1;i+=2)
            box_at(i*2,-.68f,j*2,.24f,h+.7f,.24f,steel);
        for(int i=-1;i<=1;i+=2){
            vq(vp(i*2,.33f,j*2),vp(i*2,.83f,j*2),
               vp(-i*2,h,j*2),vp(-i*2,h-.5f,j*2),steel);
            vq(vp(j*2,.33f,i*2),vp(j*2,.83f,i*2),
               vp(j*2,h,-i*2),vp(j*2,h-.5f,-i*2),steel);
        }
    }
    box_at(0,h,0,3.2f,.48f,3.2f,steel);
    if(arid){
        drum(0,h+.48f,0,2.96f,2.9f,5,10,paint);
        for(int i=0;i<3;i++)
            drum(0,h+.91f+i*2,0,3.01f,3.01f,.19f,10,steel);
        drum(0,h+5.48f,0,3.13f,.31f,1.69f,10,0x76635c);
        box_at(0,h+7.17f,0,.16f,.66f,.16f,steel);
    }else{
        box_at(0,h+.48f,0,2.54f,1.33f,2.54f,paint);
        box_at(0,h+1.8f,0,2.51f,1.72f,2.51f,city?0x34566e:0x455361);
        box_at(0,h+3.46f,0,3.11f,.39f,3.11f,rail);
        for(int j=-1;j<=1;j+=2)for(int i=-1;i<=1;i+=2)
            box_at(i*2.48f,h+1.76f,j*2.48f,.12f,1.81f,.12f,paint);
        if(city){
            drum(0,h+3.85f,0,.41f,.19f,6.5f,6,steel);
            drum(0,h+9.99f,0,.39f,.3f,.63f,6,0xff8c60);
        }else{
            for(int j=-1;j<=1;j+=2)box_at(0,h+1.41f,j*3.08f,3.03f,.13f,.09f,rail);
        }
    }
}

static void tower(void){
    int coast=course_id==LAGOON;
    unsigned facade=coast?0xe4d4b9:0x41485d;
    unsigned light=coast?0x73a1aa:course_id==NEON?0xefbb83:0x89accc;
    box_at(0,-.68f,0,3.26f,18.68f,3.1f,facade);
    for(int i=0;i<6;i++){
        float h=i*3.f;
        box_at(0,h+2.68f,0,3.52f,.29f,3.33f,coast?0xece1cd:0x2e3449);
        for(int j=-1;j<=1;j+=2){
            float edge=j*3.14f;
            for(int k=-1;k<=1;k+=2){
                float x=k*1.54f;
                vq(vp(x-1.25f,h+.74f,edge),vp(x+1.25f,h+.74f,edge),
                   vp(x+1.25f,h+2.46f,edge),vp(x-1.25f,h+2.46f,edge),
                   (i+k+j)%3?light:shade(light,107));
            }
            edge=j*3.3f;
            vq(vp(edge,h+.76f,-2.88f),vp(edge,h+.76f,2.88f),
               vp(edge,h+2.46f,2.88f),vp(edge,h+2.46f,-2.88f),
               i&1?light:shade(light,60));
        }
    }
    box_at(.47f,18,0,1.8f,2.22f,2.1f,shade(facade,32));
    box_at(.47f,20.2f,0,1.96f,.35f,2.26f,coast?0xac6547:theme->accent);
    drum(-2.37f,18,1,.52f,.49f,1.43f,6,0x646d7c);
}
static void outcrop(int close){
    int heat=course_id==EMBER;
    int ice=course_id==AURORA||course_id==FROST;
    unsigned c=heat?0x4b3b3e:ice?0x5d778a:0x945d46;
    unsigned cap=heat?0x9d5034:ice?0xe1eef2:0xc29269;
    float r=close?.36f:1.f,h=close?4.64f:20.4f;
    mass(0,-.33f,0,3.41f*r,h,.22f,10,c,cap);
    for(int j=-1;j<=1;j+=2){
        mass(j*2.52f*r,-.38f,.51f*r,2.24f*r,h*(j<0?.78f:.44f),-.32f,9,shade(c,41),cap);
        mass(-.28f*r,-.34f,2.8f*r*j,2.12f*r,h*(j<0?.38f:.64f),.31f,9,sun(c,19),cap);
    }
}
/* Shore-side utility cabinets with insulated bases, vents and corner guards. */
static void equipment(void){
    unsigned panel=course_id==ORBIT?0xc2ccd0:course_id==NEON?0x485277:0x69777c;
    unsigned trim=course_id==NEON?0x62cad4:0xc5a258;
    box_at(0,-.67f,0,.88f,.85f,1.34f,0x635e58);
    box_at(0,.18f,0,.73f,2.05f,1.23f,panel);
    box_at(0,2.21f,0,.84f,.15f,1.32f,shade(panel,61));
    for(int j=-1;j<=1;j+=2){
        for(int k=-1;k<=1;k+=2)
            box_at(j*.74f,.19f,k*1.21f,.067f,2.05f,.067f,0x454b4d);
        box_at(0,.59f,j*1.25f,.53f,1.35f,.055f,0x292c33);
        for(int i=0;i<5;i++){
            float y=.78f+i*.21f;
            vq(vp(-.46f,y,j*1.37f),vp(.46f,y,j*1.37f),
               vp(.46f,y+.14f,j*1.29f),vp(-.46f,y+.14f,j*1.29f),panel);
        }
        box_at(j*.76f,1.56f,0,.054f,.33f,.89f,trim);
    }
    drum(.29f,2.36f,.67f,.21f,.19f,.33f,6,trim);
}
static void verge(void){
    int pink=course_id==SAKURA;
    int dry=course_id==MESA||course_id==EMBER;
    int cold=course_id==FROST||course_id==AURORA;
    unsigned rock=dry?0x7e4f3f:cold?0x677886:0x777366;
    unsigned upper=cold?0xe3edee:dry?0xc3885d:0xb3aa92;
    mass(.36f,-.31f,0,1.29f,1.45f,.13f,10,rock,upper);
    for(int j=-1;j<=1;j+=2){
        mass(-.34f,-.36f,j*.9f,.81f,1.13f+j*.18f,-.23f,8,shade(rock,25),upper);
        if(cold){
            mass(.8f,-.43f,j*.92f,.56f,1.17f,-.31f,7,rock,upper);
            continue;
        }
        unsigned leaf=dry?0x8c804e:course_id==JADE?0x517657:0x647243;
        mass(-.84f,-.19f,j*.45f,.8f,1.54f,-.1f,7,leaf,pink?0xd495a5:sun(leaf,39));
        for(int i=0;i<9;i++){
            float a=i*.698132f,u=rcos(a),v=rsin(a);
            float x=-.56f+u*.26f,z=j*1.06f+v*.26f;
            int l=vp(x-.15f*v,-.41f,z+.15f*u),r=vp(x+.15f*v,-.41f,z-.15f*u);
            vf(l,r,vp(x+.35f*u,.71f+(i%4)*.19f,z+.35f*v),i&1?leaf:sun(leaf,68));
        }
    }
}
/* The ridge runs along Z. Fascias and the overhanging underside are
   visible at road height, especially when the structure is on stilts. */
static void roof(float y,float w,float l,float rise,float lip,unsigned tile,unsigned wood){
    int v[2][6];
    for(int j=0;j<2;j++){
        float z=j?l:-l;
        for(int k=0;k<3;k++){
            float x=(k-1)*w,h=y+(k==1?rise:0);
            v[j][k]=vp(x,h,z);
            v[j][k+3]=vp(x,h-lip,z);
        }
        vf(v[j][3],v[j][4],v[j][5],wood);
        for(int k=0;k<2;k++)vq(v[j][k],v[j][k+1],v[j][k+4],v[j][k+3],shade(tile,66));
    }
    for(int i=0;i<2;i++){
        vq(v[0][i],v[0][i+1],v[1][i+1],v[1][i],i?tile:shade(tile,38));
        vq(v[0][i+3],v[0][i+4],v[1][i+4],v[1][i+3],shade(wood,64));
        int k=i*2;
        vq(v[0][k],v[0][k+3],v[1][k+3],v[1][k],wood);
    }
}
static void harbor_light(void){
    int coast=course_id==LAGOON;
    int garden=course_id==SAKURA||course_id==JADE;
    unsigned stone=garden?0x777a73:coast?0xd0c3a0:0x607180;
    unsigned trim=garden?0x425145:coast?0xb44131:0x445970;
    float h=garden?2.18f:coast?3.95f:3.32f;
    drum(0,-.72f,0,.91f,.8f,1.1f,10,shade(stone,42));
    drum(0,.38f,0,.82f,.48f,.35f,10,stone);
    drum(0,.73f,0,.38f,.26f,h-.73f,9,stone);
    drum(0,h,0,.62f,.84f,.23f,10,trim);
    drum(0,h+.23f,0,.49f,.49f,.92f,8,course_id==AURORA?0x9ee6dc:0xffce77);
    for(int k=-1;k<=1;k+=2)for(int j=-1;j<=1;j+=2)
        box_at(k*.4f,h+.23f,j*.4f,.071f,.98f,.071f,shade(trim,52));
    drum(0,h+1.15f,0,garden?1.13f:.83f,.32f,.57f,10,trim);
    drum(0,h+1.72f,0,.19f,.1f,.43f,7,sun(trim,44));
    for(int i=-1;i<=1;i+=2)
        mass(.27f,-.29f,1.18f*i,.62f,.83f,.28f,7,shade(stone,38),sun(stone,12));
}
/* Timber winch, stave-lined stone well and a suspended pail. */
static void well(void){
    unsigned stone=course_id==MESA?0xae7759:0x938774;
    unsigned wood=0x71482d;
    drum(0,-.69f,0,1.17f,1.06f,1.84f,12,stone);
    drum(0,1.15f,0,.86f,.86f,.015f,12,0x203340);
    for(int i=0;i<12;i++){
        float a=i*.52359878f,b=(i+1)*.52359878f;
        int pts[8];
        for(int k=0;k<8;k++){
            float r=k&1?1.23f:.83f,t=k&2?b:a;
            pts[k]=vp(r*rcos(t),k&4?1.4f:1.15f,r*rsin(t));
        }
        unsigned col=i&1?stone:sun(stone,54);
        vq(pts[1],pts[3],pts[7],pts[5],col);
        vq(pts[0],pts[2],pts[6],pts[4],shade(col,79));
        vq(pts[4],pts[5],pts[7],pts[6],sun(col,38));
    }
    for(int j=-1;j<=1;j+=2){
        box_at(.0f,-.62f,j*1.22f,.12f,4.84f,.12f,wood);
        box_at(0,3.2f,j*1.13f,.97f,.18f,.11f,shade(wood,26));
    }
    box_at(0,2.57f,0,.15f,.27f,1.52f,wood);
    box_at(0,2.14f,1.49f,.06f,.71f,.068f,0x393944);
    box_at(0,2.13f,1.63f,.07f,.11f,.18f,wood);
    drum(0,1.4f,0,.24f,.32f,.52f,8,0x8d6046);
    drum(0,1.92f,0,.034f,.034f,.67f,5,0xb59463);
    roof(3.52f,1.12f,1.5f,.78f,.19f,course_id==MESA?0xb95b38:0x39554d,wood);
}
static void relay(void){
    equipment();
    unsigned trim=course_id==EMBER?0xc97745:course_id==NEON?0x52cdf1:0xc1cacd;
    drum(-.35f,2.36f,-.56f,.33f,.28f,.43f,8,0x323e49);
    drum(-.35f,2.79f,-.56f,.15f,.09f,2.84f,6,0x82929b);
    for(int k=0;k<3;k++)box_at(-.35f,3.51f+.53f*k,-.56f,.067f,.125f,.81f-k*.15f,trim);
    drum(-.35f,5.63f,-.56f,.16f,.129f,.31f,7,0xff8955);
    for(int i=-1;i<=1;i+=2)box_at(.34f*i,-.61f,1.46f,.129f,1.5f,.13f,trim);
}
/* Broad deck, paired pilings, wraparound windows and a pitched roof.
   The alpine houses exchange a mooring post for a masonry chimney. */
static void lodge(void){
    int coast=course_id==LAGOON;
    unsigned wall=coast?0xd8c3a2:course_id==AURORA?0x844034:0x976447;
    unsigned trim=coast?0x295864:0x4d3933;
    unsigned tile=coast?0xa85739:0xd2e1e8;
    float y=coast?1.19f:.48f;
    for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
        box_at(i*2.74f,-.71f,j*2.97f,.25f,y+.75f,.26f,trim);
        box_at(i*2.99f,y+.23f,j*3.12f,.105f,1.31f,.105f,trim);
    }
    box_at(0,y,0,3.4f,.3f,3.71f,0xb08a66);
    box_at(0,y+.29f,0,2.46f,coast?3.92f:4.19f,2.57f,wall);
    for(int side=-1;side<=1;side+=2){
        box_at(0,y+1.43f,side*3.12f,3.09f,.15f,.11f,trim);
        box_at(side*2.99f,y+1.43f,0,.11f,.15f,3.18f,trim);
        box_at(0,y+.29f,side*2.62f,.46f,2.74f,.075f,trim);
        for(int k=-1;k<=1;k+=2){
            float z=side*2.61f,x=k*1.52f;
            box_at(x,y+1.33f,z,.66f,1.22f,.08f,coast?0x598899:0xfdc17a);
            vq(vp(x-.06f,y+1.3f,z+.11f*side),vp(x+.06f,y+1.3f,z+.11f*side),
               vp(x+.06f,y+2.62f,z+.11f*side),vp(x-.06f,y+2.62f,z+.11f*side),trim);
            float edge=side*2.5f;
            vq(vp(edge,y+1.3f,x-.62f),vp(edge,y+1.3f,x+.62f),
               vp(edge,y+2.6f,x+.62f),vp(edge,y+2.6f,x-.62f),coast?0x425c64:0xf2ce89);
        }
    }
    roof(y+4.15f,3.16f,3.2f,coast?1.41f:2.68f,.33f,tile,wall);
    if(coast){
        drum(.39f,y+4.74f,1.3f,.098f,.073f,2.82f,6,trim);
        vf(vp(.39f,y+7.5f,1.31f),vp(.39f,y+6.6f,1.31f),vp(1.91f,y+7.05f,1.31f),0xd7493d);
    }else{
        box_at(1.45f,y+4.12f,-1.68f,.34f,3.23f,.36f,0x865546);
        box_at(1.45f,y+7.35f,-1.68f,.41f,.21f,.44f,0x534a47);
    }
}
static void arcade(void){
    int garden=course_id!=CLOVER;
    unsigned timber=garden?0x834234:0x8d6949;
    unsigned stone=garden?0x757468:0x93877c;
    /* The soffit is continuous through the open arch. */
    int prev[4];
    for(int i=0;i<=12;i++){
        float a=i*.26179939f,z=rcos(a)*3.45f,h=rsin(a)*2.86f;
        int next[4];
        for(int k=0;k<4;k++)next[k]=vp(k&1?1.62f:-1.62f,k&2?3.5f:h,z);
        if(i){
            unsigned c=i%3?stone:sun(stone,37);
            vq(prev[0],next[0],next[1],prev[1],shade(c,71));
            for(int j=0;j<2;j++)vq(prev[j],next[j],next[j+2],prev[j+2],c);
        }
        for(int k=0;k<4;k++)prev[k]=next[k];
    }
    for(int j=-1;j<=1;j+=2){
        box_at(0,-.68f,j*3.89f,1.71f,4.2f,.5f,shade(stone,25));
        box_at(j*1.62f,4.73f,0,.097f,.18f,4.21f,timber);
        for(int k=-1;k<=1;k++){
            box_at(j*1.59f,3.72f,3.66f*k,.16f,3.94f,.16f,timber);
            box_at(j*1.59f,6.58f,3.66f*k,.29f,.88f,.29f,sun(timber,49));
        }
    }
    box_at(0,3.5f,0,1.87f,.28f,4.43f,stone);
    roof(7.21f,2.35f,4.53f,1.57f,.29f,garden?0x2e4748:0x724832,timber);
    box_at(0,8.73f,0,.135f,.24f,4.65f,garden?0x464b46:0xa97952);
}

/* Interlocking terraces of split shale. The same faults cut through
   each layer, while the snow line and exposed ledges vary by summit. */
static void crag(float x,float z,float width,float height,float lean){
    int snow=course_id==FROST||course_id==AURORA;
    unsigned stone=snow?0x647b8d:course_id==MESA?0xa8684b:0x514044;
    unsigned light=snow?0xe4edec:course_id==MESA?0xddac81:0xb16443;
    static const float level[]={0,.24f,.51f,.57f,.74f,.93f};
    static const float radius[]={1,.93f,.71f,.75f,.64f,.38f};
    int prev[9];
    for(int k=0;k<6;k++){
        int row[9];
        for(int i=0;i<9;i++){
            float a=i*.6981317f+lean;
            float chip=((i*13+k*3)%7)*.012f;
            float r=(radius[k]-chip)*width;
            float y=k?(level[k]-.011f*(i%4)+chip)*height:-.73f;
            if(course_id==MESA){
                static const float cliff[]={1,.91f,.72f,.85f,.84f,.73f};
                r=width*(cliff[k]-chip);
                y=k?(level[k]+.27f*chip)*height:-.73f;
            }
            row[i]=vp(x+r*rcos(a)+lean*level[k],y,z+r*rsin(a));
        }
        if(k){
            for(int i=0;i<9;i++){
                int j=(i+1)%9;
                unsigned c=k==3 || (snow && k==5)?light:stone;
                if(course_id==AURORA&&k==4)c=0x42949a;
                if(course_id==EMBER&&k==3)c=0xf58131;
                vq(prev[i],prev[j],row[j],row[i],shade(c,(27*i+13*k)%69));
            }
        }
        for(int i=0;i<9;i++)prev[i]=row[i];
    }
    int summit=vp(x+lean,height*1.07f,z+.12f*width);
    for(int i=0;i<9;i++)vf(prev[i],prev[(i+1)%9],summit,light);
}
static void ridge(void){
    crag(.43f,.3f,3.36f,course_id==FROST?28.4f:19.5f,.51f);
    crag(-2.56f,1.11f,2.27f,14.12f,-.47f);
    crag(-.93f,-2.63f,2.24f,9.51f,.62f);
}
static void sanctuary(void){
    unsigned brick=course_id==JADE?0x936444:0xad4b3c;
    unsigned cap=course_id==JADE?0x335656:0x343f52;
    box_at(0,-.7f,0,3.21f,1.7f,3.21f,0x747067);
    for(int i=0;i<3;i++){
        float y=1+i*4.24f,w=2.74f-i*.49f,r=w+.73f;
        box_at(0,y,0,w,3.23f,w,brick);
        for(int j=-1;j<=1;j+=2){
            box_at(j*(w+.01f),y+.59f,0,.078f,2.15f,w*.64f,0x33404b);
            box_at(0,y+.59f,j*(w+.01f),w*.64f,2.15f,.078f,0x2b3542);
        }
        box_at(0,y+3.18f,0,w+.13f,.17f,w+.13f,shade(cap,71));
        hip(y+3.43f,r,i==2?4.1f:2.47f,cap,brick,1);
    }
    drum(0,16.45f,0,.38f,.21f,1.11f,7,0xc0a66a);
    drum(0,17.56f,0,.19f,.046f,2.17f,7,0xca9854);
}
/* Machinery gantry with two vertical tanks and crossover pipework. */
static void refinery(void){
    unsigned metal=course_id==EMBER?0x634945:course_id==MESA?0x846551:0x576777;
    unsigned stripe=course_id==ORBIT?0xeb784f:course_id==NEON?0x7dcfdd:0xd39958;
    box_at(0,-.78f,0,3.29f,1.24f,3.21f,shade(metal,30));
    for(int i=-1;i<=1;i+=2){
        float x=1.78f*i,h=i>0?9.23f:7.42f;
        drum(x,.46f,0,1.47f,1.43f,h,10,sun(metal,53));
        drum(x,h+.46f,0,1.44f,.56f,1.21f,10,sun(metal,90));
        drum(x,h+.04f,0,1.49f,1.49f,.37f,10,stripe);
        drum(x,h+1.67f,0,.45f,.42f,2.73f,8,metal);
        box_at(x,.45f,-2.25f,.17f,5.7f,.17f,shade(metal,57));
        box_at(x,5.91f,-1.58f,.21f,.34f,.84f,metal);
    }
    box_at(0,5.91f,-2.27f,2.93f,.35f,.43f,stripe);
    box_at(0,.41f,2.37f,2.31f,1.8f,.74f,sun(metal,34));
}
static void orbital(void){
    unsigned metal=course_id==NEON?0x47405f:0xa7b5c1;
    unsigned lamps=course_id==NEON?0xf473ad:0x51d4f2;
    drum(0,-.77f,0,3.74f,3.53f,1.96f,10,shade(metal,76));
    drum(0,1.19f,0,3.19f,2.61f,1.4f,10,metal);
    box_at(0,2.59f,0,1.06f,6.41f,1.35f,shade(metal,27));
    /* Square-section annular collector. Its entire underside and bore
       are visible when approaching from the opposite lane. */
    int rings[24][4];
    for(int i=0;i<24;i++){
        float a=i*.26179939f,u=rcos(a),v=rsin(a);
        for(int k=0;k<4;k++){
            float r=k&1?4.73f:3.74f,b=k&2?.51f:-.51f;
            rings[i][k]=vp(u*r*.63f+b*.77f,12.67f+v*r,u*r*.77f-b*.63f);
        }
    }
    for(int i=0;i<24;i++){
        int *a=rings[i],*b=rings[(i+1)%24];
        unsigned c=i%4?metal:lamps;
        vq(a[0],a[1],b[1],b[0],c);vq(a[2],a[3],b[3],b[2],c);
        vq(a[0],a[2],b[2],b[0],shade(lamps,25));
        vq(a[1],a[3],b[3],b[1],shade(metal,71));
    }
    for(int i=-1;i<=1;i+=2)box_at(i*.92f,2.52f,0,.33f,.68f,1.69f,lamps);
}
static void beds(void){
    int desert=course_id==MESA||course_id==EMBER;
    int snow=course_id==FROST||course_id==AURORA;
    unsigned green=desert?0x877351:course_id==JADE?0x436b55:0x587448;
    unsigned stone=snow?0x667e90:desert?0x96644e:0x7f785f;
    unsigned top=snow?0xd6e1eb:desert?0xc5976e:0x9d996e;
    mass(0,-.27f,0,1.49f,1.4f,-.38f,10,stone,top);
    for(int k=0;k<3;k++){
        float a=k*2.0943951f,x=.95f*rcos(a),z=.95f*rsin(a);
        mass(x,-.32f,z,.76f,.98f+.22f*k,.08f,7,shade(stone,12*k),top);
        if(snow){
            conifer(x,z,2.21f+.76f*k,.83f,1,8);
        }else{
            /* Split agave blades are folded along a pale central vein. */
            for(int j=0;j<12;j++){
                float t=j*.52359878f,u=rcos(t),v=rsin(t),h=1.58f+.31f*(j%3);
                int root=vp(x,.24f,z);
                int l=vp(x+.43f*u-.15f*v,h*.62f,z+.43f*v+.15f*u);
                int r=vp(x+.43f*u+.15f*v,h*.62f,z+.43f*v-.15f*u);
                int mid=vp(x+.52f*u,h*.68f,z+.52f*v);
                int tip=vp(x+.86f*u,h,z+.86f*v);
                vf(root,l,mid,green);vf(root,mid,r,shade(green,37));
                vf(l,tip,mid,sun(green,50));vf(mid,tip,r,green);
            }
            mass(x,1.04f,z,.28f,1.24f,.31f,5,green,course_id==SAKURA?0xe7a29d:sun(green,72));
        }
    }
}
static void stores(void){
    unsigned crate=course_id==LAGOON?0xa77c51:0x646b82;
    for(int j=-1;j<=1;j+=2){
        box_at(j*.58f,-.68f,0,.126f,.85f,1.36f,shade(crate,80));
        for(int k=-1;k<=1;k+=2){
            float x=j*.54f,z=k*.61f;
            box_at(x,.17f,z,.53f,.95f,.59f,crate);
            for(int i=-1;i<=1;i+=2)box_at(x,.18f,z+i*.38f,.544f,.977f,.056f,shade(crate,54));
        }
    }
    for(int j=-1;j<=1;j+=2){
        unsigned color=course_id==LAGOON?0x267880:course_id==NEON?0x934c6f:0xb36948;
        drum(j*.53f,1.145f,0,.46f,.46f,1.54f,9,color);
        for(int k=0;k<2;k++)drum(j*.53f,1.49f+.78f*k,0,.49f,.49f,.09f,8,0x434657);
    }
}
/* The wind holds the sleeve open. Each ring droops further downwind. */
static void windsock(int far){
    int alpine=course_id==FROST||course_id==AURORA;
    unsigned orange=alpine?0xe04625:course_id==LAGOON?0xb93931:0xe17b25;
    unsigned canvas=0xf7eacd,steel=alpine?0x526778:0x726c60;
    if(!far){
        box_at(-.92f,-.6f,0,.43f,.93f,.46f,0x807b70);
        for(int j=-1;j<=1;j+=2){
            drum(-.64f,-.54f,j*.98f,.15f,.13f,1.82f,6,steel);
            drum(-.64f,1.28f,j*.98f,.14f,.14f,.36f,6,orange);
        }
        for(int i=0;i<3;i++)drum(-.92f,.67f+i*.95f,0,.15f,.15f,.38f,6,canvas);
        drum(-.92f,3.66f,0,.19f,.19f,.67f,8,steel);
        drum(-.92f,4.33f,0,.16f,.09f,.21f,6,orange);
        for(int k=0;k<4;k++){
            float z=k&1?.32f:-.32f,y=k&2?4.32f:3.68f;
            vq(vp(-.84f,3.96f,0),vp(-.84f,4.04f,0),
               vp(-.36f,y+.026f,z),vp(-.36f,y-.026f,z),steel);
        }
    }
    if(far)vq(vp(-.92f,3.91f,0),vp(-.92f,4.14f,0),vp(-.36f,4.39f,0),vp(-.36f,3.61f,0),steel);
    drum(-.92f,far?-.6f:.33f,0,.146f,.098f,far?4.66f:3.69f,far?4:8,steel);
    int prev[8],n=far?5:8;
    for(int i=0;i<=5;i++){
        int row[8];
        float x=-.36f+.4f*i,y=4.f-.018f*i*i,r=.45f-.054f*i;
        for(int j=0;j<n;j++){
            float a=j*(6.28318531f/n);
            row[j]=vp(x,y+r*rcos(a),r*rsin(a));
        }
        if(i)for(int j=0;j<n;j++){
            int k=(j+1)%n;
            vq(prev[j],prev[k],row[k],row[j],shade(i&1?orange:canvas,j<n/2?j*10:(n-j)*10));
        }
        for(int j=0;j<n;j++)prev[j]=row[j];
    }
}
/* Fabric valances and two paper shades under the timber gables. */
static void tea_stall(int far){
    unsigned oak=0x74462e,trim=course_id==SAKURA?0x9c3433:0x356657;
    unsigned tile=course_id==CLOVER?0x924931:0x345054;
    box_at(0,-.6f,0,.97f,1.84f,1.02f,oak);
    roof(3.04f,1.14f,1.28f,.87f,.19f,tile,oak);
    if(!far){
        box_at(0,1.24f,0,1.06f,.14f,1.14f,0xc09866);
        box_at(0,3.88f,0,.088f,.17f,1.33f,sun(tile,49));
        for(int j=-1;j<=1;j+=2){
            box_at(j*.82f,2.63f,0,.086f,.26f,1.12f,oak);
            box_at(j*.97f,.43f,0,.042f,.46f,.94f,trim);
            for(int k=-1;k<=1;k+=2)box_at(k*.82f,1.38f,j*.9f,.088f,1.46f,.088f,oak);
            drum(0,1.92f,j*1.15f,.19f,.19f,.13f,6,oak);
            drum(0,2.05f,j*1.15f,.31f,.29f,.56f,8,0xffbf60);
            drum(0,2.61f,j*1.15f,.18f,.12f,.26f,6,oak);
        }
    }
    for(int j=-1;j<=1;j+=2){
        float x=j*.92f;
        if(far){
            box_at(j*.82f,1.24f,0,.08f,1.62f,.89f,shade(oak,84));
            float z=j*1.14f;
            vq(vp(-.29f,2,z),vp(.29f,2,z),vp(.29f,2.75f,z),vp(-.29f,2.75f,z),0xffbf60);
            vq(vp(0,2,z-.29f),vp(0,2,z+.29f),vp(0,2.75f,z+.29f),vp(0,2.75f,z-.29f),0xffbf60);
        }else for(int k=-1;k<=1;k++){
            float a=k*.64f;
            vq(vp(x,2.82f,a-.31f),vp(x,2.82f,a+.31f),
               vp(x,2.12f,a+.28f),vp(x,2.12f,a-.28f),k?trim:0xead9b5);
        }
    }
}
static void signal_box(int far){
    unsigned steel=course_id==ORBIT?0xa3acba:0x414854;
    unsigned light=course_id==NEON?0xff6092:course_id==ORBIT?0x67edfc:0xffb042;
    box_at(0,-.62f,0,1.27f,.97f,.47f,0x6b6c69);
    box_at(0,1.94f,0,1.39f,1.53f,.34f,0x202933);
    for(int j=-1;j<=1;j+=2){
        box_at(j*.94f,.35f,0,.16f,1.59f,.19f,steel);
        if(!far){
            box_at(j*.94f,.92f,0,.18f,.33f,.21f,light);
            box_at(j*1.38f,1.94f,0,.075f,1.53f,.35f,steel);
            drum(j*.94f,3.61f,0,.29f,.27f,.18f,8,steel);
            drum(j*.94f,3.79f,0,.23f,.18f,.44f,8,light);
            drum(j*.94f,4.23f,0,.21f,.19f,.08f,8,steel);
        }else drum(j*.94f,3.47f,0,.26f,.18f,.79f,4,light);
        float z=j*.36f;
        if(far)vq(vp(-1.13f,2.34f,z),vp(1.13f,2.34f,z),vp(1.13f,3.04f,z),vp(-1.13f,3.04f,z),light);
        else for(int k=-1;k<=1;k++)for(int side=-1;side<=1;side+=2){
            float x=k*.8f,edge=x+side*.36f;
            vq(vp(edge,2.17f,z),vp(edge,2.56f,z),vp(x,3.22f,z),vp(x,2.83f,z),light);
        }
    }
    if(!far)box_at(0,3.47f,0,1.52f,.14f,.51f,steel);
}
/* Four timber-framed cloth sails on a limewashed or adobe mill. */
static void mill(int far){
    unsigned wood=0x583b2e,plaster=course_id==MESA?0xd7a171:0xe4d9ba;
    unsigned cap=course_id==LAGOON?0x2d626a:0x9e4433;
    drum(0,-.55f,0,2.43f,1.33f,8.73f,far?6:12,plaster);
    drum(0,8.18f,0,1.69f,.18f,1.77f,far?6:12,cap);
    if(!far){
        drum(0,7.91f,0,1.51f,1.72f,.27f,12,wood);
        box_at(-1.74f,6.61f,0,.41f,.63f,.32f,wood);
        for(int j=-1;j<=1;j+=2){
            box_at(0,-.43f,2.18f*j,.48f,2.74f,.22f,wood);
            box_at(0,4.44f,j*1.74f,.4f,1.29f,.16f,0x40505c);
            box_at(0,4.36f,j*1.83f,.56f,.18f,.22f,wood);
        }
    }
    for(int i=0;i<4;i++){
        float a=.45f+i*1.5707963f,u=rcos(a),v=rsin(a);
        int sail[4];
        for(int k=0;k<4;k++){
            float r=k&1?3.02f:.54f,t=k&2?.69f:0;
            sail[k]=vp(-2.05f,6.93f+r*u-t*v,r*v+t*u);
        }
        vq(sail[0],sail[1],sail[3],sail[2],i&1?0xecd496:0xffedbb);
        int frame[8];
        for(int k=0;k<8;k++){
            float r=k&1?3.18f:0,t=k&2?.092f:-.092f;
            frame[k]=vp(k&4?-2.13f:-1.94f,6.93f+r*u-t*v,r*v+t*u);
        }
        for(int k=0;k<8;k+=4)vq(frame[k],frame[k+1],frame[k+3],frame[k+2],wood);
        if(!far){
            for(int k=0;k<2;k++)vq(frame[k*2],frame[k*2+1],frame[k*2+5],frame[k*2+4],shade(wood,43));
            vq(frame[1],frame[3],frame[7],frame[5],wood);
            for(int j=0;j<4;j++){
                int rib[4];
                for(int k=0;k<4;k++){
                    float r=.55f+j*.79f+(k&1?.09f:0),t=k&2?.72f:0;
                    rib[k]=vp(-2.1f,6.93f+r*u-t*v,r*v+t*u);
                }
                vq(rib[0],rib[1],rib[3],rib[2],wood);
            }
        }
    }
    if(!far)box_at(-2.16f,6.68f,0,.1f,.51f,.26f,cap);
}
static void bell_house(int far){
    unsigned beam=course_id==SAKURA?0xa43823:0x76432b,tile=0x304849;
    unsigned bell=course_id==SAKURA?0xb79155:0x679788;
    box_at(0,-.62f,0,2.35f,1.44f,2.35f,0x86807b);
    for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
        if(far){
            float x=i*1.98f,z=j*1.98f;
            vq(vp(x-.32f,.82f,z),vp(x+.32f,.82f,z),vp(x+.32f,6.52f,z),vp(x-.32f,6.52f,z),beam);
            vq(vp(x,.82f,z-.32f),vp(x,.82f,z+.32f),vp(x,6.52f,z+.32f),vp(x,6.52f,z-.32f),beam);
        }else{
            box_at(i*1.98f,.82f,j*1.98f,.24f,5.23f,.24f,beam);
            box_at(i*1.98f,5.51f,j*1.98f,.47f,.53f,.47f,sun(beam,45));
        }
    }
    if(!far){
        box_at(0,6.04f,0,2.66f,.54f,2.66f,shade(beam,45));
        drum(0,2.45f,0,1.44f,1.16f,.46f,10,bell);
        drum(0,5.33f,0,.68f,.23f,.71f,10,bell);
        drum(0,3.21f,0,1.22f,1.2f,.17f,10,shade(bell,50));
        box_at(0,8.63f,0,.17f,.28f,2.77f,tile);
    }
    drum(0,far?2.45f:2.91f,0,1.2f,.91f,far?3.84f:2.42f,far?6:12,bell);
    roof(6.61f,2.81f,2.77f,2.07f,.37f,tile,beam);
}
/* Tilted parabolic reflector with three feed support struts. */
static void dish(int far){
    unsigned steel=course_id==NEON?0x65748a:course_id==EMBER?0x905c44:0x748595;
    unsigned enamel=course_id==NEON?0x8493be:0xd0d7d8;
    unsigned trim=course_id==EMBER?0xe08e48:theme->accent;
    drum(0,-.6f,0,2.34f,1.57f,2.42f,far?5:10,steel);
    drum(0,1.82f,0,1.12f,.67f,far?7.5f:6.34f,far?5:10,shade(steel,58));
    if(!far){
        drum(0,4.5f,0,1.07f,1.03f,.45f,9,trim);
        box_at(0,7.28f,0,.78f,.94f,1.14f,steel);
        box_at(0,7.96f,0,.47f,1.44f,.84f,shade(steel,49));
        for(int j=-1;j<=1;j+=2)box_at(0,7.81f,j*1.04f,.55f,.94f,.26f,trim);
        drum(0,1.36f,0,1.88f,1.78f,.14f,10,trim);
    }
    int n=far?9:15,hub=vp(0,9.23f,0),feed=vp(-2.53f,11.13f,0);
    int inner[15],outer[15],rim[15];
    for(int k=0;k<n;k++){
        float a=k*(6.28318531f/n),u=rcos(a),v=rsin(a);
        if(!far)inner[k]=vp(1.11f*u-.22f,9.39f+1.48f*u,1.85f*v);
        outer[k]=vp(2.21f*u-.86f,9.88f+2.95f*u,3.68f*v);
        rim[k]=vp(2.21f*u-.68f,9.74f+2.95f*u,3.68f*v);
    }
    for(int k=0;k<n;k++){
        int j=(k+1)%n;
        unsigned c=shade(enamel,(k%5)*9);
        if(!far){
            vf(hub,inner[k],inner[j],shade(c,52));
            vq(inner[k],inner[j],outer[j],outer[k],c);
        }else vf(hub,outer[k],outer[j],c);
        vq(outer[k],outer[j],rim[j],rim[k],trim);
        vf(hub,rim[k],rim[j],steel);
        if(k%(n/3)==0){
            int l=vp(-2.39f,11.22f,.13f);
            vf(feed,l,outer[k],shade(steel,85));
        }
    }
    if(!far)box_at(-2.55f,10.88f,0,.29f,.56f,.29f,trim);
}
/* Near views keep the middle-distance mesh intact. Only features that
   catch the light or leave a gap through the silhouette are added here. */
static void branches(int grove){
    int ice=course_id==FROST||course_id==AURORA;
    int pine=ice||course_id==JADE||grove;
    unsigned col=course_id==AURORA?0x59a8b7:ice?0x91aab6:pine?0x496854:course_id==SAKURA?0xdd9aa7:0x628547;
    unsigned tip=ice?0xf2f5f1:course_id==SAKURA?0xf7d3c7:sun(col,47);
    if(course_id==LAGOON){
        /* Bent spear leaves between the long overhanging palm fronds. */
        for(int i=0;i<10;i++){
            float t=i*.62831853f+.29f,u=rcos(t),v=rsin(t);
            int stem=vp(.07f*u,4.4f,.07f*v),mid=vp(.86f*u,4.99f,.86f*v);
            int l=vp(.71f*u-.21f*v,4.74f,.71f*v+.21f*u);
            int r=vp(.71f*u+.21f*v,4.74f,.71f*v-.21f*u);
            int end=vp(1.51f*u,3.81f+.37f*(i%3),1.51f*v);
            vf(stem,l,mid,0x395436);vf(stem,r,mid,0x617438);
            vf(mid,l,end,0x547341);vf(mid,r,end,0x789445);
            mass(.33f*u,4.f+.13f*(i%3),.33f*v,.16f,.43f,.17f,4,0x77512a,0xc2a445);
        }
    }else if(pine){
        /* The low limb tips spread out from the skirt of each spruce. */
        float x=grove?-1.8f:0,z=grove?.81f:0,h=grove?10.92f:6.36f;
        for(int k=0;k<2;k++)for(int i=0;i<10;i++){
            float t=i*.62831853f+k*.32f,u=rcos(t),v=rsin(t);
            float y=h*(.19f+.18f*k),len=h*(.252f-.04f*k);
            float w=.13f*len,r=.76f*len;
            int root=vp(x,y+.28f*h,z),end=vp(x+u*len,y-.08f*h,z+v*len);
            int l=vp(x+u*r-w*v,y,z+v*r+w*u),b=vp(x+u*r,y-.05f*h,z+v*r);
            int rgt=vp(x+u*r+w*v,y,z+v*r-w*u),a=vp(x+u*r,y+.1f*h,z+v*r);
            vf(root,l,a,col);vf(root,a,rgt,tip);vf(a,l,end,col);vf(a,end,rgt,tip);
            vf(root,b,l,shade(col,72));vf(root,rgt,b,col);
            vf(b,end,l,shade(col,76));vf(b,rgt,end,shade(col,31));
        }
    }else{
        for(int i=0;i<8;i++){
            float t=.78539816f*i+.38f;
            mass(1.24f*rcos(t),3.14f+(i%3)*.51f,1.24f*rsin(t),
                 .47f,.89f+.2f*(i&1),.19f,6,shade(col,i*6),tip);
        }
    }
}
/* Individual blocks broken loose at the foot of the cliff. Preserve the
   original footprint even where a narrow track curves around the rocks. */
static void scree(int kind){
    int ice=course_id==FROST||course_id==AURORA;
    unsigned body=ice?0x536c81:course_id==MESA?0x995335:0x504246;
    unsigned top=ice?0xcbdde4:course_id==MESA?0xd48b56:0x9e5135;
    int close=kind==0;
    float radial=close?1.21f:kind==2?3.43f:3.55f;
    for(int i=0;i<6;i++){
        float a=i*1.04719755f+.54f;
        float h=(close?1.02f:4.4f)*(.72f+(i*5%7)*.18f);
        mass(radial*rcos(a),-.23f,radial*rsin(a),close?.46f:1.24f,h,
             i&1?.23f:-.13f,kind==6?5:7,shade(body,8*i),top);
    }
}
static void control_panel(int relay_box){
    unsigned trim=course_id==ORBIT?0x497c9c:course_id==NEON?0x59ebeb:0xf7ad48;
    for(int j=-1;j<=1;j+=2){
        float x=j*.81f;
        box_at(x,.32f,0,.069f,1.11f,.75f,0x313849);
        box_at(x,1.83f,0,.092f,.22f,.63f,trim);
        box_at(x*1.1f,.51f,.45f,.061f,.73f,.127f,0x788695);
        for(int i=0;i<5;i++){
            float y=.43f+i*.19f;
            vq(vp(j*.9f,y,-.61f),vp(j*.9f,y,.16f),vp(j*.96f,y+.115f,.16f),
               vp(j*.96f,y+.115f,-.61f),0x808b96);
        }
        for(int i=-1;i<=1;i+=2)
            box_at(i*.39f,2.f,j*1.265f,.19f,.106f,.057f,i>0?trim:0xdc4932);
        if(!relay_box){
            box_at(x,.23f,-.97f,.119f,.94f,.126f,0x425366);
            box_at(x,1.17f,-.97f,.123f,.26f,.131f,trim);
        }
    }
}
static void observation_deck(void){
    int dry=course_id==MESA||course_id==EMBER;
    int city=course_id==NEON||course_id==ORBIT;
    float h=city?12:dry?7:9;
    unsigned metal=city?0x637685:dry?0x713f32:0x947458;
    for(int j=-1;j<=1;j+=2){
        /* Braced catwalk, high rails and the warning stripe at deck level. */
        box_at(j*3.11f,h+1.38f,0,.07f,.11f,3.07f,metal);
        if(dry)box_at(0,h+1.38f,j*3.11f,3.08f,.11f,.073f,metal);
        for(int i=-1;i<=1;i++){
            box_at(j*3.11f,h+.48f,i*3.03f,.071f,.9f,.07f,metal);
            if(!dry)box_at(j*2.56f,h+1.8f,i*1.28f,.073f,1.66f,.071f,metal);
        }
        box_at(0,h+.04f,j*3.21f,2.87f,.28f,.043f,dry?0xd69248:0xe2d2b0);
    }
}
static void balconies(void){
    int coast=course_id==LAGOON;
    unsigned glass=coast?0x5b8996:course_id==ORBIT?0x467eaf:0xbe7d9a;
    for(int j=-1;j<=1;j+=2)for(int i=0;i<6;i++){
        float y=3*i+.08f;
        box_at(0,y,j*3.46f,2.91f,.16f,.36f,coast?0xe9dcca:0x46516a);
        float z=j*3.8f;
        vq(vp(-2.73f,y+.16f,z),vp(2.73f,y+.16f,z),
           vp(2.73f,y+1.02f,z),vp(-2.73f,y+1.02f,z),shade(glass,8*i));
    }
}
static void verge_plants(int bed){
    int ice=course_id==FROST||course_id==AURORA;
    int arid=course_id==MESA||course_id==EMBER;
    unsigned leaf=arid?0x9b7844:ice?0x667e90:0x4b6539;
    unsigned tips=ice?0xf0ffff:course_id==SAKURA?0xf6bcb5:arid?0xd98940:0xcbbe77;
    int count=bed?6:8;
    for(int i=0;i<count;i++){
        float a=i*(6.28318531f/count)+.32f,u=rcos(a),v=rsin(a);
        float x=u*1.36f,z=v*1.36f;
        if(ice)mass(x,-.25f,z,.34f,.88f+(i%3)*.16f,.18f,6,leaf,tips);
        else{
            /* Flowering spikes alternate with fine folded grasses. */
            int base=vp(x,-.34f,z),mid=vp(x,.79f,z);
            for(int k=0;k<3;k++){
                float t=k*1.57079633f+a,c=rcos(t),s=rsin(t);
                int l=vp(x-s*.094f,-.47f,z+c*.094f),r=vp(x+s*.094f,-.47f,z-c*.094f);
                int fold=vp(x+c*.23f,.41f,z+s*.23f),tip=vp(x+c*.35f,.79f+.09f*k,z+s*.35f);
                vf(l,fold,tip,shade(leaf,48));vf(fold,r,tip,sun(leaf,24));vf(l,r,fold,leaf);
                vf(base,mid,vp(x+c*.059f,.51f,z+s*.059f),leaf);
            }
            mass(x,.76f,z,.16f,.44f+.08f*(i&1),.14f,3,leaf,tips);
        }
    }
}
static void lamp_detail(void){
    int garden=course_id==JADE||course_id==SAKURA;
    float h=garden?2.18f:course_id==LAGOON?3.95f:3.32f;
    unsigned brass=garden?0x8b7546:0x526476;
    for(int j=-1;j<=1;j+=2){
        box_at(j*.41f,h+.62f,0,.06f,.12f,.43f,brass);
        box_at(0,h+.62f,j*.41f,.43f,.12f,.06f,brass);
    }
    drum(0,.83f,0,.44f,.4f,.15f,10,brass);
    drum(0,h-.28f,0,.31f,.39f,.22f,10,brass);
    drum(0,h+1.07f,0,.59f,.64f,.11f,9,brass);
}
static void well_detail(void){
    unsigned oak=0x543326;
    for(int j=-1;j<=1;j+=2){
        box_at(0,3.18f,j*1.26f,.39f,.11f,.094f,0xbb894c);
        box_at(j*.92f,3.27f,0,.074f,.19f,1.39f,oak);
    }
    for(int i=0;i<12;i++){
        float a=i*.52359878f;
        float x=rcos(a)*1.107f,z=rsin(a)*1.107f;
        vq(vp(x+.034f*rsin(a),1.11f,z-.034f*rcos(a)),vp(x-.034f*rsin(a),1.11f,z+.034f*rcos(a)),
           vp(x-.034f*rsin(a),.14f,z+.034f*rcos(a)),vp(x+.034f*rsin(a),.14f,z-.034f*rcos(a)),0x554434);
    }
    drum(0,.26f,0,1.18f,1.17f,.15f,12,oak);
    drum(0,1.93f,0,.335f,.32f,.085f,8,oak);
}
static void quarters(void){
    int coast=course_id==LAGOON;
    float base=coast?1.19f:.48f;
    unsigned shutters=coast?0x397579:0x59413a;
    for(int j=-1;j<=1;j+=2){
        for(int k=-1;k<=1;k+=2){
            box_at(k*2.27f,base+1.23f,j*2.63f,.149f,1.43f,.094f,shutters);
            box_at(j*2.55f,base+1.18f,k*1.52f,.23f,.16f,.76f,shutters);
        }
        box_at(0,base+3.22f,j*2.93f,1.11f,.26f,.39f,shutters);
    }
}
static void pavilion(int pagoda){
    unsigned timber=course_id==SAKURA?0x793933:0x504639;
    for(int j=-1;j<=1;j+=2){
        if(pagoda){
            for(int k=0;k<3;k++){
                float r=2.77f-.49f*k,y=2.61f+k*4.24f;
                box_at(j*r,y,0,.089f,.19f,r*.66f,timber);
                box_at(0,y,j*r,r*.66f,.19f,.089f,timber);
            }
        }else for(int i=-1;i<=1;i+=2){
            drum(j*1.56f,5.16f,i*1.82f,.41f,.38f,1.14f,7,0xe4884e);
            drum(j*1.56f,6.3f,i*1.82f,.31f,.13f,.48f,5,timber);
        }
    }
}
static void pipework(void){
    unsigned steel=course_id==MESA?0x9b6e56:0x5b6670;
    for(int j=-1;j<=1;j+=2){
        drum(j*2.88f,.45f,1.51f,.26f,.23f,5.78f,8,steel);
        box_at(j*2.34f,6.f,1.51f,.71f,.46f,.23f,steel);
        drum(j*2.88f,1.95f,1.51f,.36f,.36f,.56f,8,theme->accent);
    }
}
static void loading_bay(int orbital_site){
    if(orbital_site){
        unsigned stripe=course_id==ORBIT?0x6ccddc:0xd7769f;
        for(int j=-1;j<=1;j+=2){
            box_at(0,5.64f,j*1.42f,1.33f,.29f,.15f,stripe);
            for(int i=-1;i<=1;i+=2){
                box_at(i*1.21f,3.19f,j*1.31f,.13f,3.92f,.14f,0x647483);
                drum(i*1.21f,7.11f,j*1.31f,.26f,.15f,.62f,7,stripe);
            }
        }
    }else{
        for(int j=-1;j<=1;j+=2){
            for(int i=-1;i<=1;i+=2)
                box_at(j*.52f,.22f,i*1.22f,.069f,.87f,.043f,0xc59b6b);
            drum(j*.53f,2.62f,0,.475f,.475f,.064f,9,0x495357);
            box_at(j*1.07f,.51f,0,.042f,.23f,1.08f,0xd0b68c);
        }
    }
}
static void forecourt(void){
    if(course_id==CLOVER||course_id==JADE||course_id==SAKURA){
        for(int i=0;i<4;i++){
            float z=-.69f+i*.46f;
            drum(-.55f,1.38f,z,.136f,.188f,.31f,6,0xe4d4b8);
            drum(-.55f,1.69f,z,.142f,.14f,.018f,5,0x4e362d);
        }
    }else if(course_id==ORBIT||course_id==NEON||course_id==EMBER){
        for(int i=-1;i<=1;i+=2){
            for(int j=-1;j<=1;j+=2){
                box_at(i*1.19f,1.93f,j*.37f,.18f,.106f,.042f,0xb9cbcf);
                box_at(i*1.28f,3.09f,j*.38f,.063f,.31f,.05f,0xa5b0c3);
            }
            box_at(i*.94f,1.55f,0,.21f,.25f,.25f,0x606977);
        }
    }else{
        for(int j=-1;j<=1;j+=2){
            drum(-.64f,.93f,j*.98f,.148f,.145f,.18f,6,0xe8d091);
            drum(-.64f,.12f,j*.98f,.19f,.17f,.18f,6,0x455c65);
        }
        box_at(-.92f,2.93f,0,.089f,.46f,.67f,0x4a5c66);
        for(int j=-1;j<=1;j+=2)
            box_at(-.92f,3.07f,j*.43f,.11f,.13f,.16f,0xf5d576);
        drum(-.92f,.33f,0,.23f,.23f,.17f,8,0x455360);
    }
}
static void landmark_detail(int antenna,int garden){
    if(antenna){
        /* Radial stiffeners on the back of the reflector. */
        for(int i=0;i<15;i++){
            float a=i*.41887902f,u=rcos(a),v=rsin(a);
            int root=vp(.08f,9.17f,0),end=vp(2.21f*u-.61f,9.69f+2.95f*u,3.68f*v);
            int l=vp(1.14f*u-.21f,9.43f+1.5f*u,1.9f*v+.088f);
            int r=vp(1.14f*u-.21f,9.43f+1.5f*u,1.9f*v-.088f);
            int mid=vp(1.14f*u-.03f,9.24f+1.5f*u,1.9f*v);
            vf(root,l,mid,0x465878);vf(root,mid,r,0x394456);
            vf(mid,l,end,0x718696);vf(mid,end,r,0x98a8b3);
        }
        drum(0,2.25f,0,1.21f,1.19f,.39f,10,0xbac4c7);
        drum(0,6.82f,0,.92f,.88f,.25f,10,0x8da8b3);
    }else if(garden){
        for(int j=-1;j<=1;j+=2)for(int i=-1;i<=1;i+=2){
            drum(i*1.98f,.82f,j*1.98f,.39f,.36f,.5f,6,0x544744);
            box_at(i*1.98f,4.83f,j*1.98f,.29f,.18f,.29f,0xdeab5f);
        }
        drum(0,2.4f,0,1.44f,1.43f,.1f,8,0x815637);
    }else for(int j=-1;j<=1;j+=2){
        for(int i=-1;i<=1;i+=2){
            box_at(i*.56f,.11f,j*2.27f,.087f,2.42f,.141f,0x794833);
            box_at(i*.52f,4.44f,j*1.75f,.112f,1.29f,.151f,0x683d2c);
        }
        box_at(0,2.41f,j*2.12f,.82f,.19f,.15f,0x874b2c);
    }
}
/* The additional geometric masses that form the skyline belong to both
   the close and the middle model. They are not applied over the far proxy. */
/* Raised municipal water tank above the hedgerows. Open spans separate
   the tank from the pump house even in a compressed horizon. */
static void field_tank(int near){
    unsigned steel=0x495d56,oak=0x906543;
    if(!near){
        box_at(0,-.7f,0,2.63f,2.29f,2.4f,0x9e8360);
        for(int j=-1;j<=1;j+=2)for(int i=-1;i<=1;i+=2){
            box_at(i*2.53f,-.7f,j*2.51f,.27f,10.12f,.26f,steel);
            brace(pt(i*2.53f,1.18f,j*2.51f),pt(-i*2.53f,9.41f,j*2.51f),.126f,steel);
        }
        box_at(0,9.37f,0,3.58f,.46f,3.58f,steel);
        drum(0,9.83f,0,3.39f,3.38f,6.62f,12,oak);
        drum(0,16.45f,0,3.78f,.51f,2.4f,12,0x47655f);
        drum(0,18.85f,0,.32f,.24f,.88f,6,steel);
    }else{
        for(int j=-1;j<=1;j+=2)for(int i=-1;i<=1;i+=2){
            brace(pt(i*2.53f,1.18f,j*2.51f),pt(i*2.53f,9.41f,-j*2.51f),.134f,steel);
            box_at(i*2.53f,-.62f,j*2.51f,.48f,1.73f,.48f,0x85786c);
        }
        for(int j=-1;j<=1;j+=2){
            box_at(0,4.98f,j*2.51f,2.8f,.36f,.27f,steel);
            box_at(j*2.53f,4.98f,0,.28f,.36f,2.2f,steel);
            box_at(0,.1f,j*2.43f,.72f,1.77f,.08f,0x63402b);
        }
        for(int i=0;i<4;i++)
            drum(0,10.12f+i*1.97f,0,3.46f,3.46f,.22f,12,steel);
        for(int i=0;i<12;i++){
            float a=i*.52359878f;
            box_at(3.37f*rcos(a),9.83f,3.37f*rsin(a),.085f,6.61f,.085f,0xc8955b);
        }
        drum(0,-.61f,0,.43f,.38f,10.94f,8,0x62544a);
        for(int j=-1;j<=1;j+=2)
            box_at(j*.54f,1.57f,-2.91f,.083f,7.84f,.089f,0x6e513b);
        for(int i=0;i<8;i++)
            box_at(0,1.93f+i*.96f,-2.91f,.61f,.15f,.094f,0xb6a48a);
    }
}
static void beacon_tower(void){
    unsigned white=0xebe1c7,cap=0xa84534;
    unsigned glass=0xffdb86,base=shade(white,88);
    drum(0,-.70f,0,3.63f,3.28f,2.31f,10,base);
    drum(0,1.61f,0,3.17f,2.07f,10.44f,10,white);
    drum(0,6.4f,0,2.74f,2.52f,2.02f,10,cap);
    drum(0,12.05f,0,2.12f,3.17f,1.41f,10,base);
    drum(0,13.46f,0,3.17f,3.17f,.4f,10,white);
    drum(0,13.86f,0,1.91f,1.91f,2.79f,10,glass);
    drum(0,16.65f,0,2.47f,.56f,1.69f,10,cap);
    drum(0,18.34f,0,.24f,.095f,1.39f,6,0xb8965e);
    for(int j=-1;j<=1;j+=2)
        box_at(0,.42f,j*3.02f,1.39f,2.33f,.78f,0xccb899);
}
static void city_crown(void){
    int coast=course_id==LAGOON,night=course_id==NEON;
    unsigned frame=coast?0xdbbc96:night?0x674f75:0x768eac;
    unsigned glass=coast?0x386674:night?0x29283e:0x394957;
    unsigned beacon=coast?0xb65a3c:theme->accent;
    /* A stepped lift shaft spanning five floors, passing the parapet
       at one corner. A slender counter-fin closes the opposite end. */
    box_at(-2.61f,-.62f,-2.27f,1.14f,19.47f,1.09f,frame);
    box_at(-2.64f,.86f,-3.39f,.68f,17.36f,.12f,glass);
    box_at(-2.88f,18.85f,-2.27f,.77f,1.69f,.79f,shade(frame,49));
    box_at(-2.88f,20.54f,-2.27f,.81f,.37f,.82f,beacon);
    box_at(3.32f,-.6f,2.21f,.5f,15.75f,.51f,frame);
    if(!coast)box_at(3.76f,1.1f,1.68f,.12f,13.51f,.18f,beacon);
}
static void lookout_cap(void){
    int ice=course_id==FROST||course_id==AURORA;
    if(course_id==MESA||course_id==EMBER){
        box_at(2.07f,-.66f,-2.7f,.49f,12.92f,.45f,0x493739);
        box_at(1.37f,12.18f,-2.7f,1.21f,.54f,.43f,0x937568);
        box_at(.54f,12.11f,-2.12f,.38f,.46f,.62f,0x755447);
    }else if(course_id==NEON||course_id==ORBIT){
        for(int i=-1;i<=1;i+=2){
            spar(pt(2.46f*i,15.87f,0),pt(.36f*i,19.7f,0),.21f,0x8c95a3);
            box_at(i*.61f,18.65f,0,.33f,2.4f,.54f,theme->accent);
        }
    }else hip(12.82f,3.39f,2.36f,ice?0xecf1f2:course_id==LAGOON?0x346368:0x76463c,
               0x72604b,course_id==SAKURA||course_id==JADE);
}
static void villa_canopy(void){
    float y=course_id==LAGOON?1.19f:.48f;
    unsigned c=course_id==LAGOON?0x5f9095:0x583a32;
    for(int j=-1;j<=1;j+=2){
        float z=j*2.98f;
        /* Stepped portico with visible uprights and a pitched canopy. */
        for(int k=-1;k<=1;k+=2)box_at(k*.96f,y+.3f,z,.086f,2.93f,.105f,c);
        vq(vp(-1.36f,y+3.63f,z-.48f*j),vp(1.36f,y+3.63f,z-.48f*j),
           vp(1.36f,y+3.02f,z+.48f*j),vp(-1.36f,y+3.02f,z+.48f*j),sun(c,65));
    }
}
static void ring_frame(void){
    unsigned steel=course_id==NEON?0x776479:0x8396ad;
    for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
        float x=1.81f*i+.38f*j,z=2.21f*i-.32f*j;
        spar(pt(x,1.67f,z),pt(x,10.03f,z),.26f,steel);
        brace(pt(x,3.24f,z),pt(.39f*j,8.34f,-.32f*j),.16f,shade(steel,58));
    }
}
static void hedge(int ridge){
    int cold=course_id==FROST||course_id==AURORA;
    unsigned stone=cold?0x7894a7:course_id==MESA?0xb8734b:0x604042;
    unsigned snow=cold?0xe1ecef:course_id==MESA?0xe7b683:0xb4653d;
    float h=ridge&&course_id==FROST?28.4f:19.5f;
    /* The two highest horns lean away from the dominant peak. */
    spur(-2.95f,-.44f,1.93f,h*.79f,.81f,stone,snow);
    spur(2.61f,1.79f,1.85f,h*.58f,-.33f,shade(stone,21),snow);
}
static void turbine_bore(void);
static void middle(int kind){
    int cold=course_id==FROST||course_id==AURORA;
    int dry=course_id==MESA||course_id==EMBER;
    int city=course_id==ORBIT||course_id==NEON;
    int sea=course_id==LAGOON;
    switch(kind){
    case 0:
        if(sea){
            spar(pt(.14f,-.58f,.3f),pt(.81f,2.97f,.51f),.13f,0x725436);
            for(int j=0;j<6;j++)
                spray(.81f,2.97f,.51f,j*1.0472f,.98f,-.25f,.35f,0x668941);
        }else if(city){
            box_at(-.44f,2.32f,.32f,.34f,1.34f,.76f,0x43495e);
            box_at(-.44f,3.42f,.32f,.41f,.34f,.84f,theme->accent);
            drum(.35f,2.34f,-.63f,.39f,.31f,.84f,6,0x9dacb4);
        }else if(dry)spur(-.98f,.38f,.83f,3.84f,.28f,0x75453d,0xc3825c);
        else if(!cold&&course_id!=JADE)
            mass(-.87f,4.61f,-.52f,.98f,1.32f,.28f,9,course_id==SAKURA?0xb97589:0x547444,
                 course_id==SAKURA?0xffc6c1:0xa2b660);
        break;
    case 1:lookout_cap();break;
    case 2:
        if(city||sea)city_crown();
        else if(dry||course_id==AURORA)hedge(0);
        else{
            float r=course_id==SAKURA?1.87f:1.52f;
            mass(2.16f,.95f,-.88f,r,4.54f,.14f,9,cold?0x466373:0x304b3d,
                cold?0xd8e2e3:course_id==SAKURA?0xe69da6:0x79a06a);
        }
        break;
    case 3:
        if(city){
            box_at(.3f,-.69f,0,.29f,2.66f,.31f,0x41495a);
            box_at(.3f,1.89f,0,.38f,.5f,.35f,theme->accent);
        }else if(cold||dry)spur(-.71f,.32f,1.02f,cold?2.27f:2.04f,-.27f,
            cold?0x678096:0x9a6148,cold?0xe8f3f5:0xcf8956);
        break;
    case 4:
        if(city||course_id==EMBER){
            spar(pt(-.34f,4.76f,-.56f),pt(.68f,4.76f,-.56f),.09f,0x5f6069);
            box_at(.68f,4.1f,-.56f,.18f,1.37f,.31f,theme->accent);
        }else if(course_id!=CLOVER&&course_id!=MESA)
            drum(0,.89f,0,.79f,.53f,.58f,8,0x515868);
        break;
    case 5:
        if(cold||sea) villa_canopy();
        else if(city||dry){
            box_at(-2.44f,.59f,2.18f,.37f,10.3f,.36f,0x535566);
            box_at(-2.44f,10.89f,2.18f,.41f,.76f,.42f,theme->accent);
            spar(pt(-2.44f,8.32f,2.18f),pt(-1.83f,8.32f,.97f),.17f,0x5e5958);
        }else for(int j=-1;j<=1;j+=2)
            box_at(0,3.94f,j*3.65f,1.72f,2.95f,.17f,0x483a31);
        break;
    case 6:
        if(city)turbine_bore();
        else if(dry||cold)hedge(1);
        break;
    case 7:
        if(city||sea){
            for(int j=-1;j<=1;j+=2)box_at(-1.14f,.16f,j*1.18f,.093f,2.74f,.078f,0x353e42);
            box_at(-1.14f,2.85f,0,.11f,.12f,1.26f,0xceb372);
        }
        break;
    case 8:
        if(city||course_id==EMBER)
            box_at(0,3.54f,0,.51f,.49f,.36f,theme->accent);
        break;
    case 9:
        if(city||cold||course_id==EMBER){
            spar(pt(.49f,3.23f,.39f),pt(2.76f,6.65f,.39f),.28f,0x536472);
            spar(pt(.49f,7.82f,.39f),pt(2.76f,6.65f,.39f),.22f,0x71808d);
            box_at(2.91f,5.83f,.4f,.59f,1.36f,1,0x625c61);
        }else if(course_id==SAKURA||course_id==JADE)
            box_at(0,.66f,0,2.73f,.31f,2.73f,0x67584e);
        else drum(0,4.02f,0,2.68f,2.62f,.31f,10,0x644433);
        break;
    }
}

/* Closest LOD. Subassemblies connect the dominant silhouettes and catch
   low, oblique light on the sides visible through bends. */
static void branches_near(int distant){
    int snow=course_id==FROST||course_id==AURORA,flower=course_id==SAKURA;
    int pine=distant||snow||course_id==JADE;
    unsigned leaf=snow?0x678796:pine?0x3c674f:flower?0xd793a3:0x60854a;
    unsigned lit=snow?0xe8f1f3:flower?0xfacdc5:sun(leaf,64);
    if(course_id==LAGOON){
        /* Buttress roots where the two trunks meet the sand. */
        for(int i=0;i<6;i++){
            float a=i*1.047198f;
            brace(pt(.11f*rcos(a),.86f,.11f*rsin(a)),pt(.71f*rcos(a),-.26f,.71f*rsin(a)),
                 .12f,0x8e6446);
        }
        for(int i=0;i<12;i++){
            float a=i*.523599f+.18f;
            spray(0,4.51f,0,a,1.8f,-.69f+.29f*(i%3),.27f,i&1?0x41623a:0x789052);
            spray(.81f,2.87f,.51f,a+.12f,.94f,-.68f+.28f*(i%4),.23f,0x658741);
        }
    }else if(pine){
        for(int k=0;k<(distant?3:2);k++){
            float x=distant?(k==0?-1.8f:k==1?1.47f:.08f):k?.34f:0;
            float z=distant?(k==0?.81f:k==1?1.85f:-2.f):k?-.98f:0;
            float h=distant?(k==0?10.92f:k==1?8.62f:6.91f):k?3.53f:6.36f;
            for(int i=0;i<(distant?14:12);i++){
                float a=i*2.399963f;
                float len=h*(.22f+.014f*(i%3));
                spray(x,h*(.38f+.12f*(i%4)),z,a,len,-.21f*h,.18f*len,
                      i%3==0?lit:shade(leaf,8*(i%5)));
            }
        }
    }else for(int k=0;k<6;k++){
        float a=k*1.047198f,u=rcos(a),v=rsin(a);
        brace(pt(0,1.21f+.19f*(k%3),0),pt(u*1.22f,3.37f,v*1.22f),.093f,0x564237);
        mass(1.4f*u,3.76f+.94f*(k&1),1.4f*v,.59f,1.29f,-.42f,6,shade(leaf,k*9),lit);
    }
}
static void strata(int kind){
    int ice=course_id==FROST||course_id==AURORA;
    unsigned top=ice?0xddeaf2:course_id==EMBER?0xb95d37:0xdeac77;
    unsigned color=ice?0x728aa0:course_id==EMBER?0x4a424d:0x9c5a3e;
    int small=kind==0,n=small?7:kind==2?9:11;
    for(int i=0;i<n;i++){
        float a=6.283185f*i/n+.11f,d=small?1.27f:3.61f;
        float h=(small?.64f:kind==2?2.44f:3.2f)*(1.47f+(i*7%5)*.53f);
        spur(d*rcos(a),d*rsin(a),small?.58f:1.46f,h,a,shade(color,(i*31)%55),top);
    }
}
static void bankside(int bed){
    int cold=course_id==FROST||course_id==AURORA;
    int dry=course_id==MESA||course_id==EMBER;
    unsigned leaf=dry?0xa2854e:course_id==JADE?0x397257:0x65884c;
    unsigned bloom=course_id==SAKURA?0xecafbe:course_id==LAGOON?0xbd7734:sun(leaf,66);
    if(cold||dry){
        unsigned stone=cold?0x657b8c:0x7b4739;
        unsigned light=cold?0xe9ecf1:course_id==MESA?0xd49d6c:0xdb6c36;
        for(int i=0;i<(bed?4:5);i++){
            float a=1.26f*i+.52f;
            spur(1.24f*rcos(a),1.24f*rsin(a),.66f,.91f+.38f*(i%3),a,stone,light);
        }
    }else{
        /* Colonies spring from opposite banks of the rock, leaving an
           open notch in the crown. */
        for(int k=0;k<3;k++){
            float x=k==1?1.f:-.77f,z=(k-1)*.73f;
            for(int i=0;i<(bed?6:9);i++){
                float a=i*2.4f+k*.69f;
                spray(x,.4f,z,a,.61f+.09f*(i%3),.69f+.26f*((i*3)%5),.18f,i%4?leaf:bloom);
            }
        }
    }
}
static void siding(int store,int tall){
    unsigned frame=course_id==NEON?0x584b6c:course_id==EMBER?0x705749:0x435464;
    unsigned paint=course_id==LAGOON?0xcc9b5c:theme->accent;
    if(store){
        /* Forklift cage around the double drum. */
        for(int j=-1;j<=1;j+=2){
            box_at(1.14f,.12f,j*1.18f,.093f,2.7f,.08f,frame);
            box_at(0,2.81f,j*1.18f,1.24f,.14f,.094f,paint);
            spar(pt(-1.18f,1.17f,j*1.22f),pt(1.18f,2.86f,j*1.22f),.048f,frame);
            spar(pt(1.18f,1.17f,j*1.22f),pt(-1.18f,2.86f,j*1.22f),.048f,frame);
            box_at(j*1.17f,1.19f,0,.099f,.12f,1.29f,frame);
        }
        box_at(1.14f,2.83f,0,.11f,.13f,1.26f,paint);
    }else{
        /* Paired external cooling lines and outward-sloping intake ribs. */
        for(int j=-1;j<=1;j+=2){
            float x=1.19f*j,z=tall?-.49f:-.64f;
            drum(x,-.62f,z,.23f,.19f,2.47f,7,frame);
            spar(pt(x,1.83f,z),pt(.69f*j,2.32f,z),.17f,paint);
            for(int k=0;k<3;k++)
                spar(pt(.8f*j,.27f,k*.36f-.26f),pt(1.14f*j,1.54f,k*.36f-.26f),.087f,frame);
            drum(x,.61f,z,.28f,.28f,.43f,7,paint);
        }
        if(tall){
            for(int j=-1;j<=1;j+=2)
                brace(pt(j*.66f,2.29f,-.56f),pt(-.35f,3.68f,-.56f),.059f,frame);
        }else for(int i=-1;i<=1;i+=2){
            box_at(-.44f,2.44f,.32f+i*.71f,.42f,.77f,.052f,0x252939);
            for(int j=0;j<3;j++)box_at(-.44f,2.53f+j*.23f,.32f+i*.81f,.41f,.084f,.18f,frame);
        }
    }
}
static void stilt_frame(void){
    int city=course_id==NEON||course_id==ORBIT,arid=course_id==MESA||course_id==EMBER;
    float h=city?12.f:arid?7.f:9.f;
    unsigned metal=city?0x526783:arid?0x733c31:0x75513c,trim=city?theme->accent:0xc3ad8c;
    for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
        box_at(2*i,-.68f,2*j,.58f,1.64f,.58f,0x736b62);
        spar(pt(2*i,h-3.67f,2*j),pt(3.05f*i,h,2*j),.16f,metal);
        spar(pt(2*i,h-2.19f,2*j),pt(2*i,h,3.05f*j),.17f,metal);
        spar(pt(2*i,1,2*j),pt(2*i,h-1.12f,-2*j),.12f,sun(metal,25));
    }
    for(int j=-1;j<=1;j+=2){
        box_at(2.06f*j,h*.46f,0,.21f,.41f,2.29f,metal);
        box_at(0,h*.46f,2.06f*j,1.95f,.41f,.21f,metal);
        if(!arid)for(int i=-1;i<=1;i++)
            box_at(i*1.46f,h+1.85f,j*2.54f,.11f,1.61f,.09f,trim);
        if(city)box_at(0,h+3.66f,j*3.12f,2.71f,.29f,.09f,theme->accent);
        else if(arid)drum(2.19f*j,h+.63f,2.26f,.113f,.113f,4.58f,7,metal);
    }
    if(!arid){
        for(int j=-1;j<=1;j+=2)
            box_at(2.66f,.96f,.49f*j,.08f,h-1.f,.084f,metal);
        for(int i=0;i<8;i++)
            box_at(2.66f,1.24f+i*(h-1.46f)/8,0,.072f,.115f,.57f,trim);
    }else{
        for(int j=-1;j<=1;j+=2){
            drum(2.19f*j,h+4.29f,2.26f,.21f,.21f,.35f,6,trim);
            box_at(2.19f*j,h+5.1f,1.84f,.154f,.24f,.59f,metal);
            spar(pt(2.f*j,h*.48f,-2.f),pt(2.f*j,h*.53f,2.f),.12f,trim);
        }
        box_at(0,h+5.16f,2.26f,2.24f,.25f,.156f,metal);
    }
}
static void atrium(void){
    int coast=course_id==LAGOON,night=course_id==NEON;
    unsigned frame=coast?0xc4a881:night?0x594a70:0xb5c6d2;
    unsigned glass=coast?0x427589:night?0x233255:0x274665;
    for(int j=-1;j<=1;j+=2){
        float edge=j*3.71f;
        for(int k=-1;k<=1;k+=2)
            box_at(edge,-.61f,1.39f*k,.14f,18.23f,.16f,frame);
        for(int i=0;i<6;i++){
            float y=i*3.f+.23f;
            box_at(j*3.56f,y,0,.35f,.28f,1.53f,shade(frame,13));
            box_at(edge,y+.28f,0,.18f,1.98f,1.28f,i%3==0?sun(glass,37):glass);
            box_at(j*3.91f,y+2.19f,0,.055f,.36f,1.53f,coast?frame:theme->accent);
        }
    }
    if(coast){
        roof(20.56f,2.54f,2.39f,1.3f,.13f,0x954b35,frame);
        for(int i=-1;i<=1;i+=2)
            box_at(2.28f*i,20.15f,0,.26f,.51f,2.34f,frame);
    }
}
static void signal_roof(int pole){
    unsigned metal=course_id==ORBIT?0x8796ab:0x514c52;
    unsigned trim=pole?0xe7c173:theme->accent;
    if(pole){
        /* Anemometer and gauge alongside the wind sleeve. */
        drum(.71f,-.58f,-.97f,.19f,.12f,2.62f,7,metal);
        box_at(.71f,.3f,-.97f,.34f,.72f,.38f,trim);
        for(int i=0;i<3;i++){
            float a=2.094395f*i,x=.71f+.54f*rcos(a),z=-.97f+.54f*rsin(a);
            brace(pt(.71f,1.94f,-.97f),pt(x,1.94f,z),.037f,metal);
            drum(x,1.87f,z,.15f,.22f,.31f,6,trim);
        }
    }else{
        for(int j=-1;j<=1;j+=2){
            brace(pt(1.17f*j,.31f,.96f),pt(.98f*j,2.23f,0),.106f,metal);
            brace(pt(1.17f*j,.31f,-.96f),pt(.98f*j,2.23f,0),.106f,metal);
            box_at(1.14f*j,-.61f,0,.21f,.98f,1.14f,0x585355);
            box_at(1.09f*j,1.24f,0,.2f,.23f,.63f,trim);
            box_at(j*1.54f,2.21f,0,.11f,.93f,.44f,shade(metal,19));
            for(int i=-1;i<=1;i+=2)
                brace(pt(.44f*j,3.94f,0),pt(.84f*j,3.46f,.42f*i),.041f,metal);
        }
    }
}

/* Wrap-around masonry and sloping timber are sized for the low chase
   camera. Keep a clear light gap rather than filling the bridge arch. */
static void bridge_trim(void){
    unsigned c=course_id==CLOVER?0x734c34:course_id==SAKURA?0x8a332b:0x754d32;
    unsigned stone=course_id==CLOVER?0xb1a088:0x978b80;
    for(int j=-1;j<=1;j+=2){
        int prev[4];
        for(int i=0;i<=12;i++){
            float a=i*.26179939f,u=rcos(a),v=rsin(a);
            int q[4];
            for(int k=0;k<4;k++)q[k]=vp((k&1?1.84f:1.61f)*j,
                v*(k&2?3.26f:2.86f),u*(k&2?3.85f:3.45f));
            if(i){
                vq(prev[0],prev[1],q[1],q[0],shade(stone,90));
                vq(prev[1],prev[3],q[3],q[1],shade(stone,11*(i%4)));
                vq(prev[2],prev[3],q[3],q[2],sun(stone,26));
            }
            for(int k=0;k<4;k++)prev[k]=q[k];
        }
        box_at(j*1.7f,3.92f,0,.11f,.16f,4.36f,c);
        for(int i=-1;i<=1;i+=2){
            spar(pt(j*1.61f,5.36f,i*3.68f),pt(j*1.61f,7.17f,i*1.61f),.123f,c);
            brace(pt(j*1.61f,5.77f,0),pt(j*1.61f,7.02f,i*1.36f),.107f,c);
            for(int k=0;k<3;k++)
                box_at(j*1.66f,4.07f,i*(.92f+k*.92f),.08f,.66f,.079f,c);
        }
    }
}
static void villa_trim(void){
    int sea=course_id==LAGOON;
    unsigned plank=sea?0x38717c:0x5e4030;
    float dy=sea?1.19f:.48f;
    for(int j=-1;j<=1;j+=2){
        box_at(j*2.83f,dy+.26f,0,.094f,3.71f,.12f,plank);
        for(int k=-1;k<=1;k+=2){
            brace(pt(j*2.83f,dy+2.34f,0),pt(j*2.83f,dy+3.89f,k*1.74f),.093f,plank);
            spar(pt(j*2.96f,dy+.29f,k*2.91f),pt(j*2.96f,dy+1.46f,k*.58f),.069f,plank);
            box_at(j*2.88f,dy+.3f,k*2.84f,.09f,3.62f,.115f,plank);
            spar(pt(j*.36f,dy+3.97f,k*2.64f),pt(j*1.43f,dy+3.97f,k*2.64f),.12f,plank);
        }
        /* Frosted gable window and its lintel. */
        box_at(0,dy+4.1f,j*3.23f,.71f,.68f,.082f,sea?0x366067:0xffc670);
        box_at(0,dy+4.02f,j*3.34f,.79f,.14f,.17f,plank);
        box_at(0,dy+4.11f,j*3.34f,.064f,.76f,.063f,plank);
    }
    for(int i=-1;i<=1;i+=2){
        spar(pt(i*2.78f,0,-2.8f),pt(i*2.78f,dy,2.81f),.09f,plank);
        spar(pt(i*2.78f,0,2.81f),pt(i*2.78f,dy,-2.8f),.09f,plank);
        box_at(i*3.1f,dy+3.83f,0,.16f,.3f,3.31f,plank);
    }
}
static void foundry_trim(void){
    unsigned steel=course_id==MESA?0x75493b:0x4e5c71;
    unsigned stripe=course_id==NEON?0x50babe:0xb47844;
    for(int j=-1;j<=1;j+=2){
        box_at(j*2.41f,.4f,2.19f,.21f,5.43f,.19f,steel);
        box_at(j*2.48f,5.81f,0,.27f,.38f,2.58f,stripe);
        for(int i=-1;i<=1;i+=2){
            spar(pt(j*2.48f,1.4f,i*2.09f),pt(j*2.48f,5.86f,-i*2.09f),.14f,steel);
            spar(pt(j*2.48f,5.83f,i*2.23f),pt(j*1.83f,j>0?10.f:8.2f,i*.87f),.082f,steel);
        }
        for(int i=0;i<4;i++)box_at(j*1.69f,1.16f+i*.97f,-2.41f,.81f,.34f,.21f,
                                    i==2?stripe:shade(steel,33));
        drum(j*.82f,2.21f,2.41f,.44f,.41f,.67f,7,steel);
        drum(j*.82f,2.88f,2.41f,.29f,.14f,.59f,7,sun(stripe,46));
    }
    box_at(0,5.88f,2.27f,2.64f,.34f,.33f,steel);
    for(int j=-1;j<=1;j+=2)
        spar(pt(j*2.45f,2.01f,2.22f),pt(-j*2.45f,5.72f,2.22f),.121f,steel);
}
static void turbine_bore(void){
    /* A recessed impeller is aligned to the inclined generator ring.
       Its pitched vanes expose sky between the hub and each blade. */
    unsigned blue=course_id==NEON?0x50b3cc:0x547186;
    unsigned ivory=course_id==NEON?0xc5a4b7:0xd7dbd6;
    int blades=course_id==NEON?6:8;
    for(int i=0;i<blades;i++){
        float a=i*(6.28318531f/blades);
        int q[4][2];
        for(int j=0;j<4;j++)for(int k=0;k<2;k++){
            float r=j<2?.58f:3.79f,angle=a+(j==0?0:j==1?.42f:j==2?.59f:.34f);
            if(course_id==NEON)angle=a+(j==0?0:j==1?.42f:j==2?.19f:.02f);
            float b=(j==1||j==2?.15f:-.39f)+.17f*k;
            float u=r*rcos(angle);
            q[j][k]=vp(.63f*u+.77f*b,12.67f+r*rsin(angle),.77f*u-.63f*b);
        }
        for(int k=0;k<2;k++)vq(q[0][k],q[1][k],q[2][k],q[3][k],k?ivory:blue);
        for(int j=0;j<4;j++)vq(q[j][0],q[j][1],q[(j+1)&3][1],q[(j+1)&3][0],
                                  j==2?theme->accent:shade(blue,44));
    }
    int hub[12][2];
    for(int i=0;i<12;i++){
        float a=.52359878f*i,u=.87f*rcos(a),v=.87f*rsin(a);
        for(int j=0;j<2;j++){
            float b=j?.69f:-.69f;
            hub[i][j]=vp(.63f*u+.77f*b,12.67f+v,.77f*u-.63f*b);
        }
    }
    for(int i=0;i<12;i++)vq(hub[i][0],hub[i][1],hub[(i+1)%12][1],hub[(i+1)%12][0],blue);
    for(int j=0;j<2;j++){
        float b=j?1.06f:-1.06f;
        int nose=vp(.77f*b,12.67f,-.63f*b);
        for(int i=0;i<12;i++)vf(hub[i][j],hub[(i+1)%12][j],nose,i%3?ivory:theme->accent);
    }
}
static void turbine_pylons(void){
    unsigned blue=course_id==NEON?0x50b3cc:0x547186;
    unsigned ivory=course_id==NEON?0xc5a4b7:0xd7dbd6;
    for(int i=-1;i<=1;i+=2){
        float x=3.36f*i,z=.33f*i;
        drum(x,.14f,z,.76f,.62f,3.54f,8,blue);
        drum(x,3.68f,z,.62f,.44f,.72f,8,theme->accent);
        spar(pt(x,3.51f,z),pt(1.21f*i,6.16f,1.67f*i),.25f,ivory);
    }
}
static void open_gallery(unsigned frame,int mill){
    int n=mill?10:12;
    float y=mill?4.33f:13.86f,r=mill?2.53f:3.07f;
    for(int i=0;i<n;i++){
        float a=i*(6.28318531f/n),b=(i+1)*(6.28318531f/n);
        float x=r*rcos(a),z=r*rsin(a);
        box_at(x,y,z,.067f,.97f,.07f,frame);
        brace(pt(x,y+.96f,z),pt(r*rcos(b),y+.96f,r*rsin(b)),.073f,frame);
    }
}
static void lantern_room(void){
    unsigned frame=0x484640;
    open_gallery(frame,0);
    for(int i=0;i<10;i++){
        float a=i*.62831853f;
        box_at(1.88f*rcos(a),13.86f,1.88f*rsin(a),.098f,2.81f,.098f,frame);
    }
    for(int j=-1;j<=1;j+=2){
        box_at(0,.25f,j*3.86f,.69f,1.81f,.067f,0x663e32);
        box_at(0,2.61f,j*3.59f,1.58f,.3f,.37f,0x864232);
        for(int k=0;k<3;k++){
            float z=j*(2.94f-k*.32f),y=3.43f+2.94f*k;
            box_at(0,y,z,.48f,1.39f,.17f,frame);
            box_at(0,y,z+.17f*j,.32f,1.14f,.069f,0x6192a8);
        }
    }
}
static void tile_brackets(int shrine){
    unsigned beam=course_id==SAKURA?0xab412b:0x57382c;
    for(int k=0;k<(shrine?3:1);k++){
        float w=shrine?2.61f-.49f*k:1.93f;
        float y=shrine?1+k*4.24f:.89f;
        for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
            if(shrine){
                box_at(i*w,y,j*w,.15f,3.17f,.15f,beam);
                spar(pt(i*w,y+2.09f,j*w),pt(i*(w+.48f),y+3.41f,j*(w+.48f)),.11f,0xc68f4c);
            }else{
                brace(pt(i*w,y+3.39f,j*w),pt(i*.47f,y+5.19f,j*w),.187f,beam);
                brace(pt(i*w,y+3.39f,j*w),pt(i*w,y+5.19f,j*.47f),.187f,beam);
                box_at(i*w,y+4.39f,j*w,.78f,.22f,.28f,0xc69555);
                box_at(i*w,y+4.61f,j*w,.27f,.22f,.91f,0x804b31);
                box_at(i*w,1.33f,j*w,.29f,.27f,.29f,0x76492e);
            }
        }
    }
    if(!shrine){
        for(int j=-1;j<=1;j+=2){
            box_at(0,.26f,j*2.9f,1.83f,.35f,.54f,0x6e6a6b);
            box_at(0,.55f,j*2.53f,1.83f,.28f,.45f,0x9d9681);
            box_at(0,1.23f,j*2.31f,2.13f,.13f,.12f,beam);
        }
        drum(0,1.69f,0,.23f,.26f,.88f,7,0x473629);
        drum(0,1.46f,0,.31f,.24f,.23f,7,0x876433);
    }
}
static void dish_mount(void){
    unsigned steel=course_id==NEON?0x4b5d7c:0x556474;
    for(int j=-1;j<=1;j+=2){
        box_at(0,.81f,j*1.41f,.38f,1.33f,.53f,steel);
        spar(pt(0,1.63f,j*1.71f),pt(0,5.71f,j*.74f),.28f,0x8d9fae);
        spar(pt(.35f,5.56f,j*.81f),pt(2.65f,6.68f,j*.96f),.22f,shade(steel,31));
        brace(pt(-2.54f,11.14f,0),pt(-.86f,9.88f,j*3.66f),.046f,steel);
        box_at(0,6.01f,j*1.01f,.28f,2.38f,.21f,steel);
        drum(0,5.29f,j*1.12f,.38f,.32f,1.14f,8,shade(steel,36));
        drum(0,6.43f,j*1.12f,.33f,.34f,.55f,7,theme->accent);
        for(int i=-1;i<=1;i+=2){
            float x=i*1.16f,z=j*1.16f;
            drum(x,.13f,z,.34f,.24f,1.56f,7,steel);
            box_at(x,-.56f,z,.54f,.87f,.54f,shade(steel,28));
        }
    }
}
static void awning(void){
    unsigned timber=0x704b32,cloth=course_id==SAKURA?0xb54553:0x276355;
    for(int j=-1;j<=1;j+=2){
        float z=j*1.19f;
        for(int k=-1;k<=1;k+=2){
            spar(pt(.83f*k,1.89f,j*.9f),pt(.83f*k,2.63f,j*1.43f),.068f,timber);
            spar(pt(.83f*k,2.83f,j*.91f),pt(.83f*k,2.79f,j*1.51f),.08f,timber);
        }
        box_at(0,2.68f,j*1.52f,1.07f,.16f,.073f,timber);
        for(int i=0;i<5;i++){
            float x=-1.05f+i*.42f;
            vq(vp(x,2.94f,z),vp(x+.42f,2.94f,z),vp(x+.42f,2.78f,j*1.53f),vp(x,2.78f,j*1.53f),
               i%2?0xe9d5aa:cloth);
        }
        box_at(0,1.11f,j*1.29f,1.06f,.13f,.17f,timber);
    }
}
static void basket(int draw_well){
    int garden=course_id==SAKURA||course_id==JADE;
    float y=garden?2.18f:course_id==LAGOON?3.95f:3.32f;
    if(draw_well){
        unsigned oak=0x593825;
        for(int i=-1;i<=1;i+=2){
            for(int j=-1;j<=1;j+=2)
                brace(pt(i*.81f,3.44f,j*1.21f),pt(0,2.35f,j*1.21f),.071f,oak);
            box_at(.58f*i,-.41f,1.29f,.29f,.62f,.34f,0x7e684d);
        }
        drum(.76f,2.36f,1.42f,.43f,.38f,.24f,8,oak);
        spar(pt(0,2.71f,1.41f),pt(.86f,2.62f,1.41f),.089f,oak);
        for(int i=0;i<6;i++){
            float a=i*1.0471975f;
            box_at(.76f+.38f*rcos(a),2.51f,1.42f+.28f*rsin(a),.1f,.18f,.1f,0xb39061);
        }
    }else{
        unsigned trim=garden?0x534737:course_id==LAGOON?0xbd4534:0x3e535f;
        for(int j=-1;j<=1;j+=2){
            box_at(.94f*j,-.59f,0,.21f,.9f,.56f,0x6b6966);
            for(int i=-1;i<=1;i+=2){
                spar(pt(.78f*j,y+.23f,.19f*i),pt(.39f*j,y+1.21f,.39f*i),.054f,trim);
                spar(pt(.51f*j,1.16f,.33f*i),pt(.68f*j,.18f,.49f*i),.117f,trim);
            }
        }
        drum(0,y+.14f,0,.86f,.84f,.15f,10,trim);
        drum(0,y+1.7f,0,.38f,.39f,.21f,8,trim);
        if(course_id==LAGOON){
            /* A raised circular landing and open handrail at the beacon. */
            drum(0,y-.31f,0,1.02f,1.19f,.22f,8,0x654f45);
            for(int i=0;i<6;i++){
                float a=i*1.04719755f,b=a+1.04719755f;
                float x=1.13f*rcos(a),z=1.13f*rsin(a);
                box_at(x,y-.09f,z,.037f,.63f,.037f,trim);
                brace(pt(x,y+.54f,z),pt(1.13f*rcos(b),y+.54f,1.13f*rsin(b)),.039f,trim);
            }
        }
    }
}
static void finish_shape(int kind){
    int ice=course_id==FROST||course_id==AURORA;
    int city=course_id==NEON||course_id==ORBIT;
    int arid=course_id==MESA||course_id==EMBER;
    int coast=course_id==LAGOON;
    switch(kind){
    case 0:
        if(city)siding(0,0);
        else if(arid)strata(kind);
        else branches_near(0);
        break;
    case 1:stilt_frame();break;
    case 2:
        if(city||coast)atrium();
        else if(arid||course_id==AURORA)strata(kind);
        else branches_near(1);
        break;
    case 3:bankside(0);break;
    case 4:
        if(city||course_id==EMBER)siding(0,1);
        else basket(course_id==CLOVER||course_id==MESA);
        break;
    case 5:
        if(coast||ice)villa_trim();
        else if(city||arid)foundry_trim();
        else bridge_trim();
        break;
    case 6:
        if(city){turbine_pylons();ring_frame();}
        else if(ice||arid)strata(kind);
        else if(course_id==CLOVER)field_tank(1);
        else if(coast)lantern_room();
        else tile_brackets(1);
        break;
    case 7:
        if(city||coast)siding(1,0);
        else bankside(1);
        break;
    case 8:
        if(city||course_id==EMBER)signal_roof(0);
        else if(ice||course_id==MESA||coast)signal_roof(1);
        else awning();
        break;
    case 9:
        if(city||ice||course_id==EMBER)dish_mount();
        else if(course_id==SAKURA||course_id==JADE)tile_brackets(0);
        else open_gallery(0x634a39,1);
        break;
    }
}

void vista_make(int kind){
    int ice=course_id==FROST||course_id==AURORA;
    int city=course_id==NEON||course_id==ORBIT;
    int arid=course_id==MESA||course_id==EMBER;
    switch(kind){
    case 0:
        if(course_id==LAGOON)palm();
        else if(city)equipment();
        else if(arid)outcrop(1);
        else if(ice || course_id==JADE){
            conifer(0,0,6.36f,1.65f,ice,12);
            conifer(.34f,-.98f,3.53f,.77f,ice,9);
            conifer(-.22f,1.f,4.16f,.74f,ice,9);
        }else orchard(course_id==SAKURA);
        break;
    case 1:lookout();break;
    case 2:
        if(city || course_id==LAGOON)tower();
        else if(arid || course_id==AURORA)outcrop(0);
        else{
            conifer(-1.8f,.81f,10.92f,2.77f,ice,9);
            conifer(1.47f,1.85f,8.62f,2.38f,ice,9);
            conifer(.08f,-2.f,6.91f,2.36f,ice,8);
        }
        break;
    case 3:verge();break;
    case 4:
        if(city || course_id==EMBER)relay();
        else if(course_id==CLOVER || course_id==MESA)well();
        else harbor_light();
        break;
    case 5:
        if(course_id==LAGOON || ice)lodge();
        else if(city || arid)refinery();
        else arcade();
        break;
    case 6:
        if(city)orbital();
        else if(arid || ice)ridge();
        else if(course_id==CLOVER)field_tank(0);
        else if(course_id==LAGOON)beacon_tower();
        else sanctuary();
        break;
    case 7:
        if(city || course_id==LAGOON)stores();
        else beds();
        break;
    case 8:case 18:
        if(city || course_id==EMBER)signal_box(kind==18);
        else if(ice || course_id==MESA || course_id==LAGOON)windsock(kind==18);
        else tea_stall(kind==18);
        break;
    case 9:case 19:
        if(course_id==SAKURA || course_id==JADE)bell_house(kind==19);
        else if(city || ice || course_id==EMBER)dish(kind==19);
        else mill(kind==19);
        break;
    }
    if(kind<10)middle(kind);
    if(kind==19 && course_id!=JADE && course_id!=SAKURA){
        if(city||ice||course_id==EMBER){
            spar(pt(.49f,3.23f,.39f),pt(2.76f,6.65f,.39f),.28f,0x536472);
            box_at(2.91f,5.83f,.4f,.59f,1.36f,1,0x625c61);
        }else{
            drum(0,4.02f,0,2.68f,2.62f,.31f,6,0x644433);
            box_at(-1.74f,6.61f,0,.41f,.63f,.32f,0x583b2e);
        }
    }
}
void vista_upgrade(int kind){
    int ice=course_id==FROST||course_id==AURORA;
    int city=course_id==NEON||course_id==ORBIT;
    int arid=course_id==MESA||course_id==EMBER;
    switch(kind){
    case 0:
        if(city)control_panel(0);
        else if(arid)scree(0);
        else branches(0);
        break;
    case 1:observation_deck();break;
    case 2:
        if(city||course_id==LAGOON)balconies();
        else if(arid||course_id==AURORA)scree(2);
        else branches(1);
        break;
    case 3:verge_plants(0);break;
    case 4:
        if(city||course_id==EMBER)control_panel(1);
        else if(course_id==CLOVER||course_id==MESA)well_detail();
        else lamp_detail();
        break;
    case 5:
        if(course_id==LAGOON||ice)quarters();
        else if(city||arid)pipework();
        else pavilion(0);
        break;
    case 6:
        if(city)loading_bay(1);
        else if(arid||ice)scree(6);
        else if(course_id==JADE||course_id==SAKURA)pavilion(1);
        break;
    case 7:
        if(city||course_id==LAGOON)loading_bay(0);
        else verge_plants(1);
        break;
    case 8:forecourt();break;
    case 9:landmark_detail(city||ice||course_id==EMBER,course_id==JADE||course_id==SAKURA);break;
    }
    finish_shape(kind);
}
