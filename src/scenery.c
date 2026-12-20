/* Static, seeded island scenery. Every model is built in its own local
   frame so the sides of the road stay clear even on tight corners. */
#include "tracks.h"
#if defined(__GNUC__) && !defined(__clang__)
/* These builders run once per course, never in the draw loop. */
#pragma GCC optimize ("Os")
#endif

static unsigned seed;
static float rand01(void) {
    seed = seed * 1664525u + 1013904223u;
    return (float)(seed >> 16) * (1.f / 65536.f);
}
static V base, across, along;
/* Move anchored scenery outward without stretching the objects. The
   central gates and arches are placed symmetrically across the track. */
static float outward(float d,float side){
    float length=track_length(course_id);
    if(d>=length)d-=length;
    /* Leave room behind the two banks of grandstands and their roofs. */
    float shift=((d<26 && side<0)||(d>length-26 && side>0))?8.f:2.4f;
    return side<0?side-shift:side>0?side+shift:0;
}
static void place(float d,float side,int range) {
    group(range);
    base=road_pt(d,outward(d,side),0);
    V a=road_pt(d,0,0),b=road_pt(d,1,0),c=road_pt(d+1,0,0);
    across=pt(b.x-a.x,0,b.z-a.z);
    along=pt(c.x-a.x,0,c.z-a.z);
}
static V p(float x,float y,float z) {
    return pt(base.x+x*across.x+z*along.x,base.y+y,base.z+x*across.z+z*along.z);
}
static void block(float x,float y,float z,float a,float h,float b,unsigned col) {
    V l=p(x-a,y,z-b),r=p(x+a,y,z-b),u=p(x-a,y,z+b),v=p(x+a,y,z+b);
    V L=p(x-a,y+h,z-b),R=p(x+a,y+h,z-b),U=p(x-a,y+h,z+b),T=p(x+a,y+h,z+b);
    quad(l,r,R,L,col);quad(r,v,T,R,col);quad(v,u,U,T,col);quad(u,l,L,U,col);
    quad(L,R,T,U,col);quad(l,u,v,r,col);
}
static V ring(float x,float y,float z,float r,int i,int n) {
    float a=6.2831853f*(i%n)/n;
    return p(x+r*rcos(a),y,z+r*rsin(a));
}
static void band(float x,float y,float z,float r,float h,float top,int n,unsigned col) {
    V a=ring(x,y,z,r,0,n),b=ring(x,y+h,z,top,0,n);
    for(int i=1;i<=n;i++) {
        V c=ring(x,y,z,r,i,n),d=ring(x,y+h,z,top,i,n);
        unsigned face=col;
        if(n==6 && (i==2 || i==3 || i==5))
            face-=i==3 ? 0x182018u : 0x0c100cu;
        if(top==0)tri(a,c,b,face);
        else if(r==0)tri(a,d,b,face);
        else quad(a,c,d,b,face);
        a=c;b=d;
    }
}
/* A broken lower contour and an off-centre crown give outcrops and
   foliage overlapping planes. Keep the original scene's seed untouched. */
static void cluster(float x,float y,float z,float r,float h,float taper,int n,
                    unsigned shadow,unsigned body,unsigned light) {
    V bottom=p(x,y-h*.42f,z),top=p(x+r*.16f,y+h,z-r*.17f);
    V lo=ring(x,y,z,r,0,n),hi=ring(x,y+h*.57f,z,r*taper,0,n);
    for(int i=1;i<=n;i++){
        int k=i%n;
        float kink=(k&1)?1.f:0.f;
        V l=ring(x,y-kink*h*.16f,z,r*(1-kink*.19f),i,n);
        V u=ring(x,y+h*(.57f+kink*.13f),z,r*(taper+kink*.08f),i,n);
        tri(bottom,l,lo,shadow);
        quad(lo,l,u,hi,k==2?shadow:body);
        tri(hi,u,top,k==3?body:light);
        lo=l; hi=u;
    }
}
static void fork_branch(float x,float y,float z,float h) {
    V a=p(-.28f,h,-.23f),b=p(.28f,h,-.23f),c=p(0,h,.32f);
    V u=p(x-.14f,y,z-.13f),v=p(x+.14f,y,z-.13f),w=p(x,y,z+.16f);
    quad(a,b,v,u,0x583038);quad(b,c,w,v,0x714541);quad(c,a,u,w,0x4f3537);
    tri(a,b,c,0x52333b);tri(u,v,w,0x735245);
}
/* Ground contact for broad trees. Choose the outer floor (-0.39 m)
   or the raised inner verge (-0.04 m) at the base of each trunk. */
