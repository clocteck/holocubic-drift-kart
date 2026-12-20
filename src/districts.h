/* Four independent landforms per circuit. +X points away from the road.
   Both axes on the surface are in metres, so parallax survives steering.
   The three levels sample the same ridge, drainage and sandstone ledges. */
static float relief_noise(int u,int v,int seed){
    unsigned t=(unsigned)u*0x83b3472bu+(unsigned)v*0x6b43a9b5u+(unsigned)seed*0x27d4eb2du;
    t=(t^(t>>13))*0x85ebca6bu;
    return ((t^(t>>16))&1023)*(1.f/511.5f)-1.f;
}
static float terrain_abs(float v){return v<0?-v:v;}
static float terrain_sat(float v){return v<=0?0:v>=1?1:v;}
static int terrain_tint(float weight){return (int)(255.f*terrain_sat(weight));}

static void terrain_hill(int kind,int lod){
    static const float altitude[THEMES]={9.3f,7.4f,28.5f,22.f,16.5f,12.f,20.8f,26.f,20.f,36.f};
    static const unsigned base[THEMES]={0x64574f,0x374a30,0x485460,0x63362d,0x35473a,0x323747,0x3d2c30,0x22483b,0x33384c,0x243249};
    static const unsigned sunlit[THEMES]={0xbba074,0x95a463,0xc1c9cd,0xe6a570,0x89976a,0x445566,0x935842,0x729269,0xa7acbc,0x6393a9};
    int seed=course_id*7+kind*51;
    int ice=course_id==FROST||course_id==AURORA;
    int crags=course_id==MESA||course_id==EMBER||course_id==JADE;
    int nx=lod==0?18:lod==1?8:4, nz=lod==0?30:lod==1?14:6;
    float height=altitude[course_id]*(.8f+.129f*kind),phase=kind*1.83f+course_id;
    /* Split long ridgelines into independently projectable panels. Each
       neighbouring panel reuses identical boundary positions. */
    int block=lod?7:4;
    for(int i=0;i<nz;i+=block){
        int stop=i+block;if(stop>nz)stop=nz;
        int row=nx+1;
        for(int t=i;t<=stop;t++){
            float along=t/(float)nz;
            float crown=.63f+.17f*rsin(6.28f*along+phase)+.11f*rsin(15.8f*along+phase*.7f);
            float spine=.55f+.084f*rsin(7.f*along+phase);
            for(int j=0;j<=nx;j++){
                float across=j/(float)nx;
                float grain=relief_noise(j*72/nx,t*210/nz,seed);
                float gully=rsin(29.f*along+phase+3.1f*across);
                float ridge=terrain_sat(1-terrain_abs(across-spine)*1.68f);
                float apron=terrain_sat(5.2f*along)*terrain_sat(5.2f*(1-along));
                apron=apron*apron*(3-2*apron);
                float taper=terrain_sat(6*across)*terrain_sat(6*(1-across))*apron;
                float slope=terrain_sat(ridge+.045f*gully);
                float h=crags?terrain_sat(slope*1.92f-.39f):ice?slope*(.26f+.74f*slope):slope*(1.65f-.65f*slope);
                if(crags){
                    float cut=h*4.01f;
                    int terrace=(int)cut;
                    h=.19f*h+.2025f*(terrace+terrain_sat(5.f*(cut-terrace)-2.f));
                }
                if(course_id==CLOVER)h=.56f*h+.44f*ridge;
                float high=taper*(h*crown+.052f*gully+grain*(ice?.065f:crags?.042f:.019f));
                float x=(across-.5f)*19.f+taper*(1.36f*rsin(12.f*along+phase)+.33f*grain);
                float z=(along-.5f)*24.f+taper*.27f*grain;
                int now=vp(x,high*height-.57f,z);
                if(t==i||!j)continue;
                float lighting=.22f+.53f*high+.18f*gully+.12f*grain;
                unsigned color=blend(base[course_id],sunlit[course_id],terrain_tint(lighting));
                if(ice){
                    float snow=terrain_sat((high-.28f+.09f*gully)*4.f);
                    color=blend(color,course_id==AURORA?0x9bc9d0:0xefece2,terrain_tint(snow));
                }else if(course_id==MESA || course_id==EMBER){
                    int layer=(int)(high*13.f+2.f+grain*.24f);
                    color=blend(color,(layer%4==0)?0xe1b68b:0x341f2a,layer%4==0?60:22);
                    if(course_id==EMBER && gully<-.84f && high>.17f)color=blend(color,0xff6828,104);
                }else if(course_id==JADE || course_id==SAKURA){
                    if(high>.27f && gully>.25f)
                        color=blend(color,course_id==SAKURA?0xcfa0a4:0x528047,terrain_tint(.28f+.33f*grain));
                    else if(gully<-.48f)color=blend(color,0x3c4145,64);
                }else if(course_id==LAGOON && high<.18f)color=blend(color,0xd8bc91,115);
                unsigned flank=blend(color,grain>0?0xe7d9bd:0x1b2834,15);
                vf(now-row-1,now-1,now,color);
                vf(now,now-row,now-row-1,flank);
            }
        }
    }
}

