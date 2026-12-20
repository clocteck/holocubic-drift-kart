#include "tracks.h"
#include "vista.h"

/* One small set of reusable props per venue. The local mesh is immutable.
   Their transforms follow the ground and the actual road shoulder. */
enum { TYRES, SIGN, PENNANT, CONES, CROWD, BORDER, GRID, LANDMARK, FEATURE, PROP_COUNT };
/* The biggest current mesh is the crowd (120 vertices / 150 faces). */
enum { PROP_V=128, PROP_T=160 };
typedef struct {
    Vertex v[PROP_V];
    Face f[PROP_T];
    uint16_t c[PROP_T];
    S3R_Model id;
    int nv,nt;
} Prop;
static Prop props[PROP_COUNT],*m;
static int failed;
static const unsigned rubber=0x202332,cream=0xf7f5db,shadow=0x252d3c;
static int point(float x,float y,float z){
    if(m->nv>=PROP_V){failed=1;return 0;}
    m->v[m->nv]=(Vertex){x,y,z,0,0};
    return m->nv++;
}
static void face(int a,int b,int c,unsigned rgb){
    if(m->nt>=PROP_T){failed=1;return;}
    m->c[m->nt]=to565(rgb);
    m->f[m->nt++]=(Face){a,b,c,15};
}
static void q(int a,int b,int c,int d,unsigned rgb){
    face(a,b,c,rgb);face(c,d,a,rgb);
}
static void card(float x,float y,float z,float w,float h,unsigned rgb){
    int i=point(x,y,z);point(x+w,y,z);point(x+w,y+h,z);point(x,y+h,z);
    q(i,i+1,i+2,i+3,rgb);
}
static void ribbon(float x,float y,float z,float w,float h,unsigned rgb){
    int i=point(x,y,z);point(x,y,z+w);point(x,y+h,z+w);point(x,y+h,z);
    q(i,i+1,i+2,i+3,rgb);
}
static void top(float x,float y,float z,float w,float l,unsigned c){
    int i=point(x,y,z);point(x+w,y,z);point(x+w,y,z+l);point(x,y,z+l);
    q(i,i+1,i+2,i+3,c);
}
static void post(float x,float y,float z,float r,float h,unsigned col){
    int i=m->nv;
    for(int j=0;j<8;j++)point(x+(j&1?r:-r),y+(j&2?h:0),z+(j&4?r:-r));
    q(i,i+1,i+3,i+2,col);q(i+4,i+5,i+7,i+6,col);
    q(i,i+2,i+6,i+4,blend(col,0x171931,67));q(i+1,i+3,i+7,i+5,blend(col,0x171931,52));
    q(i+2,i+3,i+7,i+6,blend(col,0xffffff,52));
}
static void stack(float z,unsigned c){
    int i=m->nv;
    for(int k=0;k<4;k++)for(int j=0;j<8;j++){
        float r=k==3?.21f:.43f;
        point(r*rcos(j*.78539816f),k==3?.91f:.30f*k,z+r*rsin(j*.78539816f));
    }
    for(int k=0;k<3;k++)for(int j=0;j<8;j++){
        int a=i+8*k+j,b=i+8*k+(j+1)%8;
        unsigned tint=k==0?rubber:k==1?c:0x434655;
        q(a,b,b+8,a+8,blend(tint,0x090e19,j*17));
    }
    top(-.2f,.75f,z-.2f,.4f,.4f,0x090e19);
}
/* Faceted foliage and spires share a five-sided outline. A slight lean
   keeps the silhouettes distinct at the small on-screen sizes. */