static void shadow(float side,float r){
    float y=side>10||side< -10?-.346f:-.022f;
    unsigned ground=side>10||side< -10?theme->rim:theme->ground;
    unsigned ink=blend(ground,0x18172b,78);
    V c=p(0,y,0);
    for(int i=0;i<6;i++){
        V a=ring(.32f,y,.37f,r,i,6),b=ring(.32f,y,.37f,r,i+1,6);
        /* A sloped sun vector projects an elliptical, off-centre shadow. */
        a.z+=(a.x-c.x)*.41f;b.z+=(b.x-c.x)*.41f;
        tri(c,a,b,ink);
    }
}
static void home(float d,float side,int cabin) {
    place(d,side,140);
    float a=2.4f+rand01(),b=2.2f+rand01(),h=3.5f+rand01()*2;
    unsigned wall=cabin?0x966646:(rand01()>.5f?0xe9dfcb:0xdec3a0);
    unsigned roof=cabin?0xd6e4eb:(rand01()>.5f?0xad513b:0xc46d48);
    unsigned trim=cabin?0xd9ad72:0x486574;
    block(0,-.55f,0,a,h+.55f,b,wall);
    for(int k=-1;k<=1;k+=2) {
        tri(p(-a,h,k*b),p(a,h,k*b),p(0,h+2,k*b),wall);
        quad(p(k*(a+.4f),h-.25f,-b-.4f),p(k*(a+.4f),h-.25f,b+.4f),
             p(0,h+2.12f,b+.4f),p(0,h+2.12f,-b-.4f),roof);
        float x=k*(a+.05f);
        /* Recessed fascia and a masonry plinth facing the street. */
        quad(p(x,h-.36f,-b),p(x,h-.36f,b),p(x,h,b),p(x,h,-b),0x795241);
        quad(p(x,0,-b),p(x,0,b),p(x,.36f,b),p(x,.36f,-b),0x928477);
        float e=k*(a+.4f);
        quad(p(e,h-.43f,-b-.4f),p(e,h-.43f,b+.4f),
             p(e,h-.25f,b+.4f),p(e,h-.25f,-b-.4f),0x543e35);
        for(int t=-1;t<=1;t+=2) {
            float z=t*1.65f;
            float u=k*(a+.025f),v=k*(a+.078f);
            quad(p(u,h-2.13f,z-.6f),p(u,h-2.13f,z+.6f),
                 p(u,h-.58f,z+.6f),p(u,h-.58f,z-.6f),0x594537);
            quad(p(v,h-2,z-.048f),p(v,h-2,z+.048f),
                 p(v,h-.7f,z+.048f),p(v,h-.7f,z-.048f),0xe4d5b7);
            quad(p(v,h-1.28f,z-.48f),p(v,h-1.28f,z+.48f),
                 p(v,h-1.17f,z+.48f),p(v,h-1.17f,z-.48f),0xe4d5b7);
            quad(p(x,h-2,z-.48f),p(x,h-2,z+.48f),p(x,h-.7f,z+.48f),p(x,h-.7f,z-.48f),trim);
            float w=t*1.35f;
            quad(p(w-.5f,h-2,-b-.04f),p(w+.5f,h-2,-b-.04f),
                 p(w+.5f,h-.7f,-b-.04f),p(w-.5f,h-.7f,-b-.04f),trim);
        }
        quad(p(x,0,-.65f),p(x,0,.65f),p(x,2.45f,.65f),p(x,2.45f,-.65f),0x623939);
    }
    block(1,h+.55f,1,.38f,2.2f,.38f,0xb85036);
    group(56);
    float k=side<0?1.f:-1.f;
    unsigned wood=cabin?0x67402c:0x426163;
    /* Street-facing porches and individual French balconies. */
    block(k*(a+.14f),2.4f,0,.21f,.22f,.83f,wood);
    block(k*(a+.36f),2.62f,0,.41f,.14f,.99f,roof);
    block(k*(a+.43f),-.04f,0,.48f,.29f,.84f,0x978875);
    for(int t=-1;t<=1;t+=2){
        float z=t*1.65f;
        /* The gable on the return leg has its own windows, lintels and
           dark timber sills. Give the front facade matching deep reveals. */
        float x=t*1.35f;
        quad(p(x-.51f,h-2,b+.04f),p(x+.51f,h-2,b+.04f),
             p(x+.51f,h-.7f,b+.04f),p(x-.51f,h-.7f,b+.04f),trim);
        for(int j=-1;j<=1;j+=2){
            float e=j*(b+.078f);
            quad(p(x-.64f,h-2.16f,e),p(x+.64f,h-2.16f,e),
                 p(x+.64f,h-1.97f,e),p(x-.64f,h-1.97f,e),0x594a40);
        }
        block(k*(a+.34f),h-2.26f,z,.38f,.2f,.82f,0xb9a487);
        block(k*(a+.67f),h-1.56f,z,.07f,.1f,.81f,wood);
        for(int j=-1;j<=1;j+=2)
            block(k*(a+.67f),h-2.1f,z+j*.68f,.068f,.62f,.07f,wood);
    }
    for(int j=1;j<=3;j++){
        float t=.25f*j;
        block(k*(a+.4f)*t,h+2.12f-2.37f*t-.042f,0,.1f,.12f,b+.42f,
              cabin?0xb4c3cf:0x90422c);
    }
    block(1,h+2.68f,1,.48f,.18f,.48f,0x53453c);
}
static void mill(float d,float side) {
    place(d,side,-1);
    band(0,-1,0,3.7f,12,2.3f,8,0xfff2d5);
    band(0,11,0,3,3,0,8,0xe1442c);
    for(int i=0;i<4;i++){
        float a=i*1.5707963f+.22f+rand01()*.1f,c=rcos(a),s=rsin(a);
        quad(p(0,8,-3.3f),p(6*c,8+6*s,-3.3f),p(6*c-1.35f*s,8+6*s+1.35f*c,-3.3f),
             p(.9f*c-.23f*s,8+.9f*s+.23f*c,-3.3f),0xffdf8d);
        quad(p(-.24f*s,8+.24f*c,-3.4f),p(6*c-.24f*s,8+6*s+.24f*c,-3.4f),
             p(6*c+.24f*s,8+6*s-.24f*c,-3.4f),p(.24f*s,8-.24f*c,-3.4f),0x7d4634);
    }
    block(0,7.55f,-3.47f,.5f,1,.3f,0xd74425);
    group(65);
    band(0,10.58f,0,2.52f,.29f,2.54f,8,0x694536);
    band(0,3.23f,0,3.32f,.28f,3.31f,8,0x9f8266);
    block(0,-.2f,-3.45f,1,2.95f,.19f,0x754535);
    block(0,2.63f,-3.49f,1.2f,.22f,.33f,0xc69765);
    for(int i=-1;i<=1;i+=2) {
        block(i*2.93f,4.12f,0,.18f,1.58f,.55f,0x334654);
        for(int j=-1;j<=1;j+=2)
            block(i*2.93f,4.07f,j*.73f,.15f,1.68f,.18f,0x417676);
    }
}
static void palm(float d,float side) {
    place(d,side,100);
    if(course_id==LAGOON && side>0)shadow(side,1.85f);
    float h=5.8f+rand01()*3.8f;
    band(0,-.45f,0,.43f,h+.45f,.23f,5,0xad6930);
    float start=rand01()*6;
    for(int i=0;i<8;i++){
        float a=start+i*.785398f,c=rcos(a),s=rsin(a);
        float w=3+rand01()*1.6f,y=h+.45f+(i&1)*.8f;
        V l=p(1.9f*c-.72f*s,y,1.9f*s+.72f*c),r=p(1.9f*c+.72f*s,y,1.9f*s-.72f*c);
        tri(p(0,h,0),l,r,(i&1)?0x526a40:0x355843);
        tri(l,p(w*c,y-1.5f-rand01(),w*s),r,(i&1)?0x859957:0x587e4c);
    }
    band(0,h-.76f,0,.68f,.8f,.45f,5,0xae8146);
    group(45);
    for(int j=0;j<2;j++)
        band(0,h*(.24f+j*.32f),0,.43f-j*.06f,.19f,.4f-j*.06f,5,0x69462c);
    /* Folded, drooping pinnae along both edges of each palm frond. */
    for(int i=0;i<8;i++){
        float a=start+i*.785398f,c=rcos(a),s=rsin(a);
        float y=h+.45f+(i&1)*.8f;
        V mid=p(1.9f*c,y+.15f,1.9f*s);
        for(int j=-1;j<=1;j+=2){
            V lo=p(.87f*c-.26f*j*s,(h+y)*.5f,.87f*s+.26f*j*c);
            V tip=p(2.9f*c-.58f*j*s,y-.47f,2.9f*s+.58f*j*c);
            V wing=p(2.24f*c-1.08f*j*s,y-.52f,2.24f*s+1.08f*j*c);
            V end=p(3.32f*c-.88f*j*s,y-1.15f,3.32f*s+.88f*j*c);
            tri(lo,mid,wing,0x526d44);
            tri(mid,tip,wing,0x889a68);
            tri(wing,tip,end,0x435e42);
        }
    }
}
static void mesa(float d,float side,float r,float h) {
    /* Keep the skyline, cull the low buttresses below it sooner. */
    place(d,side,r<6.f?78:140);
    /* Strata dip across the cliff. Offset the upper rings and weather the
       skyline, keeping shared edges exact even across the overhanging cap. */
    static const float levels[]={0,.36f,.51f,.84f,.97f};
    static const float radii[]={1,.81f,.78f,.72f,.77f};
    static const unsigned stone[]={0x854938,0xbd825e,0x9d5540,0xbd704b};
    V prev[7];
    for(int j=0;j<5;j++){
        V row[7];
        for(int i=0;i<7;i++){
            float t=levels[j],chip=((i*37+(int)d)%9)*.013f;
            float y=j?h*(t+chip-.035f*i/7):-7;
            row[i]=ring(r*.12f*t,y,r*.09f*t,r*(radii[j]-chip),i,7);
        }
        if(j)for(int i=0;i<7;i++){
            int n=(i+1)%7;
            quad(prev[i],prev[n],row[n],row[i],blend(stone[j-1],0x4b3332,(i%3)*29));
            if(j==4)tri(row[i],row[n],p(.12f*r,h*1.05f,0),0xd89b6a);
        }
        for(int i=0;i<7;i++)prev[i]=row[i];
    }
    group(63);
    /* Eroded buttresses extend down the road-facing cliff face. */
    float k=side<0?1.f:-1.f;
    for(int i=-1;i<=1;i+=2){
        cluster(k*r*.75f,-.1f,i*r*.33f,r*.35f,h*(.53f+i*.15f),.69f,6,
                0x673e35,0x995e41,0xc98862);
        cluster(k*r*.72f,h*.53f,i*r*.16f,r*.22f,h*.26f,.56f,6,
                0x99452b,0xa8654a,0xc89676);
    }
}
static void cactus(float d,float side) {
    place(d,side,90);
    float h=2.4f+rand01()*2;
    band(0,-.5f,0,.4f,h+.5f,.32f,5,0x588365);
    band(0,h,0,.32f,.32f,0,5,0x91a76c);
    for(int i=-1;i<=1;i+=2){
        float y=h*(.28f+.3f*rand01());
        block(i*.58f,y,0,.55f,.46f,.23f,0x507453);
        band(i*.92f,y+.45f,0,.26f,1,.24f,4,0x719662);
        band(i*.92f,y+1.45f,0,.25f,.27f,0,4,0xff5267);
    }
    group(39);
    cluster(.54f,.22f,-1.12f,.9f,.71f,.73f,5,0x515329,0x798248,0xa4a45b);
    cluster(-.45f,.04f,1.13f,.72f,.61f,.5f,5,0x804332,0xba6e47,0xebae77);
}
static void peak(float d,float side,float r,float h) {
    place(d,side,-1);
    V tip=p(r*.2f,h,-r*.16f),foot[10],snow[10];
    for(int i=0;i<10;i++){
        float cut=((i*7+(int)d)%11)*.029f;
        foot[i]=ring(0,-6,0,r*(1-cut),i,10);
        snow[i]=ring(r*.08f,h*(.48f+cut),-.05f*r,r*(.59f-cut),i,10);
    }
    for(int i=0;i<10;i++){
        int j=(i+1)%10;
        quad(foot[i],foot[j],snow[j],snow[i],i&1?0x65788d:0x8397a9);
        tri(snow[i],snow[j],tip,i%3?0xeaf3f6:0xb8cbdc);
    }
    group(65);
    float k=side<0?1.f:-1.f;
    for(int i=-1;i<=1;i+=2)
        cluster(k*r*.5f,h*.15f,i*r*.35f,r*.39f,h*(.55f+i*.12f),.47f,7,
                0x384c70,0x657790,0xe4f1f7);
}
static void pine(float d,float side) {
    place(d,side,110);
    if(course_id==FROST || course_id==CLOVER)shadow(side,2.24f);
    float h=5.5f+rand01()*5;
    band(0,-.52f,0,.42f,h*.38f+.12f,.32f,4,0x723d26);
    band(0,h*.18f,0,h*.31f,h*.51f,0,6,0x21483f);
    band(0,h*.4f,0,h*.26f,h*.46f,0,6,0x39624c);
    band(0,h*.6f,0,h*.2f,h*.4f,0,6,rand01()<.45f?0xdce8ed:0x527957);
    group(46);
    float k=side<0?1.f:-1.f;
    cluster(k*h*.15f,h*.26f,-h*.12f,h*.134f,h*.24f,.48f,4,
            0x153933,0x255240,0x40765e);
    cluster(k*h*.095f,h*.49f,h*.11f,h*.108f,h*.21f,.51f,4,
            0x1e403c,0x436c5b,((int)d&2)?0xc5d9df:0x70956a);
}
static void blossom(float d,float side) {
    place(d,side,110);
    shadow(side,2.65f);
    float h=4+rand01()*2;
    band(0,-.6f,0,.56f,h+.6f,.34f,5,0x633444);
    for(int j=-1;j<=1;j++) {
        float x=j*1.9f,y=h+(j==0?1.8f:.1f)+rand01()*.6f,z=rand01()*2-1;
        float r=j?2.25f:2.9f;
        band(x,y-2,z,0,2,r,6,0xa25d72);
        band(x,y,z,r,1.4f,r*.76f,6,j?0xd98a9c:0xe6a9b2);
        band(x,y+1.4f,z,r*.76f,.9f,0,6,0xf5d5d2);
    }
    group(51);
    for(int i=-1;i<=1;i+=2){
        float z=i*.76f-.8f;
        fork_branch(i*1.8f,h+.25f,z,h*.47f);
        cluster(i*1.92f,h-.3f,z,1.46f,1.81f,.72f,5,
                0x924b62,0xd78196,i<0?0xf4b4c3:0xf0c2c6);
    }
}
static void gate(float d) {
    place(d,0,140);
    /* Keep the footings clear of the rail even on curved, widening panels. */
    float span=road_width(d)+3.5f;
    for(int k=-1;k<=1;k+=2) {
        float post=k*(span-1.f);
        block(post,-.4f,0,.55f,11,.55f,0xf33917);
        block(post,-.35f,0,.69f,2,.69f,0x342639);
        block(post,8.9f,0,.67f,.5f,.68f,0xffae24);
        quad(p(k*span,10.45f,-.9f),p(k*(span+3),11.15f,-.9f),
             p(k*(span+3),11.8f,-.9f),p(k*span,11.1f,-.9f),0x2d2334);
    }
    block(0,7.6f,0,span+.6f,.65f,.41f,0xf34419);
    block(0,9.5f,0,span+1,1,.7f,0xe53517);
    block(0,10.46f,0,span,.65f,.9f,0x2d2334);
    block(0,8.1f,0,.75f,1.65f,.52f,0xffbe36);
    group(64);
    for(int i=-1;i<=1;i+=2){
        cluster(i*6.7f,6.35f,0,.56f,.97f,.87f,6,0x8e271f,0xce4930,0xf9ad5a);
        cluster(i*6.7f,7.38f,0,.64f,.38f,.37f,6,0x251f30,0x3b3037,0x78584a);
    }
}
static void tower(float d,float side) {
    place(d,side,-1);
    for(int k=0;k<4;k++) {
        float r=5-k*.75f,y=k*4.f;
        block(0,y-.5f,0,r*.57f,3.65f,r*.57f,0xffe2a6);
        band(0,y+2.7f,0,r*1.4f,.42f,r*1.45f,4,0xc32728);
        band(0,y+3.12f,0,r*1.45f,1.95f,k==3?0:r*.57f,4,0x193757);
    }
    band(0,16.7f,0,.44f,3.2f,0,5,0xffbd17);
    for(int i=0;i<3;i++)band(0,17.3f+.71f*i,0,.78f-.15f*i,.37f,0,6,0xc39758);
    group(65);
    for(int k=0;k<4;k++){
        float a=(5-k*.75f)*.57f,y=k*4.f;
        for(int j=-1;j<=1;j+=2){
            block(j*a,y-.35f,-a,.16f,3.12f,.16f,0x9a392c);
            block(j*(a+.044f),y+.41f,0,.086f,1.81f,a*.63f,0x663e33);
        }
    }
}
static void yacht(float d,float side){
    place(d,side,111);
    unsigned col=rand01()>.5f?0xcb6949:0x529b9b;
    block(0,-.7f,0,1.3f,1.32f,3.7f,0xf0f0d7);
    block(0,.64f,0,1.28f,.24f,3.75f,col);
    block(0,.6f,0,.09f,10,.09f,0x485561);
    tri(p(-.08f,1.1f,0),p(-3.7f,1.1f,0),p(-.08f,10.3f,0),0xfffaf0);
    tri(p(.15f,1.1f,.1f),p(2.84f,1.1f,.1f),p(.15f,8.7f,.1f),col);
    tri(p(0,10.6f,0),p(1.8f,10.2f,0),p(0,9.87f,0),0xf25550);
    group(72);
    for(int k=-1;k<=1;k+=2){
        tri(p(-1.3f,.83f,3.69f*k),p(1.3f,.83f,3.69f*k),p(0,.75f,5.2f*k),0xebddc4);
        for(int j=-1;j<=1;j+=2)
            quad(p(j*1.3f,.83f,3.69f*k),p(j*1.3f,-.46f,3.69f*k),
                 p(0,-.43f,4.51f*k),p(0,.75f,5.2f*k),0xd4d8c9);
    }
    if((int)d&2){
        block(0,.87f,-1.37f,.84f,.54f,.94f,0x405d70);
        block(0,1.41f,-1.37f,.91f,.13f,.99f,0xeee1ce);
    }
}
static void skyline(float d,float side){
    place(d,side,123);
    int n=3+(int)(rand01()*6.f);
    float w=2+2*rand01();
    unsigned panel=(int)d&8?0x2e3977:0x242551;
    unsigned sign=rand01()<.5f?theme->accent:theme->edge;
    block(0,-1,0,w,n*3+1,3.6f,panel);
    block(0,n*3,0,w+.07f,.46f,3.67f,sign);
    block(0,n*3+.46f,0,w*.49f,2.75f,2,0x272344);
    float x=side<0?w+.07f:-w-.07f;
    for(int i=0;i<n;i++){
        float y=1.2f+i*3;
        unsigned col=(i&1)?0xffd77b:0x73a7fc;
        quad(p(x,y,-3),p(x,y,3),p(x,y+.67f,3),p(x,y+.67f,-3),col);
        /* Breaking up dark end walls matters on reverse laps. */
        if(i%3!=2)quad(p(-.77f*w,y,3.65f),p(.77f*w,y,3.65f),p(.77f*w,y+.71f,3.65f),
                        p(-.77f*w,y+.71f,3.65f),i%3?0xc5a57d:0x729cc0);
        for(int j=-1;j<=1;j++){
            float u=j*w*.62f;
            quad(p(u-w*.18f,y,-3.66f),p(u+w*.18f,y,-3.66f),
                 p(u+w*.18f,y+1,-3.66f),p(u-w*.18f,y+1,-3.66f),i%3==1?sign:col);
        }
    }
    if(n>=7 && course_id==NEON){
        band(0,n*3+3.2f,0,.29f,3.6f,.09f,4,0x808ea1);
        band(0,n*3+6.8f,0,.23f,.59f,0,4,0xff805a);
    }
}
static void basalt(float d,float side,int ice){
    place(d,side,110);
    unsigned col=ice?0x7caebb:0xe67132,dim=ice?0x516477:0x39303a;
    float r=1.8f+2.1f*rand01(),h=5+rand01()*18;
    band(0,-.94f,0,r,1+h*.35f,r*.8f,5,dim);
    band(0,h*.35f,0,r*.8f,.62f,r*.79f,5,col);
    band(0,h*.35f+.62f,0,r*.79f,h*.4f,r*.66f,5,ice?0x8aaaba:0x554248);
    V crest=p(.24f*r,h+.62f,-.32f*r);
    for(int k=0;k<5;k++)
        tri(ring(0,h*.75f+.62f,0,r*.66f,k,5),ring(0,h*.75f+.62f,0,r*.66f,k+1,5),
            crest,ice?0xbfd3da:0xb27950);
    cluster(.6f,-.23f,1.62f,r*.79f,h*.45f,.4f,5,dim,ice?0x647d92:0x754039,col);
}
static void rocket(float d,float side){
    place(d,side,-1);
    band(0,-1,0,4.7f,2,4.7f,8,0x514774);
    band(0,.98f,0,2.25f,2,1.4f,8,0x342b51);
    band(0,2.98f,0,2,11,2,8,0xf1eced);
    band(0,13.98f,0,2,1,2,8,0xff632e);
    band(0,14.98f,0,2,5,0,8,0xff874d);
    for(int s=-1;s<=1;s+=2){
        tri(p(s*1.4f,9,0),p(s*4,2,0),p(s*1.4f,3,0),0xff602f);
        band(s*2.47f,1,.7f,.76f,6,.76f,6,0x7b98b8);
        band(s*2.47f,7,.7f,.76f,2,0,6,0xddf9ff);
    }
    quad(p(-.7f,10,-2.05f),p(.7f,10,-2.05f),p(.7f,11.5f,-2.05f),p(-.7f,11.5f,-2.05f),0x246bb6);
    /* Service tower and retractable arms on the launch apron. */
    group(124);
    for(int s=-1;s<=1;s+=2){
        block(s*1.38f,-.7f,5.7f,.24f,18.7f,.24f,0x887ca1);
        for(int j=0;j<5;j++){
            float y=3.5f*j;
            quad(p(-s*1.38f,y,5.46f),p(-s*1.38f,y+.44f,5.46f),
                 p(s*1.38f,y+3.94f,5.46f),p(s*1.38f,y+3.5f,5.46f),0x645570);
        }
    }
    for(int i=1;i<=5;i++){
        block(0,3.5f*i,5.7f,1.85f,.44f,1.3f,0x8d91a1);
        if(i==2 || i==4)block(0,3.5f*i,3.1f,.68f,.32f,1.3f,0xec7149);
    }
}
static void halo(float d){
    place(d,0,-1);
    float r=road_width(d)+2.6f;
    for(int k=0;k<16;k++){
        float a=k*.19634954f,b=(k+1)*.19634954f;
        float x=rcos(a),y=rsin(a),u=rcos(b),v=rsin(b);
        quad(p(r*x,9*y,-.67f),p(r*u,9*v,-.67f),p((r+1)*u,10*v,-.67f),p((r+1)*x,10*y,-.67f),k&1?theme->accent:0xeaedff);
        quad(p(r*x,9*y,-.67f),p(r*u,9*v,-.67f),p(r*u,9*v,.67f),p(r*x,9*y,.67f),0x584280);
    }
}
static void bamboo(float d,float side){
    place(d,side,88);
    for(int n=-1;n<=1;n++){
        float z=n*1.07f,h=6+rand01()*7;
        band(0,-.52f,z,.22f,h+.52f,.12f,4,0x72864e);
        for(int k=0;k<5;k++){
            float y=h*(.49f+k*.124f),s=k&1?1.f:-1.f;
            tri(p(0,y,z),p(1.6f*s,y+.66f,z-.5f),p(.63f*s,y+.63f,z),k&1?0x4a825f:0x1c6653);
            tri(p(0,y,z),p(-1.5f*s,y+.38f,z+.5f),p(-.55f*s,y+.63f,z),0x789b63);
        }
    }
}