/* A continuous podium, stepped curtain walls and recessed ribbons of glass.
   Floors, end elevations, roof parapets and the service towers are actual
   geometry. Keep the main three masses even at the skyline level. */
static void district_block(float x,float y,float z,float w,float h,float l,
                           unsigned front,unsigned end,unsigned top){
    int a=vp(x-w,y,z-l);vp(x+w,y,z-l);vp(x+w,y,z+l);vp(x-w,y,z+l);
    vp(x-w,y+h,z-l);vp(x+w,y+h,z-l);vp(x+w,y+h,z+l);vp(x-w,y+h,z+l);
    vq(a,a+4,a+7,a+3,front);vq(a+1,a+2,a+6,a+5,front);
    vq(a,a+1,a+5,a+4,end);vq(a+2,a+3,a+7,a+6,end);
    vq(a+4,a+5,a+6,a+7,top);
}
/* Low service buildings and paired photovoltaic wings alternate with
   the high control towers. All LODs share the same tilt and outer corners. */
static void solar_yard(int kind,int lod){
    unsigned ivory=0x8e9ba9,steel=0x566478,shade=0x293446,signal=0xb67647;
    float h=5.8f+kind*1.7f;
    district_block(.4f,-.64f,0,3.32f,h,2.47f,steel,shade,ivory);
    if(lod!=2){
        district_block(.4f,h-.7f,0,3.74f,1.4f,2.91f,0x448a9e,0x306582,ivory);
        district_block(.4f,h+.7f,0,3.88f,.4f,3.f,ivory,steel,ivory);
        district_block(.4f,h+1.1f,0,1.46f,1.27f,1.12f,steel,shade,ivory);
        district_block(.4f,h+2.37f,0,.16f,3.9f,.16f,signal,steel,ivory);
    }
    if(!lod)for(int i=0;i<6;i++){
        float z=i*.82f-2.06f;
        district_block(-3.02f,.21f,z,.26f,h-1.02f,.082f,i&1?steel:ivory,shade,steel);
    }
    for(int s=-1;s<=1;s+=2){
        float z=s*7.2f,y=h*(s<0?.89f:1.31f);
        float rise=kind==0?2.8f:kind==2?4.1f:3.5f;
        district_block(0,-.63f,z,.64f,y+.64f,.68f,ivory,steel,ivory);
        if(lod!=2){
            district_block(0,-.53f,z,1.95f,1.81f,1.94f,steel,shade,steel);
            district_block(0,y-.78f,z,.91f,.6f,3.98f,signal,shade,ivory);
        }
        int nx=lod==0?18:lod==1?4:1,nz=lod==0?9:lod==1?2:1;
        for(int i=0;i<=nx;i++){
            float u=i*2.f/nx-1;
            for(int j=0;j<=nz;j++){
                float v=j*2.f/nz-1;
                int p=vp(u*6.65f,y+rise*u,z+v*4.18f);
                if(!i||!j)continue;
                unsigned cell=lod==2?0x335585:
                    (i+j+(kind&1))%3?0x253d65:0x315880;
                if(lod!=2 && (i==nx||i==1||(!lod&&j==5)))cell=0x6591b0;
                vq(p-nz-2,p-1,p,p-nz-1,cell);
            }
        }
        if(!lod)for(int i=-1;i<=1;i+=2){
            district_block(i*6.65f,y+rise*i-.18f,z,.095f,.27f,4.27f,ivory,steel,ivory);
            float a=z+4.17f*i;
            int p=vp(-6.65f,y-rise,a);vp(6.65f,y+rise,a);
            vp(6.65f,y+rise-.24f,a);vp(-6.65f,y-rise-.24f,a);
            vq(p,p+1,p+2,p+3,ivory);
        }
    }
}
static void waterfront(int kind,int lod){
    int ring=course_id==ORBIT;
    unsigned glass=ring?0x26364b:0x182535,frame=ring?0x586677:0x33455a;
    unsigned roof=ring?0x99a8ae:0x455b69,side=ring?0x354253:0x202c3c;
    unsigned lamp=(kind&1)?0xd8ac68:0x60b7c5;
    district_block(0,-.68f,0,6.5f,2.65f,11.7f,frame,side,roof);
    for(int wing=0;wing<3;wing++){
        float z=(wing-1)*7.42f,x=wing==1?-1.35f:1.8f;
        float h=9.3f+((wing*3+kind*2)%7)*2.75f+(wing==1?4.f:0.f);
        if(!ring && (kind==1 || kind==3))h*=wing==1?.74f:.56f;
        float w=3.1f+(kind%3)*.48f;
        unsigned facade=blend(glass,wing==1?0x274264:0x675164,ring?48:73);
        district_block(x,1.9f,z,w,h,3.35f,facade,side,roof);
        if(lod){
            /* Echo the near windows as lit bands on the glass, including
               the short returns seen down the length of the boulevard. */
            unsigned light=blend(facade,ring?0x8bd5ed:lamp,wing==1?165:103);
            float a=x-w-.12f,b=1.9f+h*(wing==0?.69f:.82f),e=b+(ring?.61f:1.f);
            int u=vp(a,b,z-3.43f);vp(a,b,z+3.43f);vp(a,e,z+3.43f);vp(a,e,z-3.43f);
            vq(u,u+1,u+2,u+3,light);
            if(lod==2){
                vp(x+w,b,z-3.43f);vp(x+w,b,z+3.43f);vp(x+w,e,z+3.43f);vp(x+w,e,z-3.43f);
                vq(u,u+4,u+7,u+3,light);vq(u+1,u+5,u+6,u+2,light);
                continue;
            }
        }
        district_block(x+.5f,1.9f+h,z,1.77f,2.4f,1.94f,frame,side,roof);
        int floors=lod?3:8;
        for(int n=0;n<floors;n++){
            float y=2.f+(h-.23f)*(n+1)/floors;
            unsigned trim=ring&&n%4==0?0xb99460:lod?blend(frame,lamp,n==1?89:36):frame;
            district_block(x,y-.22f,z,w+.18f,.20f,3.52f,trim,side,roof);
            if(lod)continue;
            int previous=0;
            for(int window=0;window<5;window++){
                float q=z-3.13f+window*1.31f;
                unsigned albedo=relief_noise(n,window+wing*5,kind)>.32f?lamp:blend(glass,0x558099,85);
                float a=x-w-.024f,b=y-.33f-(h/floors)*.51f;
                int p=vp(a,b,q);vp(a,b,q+1.03f);vp(a,y-.33f,q+1.03f);vp(a,y-.33f,q);
                vq(p,p+1,p+2,p+3,albedo);
                if(window)vq(previous+1,p,p+3,previous+2,frame);
                previous=p;
                if(window<2 && (n || !window)){
                    float u=x-w+.47f+window*2.62f;
                    int e=vp(u,b,z-3.38f);vp(u+1.22f,b,z-3.38f);vp(u+1.22f,y-.38f,z-3.38f);vp(u,y-.38f,z-3.38f);
                    vq(e,e+1,e+2,e+3,blend(albedo,0x0f1e2c,75));
                }
            }
        }
        for(int s=-1;s<=1;s+=2){
            district_block(x-w,1.96f,z+3.39f*s,.155f,h+.18f,.175f,roof,frame,roof);
        }
    }
}
static void build_district(int id,int lod){
    if(course_id==ORBIT && id!=1)solar_yard(id,lod);
    else if(course_id==NEON || course_id==ORBIT)waterfront(id,lod);
    else terrain_hill(id,lod);
}