static void crown(float x,float y,float z,float r,float h,float lean,unsigned c,int closed){
    int a=m->nv;
    for(int j=0;j<5;j++){
        float a=j*1.256637f+lean,radius=r*(1.f-.061f*((j*3)%4));
        point(x+radius*rcos(a),y+.043f*h*(j&1),z+radius*rsin(a));
    }
    int tip=point(x+lean,y+h,z+.18f);
    int base=closed?point(x,y-.55f*h,z):0;
    for(int j=0;j<5;j++){
        int l=a+j,b=a+(j+1)%5;
        face(l,b,tip,blend(c,0x172845,(j*71)%96));
        if(closed)face(b,l,base,blend(c,0x242444,110));
    }
}
static void landmark(void){
    switch(course_id){
    case LAGOON:{
        post(0,-.65f,0,.16f,5.2f,0xa86a37);
        int heart=point(0,4.54f,0);
        for(int i=0;i<7;i++){
            float c=rcos(i*.8976f),s=rsin(i*.8976f);
            float y=5+(i&1)*.53f;
            int a=point(c-.5f*s,y,s+.5f*c),b=point(c+.5f*s,y,s-.5f*c);
            face(heart,a,b,0x386550);
            face(b,a,point(2.21f*c,y-1.12f,2.21f*s),i&1?0x89a461:0x618654);
            face(a,b,point(1.85f*c-.53f*s,y-.92f,1.85f*s+.53f*c),0x4e7859);
        }
        crown(0,4.26f,0,.48f,.57f,0,0xaa7646,1);
        break;
    }
    case SAKURA:case CLOVER:{
        int pink=course_id==SAKURA;
        post(0,-.62f,0,.23f,4.5f,0x784336);
        crown(0,4.27f,0,1.85f,2.25f,.32f,pink?0xe6acb9:0x7e9557,1);
        crown(.14f,3.78f,.93f,1.15f,1.26f,-.21f,pink?0xbb7f8a:0x557443,1);
        crown(-.79f,3.45f,-.51f,.99f,1.46f,.39f,pink?0xf4cdbd:0xa3b577,1);
        break;
    }
    case FROST:case JADE:case AURORA:
        post(0,-.61f,0,.21f,3.2f,0x63403a);
        crown(0,1.27f,0,1.68f,3.49f,.04f,0x26473d,1);
        crown(0,3.08f,0,1.31f,3.66f,-.12f,course_id==JADE?0x507956:0xd5e3ed,0);
        crown(0,2.31f,0,1.58f,2.46f,.04f,course_id==JADE?0x426449:0x577789,1);
        break;
    case MESA:case EMBER:{
        int hot=course_id==EMBER;
        crown(0,-.64f,0,1.34f,5.1f,.46f,hot?0x3b283e:0x894d39,0);
        crown(0,-.58f,-1.3f,.92f,2.94f,-.21f,hot?0x853029:0xb87750,0);
        crown(.31f,3.44f,.14f,.45f,1.18f,.13f,hot?0xd87a3c:0xdbad83,0);
        crown(.17f,-.57f,1.12f,1.24f,2.24f,.11f,hot?0x763123:0xa86041,0);
        crown(-.37f,.16f,.79f,.74f,.82f,-.13f,hot?0xb65229:0x7d4d41,1);
        break;
    }
    case NEON:case ORBIT:
        post(0,-.64f,0,.55f,1.61f,0x34325b);
        post(0,.97f,0,.27f,4.86f,0x322854);
        post(0,4.28f,0,.32f,1.33f,theme->accent);
        post(0,1.28f,0,.34f,.29f,0xf95ead);
        crown(0,5.81f,0,.61f,1.05f,0,0x87fcff,1);
        break;
    }
}
/* A second, irregularly spaced silhouette per venue. All meshes share
   the same local origin at the shoulder, including their buried foot. */