/* Materialize a low plinth under roadside structures. The outer terrain is
   at -0.39 m and the verge at -0.04 m. All foundations extend below both. */
static void footprint(float width,float length,unsigned color){
    block(0,-.63f,0,width,.615f,length,color);
    quad(p(-width,-.006f,-length),p(width,-.006f,-length),
         p(width,-.006f,length),p(-width,-.006f,length),blend(color,0x202134,52));
}
/* Stepped coastal hotels, each with a rooftop penthouse, wraparound glass,
   cantilevered floors and a striped canvas sidewalk canopy. */
static void hotel(float d,int i){
    place(d,15.4f,100);
    int floors=2+i%3;
    unsigned tone=i%2?0xda7655:0x468b83;
    unsigned wall=i%3==1?0xecd4ae:0xfff5da;
    footprint(4.35f,4.7f,0xceb284);
    block(0,-.02f,0,2.84f,3*floors+1,3.85f,wall);
    float h=3.f*floors+1.f;
    block(.66f,h,.38f,1.77f,1.36f,2.15f,0xffdda6);
    block(.66f,h+1.36f,.38f,1.9f,.26f,2.29f,tone);
    for(int j=0;j<floors;j++){
        float y=1+3.f*j;
        block(0,y+1.85f,0,3.08f,.27f,4.1f,j==floors-1?tone:0xf9e1ba);
        quad(p(-2.88f,y,-3.56f),p(-2.88f,y,3.56f),p(-2.88f,y+1.62f,3.56f),
             p(-2.88f,y+1.62f,-3.56f),0x547d91);
        quad(p(-2.57f,y,-3.89f),p(2.57f,y,-3.89f),p(2.57f,y+1.62f,-3.89f),
             p(-2.57f,y+1.62f,-3.89f),0x36597a);
    }
    group(49);
    for(int j=0;j<floors;j++){
        float y=1+3.f*j;
        for(int i=-1;i<=1;i++){
            float z=i*1.93f;
            quad(p(-2.92f,y,z),p(-2.92f,y,z+.17f),p(-2.92f,y+1.62f,z+.17f),
                 p(-2.92f,y+1.62f,z),wall);
            float x=i*1.44f;
            quad(p(x,y,-3.94f),p(x+.17f,y,-3.94f),p(x+.17f,y+1.62f,-3.94f),
                 p(x,y+1.62f,-3.94f),wall);
        }
    }
    for(int j=-4;j<4;j++){
        float z=j*.87f;
        unsigned col=j&1?0xfff1ca:tone;
        quad(p(-2.88f,2.93f,z),p(-4.16f,2.35f,z),p(-4.16f,2.35f,z+.87f),
             p(-2.88f,2.93f,z+.87f),col);
        quad(p(-4.16f,2.35f,z),p(-4.16f,2.11f,z),p(-4.16f,2.11f,z+.87f),
             p(-4.16f,2.35f,z+.87f),col);
    }
    for(int k=-1;k<=1;k+=2)block(-4.02f,0,k*3.23f,.072f,2.34f,.072f,0x74523c);
}
static void beacon(float d){
    place(d,-17,130);
    cluster(0,-.45f,0,5.6f,2.1f,.74f,8,0x485362,0x756766,0xc49270);
    for(int j=0;j<4;j++)band(0,1+j*2.7f,0,2.36f-j*.23f,2.7f,2.13f-j*.23f,8,
                              j&1?0xd63829:0xfff7d9);
    band(0,11.8f,0,2.2f,.43f,2.2f,8,0x1d3b53);
    band(0,12.23f,0,1.28f,2.14f,1.28f,8,0xffd182);
    band(0,14.37f,0,1.93f,1.63f,0,8,0xb03532);
    group(60);
    for(int j=0;j<8;j++){
        V a=ring(0,12.23f,0,1.31f,j,8),b=ring(0,12.23f,0,1.31f,j+1,8);
        V u=ring(0,14.37f,0,1.31f,j,8),v=ring(0,14.37f,0,1.31f,j+1,8);
        b.x=a.x+.16f*(b.x-a.x);b.z=a.z+.16f*(b.z-a.z);
        v.x=b.x;v.z=b.z;
        quad(a,b,v,u,0x26354b);
    }
    band(0,12.94f,0,2.18f,.12f,2.18f,8,0x26354b);
    for(int i=0;i<4;i++){
        V a=ring(0,12.23f,0,2.13f,i,4),b=ring(0,13,0,2.13f,i,4);
        quad(a,pt(a.x+.1f,a.y,a.z+.1f),pt(b.x+.1f,b.y,b.z+.1f),b,0x26354b);
    }
}
static void parasol(float d,int i){
    place(d,-12.3f,65);
    unsigned color=i%3==0?0xe93826:i%3==1?0x128dd8:0xffb529;
    block(0,-.64f,0,2.95f,.81f,3.6f,0xb27748);
    block(0,.17f,0,2.99f,.13f,3.62f,0xf7ce85);
    band(-.5f,.29f,0,.077f,3.12f,.077f,5,0x693e28);
    for(int j=0;j<10;j++){
        unsigned c=j&1?color:0xfffcec;
        V a=ring(-.5f,2.45f,0,2.08f,j,10),b=ring(-.5f,2.45f,0,2.08f,j+1,10);
        tri(a,b,p(-.5f,3.48f,0),c);
        tri(a,b,pt(.5f*(a.x+b.x),2.13f,.5f*(a.z+b.z)),c);
    }
    group(38);
    for(int j=-1;j<=1;j+=2){
        block(.36f,.3f,j*1.32f,1.34f,.33f,.49f,0x77553d);
        block(.36f,.63f,j*1.32f,1.34f,.12f,.5f,color);
        block(-.75f,.75f,j*1.32f,.21f,.63f,.5f,0xfff8e6);
    }
}
/* Clumps of orchard trees. Splitting the lower foliage into its own
   group retains a simple crown in the middle distance. */
static void oak(float d,float side){
    place(d,side,92);
    shadow(side,2.6f);
    float h=3.3f+rand01()*2.1f;
    band(0,-.56f,0,.42f,h+.57f,.27f,5,0x743c25);
    cluster(0,h,0,2.72f,3.3f,.79f,7,0x2b5138,0x547442,0x9dab69);
    group(51);
    for(int k=-1;k<=1;k+=2){
        fork_branch(k*1.22f,h-.37f,k*1.24f,h*.36f);
        cluster(k*1.22f,h-.52f,k*1.24f,1.78f,2,.65f,5,0x29552a,0x668444,0xa6af68);
    }
}
static void barn(float d,float side){
    place(d,side,106);
    unsigned siding=0xab503b,trim=0xffedb2;
    footprint(4.48f,4.64f,0x7d9e45);
    block(0,0,0,3.35f,4.42f,4.22f,siding);
    for(int k=-1;k<=1;k+=2){
        tri(p(-3.36f,4.42f,k*4.22f),p(3.36f,4.42f,k*4.22f),p(0,7,k*4.22f),siding);
        quad(p(k*3.8f,4.19f,-4.56f),p(k*3.8f,4.19f,4.56f),
             p(0,7.19f,4.56f),p(0,7.19f,-4.56f),0x293950);
        quad(p(k*3.8f,4.19f,-4.56f),p(k*3.8f,3.92f,-4.56f),
             p(0,6.92f,-4.56f),p(0,7.19f,-4.56f),trim);
    }
    block(0,0,-4.27f,1.73f,3.44f,.09f,0x802c31);
    group(55);
    for(int k=-1;k<=1;k+=2){
        block(k*1.88f,0,-4.31f,.113f,3.74f,.14f,trim);
        quad(p(1.77f*k,.08f,-4.39f),p(1.53f*k,.08f,-4.39f),p(-1.77f*k,3.44f,-4.39f),
             p(-1.53f*k,3.44f,-4.39f),trim);
        float a=side>0?-3.39f:3.39f,z=k*2.15f;
        quad(p(a,1,z-1.18f),p(a,1,z+1.18f),p(a,2.54f,z+1.18f),p(a,2.54f,z-1.18f),0x344760);
    }
    block(0,3.39f,-4.31f,2,.31f,.13f,trim);
    block(0,5,-4.29f,.67f,.84f,.11f,0x25304d);
    group(97);
    float x=side>0?5.f:-5.f;
    band(x,-.57f,2,1.92f,10,1.92f,8,0xd9d6c0);
    band(x,9.43f,2,2.07f,1.73f,0,8,0xb04b35);
    for(int i=0;i<3;i++)band(x,1.93f+i*3.28f,2,1.96f,.27f,1.96f,8,0x545972);
}
static void orchard_fence(float d,int side){
    place(d,side*10.3f,47);
    for(int i=-1;i<=1;i++)block(0,-.5f,i*3.39f,.11f,1.86f,.105f,0xffffce);
    for(int k=0;k<2;k++)block(0,.4f+k*.59f,0,.1f,.18f,3.54f,0xffe7b6);
    for(int k=-1;k<=1;k+=2)
        cluster(.74f*side,.2f,k*2.15f,1.25f,1.36f,.76f,5,0x425f39,0x719145,0xa7b06a);
}
/* Each cable has a visible load-bearing tower at either end. */
static void lift(float d,float step,int i){
    const float offset=-15.45f;
    float top=10+(i%3)*1.5f;
    float next=10+((i+1)%3)*1.5f;
    place(d,offset,100);
    block(0,-.64f,0,.96f,1.83f,.85f,0x475a79);
    block(0,1.14f,0,.29f,top-1.14f,.34f,0x607498);
    block(0,top-.25f,0,2.54f,.58f,.31f,0x2d486e);
    if(!step)return;
    for(int j=-1;j<=1;j+=2){
        float x=outward(d,offset)+j*1.92f;
        float xnext=outward(d+step,offset)+j*1.92f;
        V a=road_pt(d,x,top+.27f),b=road_pt(d+step,xnext,next+.27f);
        quad(a,b,pt(b.x,b.y+.175f,b.z),pt(a.x,a.y+.175f,a.z),0x202737);
        float t=j<0?.36f:.62f;
        V mid=pt(a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t);
        group(97);base=mid;
        block(0,-1.18f,0,.08f,1.31f,.09f,0x273348);
        unsigned paint=j<0?0x1687b4:0xf1422e;
        block(0,-3.66f,0,1.28f,1.02f,1.3f,paint);
        block(0,-2.65f,0,1.23f,1.32f,1.24f,0x2a405f);
        block(0,-1.35f,0,1.32f,.24f,1.34f,0xf6fcff);
        for(int k=-1;k<=1;k+=2)block(k*1.22f,-2.72f,-1.24f,.07f,1.45f,.07f,paint);
    }
}
static void tank(float d,float side,int hot){
    place(d,side,127);
    unsigned steel=hot?0x433c4d:0x714030,trim=hot?0xe07e37:0xd9ad79;
    int h=hot?12:7;
    for(int s=-1;s<=1;s+=2)for(int t=-1;t<=1;t+=2)
        block(1.39f*s,-.49f,1.39f*t,.18f,h+.54f,.18f,steel);
    for(int s=-1;s<=1;s+=2)
        quad(p(s*1.4f,.35f,-1.4f),p(s*1.4f,.85f,-1.4f),p(-s*1.4f,h,-1.4f),p(-s*1.4f,h-.5f,-1.4f),steel);
    band(0,h,0,2.74f,4.5f,2.67f,8,hot?0x66434d:0xa96644);
    band(0,h+4.5f,0,2.9f,1.47f,0,8,steel);
    for(int i=0;i<2;i++)band(0,h+.51f+i*3.39f,0,2.76f,.28f,2.76f,8,trim);
}
static void caldera(float d,float x,float r,float h){
    place(d,x,124);
    band(0,-2,0,r,2+h*.78f,r*.33f,8,0x462c43);
    band(0,h*.78f,0,r*.33f,h*.22f,r*.21f,8,0x713045);
    band(0,h,0,r*.21f,.66f,r*.225f,8,0xff762a);
    band(0,h+.66f,0,r*.225f,.13f,0,8,0xffdf55);
    for(int i=0;i<8;i+=2){
        V a=ring(0,h*.78f,0,r*.34f,i,8);
        V b=ring(0,h*.78f,0,r*.34f,i+1,8);
        b.x=a.x+(b.x-a.x)*.4f;b.z=a.z+(b.z-a.z)*.4f;
        tri(a,b,ring(0,h,0,r*.22f,i,8),0xffbc37);
        tri(a,b,ring(0,h*.11f,0,r*.93f,i,8),0xff5319);
    }
}
/* A tilted, ribbed antenna with a suspended feed horn. */
static void dish(float d,float side){
    place(d,side,112);
    band(0,-.65f,0,2.56f,1.95f,2.48f,6,0x4a456d);
    band(0,1.3f,0,1.31f,6,.92f,6,0xe8e6ff);
    band(0,5.83f,0,1.16f,.52f,1.16f,6,0x29ffff);
    V center=p(0,7,0),feed=p(0,10.3f,-3.3f),last=p(4.32f,8.2f,-1.2f);
    for(int i=1;i<=12;i++){
        float a=(i%12)*.52359878f,v=3.05f*rsin(a);
        V edge=p(4.32f*rcos(a),8.2f+v,-1.2f+v);
        tri(center,last,edge,i&1?0x8885c5:0xadaae6);
        quad(last,edge,pt(edge.x,edge.y-.27f,edge.z),pt(last.x,last.y-.27f,last.z),0x3fefff);
        if(!(i%4))tri(edge,feed,pt(feed.x+.21f,feed.y,feed.z),0xcacbe3);
        last=edge;
    }
    block(0,10,-3.3f,.34f,.63f,.34f,0xf74393);
}
static void scree(float d,float x,int ice){
    place(d,x,58);
    for(int i=-1;i<=1;i++){
        float h=i?.76f+rand01()*1.3f:2.3f+rand01();
        cluster((i&1)*.7f,.04f,i*1.55f,h*.72f,h,.59f,5,
                ice?0x332e59:0x674339,ice?0x5a6084:0x9b5943,
                ice?0xb5c5eb:course_id==EMBER?0xff7a1f:0xc99168);
    }
}