static void feature(void){
    switch(course_id){
    case LAGOON:{
        post(0,-.65f,0,.1f,4.17f,0xe7b15b);
        int hub=point(0,3.56f,0),rim=m->nv;
        for(int k=0;k<10;k++){
            float a=k*.62831853f;
            point(1.95f*rcos(a),2.75f,1.95f*rsin(a));
        }
        for(int k=0;k<10;k++){
            float a=(k+.5f)*.62831853f;
            int u=rim+k,v=rim+(k+1)%10;
            unsigned c=k&1?cream:0xcc4837;
            face(hub,u,v,c);
            face(v,u,point(1.85f*rcos(a),2.36f,1.85f*rsin(a)),c);
        }
        post(0,-.68f,0,.49f,.94f,0x4d7783);
        break;
    }
    case CLOVER:
        /* Low picket gate and hedgerow between the windmills. */
        for(int i=-1;i<=1;i++){
            post(0,-.64f,i*1.65f,.112f,2.2f,0xb8a78e);
            crown(.55f,.37f,i*1.36f,1.1f,1.45f,.22f,i?0x64794a:0x8c985c,1);
        }
        for(int j=0;j<2;j++)for(int side=-1;side<=1;side+=2)
            ribbon(.115f*side,.6f+j*.54f,-1.8f,3.6f,.18f,0xe3dbc7);
        break;
    case SAKURA:
        post(0,-.63f,0,.14f,4.38f,0x6e3933);
        for(int k=-1;k<=1;k+=2){
            post(0,3.57f,.39f*k,.42f,.15f,0x553739);
            post(0,2.17f,.69f*k,.34f,1.41f,k<0?0xb54832:0xdca24b);
            post(0,2.14f,.69f*k,.39f,.17f,0x64273e);
            post(0,3.36f,.69f*k,.39f,.16f,0x64273e);
        }
        break;
    case FROST:case AURORA:case EMBER:case MESA:{
        int ice=course_id==AURORA||course_id==FROST;
        unsigned light=ice?0xdae6e5:course_id==EMBER?0xc86d3e:0xd0966a;
        unsigned rock=ice?0x63798d:course_id==EMBER?0x514345:0x975d4a;
        for(int j=-1;j<=1;j++){
            float h=j==0?4.72f:j<0?3.09f:2.21f;
            int base=m->nv;
            for(int i=0;i<5;i++){
                float a=i*1.256637f+.34f*j,c=rcos(a),s=rsin(a);
                point(c,-.69f,1.24f*j+s);
                point(c*.58f+j*.27f,h*(.55f+.04f*i),1.24f*j+s*.7f);
            }
            int tip=point(.37f*j,h-.41f,j*1.21f+.18f);
            for(int i=0;i<5;i++){
                int a=base+i*2,b=base+((i+1)%5)*2;
                q(a,b,b+1,a+1,blend(rock,0x231e24,i*22));
                face(a+1,b+1,tip,blend(light,rock,i*32));
            }
        }
        break;
    }
    case JADE:
        for(int j=-1;j<=1;j++){
            float y=4.7f+j;
            post(0,-.7f,j,.13f,y+.7f,0x788351);
            crown(0,y-1.44f,j,.82f,1.73f,j*.57f,0x4b805b,1);
        }
        break;
    case NEON:case ORBIT:{
        post(0,-.67f,0,.17f,2.97f,0x393551);
        int a=m->nv;
        for(int i=0;i<8;i++){
            float z=rsin(i*.785398f),y=rcos(i*.785398f);
            for(int j=0;j<2;j++){
                float r=j?1.16f:1.54f;
                point(-.18f,3.68f+r*y,r*z);point(.18f,3.68f+r*y,r*z);
            }
        }
        for(int i=0;i<8;i++){
            int b=a+i*4,e=a+((i+1)%8)*4;
            unsigned tint=i&1?theme->accent:0x62eaff;
            q(b,e,e+2,b+2,tint);q(b+1,e+1,e+3,b+3,tint);
            q(b,b+1,e+1,e,0x54618e);q(b+2,b+3,e+3,e+2,0xbcf3ff);
        }
        break;
    }
    }
}
static void make(int kind){
    m=props+kind;
    m->nv=m->nt=0;
    unsigned col=theme->accent;
    switch(kind){
    case LANDMARK:landmark();break;
    case FEATURE:feature();break;
    case TYRES:
        top(-.54f,.003f,-1.42f,1.08f,2.81f,shadow);
        for(int k=0;k<3;k++)stack((k-1)*.86f,k==1?cream:col);
        break;
    case SIGN:
        for(int i=-1;i<=1;i+=2)post(0,-.12f,1.82f*i,.066f,2.19f,0x515663);
        ribbon(0,.85f,-2.04f,4.08f,1.55f,0x101a32);
        for(int s=-1;s<=1;s+=2){
            float x=s*.024f;
            ribbon(x,2.21f,-2,4,.13f,col);
            ribbon(x,.9f,-2,4,.09f,cream);
            for(int j=0;j<3;j++){
                float z=j*1.02f-1.5f;
                for(int k=-1;k<=1;k+=2){
                    int start=point(x,1.6f,z+.45f);
                    point(x,1.6f,z+.87f);point(x,1.6f+k*.51f,z+.4f);point(x,1.6f+k*.51f,z);
                    q(start,start+1,start+2,start+3,j==1?cream:col);
                }
            }
        }
        break;
    case PENNANT:
        post(0,-.06f,0,.068f,4.9f,0x394252);
        post(0,.07f,0,.19f,.63f,shadow);
        for(int k=0;k<4;k++){
            float r=k*.26f,x=.32f*k;
            int j=point(.1f*r,2.1f+r,x);
            point(.1f*r,4.87f+r*.24f,x);
            point(.12f+.1f*r,4.93f+r*.24f,x+.32f);
            point(.12f+.1f*r,2.36f+r,x+.32f);
            q(j,j+1,j+2,j+3,k==2?cream:col);
        }
        break;
    case CONES:
        for(int j=-1;j<=1;j++){
            float z=j*1.49f;
            post(0,.014f,z,.25f,.085f,0x302e33);
            for(int k=0;k<3;k++){
                unsigned c=k==1?cream:0xff6939;
                int i=m->nv;
                for(int r=0;r<2;r++)for(int t=0;t<5;t++){
                    float a=t*1.256637f,d=.225f-(k+r)*.059f;
                    point(rcos(a)*d,.099f+(k+r)*.24f,z+rsin(a)*d);
                }
                for(int t=0;t<5;t++){
                    int a=i+t,b=i+(t+1)%5;
                    q(a,b,b+5,a+5,blend(c,0x3f1e1f,t*26));
                }
            }
        }
        break;
    case CROWD:
        for(int k=0;k<5;k++){
            float z=(k-2)*.83f,y=.53f+((k*7)%3)*.055f;
            unsigned c=k==0?0xff6049:k==1?0xfbec86:k==2?col:k==3?0x30cded:0xdb5688;
            post(0,.02f,z,.195f,y,c);
            post(0,y,z,.14f,.3f,0xe3b585);
            post(0,y+.23f,z,.174f,.13f,k&1?shadow:c);
        }
        break;
    case BORDER:
        for(int j=0;j<3;j++){
            float z=j*1.6f;
            ribbon(0,.06f,z,1.58f,.37f,j==1?cream:col);
            ribbon(0,.43f,z,1.58f,.11f,shadow);
            card(-.061f,.43f,z,.12f,.12f,0xffce62);
        }
        break;
    case GRID:
        for(int i=0;i<3;i++){
            float z=i*1.12f;
            top(-.53f,.024f,z,1.06f,.22f,i==2?cream:col);
        }
        break;
    }
    S3R_Mesh data={m->v,m->nv,m->f,m->nt,m->c};
    if(failed || !(m->id=s3r_model_create(&data)))failed=1;
}
static int vt,ft;
int details_init(void){
    failed=0;
    for(int k=0;k<PROP_COUNT;k++)make(k);
    return failed || vista_init();
}
static void instance(int type,float d,float x,float y,float height){
    Prop *p=props+type;
    if(p->nv>vt||p->nt>ft||view.n>=1187)return;
    V v=road_pt(d,x,y);
    S3R_Transform t=S3R_TRANSFORM_IDENTITY;
    t.x=v.x;t.y=v.y;t.z=v.z;t.ry=road_heading(d);
    t.sy=height;
    int before=view.n;
    if(s3r_model_submit(p->id,&t))return;
    if(before!=view.n){vt-=p->nv;ft-=p->nt;}
}
static void place(int type,float d,float x,float y){
    instance(type,d,x,y,1);
}
void details_draw(float d){
    vt=MAX_VERTS-RACERS_V-view.stored_vertices;
    ft=MAX_TRIS-RACERS_T-view.storage;
    if(ft>1460)ft=1460;
    if(vt>1990)vt=1990;
    int spare_v=MAX_VERTS-RACERS_V-view.stored_vertices-vt;
    int spare_t=MAX_TRIS-RACERS_T-view.storage-ft;
    if(d<20 || d>race.metres-75){
        for(int n=0;n<3;n++){
            for(int s=-1;s<=1;s+=2){
                float k=s==1?-16.f+5.5f*n:4.f+5.5f*n;
                place(CROWD,k,s*10.32f,1.10f);
            }
        }
    }
    int sectors=race.metres/10;
    float step=race.metres/(float)sectors;
    int first=(int)(d/step);
    int direction=race.backwards?-1:1;
    /* Put a few venue-specific silhouettes just beyond the guardrail.
       Vary spacing, side and height by sector, independently of frame time.
       Tight turns use the exterior to leave the opposite lane unobstructed. */
    int budget=285;
    for(int i=0;i<8 && budget>0;i++){
        int n=(first+direction*i+sectors)%sectors;
        unsigned salt=((unsigned)n+course_id*113u)*2654435761u;
        salt^=salt>>16;
        /* Concentrate roadside workshops and stalls in small villages;
           give the landscape long stretches with a clean sightline. */
        int quarter=(n*12/sectors+course_id*5)%12;
        if(quarter>2 && quarter!=6 && quarter!=9)continue;
        if((salt&7)<4u)continue;
        float pos=step*n+step*(.56f+.043f*((salt>>5)&7));
        if(pos<23 || pos>race.metres-22 || inside_tunnel(pos-5)||inside_tunnel(pos+5))continue;
        float bend=road_heading(pos+6)-road_heading(pos-6);
        int side=bend>.32f?-1:bend<-.32f?1:(salt&8)?1:-1;
        float offset=road_width(pos)+2.54f+((salt>>11)&3)*.27f;
        int before=ft;
        int kind=((salt>>20)&7)<3?FEATURE:LANDMARK;
        if(props[kind].nt>budget)continue;
        instance(kind,pos,side*offset,0,.78f+((salt>>15)&7)*.085f);
        budget-=before-ft;
    }
    for(int i=0;i<9;i++){
        int n=(first+direction*i+sectors)%sectors;
        float pos=step*(n+.5f);
        if(inside_tunnel(pos)||pos<20 || pos>race.metres-20)continue;
        int dir=((n/4+course_id)&1)?1:-1;
        float width=road_width(pos);
        float k=road_heading(pos+4)-road_heading(pos-4);
        float outer=k<0?1.f:-1.f;
        if(k>.25f||k<-.25f){
            place(TYRES,pos,outer*(width+.64f),.09f);
            if(i<5)place(PENNANT,pos+2,outer*(width+1.28f),.02f);
        }else{
            /* Event furniture only appears around the paddock and the
               occasional marshal post, not every ten metres. */
            if(pos>85 && pos<race.metres-70 && n%13!=course_id)continue;
            int phase=(n+course_id*5)%12;
            switch(phase){
            case 0:case 1:case 2:
                place(PENNANT,pos,dir*(width+1.18f),.03f);
                if(i<6)place(BORDER,pos,-dir*(width+.60f),.07f);
                break;
            case 3:case 4:case 5:
                place(SIGN,pos,-dir*(width+1.67f),0);
                break;
            case 6:case 7:
                if(i<6)place(CONES,pos,dir*(width+.38f),.11f);
                break;
            case 8:case 9:
                if(i<7)place(TYRES,pos,-dir*(width+.66f),.09f);
                break;
            default:
                place(PENNANT,pos,dir*(width+1.f),0);
                place(PENNANT,pos,-dir*(width+1.f),0);
                break;
            }
        }
        if(i<5 && road_width(pos+8)<width-.48f){
            place(GRID,pos, width-1.12f,0);place(GRID,pos,-width+1.12f,0);
        }
    }
    vista_draw(d,spare_v+vt,spare_t+ft);
}