/* Compact silhouettes beyond the hero trees, with trunks rooted below
   the outer ground and small mounds breaking up the flat snow line. */
static void grove(float d,float side,int snow){
    place(d,side,103);
    for(int i=-1;i<=1;i++){
        float x=i?0:2.6f,z=i*3.44f,h=i==0?12.f:i<0?7.4f:9.f;
        band(x,-.64f,z,.36f,h*.48f,.21f,4,0x57362f);
        band(x,h*.14f,z,2.46f,h*.64f,0,5,snow?0x20465a:0x16543b);
        band(x,h*.4f,z,1.9f,h*.6f,0,5,snow?0xdbebff:0x3b8154);
    }
}
static void garden(float d,float side,int snow){
    place(d,side,45);
    unsigned dark=snow?0x7b90ab:0x345524;
    for(int i=-1;i<=1;i++){
        float x=i?.51f:0,h=i?.84f:1.41f;
        cluster(x,.05f,i*1.63f,1.41f,h,.66f,5,dark,snow?0xc4ddef:0x627c3f,snow?0xffffff:0x9aa75b);
    }
    if(!snow)for(int i=-3;i<=3;i++){
        float x=side<0?.94f:-.55f,y=i?1.02f:1.46f;
        cluster(x,y-.33f,i*.69f,.36f,.44f,.54f,3,0xba4d25,i&1?0xffb721:0xfa564e,0xffdf61);
    }
}
/* Positive yaw bends right. Look across the footprint of the plot and
   its neighbours so the inside bank of either hairpin stays clear. */
static int inside_hairpin(float d){
    float turn=road_heading(d+36.f)-road_heading(d-20.f);
    return turn>1.25f?1:turn< -1.25f?-1:0;
}

/* Use the same joints for three different formations: layered ocean
   ice, a basalt organ and low, moss-covered karst shelves. */
static void columns(float d,int side,int n,float rise){
    int ice=course_id==AURORA || course_id==FROST;
    int lava=course_id==EMBER;
    unsigned low=ice?0x395876:lava?0x39313e:0x304441;
    unsigned mid=ice?0x689ab4:lava?0x544247:0x778378;
    unsigned rim=ice?0xb1e0e7:lava?0xcc6332:0x548365;
    unsigned cap=ice?0xe7f5fc:lava?0x766263:0x91a972;
    place(d,side*(ice?17.f:16.f),rise<12.f?88:116);
    for(int j=0;j<n;j++){
        float z=(j-.5f*(n-1))*3.56f;
        float x=side*(j%3==0?1.8f:-.64f);
        float h=rise*(.3f+rand01()*.72f),r=2.2f+rand01()*.72f;
        int sides=ice?4:6;
        band(x,-1.f,z,r,1.f+.48f*h,r*.92f,sides,low);
        band(x,.48f*h,z,r*.92f,.41f*h,r*.78f,sides,mid);
        band(x,.89f*h,z,r*.78f,.11f*h,r*.81f,sides,rim);
        for(int k=0;k<sides;k++)
            tri(ring(x,h,z,r*.81f,k,sides),ring(x,h,z,r*.81f,k+1,sides),
                p(x+.21f,h+.31f,z-.12f),cap);
    }
}
/* One weather station or observatory. The azimuth slot runs across the
   dome and rotates through 90 degrees between two stations. */
static void observatory(float d,int side,int index){
    place(d,side*17.8f,168);
    unsigned trim=course_id==AURORA?0x6ff5d7:0x9b90ff;
    band(0,-.6f,0,4.6f,4.4f,4.6f,10,0x566883);
    band(0,3.8f,0,4.8f,.46f,4.8f,10,trim);
    band(0,4.26f,0,4.7f,1.8f,4.7f,10,0x253752);
    band(0,6.06f,0,4.9f,.58f,4.9f,10,0xb3c4d1);
    for(int j=0;j<5;j++){
        float a=.3141593f*j,b=.3141593f*(j+1);
        for(int k=0;k<12;k++){
            int slit=(k+3*index)%6==2;
            unsigned coat=slit?0x2c445c:((k+j)&1)?0xd5e3ee:0xb7c7d8;
            V u=ring(0,6.64f+4.55f*rsin(a),0,4.55f*rcos(a),k,12);
            V v=ring(0,6.64f+4.55f*rsin(a),0,4.55f*rcos(a),k+1,12);
            if(j==4)tri(u,v,p(0,11.19f,0),coat);
            else quad(u,v,ring(0,6.64f+4.55f*rsin(b),0,4.55f*rcos(b),k+1,12),
                      ring(0,6.64f+4.55f*rsin(b),0,4.55f*rcos(b),k,12),coat);
        }
    }
    for(int i=0;i<10;i++){
        float a=i*.62831853f;
        block(4.67f*rcos(a),4.13f,4.67f*rsin(a),.12f,2.1f,.12f,0xe0e8ea);
    }
}
/* A lattice boom above the harbour bank. The cable and load are
   suspended outboard, beyond the road shoulder. */
static void crane(float d,int side){
    place(d,side*17.f,160);
    const unsigned amber=0xe5934d,steel=0x334860;
    for(int k=-1;k<=1;k+=2){
        block(0,-.65f,k*2.1f,.51f,15.3f,.43f,amber);
        for(int j=0;j<4;j++){
            float h=j*3.5f;
            quad(p(-.52f,h,-k*2),p(-.52f,h+.47f,-k*2),
                 p(-.52f,h+3.92f,k*2),p(-.52f,h+3.45f,k*2),steel);
        }
    }
    block(0,13.45f,0,1.4f,1.88f,3,steel);
    block(0,15.33f,0,1.56f,.29f,3.21f,amber);
    block(side*3.6f,16,0,10.4f,.82f,.82f,amber);
    block(-side*4.8f,15.23f,0,1.42f,2.66f,1.2f,steel);
    block(side*4.5f,16.84f,0,1.44f,1.83f,1.08f,0x213147);
    block(side*4.5f,18.68f,0,1.59f,.22f,1.22f,0xf2cf8e);
    block(side*11,9,0,.086f,7,.086f,steel);
    block(side*11,6.88f,0,1.62f,2.12f,2.54f,theme->edge);
    /* Stacked containers, visible only near the cranes. */
    group(86);
    for(int j=0;j<3;j++){
        for(int k=0;k<1+(j!=1);k++){
            float x=side*(j*3.f-2.8f),y=k*2.5f-.4f;
            unsigned paint=k?0xd08647:j==1?0x7a4258:0x3d6787;
            block(x,y,-7.2f,1.45f,2.48f,3.75f,paint);
            for(int t=-1;t<=1;t+=2)
                block(x+t*.82f,y+.14f,-11.01f,.062f,2.14f,.05f,0x9fa8aa);
        }
    }
}
/* Open-sided tea terrace. Each upper ledge is cut into the bank. */
static void tea_bank(float d,int side){
    place(d,side*15.f,79);
    for(int i=0;i<4;i++){
        float x=i*side*2.21f,y=1.59f+i*1.32f,z=i*1.24f;
        float w=6.87f-i*.67f;
        block(x,-1.3f,z,1.11f,y+1.3f,w,0x546055);
        block(x,y,z,1.12f,.26f,w,0x99b263);
        for(int k=0;k<2;k++){
            float u=x+side*(k-.5f);
            block(u,y+.26f,z,.36f,.62f,w-.19f,k?0x427341:0x598345);
            block(u,y+.88f,z,.32f,.13f,w-.26f,k?0x78a853:0x8cb75c);
        }
    }
}

/* In the narrow sandstone cut, two weathered bridges span the road.
   The lowest overhead lip is above seven metres. */
static void arch(float d){
    place(d,0,144);
    for(int s=-1;s<=1;s+=2){
        cluster(s*16.f,0,0,5.f,16,.8f,8,0x794438,0xb56241,0xe0a064);
        cluster(s*12,10,0,5.5f,6,.84f,7,0x723c31,0xc07b57,0xdf8954);
        cluster(s*7,11,0,5.2f,5,.88f,8,0x844633,0x994532,0xdf8954);
    }
    cluster(0,11.8f,0,4.8f,4.8f,.88f,7,0x864835,0xc36e47,0xe09f60);
}
void scenery(void){
    seed=0x58a74u+course_id*7411u;
    float length=track_length(course_id);
    /* Plot numbers identify particular stretches of road. Keep open
       banks opposite the landmarks, with longer gaps at the overlooks. */
    static const int plots[THEMES]={32,39,42,51,58,60,61,52,56,42};
    int count=plots[course_id];
    float step=length/count;
    for(int i=0;i<count;i++){
        int side=(i&1)?-1:1;
        /* Lift towers share exact station spacing. Elsewhere avoid a
           regular rhythm while keeping landmarks in the same district. */
        float jitter=course_id==FROST?0:(((i*197+course_id*43)%23)-11)*.012f;
        float d=(i+.52f+jitter)*step;
        if(inside_tunnel(d)||inside_tunnel(d+14)||inside_tunnel(d-9))continue;
        int inside=course_id>=JADE?inside_hairpin(d):0;
        if(inside)side=-inside;
        switch(course_id){
        case LAGOON:
            if(i<7 || i>=28){ /* Marina promenade */
                if(i==1 || i==6 || i==30)beacon(d);
                else yacht(d,-19-rand01()*5);
                hotel(d,i);
                if(i==3 || i==4 || i==28 || i==30)hotel(d+11,i+1);
                if(i<5)yacht(d+12,-17.6f);
                palm(d+5,10.65f);palm(d+14,11.8f);
                if(i>0)garden(d-7,12.65f,0);
            }else if(i<11 || (i>=18 && i<22)){ /* Open headlands */
                if(i==9 || i==19)mill(d,20);
                if(i==7 || i==21)beacon(d-3);
                if(i!=8 && i!=20)palm(d,side*11.75f);
                place(d+9,-15.1f,90);
                cluster(0,-.69f,0,4.2f,3.1f,.52f,7,0x493942,0x956058,0xe7ad77);
            }else{ /* Sheltered beach and hillside villas */
                home(d,15.2f,0);palm(d-7,11.4f);
                if(i<18){
                    palm(d-2,-9.4f);
                    parasol(d+7,i);
                    if(i&1)parasol(d+14,i+1);
                }else{
                    garden(d+12,12.4f,0);
                    if(i!=25)yacht(d+3,-19-rand01()*6);
                }
            }
            break;
        case CLOVER:
            if(i<7 || (i>=19 && i<25)){ /* The two farm hamlets */
                barn(d,-15.6f*side);
                home(d+4,16*side,0);
                orchard_fence(d+9,-side);
                if(i&1)garden(d+11,side*12.4f,0);
                else oak(d-7,side*12.6f);
                if(i==1 || i==4 || i==21 || i==22)barn(d-12,-side*17.5f);
            }else if(i<13 || i>=33){ /* Windmills and open pasture */
                if(i==7 || i==9 || i==34 || i==37)mill(d,18*side);
                if(i==8 || i==11 || i==35)barn(d,-16.f);
                if(!(i&1)){
                    place(d+3,-17*side,80);
                    for(int j=-1;j<=1;j++)band(0,-.48f,j*3,.98f,1.8f,.83f,7,0xd4ad5e);
                }else oak(d+6,side*14.f);
            }else{ /* Orchard, then a wooded stream */
                oak(d,side*12.8f);oak(d+9,-side*14.6f);
                grove(d+3,side*22,0);
                if(i<19){
                    orchard_fence(d+1,-side);garden(d-6,side*12.4f,0);
                    oak(d-11,-side*18.2f);oak(d+12,side*16.4f);
                }
                else if(i&1){pine(d+16,-side*12.f);grove(d+5,-side*22,0);}
            }
            break;
        case FROST:
            /* Real lift runs with terminal towers rather than a cable loop. */
            if(!(i&1) && ((i>=2 && i<=16) || (i>=26 && i<=36)))
                lift(d,i==16 || i==36?0:step*2,i/2);
            if(i<7 || (i>=14 && i<19) || i>=37){
                home(d+1,16,1);garden(d+8,11.8f,1);
                pine(d-7,11.6f);pine(d,-11.5f);
                if(i>=37){grove(d+9,-21,1);home(d+9,-13.5f,1);}
            }else if(i>=20 && i<26){
                if(i==20 || i==24)peak(d+3,31,13,24+rand01()*13);
                if(i!=23)columns(d,-1,7,9+rand01()*6);
            }else{
                grove(d+6,20,1);grove(d+14,-19,1);
                pine(d,-11.4f);pine(d+8,11.f);
                pine(d+10,-11.8f);pine(d+16,12.7f);
                if(i>=28 && i<=31)peak(d+3,31,12+rand01()*4,20+rand01()*14);
            }
            break;
        case MESA:
            if((i>=5 && i<17) || (i>=31 && i<40)){ /* Layered red canyon */
                mesa(d,side*20,6+rand01()*2,12+rand01()*18);
                mesa(d+9,-side*24,8,10+rand01()*16);
                if(i==8 || i==35)arch(d+4);
                else{
                    mesa(d+14,side*18,5.1f,5+rand01()*8);
                    mesa(d-7,-side*19,5.6f,6+rand01()*8);
                }
                if(i&1)scree(d-5,side*11.66f,0);
                else cactus(d+11,-side*11.35f);
            }else if(i<5 || (i>=22 && i<29)){ /* Old mining town */
                home(d+3,-side*16,0);
                if(i==1 || i==2 || (i>=23 && i<27))home(d-8,-side*17,0);
                if(i==2 || i==25)tank(d+1,side*16,0);
                else cactus(d+6,side*11.1f);
                if(i&1)mesa(d+14,side*22,6.3f,9+rand01()*13);
            }else if(i==17 || i==40 || i==44 || i==49){
                mesa(d,side*22,8.1f,23);scree(d+12,side*11.66f,0);
            }else if(i%3)cactus(d,-side*11.4f);
            break;
        case SAKURA:
            if((i>=3 && i<10) || (i>=29 && i<38)){ /* Shrine approaches */
                if(i==3 || i==4 || i==9 || i==30 || i==34 || i==35)gate(d+2);
                if(i==5 || i==8 || i==31 || i==37)tower(d+4,side*19);
                blossom(d,13.4f);blossom(d+9,-13.4f);
            }else if(i<3 || (i>=17 && i<23) || i>=53){ /* Garden walls */
                home(d,side*16.f,0);
                blossom(d+7,-side*13.7f);
                if(i==19 || i==55)tower(d+15,side*21);
            }else if((i>=11 && i<16) || (i>=42 && i<46)){
                if(i&1)blossom(d+5,15.f);
            }else{ /* Blossom ribbons along one bank */
                int bank=i<29?1:-1;
                blossom(d,bank*13.8f);blossom(d+12,bank*12.6f);
                if(i&1)blossom(d+6,-bank*14.f);
            }
            break;
        case NEON:
            if(i<10 || (i>=28 && i<40) || i>=53){
                skyline(d,17);skyline(d+11,-20);
                if(i==4 || i==29 || i==37 || i==58)halo(d+4);
            }else if(i<18 || i>=46){ /* Loading berths */
                if(i==11 || i==12 || i==16 || i==46 || i==49 || i==50)crane(d,1);
                else skyline(d+8,21);
                yacht(d+3,-17-rand01()*6);
            }else{
                if(i==18 || i==26 || i==41)dish(d+11,16);
                if(i&1)skyline(d+7,22);
            }
            break;
        case EMBER:
            if((i>=8 && i<20) || (i>=41 && i<49)){
                columns(d,side,7,10+rand01()*13);
                basalt(d+9,-side*16.f,0);
                if(i%3==1)scree(d-7,side*11.75f,0);
            }else if(i<6 || (i>=26 && i<33)){
                if(i==1 || i==4 || i==28 || i==30)tank(d+9,side*15,1);
                home(d+3,-side*16,0);
                if(i==3 || i==32)halo(d+7);
                if(i&1)columns(d+6,side,4,11.f);
                else if(i!=4 && i!=28 && i!=30)basalt(d+6,side*16,0);
            }else{
                if(i==21 || i==37 || i==51 || i==54)
                {
                    caldera(d,side*24,10.f,18+rand01()*14);
                    columns(d-14,side,5,7.f);
                }
                else if(i%3==2)mesa(d+3,side*23,7,12+rand01()*6);
                if(i%4==2)scree(d+12,-side*11.85f,0);
            }
            break;
        case JADE:
            /* Bamboo gorge, a terraced valley and two tea villages.
               The open side always faces away from the next switchback. */
            if((i>=5 && i<16) || (i>=24 && i<32)){
                bamboo(d,side*11.3f);bamboo(d+11,side*13.2f);
                if(!inside)grove(d+8,-side*18.f,0);
                if(i%3==1)columns(d-11,side,4,10+rand01()*8);
            }else if(i<4 || (i>=35 && i<40)){
                home(d,side*16,1);bamboo(d+11,side*11.6f);
                if(!inside)tea_bank(d+8,-side);
            }else if(!inside && (i<22 || (i>=42 && i<49))){
                tea_bank(d,side);grove(d+10,side*21,0);
            }else if(i&1)pine(d+8,side*14.1f);
            break;
        case ORBIT:
            if(i<7 || (i>=28 && i<34)){
                rocket(d,side*18);
                if(!(i&1))halo(d+7);
                if(!inside)skyline(d+9,-side*22);
            }else if((i>=12 && i<18) || (i>=39 && i<=46)){
                if(i%3==1)observatory(d,side,i);
                else dish(d+4,side*16.f);
                if(!inside && i%3==2)dish(d+10,-side*19);
            }else{
                if(i==9 || i==23 || i==50)halo(d+6);
                if(i%3)basalt(d,side*17,1);
                if(i&1)scree(d+17,side*11.75f,1);
            }
            break;
        case AURORA:
            if(i<5 || (i>=26 && i<=31)){ /* Research outpost */
                if(i==2 || i==28)observatory(d,side,i);
                else{
                    home(d,side*16,1);
                    garden(d+7,side*12.2f,1);
                }
                if(!inside && !(i&1))dish(d+9,-side*16.f);
            }else if((i>=10 && i<19) || (i>=34 && i<38)){
                columns(d,side,7,8.f+rand01()*7);
                if(!inside && i%3==1)grove(d+8,-side*18,1);
            }else if(i==6 || i==21 || i==40){
                peak(d,side*29,10,17+rand01()*9);
            }else if(i%3==1)pine(d,side*13.5f);
            break;
        }
    }
}
