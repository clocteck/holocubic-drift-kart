/* Kart body fittings. Generated once per variant on selection. All
   indices refer to the current part, including moving steering joints. */
static void oval(float x,float y,float z,float w,float h,float l,int n,int rings,int mat,int lit){
    int top=node(x,y+h,z),base=nv;
    for(int i=1;i<=rings;i++){
        float b=3.14159265f*i/(rings+1),f=rsin(b);
        for(int j=0;j<n;j++){
            float t=j*TAU/n;
            node(x+w*f*rsin(t),y+h*rcos(b),z+l*f*rcos(t));
        }
    }
    int foot=node(x,y-h,z);
    for(int j=0;j<n;j++){
        int a=base+j,b=base+(j+1)%n;
        facet(top,a,b,lit);
        for(int i=1;i<rings;i++,a+=n,b+=n)
            panel(a,b,b+n,a+n,i<rings/3?lit:i+1==rings?BAND:mat);
        facet(a,b,foot,BAND);
    }
}
/* Two rows of directional, radiused rubber tread blocks wrap around the
   tyre. The inner groove and shoulder gaps expose the underlying rubber. */
static void shod(Model *m,int s,int front){
    float x=axle(style),z=front?front_z():rear_z(style);
    float r=style==BADGER?.398f:style==MOCHI?.304f:front?.30f:.346f;
    float w=style==BADGER?.214f:front?.145f:.188f;
    bone=front?(s<0?LEFT:RIGHT):FIXED;
    int blocks=style==MOCHI?24:style==MANTA?21:20;
    for(int k=0;k<blocks;k++)for(int side=-1;side<=1;side+=2){
        int first=nv;
        for(int i=0;i<4;i++){
            float u=i/3.f,span=.045f+.72f*u;
            float angle=(k+.43f*u+(side<0?.25f:0.f))*TAU/blocks;
            float stand=r*(1.f-.019f*u*u)+(style==BADGER?.018f:.005f);
            for(int j=0;j<4;j++){
                float a=angle+TAU*((j&1?.34f:-.34f)+(j&2?0:.023f))/blocks;
                float d=stand-(j&2?0.f:style==BADGER?.048f:.011f);
                node(s*(x+side*w*span),r+d*rcos(a),z+d*rsin(a));
            }
        }
        panel(first,first+2,first+3,first+1,INK);
        for(int i=0;i<3;i++){
            int a=first+i*4;
            panel(a,a+2,a+6,a+4,INK);panel(a+1,a+3,a+7,a+5,TIRE);
            panel(a+2,a+3,a+7,a+6,i==2?TIRE:RUBBER);
            panel(a,a+1,a+5,a+4,INK);
        }
        panel(first+12,first+13,first+15,first+14,TIRE);
    }
    part(m);
    /* Split rim lip, hub nuts, the valve and a fixed red caliper. */
    int start=nv,n=48;
    for(int i=0;i<n;i++){
        float a=TAU*i/n,b=rcos(a),c=rsin(a);
        for(int j=0;j<6;j++){
            float u=TAU*j/6,R=r*.632f+.009f*rsin(u);
            node(s*(x+w*1.067f+.011f*rcos(u)),r+R*b,z+R*c);
        }
    }
    for(int i=0;i<n;i++)for(int j=0;j<6;j++){
        int a=start+i*6,b=start+((i+1)%n)*6;
        int mat=j<2?(style==MOCHI?WHITE:STEEL):j==5?BAND:GLASS;
        panel(a+j,b+j,b+(j+1)%6,a+(j+1)%6,mat);
    }
    for(int i=0;i<6;i++){
        float a=(i+.5f)*TAU/6,dy=rcos(a)*r*.224f,dz=rsin(a)*r*.224f;
        strut(pt(s*(x+.975f*w),r+dy,z+dz),pt(s*(x+1.16f*w),r+dy,z+dz),.015f,7,GLASS,STEEL);
    }
    strut(pt(s*(x+w*1.03f),r+r*.562f,z),pt(s*(x+w*1.19f),r+r*.53f,z),.008f,6,TIRE,STEEL);
    oval(s*(x+w*.98f),r,z-.41f*r,.026f,r*.225f,r*.093f,16,7,BRAKE,RED);
    bone=FIXED;
    part(m);
}
static void damper(int s,int front){
    float z=front?front_z()+.01f:rear_z(style)-.287f;
    float height=style==BADGER?.848f:.697f;
    int n=level==SHOW?16:7;
    V a=pt(.679f*s,.304f,z),b=pt(.436f*s,height,z+.028f);
    strut(a,b,.025f,n,BAND,STEEL);
    strut(pt(.689f*s,.31f,z),pt(s*.598f,.431f,z+.012f),.052f,n,RED,GOLD);
    strut(pt(.49f*s,height-.09f,z+.024f),b,.049f,n,STEEL,BAND);
    if(level!=SHOW)return;
    strut(a,pt(s*.588f,.268f,z+.237f),.027f,12,BAND,STEEL);
    strut(a,pt(s*.309f,.212f,z-.006f),.027f,12,GLASS,STEEL);
    /* Six-turn coil. One radial direction lies in the damper plane;
       the other runs along the axle's longitudinal offset. */
    int first=nv;
    for(int i=0;i<=72;i++){
        float u=i/72.f,t=.125f+.75f*u,angle=TAU*6*u;
        for(int j=0;j<7;j++){
            float v=TAU*j/7,h=.062f+.011f*rsin(v),r=h*rcos(angle);
            float f=t+.024f*rcos(v);
            node(a.x+f*(b.x-a.x)+.857f*s*r,a.y+f*(b.y-a.y)+.513f*r,
                 a.z+f*(b.z-a.z)+h*rsin(angle));
        }
        if(i)for(int j=0;j<7;j++){
            int v=first+7*(i-1),a0=v+j,b0=v+(j+1)%7;
            panel(a0,b0,b0+7,a0+7,j==1?GOLD:style==BADGER?RED:ACCENT);
        }
    }
}
static void pack_detail(void){
    int near=level==AI;
    for(int s=-1;s<=1;s+=2){
        float light=style==MOCHI?.405f:style==VORTEX?.245f:.447f;
        float wing_y=style==BADGER?1.25f:style==COMET?.96f:style==MOCHI?.685f:.826f;
        float reach=style==MOCHI?.563f:.795f;
        bezel(light*s,.55f,-1.268f,style==VORTEX?.071f:.102f,-1,BAND,RED,near?12:8);
        bezel(.302f*s,.303f,-1.266f,.125f,-1,STEEL,INK,near?12:8);
        if(style==MOCHI||style==VORTEX)
            bezel(s*.512f,style==MOCHI?.498f:.681f,style==MOCHI?1.047f:.457f,
                  .094f,1,STEEL,style==MOCHI?GOLD:ICE,10);
        sweep(.227f*s,wing_y,-1.258f,.228f,.03f,reach*s,wing_y+.056f,-.91f,.138f,.041f,LIP,BODY);
        strut(pt(.398f*s,.562f,-.865f),pt(.423f*s,wing_y,-1.135f),.038f,near?7:5,BAND,STEEL);
        block(.285f*s,.193f,-1.187f,.024f,.087f,.127f,STEEL,BAND);
        strut(pt(.501f*s,.316f,-.848f),pt(.438f*s,.679f,-.727f),.051f,8,GLASS,STEEL);
        block(.292f*s,.576f,-.894f,.073f,.089f,.128f,SHADE,BODY);
        block(.692f*s,.361f,.126f,.044f,.079f,.19f,BAND,ACCENT);
        if(near){
            block(.101f*s,.533f,-1.242f,.069f,.039f,.028f,STEEL,GLASS);
            strut(pt(.271f*s,.848f,-.09f),pt(.288f*s,.778f,.299f),.086f,8,BAND,BODY);
            bezel(.357f*s,.407f,1.232f,.114f,1,GLASS,WHITE,10);
            for(int j=0;j<3;j++)block((.115f+j*.088f)*s,.643f,-1.166f,.021f,.026f,.108f,STEEL,INK);
            block(reach*s,wing_y+.051f,-1.03f,.043f,.109f,.181f,ACCENT,SHADE);
        }
    }
}
/* Ring with an elliptical bore. Metal lips are rounded rather than
   projected onto the fairing as a flat disk. The lamp centre remains
   independent of this bezel so the brake shader can be changed in place. */
static void rolled(float x,float y,float z,float w,float h,float radius,int n,int t,int rim,int edge){
    int start=nv;
    for(int i=0;i<n;i++){
        float a=i*TAU/n,sa=rsin(a),ca=rcos(a);
        for(int j=0;j<t;j++){
            float u=TAU*j/t,d=radius*rsin(u);
            node(x+(w+d)*sa,y+(h+d)*ca,z+radius*rcos(u));
        }
    }
    for(int i=0;i<n;i++)for(int j=0;j<t;j++){
        int a=start+i*t,b=start+((i+1)%n)*t;
        int mat=j*2<t?rim:j*4<t*3?edge:BAND;
        panel(a+j,a+(j+1)%t,b+(j+1)%t,b+j,mat);
    }
}
static void cockpit(Model *m){
    int show=level==SHOW,spans=show?38:14;
    bone=HEAD;
    /* A smoked wraparound lens with a separate rubber lip, a reflection
       of the sky and a much narrower line from the coaming below. */
    static const float lip[]={1.119f,1.142f,1.175f,1.219f,1.308f,1.354f,1.382f,1.399f};
    static const float radii[]={.421f,.441f,.455f,.464f,.459f,.449f,.435f,.416f};
    static const unsigned char shade[]={INK,STEEL,BAND,GLASS,VISOR,ICE,INK};
    for(int j=0;j<=spans;j++){
        float a=(2.f*j/spans-1.f)*1.49f,front=rcos(a);
        int q=nv;
        for(int k=0;k<8;k++){
            float h=lip[k]+(1-front)*(k<3?.028f:-.054f);
            node(radii[k]*rsin(a),h,-.11f+front*radii[k]*1.109f);
        }
        if(j)for(int k=0;k<7;k++){
            int c=shade[k];
            if(k==3 && j>spans*2/3 && j<spans*4/5)c=VISOR;
            if(k==5 && j<spans/3)c=STEEL;
            if(k==4 && j==spans*3/4)c=WHITE;
            panel(q+k-8,q+k-7,q+k+1,q+k,c);
        }
    }
    for(int s=-1;s<=1;s+=2){
        /* Rear shell ventilation, hinge pins and the visor locking tabs. */
        float x=.198f*s;
        oval(x,1.306f,-.489f,.117f,.061f,.037f,show?16:8,show?5:3,BAND,STEEL);
        if(show){
            for(int j=0;j<3;j++)
                block(x,1.272f+.026f*j,-.526f,.084f,.005f,.007f,STEEL,GLASS);
            strut(pt(s*.453f,1.238f,-.105f),pt(s*.478f,1.238f,-.105f),.043f,12,GLASS,ACCENT);
            block(s*.416f,1.149f,.01f,.013f,.027f,.058f,BRAKE,RED);
        }
    }
    part(m);
    bone=FIXED;
    for(int s=-1;s<=1;s+=2){
        int n=show?18:8;
        /* Shoulder armour, harness, gloves and curved knuckles. */
        oval(s*.28f,.872f,-.135f,.132f,.123f,.155f,n,show?7:4,BODY,LIP);
        oval(s*.221f,.848f,.346f,.082f,.093f,.092f,n,show?6:3,STEEL,WHITE);
        sweep(s*.179f,.919f,-.362f,.033f,.016f,s*.237f,.955f,-.077f,.042f,.019f,ACCENT,GLASS);
        if(show){
            for(int j=0;j<3;j++)
                oval(s*(.221f+.01f*j),.801f+.037f*j,.412f,.064f,.024f,.039f,10,4,WHITE,STEEL);
            oval(s*.166f,.884f,.324f,.052f,.057f,.05f,10,4,BAND,WHITE);
            /* A curved belt pad rises out of the padded seat. */
            strut(pt(.305f*s,.687f,-.304f),pt(.29f*s,.996f,-.219f),.063f,14,BAND,GLASS);
            block(s*.284f,.889f,-.386f,.045f,.043f,.046f,STEEL,ACCENT);
        }
        part(m);
    }
}
/* Cambered horizontal blade. Both chord and sweep vary toward the end
   plates. The rolled trailing edge catches a narrow highlight. */
static void aero(float y,float z,float half,float chord,float rise,float bend,int top,int front){
    int n=level==SHOW?32:12,t=level==SHOW?12:6,first=nv;
    for(int i=0;i<=n;i++){
        float u=2.f*i/n-1.f,square=u*u;
        float dz=z+bend*square,dy=y+rise*square;
        for(int j=0;j<t;j++){
            float a=TAU*j/t,v=rcos(a);
            float h=.033f*rsin(a)*(1.f-.34f*v);
            node(half*u,dy+h-.019f*v+.013f*(1.f-v*v),dz+chord*(1.f-.19f*square)*v);
        }
        if(!i)continue;
        int a=nv-2*t,b=nv-t;
        for(int j=0;j<t;j++){
            int k=(j+1)%t;
            int shade=j*2==t?front:j*2>t?BAND:j==0?PEARL:top;
            panel(a+j,b+j,b+k,a+k,shade);
        }
    }
    for(int j=1;j<t-1;j++){
        int q=first+n*t;
        facet(first,first+j,first+j+1,SHADE);
        facet(q,q+j,q+j+1,SHADE);
    }
}
static void radiator(float y,float z,float w,float h,int count,int paint0){
    int high=level==SHOW;
    block(0,y,z+.016f,w+.012f,h+.009f,.028f,GLASS,INK);
    for(int i=0;i<count;i++){
        float f=(2.f*i+1)/count-1.f;
        float py=y+h*f,d=h/count;
        /* Louvres point downwards, with separate edge returns. */
        sweep(0,py-.27f*d,z-.034f,w,.28f*d,0,py+.31f*d,z-.009f,w-.01f,.31f*d,
              paint0,i==count-1?STEEL:BAND);
    }
    if(high)for(int side=-1;side<=1;side+=2){
        block(.62f*w*side,y,z-.04f,.009f,h,.008f,GLASS,STEEL);
        for(int j=-1;j<=1;j+=2)bezel((w+.008f)*side,y+j*h,z-.025f,.014f,-1,STEEL,BAND,8);
    }
}
static void tail_aero(Model *m){
    int high=level==SHOW;
    /* The downforce blade, deck lip, luggage shelf and centre rudder
       use the same section but follow different silhouettes. */
    if(style==COMET){
        aero(1.026f,-1.155f,.881f,.168f,.052f,.035f,BODY,ACCENT);
        for(int s=-1;s<=1;s+=2)
            strut(pt(s*.39f,.72f,-1.103f),pt(s*.54f,1.035f,-1.159f),.034f,high?18:7,GLASS,STEEL);
    }else if(style==MANTA){
        aero(.812f,-1.243f,.972f,.13f,.079f,.207f,BODY,RED);
        for(int s=-1;s<=1;s+=2)
            sweep(s*.67f,.732f,-1.16f,.051f,.092f,s*.692f,.763f,-1.027f,.079f,.07f,LIP,SHADE);
    }else if(style==VORTEX){
        aero(.828f,-1.164f,.501f,.132f,.156f,.093f,BAND,ACCENT);
    }else if(style==MOCHI){
        aero(.726f,-.927f,.577f,.067f,-.022f,.098f,WHITE,STEEL);
    }else{
        /* Spare wheel on the rack and a five-spoke recessed rim. */
        int n=high?40:18,start=nv;
        for(int i=0;i<n;i++){
            float angle=TAU*i/n;
            for(int j=0;j<8;j++){
                float v=TAU*j/8,r=.223f+.072f*rsin(v);
                if(j==2 && (i&1))r-=.015f;
                node(r*rsin(angle),.758f+.083f*rcos(v),-.909f+r*rcos(angle));
            }
        }
        for(int i=0;i<n;i++)for(int j=0;j<8;j++){
            int a=start+8*i,b=start+8*((i+1)%n);
            panel(a+j,b+j,b+(j+1)%8,a+(j+1)%8,j==7?STEEL:j==2?RUBBER:TIRE);
        }
        for(int i=0;i<5;i++){
            float a=TAU*i/5;
            strut(pt(0,.808f,-.909f),pt(.174f*rsin(a),.79f,-.909f+.174f*rcos(a)),.023f,high?10:5,STEEL,GLASS);
        }
        strut(pt(0,.733f,-.909f),pt(0,.843f,-.909f),.049f,high?14:6,BAND,GOLD);
    }
    part(m);
    /* Recessed vent between the lamps and a rising diffuser under it. */
    float plate=style==MOCHI?-1.176f:style==MANTA?-1.347f:-1.294f;
    radiator(style==MOCHI?.437f:.497f,plate,style==MANTA?.257f:.211f,.079f,high?7:4,GLASS);
    aero(.196f,-1.17f,.592f,.174f,-.035f,.04f,GLASS,STEEL);
    for(int i=-2;i<=2;i++){
        float x=i*.108f;
        sweep(x,.175f,-1.383f,.013f,.069f,x*.82f,.153f,-1.073f,.01f,.033f,STEEL,INK);
    }
    part(m);
    if(style==COMET) aero(.232f,1.223f,.86f,.13f,.054f,-.074f,BODY,GLASS);
    if(style==MOCHI) aero(.303f,1.132f,.616f,.072f,.041f,-.149f,WHITE,STEEL);
    if(style==MANTA) aero(.192f,1.247f,.794f,.118f,.038f,-.27f,BAND,ACCENT);
    if(style==VORTEX)aero(.246f,1.213f,.469f,.106f,-.018f,-.291f,GLASS,ACCENT);
    if(style==BADGER){
        /* Exposed nudge bar, winch housing, upright returns and fairlead. */
        strut(pt(-.637f,.361f,1.301f),pt(.637f,.361f,1.301f),.041f,high?26:10,BAND,STEEL);
        strut(pt(-.251f,.516f,1.285f),pt(.251f,.516f,1.285f),.028f,high?22:8,GLASS,STEEL);
        block(0,.428f,1.292f,.13f,.044f,.04f,BAND,STEEL);
        rolled(0,.42f,1.346f,.089f,.032f,.013f,high?24:10,high?6:4,GLASS,STEEL);
        for(int s=-1;s<=1;s+=2){
            strut(pt(.242f*s,.283f,1.27f),pt(.242f*s,.527f,1.291f),.026f,high?16:6,STEEL,GLASS);
            if(high)rolled(.581f*s,.301f,1.284f,.042f,.044f,.009f,12,5,RED,BRAKE);
        }
    }
    part(m);
}
static void side_pod(int s){
    /* Oval intake flared out from the waist and curving in at the rear. */
    static const float x[]={.685f,.687f,.799f,.742f,.651f};
    static const float y[]={.387f,.384f,.483f,.429f,.346f};
    float w=style==COMET?.132f:.081f,h=style==VORTEX?.137f:.096f;
    int n=level==SHOW?26:12,first=nv;
    for(int i=0;i<=6;i++){
        float u=i/6.f;
        for(int j=0;j<n;j++){
            float a=TAU*j/n;
            float r=1-.62f*u*u-.43f*(1-u)*(1-u);
            node(s*(x[style]+r*w*rsin(a)),y[style]+r*h*rcos(a)-.078f*u,.505f-u*.991f);
        }
    }
    int nose=node(x[style]*s,y[style],.464f),rear=node(x[style]*s,y[style]-.078f,-.472f);
    for(int j=0;j<n;j++){
        int a=first+j,b=first+(j+1)%n;
        facet(nose,a,b,INK);
        for(int i=0;i<6;i++,a+=n,b+=n){
            int top=j<n/5||j>4*n/5;
            int c=top?LIP:j>n/3&&j<2*n/3?BAND:BODY;
            panel(a,b,b+n,a+n,i==0?STEEL:c);
        }
        facet(rear,a,b,BAND);
    }
}
static void headlight(int s){
    /* Separate lenses, bright centre and an optical trim ring. */
    static const float lens[][5]={
        {.54f,.302f,1.306f,.119f,.037f},
        {.545f,.385f,1.211f,.146f,.039f},
        {.389f,.642f,1.191f,.132f,.132f},
        {.535f,.395f,.931f,.101f,.054f},
        {.439f,.517f,1.108f,.147f,.147f}
    };
    const float *p=lens[style];
    int high=level==SHOW;
    int color=style==MOCHI||style==BADGER?GOLD:ICE;
    oval(s*p[0],p[1],p[2],p[3],p[4],.047f,high?22:10,high?6:3,color,WHITE);
    rolled(s*p[0],p[1],p[2]+.014f,p[3],p[4],.013f,high?28:12,high?6:4,STEEL,BAND);
    if(high){
        for(int j=-1;j<=1;j++)
            bezel(s*(p[0]+p[3]*.39f*j),p[1],p[2]+.042f,p[4]*.19f,1,color,WHITE,10);
    }
}
static void coach_side(Model *m,int s){
    int high=level==SHOW;
    /* Rolled exhaust flange, heat shield and paired cooling fins. */
    rolled(.312f*s,.347f,-1.334f,.124f,.124f,.014f,high?34:12,high?8:4,STEEL,GLASS);
    for(int i=0;i<(high?12:4);i++){
        float u=i*TAU/(high?12:4);
        float x=.312f*s+.153f*rsin(u),y=.347f+.153f*rcos(u);
        strut(pt(x,y,-1.236f),pt(x,y,-1.278f),high?.012f:.018f,high?8:5,GLASS,STEEL);
    }
    if(high){
        for(int i=0;i<3;i++)
            sweep(.526f*s,.18f+i*.055f,-1.282f,.05f,.012f,.548f*s,.22f+i*.052f,-1.087f,.06f,.012f,STEEL,GLASS);
    }
    part(m);
    /* Elevate the model-specific shape over the common bellhousing. */
    if(style==VORTEX){
        int count=high?14:8;
        float x=.614f*s;
        rolled(x,.652f,-1.43f,.211f,.211f,.024f,high?38:14,high?8:4,STEEL,ICE);
        for(int i=0;i<count;i++){
            float a=TAU*i/count,b=a+.46f;
            int q=nv;
            for(int j=0;j<3;j++){
                float u=a+(b-a)*j*.5f;
                float r=.066f+.065f*j;
                node(x+r*rsin(u),.652f+r*rcos(u),-1.469f+.022f*j);
                node(x+r*rsin(u+.22f),.652f+r*rcos(u+.22f),-1.455f+.018f*j);
                if(j)panel(q+2*j-2,q+2*j-1,q+2*j+1,q+2*j,j==2?GLASS:BAND);
            }
        }
        bezel(x,.652f,-1.472f,.075f,-1,STEEL,ICE,high?22:8);
        if(high)for(int j=0;j<5;j++)
            block(.9f*s,.779f,-.68f+j*.111f,.028f,.08f,.028f,ACCENT,SHADE);
    }else{
        float x=style==MANTA?.407f:style==BADGER?.467f:style==MOCHI?.473f:.464f;
        float y=style==MANTA?.478f:style==MOCHI?.496f:.513f;
        float z=style==MANTA?-1.327f:style==BADGER?-1.304f:style==MOCHI?-1.119f:-1.225f;
        rolled(x*s,y,z,style==MANTA?.173f:.096f,style==MANTA?.046f:.092f,
               .013f,high?32:12,high?7:4,RED,BRAKE);
        int count=style==MANTA?5:3;
        for(int i=0;i<count;i++){
            float u=(2.f*i+1-count)/count;
            float dx=style==MANTA?.145f:.071f;
            bezel(s*(x+dx*u),y,z-.012f,.021f,-1,BRAKE,RED,high?13:6);
        }
        if(style==BADGER){
            strut(pt(.57f*s,.728f,-1.143f),pt(.552f*s,1.262f,-.652f),.041f,high?22:7,BAND,STEEL);
        }else if(style==COMET){
            sweep(.871f*s,.984f,-1.322f,.023f,.155f,.856f*s,.902f,-.871f,.018f,.09f,LIP,BODY);
            block(.894f*s,1.021f,-1.156f,.008f,.02f,.129f,ACCENT,ACCENT);
        }else if(style==MOCHI){
            strut(pt(.481f*s,.501f,-1.047f),pt(.488f*s,.711f,-.895f),.023f,high?18:6,STEEL,WHITE);
        }else{
            strut(pt(.607f*s,.677f,-1.254f),pt(.685f*s,.858f,-1.109f),.026f,high?18:6,BAND,STEEL);
        }
    }
    part(m);
    headlight(s);
    side_pod(s);
    if(high){
        /* Mirror on a short swept arm, polished outer rim and blue glass. */
        strut(pt(.412f*s,.696f,.218f),pt(.616f*s,.862f,.154f),.019f,12,BAND,STEEL);
        oval(s*.667f,.874f,.147f,.114f,.063f,.049f,18,6,BODY,LIP);
        rolled(s*.667f,.874f,.115f,.083f,.04f,.009f,18,5,BAND,STEEL);
        oval(s*.667f,.874f,.112f,.081f,.036f,.018f,12,4,GLASS,VISOR);
    }
    part(m);
}
#ifndef KART_BAKE_MASKS
static const uint16_t chase_count[NCARS]={
7798,8498,8202,7970,8626,};
static const unsigned chase_hash[NCARS]={
0x7f67c90fu,0x50791780u,0x0f016becu,0x26082685u,0x2bae191bu,};
static const unsigned chase_mask[NCARS][(PLAYER_T+31)/32]={
    { /* COMET */
        0xffcfffffu,0xf7fdcfffu,0xcff3fccfu,0xf0cfd3f4u,0xf3fccfc3u,0xcff3fccfu,0xfccff7fdu,0xffff7003u,
        0xf2043f43u,0xbf7ff73fu,0xff3ff3fcu,0xffefffe3u,0xffefffefu,0xffefffefu,0xffefffefu,0xe7efe7efu,
        0xe78fe7efu,0x000f800fu,0x000c000eu,0x000c000cu,0xc00f000cu,0xe3efe2cfu,0xe7efe7efu,0xffefffefu,
        0xffefffefu,0xffefffefu,0xffefffefu,0x7fffffffu,0xffffffffu,0xfd0fd000u,0x00000fd0u,0x00000000u,
        0x00000000u,0x00000000u,0x00000000u,0xfd0fd0fdu,0x00000000u,0x00000000u,0x00000000u,0xffc00000u,
        0xff77ffbfu,0x0ff03f40u,0x000003f4u,0xf40ff000u,0xffdafe03u,0x07fffff7u,0xfffff0c1u,0xffef0421u,
        0x000045ffu,0xf8000000u,0x0405fdfcu,0x41041040u,0xc0c00010u,0x001f1fdfu,0x10400000u,0x00104104u,
        0xfbfc0000u,0x3fc3fc3fu,0xfc7fc3fcu,0xc3fc3fc3u,0x7fc7fc3fu,0xccc40ffdu,0xccccc4ccu,0xccfccffcu,
        0xcfcdfccfu,0x1c01c2bfu,0xf00f01f0u,0x00f00f00u,0x1c01c00eu,0xfcffd7fcu,0xcdfccfceu,0xabebfcefu,
        0x3f83f81fu,0x000003f8u,0x83f81f80u,0x7f43f83fu,0xfffffffdu,0xfff3ffffu,0xfc5fff1fu,0xc07ff01fu,
        0x05ff817fu,0x1ff807feu,0xff817fe0u,0xf817fe05u,0xebffe0ffu,0xffffffffu,0xffffffffu,0xffffffffu,
        0xfe3fffffu,0xfffffeffu,0x7fffcbffu,0xffffffffu,0x733a33b3u,0x2f70f73fu,0xffffdf3bu,0x8cccc40bu,
        0x02eec002u,0xffc02aa8u,0x7fffffffu,0xfffc7fffu,0xff87ffe1u,0xf847fe1fu,0x807fe01fu,0x07fe01ffu,
        0x7fe01ff8u,0xff83ff80u,0xfe3fff8fu,0xf3fffcffu,0x3fffcfffu,0xfff8ffffu,0xffefffe3u,0xffffffffu,
        0xffffffffu,0xa33b3fffu,0xaf73f733u,0xfff3b0f7u,0xee62bfffu,0xeeaa2aeeu,0xffffffeeu,0xfcffcfffu,
        0x8fdcffcfu,0xccccc002u,0xd550008cu,0xfcfced8du,0x7f3f9ffbu,0xe1f8fc7eu,0x1f8f87c3u,0xfefc7e3fu,
        0xffffffffu,0x00cccce7u,0xc4c40000u,0x3cc00000u,0xc411f3ccu,0xffcfdddcu,0xffd00affu,0xabffffffu,
        0xfffffffau,0xffffffffu,0xffffffffu,0x7fffcfefu,0xffffff7fu,0xcfcfffffu,0xeeaeee2fu,0xec22a42eu,
        0xcfdfeeaau,0xffec3fefu,0xffffffffu,0xffffcfcfu,0xffffffffu,0x13b7ffffu,0x7df7cf04u,0x3d0411dfu,
        0x3d3d3d3fu,0x2d2f0c0cu,0xe33d3d3fu,0x7ff1ffcfu,0x07e01ffcu,0x00000000u,0x00000000u,0x1e006000u,
        0xffffffffu,0xc7fffaffu,0x17ff07ffu,0x5ff01ffcu,0xff017dd0u,0xf007fc01u,0x017fc0dfu,0x1ffc05ffu,
        0xfffebff8u,0xffffffffu,0xffffffffu,0xffffffffu,0xffff8fffu,0xffffffffu,0xffdffff6u,0xecffffffu,
        0xcfdcce8cu,0xced3dc3du,0x03fffff7u,0xb0033310u,0x000aabbbu,0xfffffb00u,0xff9fffffu,0xf07ffe1fu,
        0x87ffc1ffu,0x07fc11ffu,0x7fc01ff0u,0xfc01ff00u,0xc01ff007u,0xe3ffa0ffu,0x3fffcfffu,0xfffcffffu,
        0xffeffff3u,0xf8ffff7fu,0xfffffbffu,0xffffffffu,0xffffffffu,0xcce8cecfu,0x3dc3dcfdu,0xfffffcedu,
        0xbbbbbabfu,0xfabbba8au,0xffffffaeu,0xf7ff3ff3u,0x3333ff3fu,0x73000033u,0xf3100455u,0xfeff3f3du,
        0x1f9fffffu,0xf0f87e3fu,0x8fc7e3e1u,0xfffe3f1fu,0x29ffffffu,0x33330000u,0x23000003u,0xf34f3031u,
        0x54003778u,0xaffff3ffu,0xfffffe00u,0xffeaffffu,0xffffffffu,0xffffffffu,0xf3ffffffu,0xdfdfdff3u,
        0xffffffffu,0x8bbbf3ffu,0x0bbbabbbu,0xaabb08a8u,0xfff3f7fbu,0x0fdfffffu,0xf3ffffffu,0xffffffffu,
        0xffffffffu,0xc104ffdfu,0x77df7df1u,0x4f4fc004u,0x030b4f0fu,0x4fcfcbc3u,0xf3f8cf4fu,0xff1ffc7fu,
        0x0001f007u,0x00000000u,0x00000000u,0x00078018u,
    },
    { /* MANTA */
        0x43ffffffu,0x0300cd0fu,0xcef3bcccu,0xfccff3fcu,0xf3fccff3u,0xcfd3f4cfu,0x00cc0300u,0x00000000u,
        0x00000000u,0x000003ffu,0x043f43f7u,0x7bff3932u,0x307300bfu,0xefffe3f4u,0xefffefffu,0xefffefffu,
        0xefffefffu,0xefe7efffu,0x8fe7efe7u,0x0f800fe7u,0x0c000e00u,0x0c000c00u,0x0f000c00u,0xefe2cfc0u,
        0xefe7efe3u,0xefffefe7u,0xefffefffu,0xefffefffu,0xefffefffu,0xffffffffu,0xffffff7fu,0x0fd000ffu,
        0x000fd0fdu,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x0fd0fd00u,0x000000fdu,0x00000000u,
        0x00000000u,0xc0000000u,0x77ffbfffu,0xf03f40ffu,0x0003f40fu,0x0ff00000u,0xdafe03f4u,0xfffff7ffu,
        0xfff0c107u,0xef0421ffu,0x0045ffffu,0x00000000u,0x05fdfcf8u,0x04104004u,0xc0001041u,0x1f1fdfc0u,
        0x40000000u,0x10410410u,0xfc000000u,0xc3fc3ffbu,0x3fc3fc3fu,0xfe3fc3fcu,0xc3fc3fc3u,0xeffffd7fu,
        0xfccffdffu,0xccfcefccu,0x01c2bc0fu,0x0f01f01cu,0xf00f00f0u,0x01c00e00u,0xffd7c01cu,0xfccfcefcu,
        0x03fcefcdu,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0xf8000000u,0x803fe00fu,0x03fe00ffu,
        0x3fc00ff8u,0xf8007f00u,0xf807fa01u,0x807fe01fu,0x07fe01ffu,0xffe03ff8u,0xffe3ffe8u,0xfe3fffcfu,
        0x83fff0ffu,0x3ffe0fffu,0xf800fff0u,0xc00be003u,0x00ff003fu,0x3a33b3feu,0x70f73f73u,0xffdf3b2fu,
        0xaaaa23ffu,0x00000022u,0x22eeeea0u,0xff80ff80u,0xfc0fff03u,0x80ffe03fu,0x07fe03ffu,0x7fe01ff8u,
        0xfe01ff80u,0xe01ff807u,0x83ff807fu,0x3ffe0fffu,0xfff0fffcu,0xfe0fff83u,0xe0fff83fu,0x0fff83ffu,
        0xbfe03ff8u,0xf803ff00u,0x3b3fe00fu,0x73f733a3u,0xf3b0f72fu,0x62bfffffu,0x0002eeeeu,0xeeea8000u,
        0x3f0fc2eeu,0x0fc3f0fcu,0xc3f0fc3fu,0xd0f43f0fu,0xfc3c0f03u,0xfffff3f0u,0xffffffffu,0x4ff3ffffu,
        0xfdfef43fu,0xfdcddcdfu,0xbfff08dfu,0xccccc002u,0xd550008cu,0x40f0ed8du,0x3f0f8001u,0xe1f8fc7eu,
        0x1f8f87c3u,0xf8fc7e3fu,0x87c7e3f1u,0x00000007u,0x00000000u,0x3cc00000u,0xfffff3ccu,0xff7fffffu,
        0x02afffffu,0xfffffe00u,0xff002bffu,0xffffffffu,0xffffffffu,0xf003dfffu,0xffdfdffbu,0xffffffffu,
        0x000003f3u,0xa90bbbabu,0xfbaabb08u,0xd00103d3u,0xf3cbd3d3u,0xf3f3f3f3u,0xffffffffu,0xffffffffu,
        0xddffffffu,0x00001dddu,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,
        0x00000000u,0x00000000u,0x00000000u,0xf8000000u,0x803fe00fu,0x03fe00ffu,0x3fc00ff8u,0xf4007f00u,
        0xf007f801u,0x007fc01fu,0x07fc01ffu,0xffe03ff0u,0xfff3fff8u,0xfe3fff8fu,0x83fff0ffu,0x3ffe0fffu,
        0xfc00fff0u,0xc00be003u,0x00ff803fu,0x3a33b3feu,0x70f73f73u,0xffdf3b0fu,0xa22aabffu,0x0000002au,
        0x2eee2aacu,0xff80ff80u,0xf80ffe03u,0x00ffc03fu,0x07fe03ffu,0x7fc01ff0u,0xfc01ff00u,0xc01ff007u,
        0x03ff007fu,0x3ffe0ffeu,0xfff0fffcu,0xfe0fff83u,0xe0fff83fu,0x0fff83ffu,0xffc03ff8u,0xf803ff00u,
        0x3b3fe00fu,0x73f733a3u,0xf3b4f70fu,0xaabfffffu,0x0002eeeeu,0xeeaac000u,0x3f0fc2eeu,0x0fc3f0fcu,
        0xc3f0fc3fu,0xc0f03f0fu,0xfc3c0f03u,0xfffff3f0u,0xffffffffu,0x03f3ffffu,0xfdfef02fu,0xfef3ef27u,
        0xffde006fu,0x0000ccccu,0x401155ccu,0xe0f0f7ccu,0x3f1f87c3u,0xe1f8fc7eu,0x1f8f87c3u,0xf8fc7e3fu,
        0x814003e1u,0x00000007u,0x00000000u,0x3cc00000u,0xffffe3cdu,0xffffffffu,0x00afffffu,0xfffffe00u,
        0xff002affu,0xffffffffu,0xffffffefu,0xf3f3ffffu,0xffdfdfdfu,0x0fffffffu,0x000003d0u,0xa80bbbabu,
        0xfbaabb08u,0xc3d3f3f7u,0x0bd3fbd3u,0xf3f3f000u,0xffffffffu,0xffffffffu,0xddffffffu,0x00001dddu,
        0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,
        0x00000000u,0x00000000u,
    },
    { /* BADGER */
        0xc0cff7fdu,0xc3f0cf43u,0xcff3fccfu,0xffcfffffu,0xffffcfffu,0xcfffffcfu,0xffcfffffu,0xf7fff007u,
        0xf2043f43u,0x0003ff3fu,0xf3bff303u,0xe3f33f33u,0xefe7efe7u,0xefffefe7u,0xefffefffu,0xefffefffu,
        0xefe7efe7u,0x0fe78fe7u,0x0e000f80u,0x0c000c00u,0x0c000c00u,0xcfc00f00u,0xefe3efe2u,0xefe7efe7u,
        0xefffefffu,0xefffefffu,0xeff7efffu,0xffe7efe7u,0xff7fffffu,0x00ffffffu,0xd0fd0fd0u,0x0000000fu,
        0x00000000u,0x00000000u,0x00000000u,0xfd000000u,0x00fd0fd0u,0x00000000u,0x00000000u,0x00000000u,
        0xbfffc000u,0x40ff77ffu,0xf40ff03fu,0x00000003u,0x03f40ff0u,0xf7ffdafeu,0xc107ffffu,0x21fffdf0u,
        0x7dffcf04u,0x00000045u,0xfcf80000u,0x400405fdu,0x10410410u,0xdfc0c000u,0x00001f1fu,0x04104000u,
        0x00001041u,0x1ff01c00u,0xfff07ff0u,0xfff1fffcu,0xffc3ffc3u,0xff83ff83u,0xff83ff83u,0xffc3ffc3u,
        0xfff8fff1u,0x0ff00ff0u,0xccc4cff0u,0xc4ccc00cu,0x08cc4cccu,0xeeeeccc4u,0xcfccffeeu,0xfcdfccfcu,
        0xc01c2bfcu,0x00f01f01u,0x0f00f00fu,0xc01c00e0u,0xcffd7fc1u,0xdfccfcefu,0xccffcefcu,0x0c400000u,
        0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0xeffff800u,0xfff73fffu,0xfc03ff10u,
        0xc03ff00fu,0x01ff807fu,0x1ff807feu,0xff807fe0u,0xf877fe1du,0xfffffbffu,0xffffffffu,0xffffffffu,
        0xfffbffffu,0xff3fffefu,0xfbfffeffu,0xffffebffu,0xffffffffu,0xf33a37b3u,0x6f70f73fu,0xffffdf3bu,
        0xaeeeeaafu,0xacccc000u,0xffffffeeu,0x7fffffffu,0xfffc7fffu,0xff07ffe1u,0xf877fe1fu,0x877fe1dfu,
        0x57fe0dffu,0xffe05ff8u,0xffa7ff81u,0xff7fffdfu,0xf7fffdffu,0xffff9fffu,0xffffffffu,0xffffffffu,
        0xffffffffu,0xffffffffu,0xa33b3fffu,0x0f73f733u,0xfff3b0f7u,0xceeabfffu,0xecc2aaeeu,0xfffffeaeu,
        0xd3fcf3d3u,0x036cfcceu,0x029b6400u,0x8cccc400u,0x8dd40000u,0xcbe4f0edu,0x7e7f3f9fu,0xc3e1f8fcu,
        0x3f1f8f87u,0xf3f8fc7eu,0x279fcfe7u,0x0000cc40u,0x00cdddc0u,0xcc3cc000u,0xeeaaeff3u,0xfffffffeu,
        0xbfffffffu,0xfffffc02u,0xffabffffu,0xffffffffu,0xffffffffu,0xfbffffffu,0xdfdffff3u,0xffffffffu,
        0x8bf3f3ffu,0x0bbbabbbu,0xaabb08a9u,0xfbf3f7fbu,0xffffffcfu,0xf3ffffffu,0xfffffff3u,0xdfffffffu,
        0x301dfdddu,0x3c71c71cu,0xf4fc005fu,0x000000f4u,0xfcfc2c00u,0x1ff8fcf4u,0xe1ff87feu,0x001ff87fu,
        0x00000000u,0x81fe03e8u,0xf87fe07fu,0x3fffefffu,0xff10ffe7u,0xf00ffc03u,0x407fc03fu,0x07dc01f7u,
        0x7de01ff0u,0xfc3dff08u,0xebfff0f7u,0xffffffffu,0xffffffffu,0xffffffffu,0xffeffffbu,0xfeffff3fu,
        0xebfffbffu,0xffffffffu,0x33b3ffffu,0xf73f733au,0xdf3b4f72u,0xeeafffffu,0xcc402eeeu,0xffeeac8cu,
        0xffffffffu,0x7ffe7fffu,0xffc1fff0u,0xfd1fff17u,0xc1dff077u,0x15ff077fu,0x5ff077fcu,0xff017fc0u,
        0xffdffea7u,0xfdffff7fu,0x9fffe7ffu,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,0x3fffffffu,
        0xf733a33bu,0xb4f78f73u,0xfffffdf3u,0x82eeeeeau,0xbbeeeeeau,0xf3d3fffeu,0xfcef73ffu,0x20001b6cu,
        0x000cccdbu,0x0015cc00u,0xf0f7cc40u,0x3f9fcbe4u,0xf8fc7e7fu,0x8f87c3e1u,0xfc7e3f1fu,0xcfe7e3f8u,
        0x4000279fu,0x00800cccu,0xdddccc00u,0xffe3cd3cu,0xfeee62ffu,0xffffffffu,0xff80efffu,0xffffffffu,
        0xffffffffu,0xffffffffu,0xffffffffu,0xdff3f3ffu,0xffffdfdfu,0xf3ffffffu,0xabbb8bbbu,0x08a80bbbu,
        0xf7fbaabbu,0xfffffff3u,0xffffcfdfu,0xfff3f3ffu,0xffffffffu,0xdddddfffu,0xdf7c301du,0x00471c71u,
        0xf4f4fcf4u,0x00000030u,0xf4f4fc00u,0x87fe1ff8u,0xf87fe1ffu,0x0000001fu,0x03f80040u,0xe0ff81feu,
        0x0000007fu,
    },
    { /* VORTEX */
        0x40cff3fcu,0x0100cd03u,0x080200c4u,0xc00c0340u,0xc3f0cf03u,0xcff3fccfu,0xfccfffffu,0xf7cf3003u,
        0xf2043f43u,0x2b73f43fu,0xfe3fffffu,0xfefffeffu,0xfefffeffu,0xfefffeffu,0x7efffeffu,0x7efe7efeu,
        0x00fe78feu,0x00e000f8u,0x00c000c0u,0x00c000c0u,0x2cfc00f0u,0x7efe3efeu,0xfefe7efeu,0xfefffeffu,
        0xfefffeffu,0xfefffeffu,0xfffffeffu,0xfff7ffffu,0x000fffffu,0xfd0fd0fdu,0x00000000u,0x00000000u,
        0x00000000u,0x00000000u,0x0fd00000u,0x000fd0fdu,0x00000000u,0x00000000u,0x00000000u,0xfbfffc00u,
        0xf40ff77fu,0x3f40ff03u,0x00000000u,0xe03f40ffu,0xff7ffdafu,0x0c107fffu,0x421fffffu,0x5ffffef0u,
        0x00000004u,0xdfcf8000u,0x0400405fu,0x01041041u,0xfdfc0c00u,0x000001f1u,0x10410400u,0x00000104u,
        0xcfffffc0u,0x0e03f8ffu,0x70000000u,0xeffc3fc0u,0xfffffeffu,0xfccfccffu,0xfcfcdfccu,0x01c01c2bu,
        0x0f00f01fu,0xe00f00f0u,0xc1c01c00u,0xefcffd7fu,0xfcdfccfcu,0x00003fceu,0x80780100u,0x0000000fu,
        0x000f0078u,0x00000000u,0x80ffe000u,0x0ffe03ffu,0xffc03ff0u,0xfc03ff00u,0xe01ff807u,0x01ff807fu,
        0x1ff807feu,0xff817fe0u,0xfebffe0fu,0xfeffffffu,0xcffffbffu,0xfffc3fffu,0xff83ffe0u,0xf83ffe0fu,
        0x03ffc0bfu,0x3ff80ffeu,0xf733a33bu,0xb2f70f73u,0x3ffffdf3u,0x00000000u,0x00000000u,0xfffc0000u,
        0xf7ffffffu,0x03ffc7ffu,0x3ff80ffeu,0xff807fe0u,0xf807fe01u,0x807fe01fu,0x77fe0dffu,0xfffbfff8u,
        0xffffffffu,0xffbfffffu,0xf3fffeffu,0x3fff8fffu,0xfff8fffeu,0xffefffe3u,0xffffffbfu,0x3a33b3ffu,
        0x72f73f73u,0xffff3b0fu,0xeee62bffu,0x0000002eu,0xfffffffcu,0xf3ffffffu,0xf30ff3dfu,0xf3003b0fu,
        0x3fdfcc0fu,0xffffffffu,0xccc002bfu,0x40008cccu,0xf0ed8dd5u,0x3f9fcbe4u,0xf8fc7e7fu,0x8f87c3e1u,
        0xfc7e3f1fu,0xffe7e3f8u,0x000027dfu,0x00000000u,0xc0000000u,0x7ff3cc3cu,0x000ff800u,0xffff0000u,
        0xfffd00afu,0xaaffffffu,0xffffffffu,0xffffffffu,0xbfffffffu,0xfdffff3fu,0xfffffffdu,0xbf3d3ffdu,
        0xbbbabbb8u,0xabb08a90u,0x3f3f3fbau,0xffffffffu,0xffffffffu,0xff3f3fffu,0xffffffffu,0x7000ffffu,
        0x0410471cu,0xd3d2f000u,0x00000003u,0x80000000u,0x0c001340u,0x07c00f00u,0x000001f0u,0x00000000u,
        0x00000000u,0xf8000000u,0x80ffe03fu,0x0ffc03ffu,0xffc03ff0u,0xdc01ff00u,0xc01ff007u,0x01ff007fu,
        0x5ff007fcu,0xff81ffc0u,0xffffffebu,0xffffffffu,0x8ffff3ffu,0xfff83fffu,0xff83ffe0u,0xf02ffe0fu,
        0x03ff80ffu,0xe8cecffeu,0xc3dcfdccu,0xff7ced3du,0x00000fffu,0x00000000u,0x00000000u,0xffffffffu,
        0xe1fff9ffu,0x03ff00ffu,0x1ff80ffcu,0xff007fc0u,0xf007fc01u,0x097fc01fu,0xfffc3dffu,0xfffffffau,
        0xffffffffu,0xffffffffu,0xe3fffcffu,0x3fff8fffu,0xfff8fffeu,0xfffffffbu,0xecffffffu,0xcfdcce8cu,
        0xced3dc3du,0xabffffffu,0x000bbbbbu,0xfaef0000u,0xfdffffffu,0x4cffdcffu,0x4dfd0dffu,0xf303fc03u,
        0xffffcfffu,0x333fffffu,0x73000023u,0xf3100055u,0xe2ff3f3du,0x1f9fcfe7u,0xf0f87e3fu,0x8fc7e3e1u,
        0xf8fe3f1fu,0x09e7f3f9u,0x00000000u,0x00000000u,0xf34f3000u,0xfe001bf8u,0xc0000003u,0x400bffffu,
        0xffffffffu,0xfffffaffu,0xffffffffu,0xffffffffu,0x7fcf4fffu,0xffff7f7fu,0xcfffffffu,0xaeee2eefu,
        0x22a02eeeu,0xdfeeaaecu,0xffffffcfu,0xffffffffu,0xcfcfffffu,0xffffffffu,0x3fffffffu,0x70410400u,
        0x9000071cu,0x00000010u,0x08000000u,0x00f4f4fcu,0x03c00300u,0x007c01f0u,0x00000004u,0x00000000u,
        0x00000000u,0x00000000u,
    },
    { /* MOCHI */
        0xffcff3fcu,0xf6fdcfffu,0xcf43d0cbu,0xc0cf03c0u,0xf3fccf03u,0xcff3fccfu,0xc0cff3fcu,0x03c0cf03u,
        0xcf03c0cfu,0x00000000u,0x00000000u,0x3003f000u,0x3f43f7ffu,0x003f7204u,0x00003ff0u,0xfefffe3fu,
        0xfefffeffu,0xfefffeffu,0xfefffeffu,0x7efe7effu,0x78fe7efeu,0x00f800feu,0x00c000e0u,0x00c000c0u,
        0x00f000c0u,0x3efe2cfcu,0x7efe7efeu,0xfefffefeu,0xfefffeffu,0xfefffeffu,0xfefffeffu,0xffffffffu,
        0xfffffff7u,0xd0fd000fu,0x0000fd0fu,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0xd0fd0fd0u,
        0x0000000fu,0x00000000u,0x00000000u,0xfc000000u,0xf77ffbffu,0xff03f40fu,0x00003f40u,0x40ff0000u,
        0xfdafe03fu,0x7fffff7fu,0xffff0c10u,0xfef0421fu,0x00045fffu,0x80000000u,0x405fdfcfu,0x10410400u,
        0x0c000104u,0x01f1fdfcu,0x04000000u,0x01041041u,0xbf800000u,0xf83f83f8u,0x83f87f83u,0x3f83f83fu,
        0xfc3f83f8u,0x0cffffc7u,0xcfcec0ccu,0x1c2bfefcu,0xf01f01c0u,0x00f00f00u,0x1c00e00fu,0xfd7fc1c0u,
        0xccfcefcfu,0x3fcefcdfu,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x80000000u,0x03fe00ffu,
        0x3ff80ffeu,0xff00ffc0u,0xf007fc01u,0x807fe01fu,0x07fe01ffu,0x7fe01ff8u,0xfe03ff80u,0xfe3ffe8fu,
        0xf3fffcffu,0x3fffcfffu,0xfff0ffffu,0xc00fffe3u,0x00bf803fu,0x0ff803feu,0xa33b3fe0u,0x0f73ff33u,
        0xfdf3b0f7u,0xeeaabfffu,0xddc00aaeu,0xfffeeaddu,0xe00fe002u,0xc0ffe03fu,0x0fff03ffu,0x7fc03ff0u,
        0xfe01ff80u,0xe01ff807u,0x01ff807fu,0x3ff807feu,0xffe8fff0u,0xff8fffe3u,0xe0fffc3fu,0x0fff83ffu,
        0xfff03ffeu,0xf803ff00u,0x003fc00bu,0xb3e000feu,0x3f733a33u,0x3b0f70f7u,0xa3ffffffu,0x002aaaa2u,
        0xeea80000u,0xfdffeeeeu,0xfc3f4ff3u,0x3f0fc3f0u,0x0fc3f0fcu,0x03d0f43fu,0xf0fc3f0fu,0xfc3f0fc3u,
        0x7fcff3fcu,0x0ff3fdffu,0x0340f03du,0xf1ed3f0fu,0x036dffcfu,0xffdb6000u,0x2bfff7ffu,0xccccc400u,
        0xdd540008u,0xbfcfced8u,0xe7f3f9ffu,0x3e1f8fc7u,0xf1f8f87cu,0xffefc7e3u,0x7fffffffu,0x00000002u,
        0x00000000u,0xc3cc0000u,0x22eeef3cu,0xfcffeec4u,0x00000000u,0xffffffffu,0xffffffeau,0xffffffffu,
        0xffffffffu,0xfffcfeffu,0xfffff7f7u,0xfcffffffu,0xeaeee2fcu,0xc22a42eeu,0xfdfeeaaeu,0xffcbfefcu,
        0xffffd3f7u,0xfffdfcffu,0xffffffffu,0x777b13ffu,0xc71c70c0u,0xf0003c71u,0x0003d3d3u,0xa0000000u,
        0x03f3d3f2u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00800000u,0x803fe000u,0x03ff00ffu,
        0x3ff00ffcu,0xf7007fc0u,0x7007fc01u,0x007fc01fu,0x07fc01f7u,0xffc01ff0u,0xffe3ff00u,0xff3fffcfu,
        0xf3fffcffu,0x3fffcfffu,0xfff8fffcu,0xc00ff043u,0x00ff802fu,0xcff803feu,0xfdcce8ceu,0xed3dc3dcu,
        0xaffffa7cu,0x02bfbbaau,0xaaf77770u,0xf800fff8u,0xf80ff803u,0x00ffe03fu,0x0ffc03ffu,0x7fc01ff8u,
        0xfc01ff00u,0xe01ff007u,0x01ff007fu,0x3ff80ffcu,0xfffcfffeu,0xff0fffe3u,0xe0fff83fu,0x0fff83ffu,
        0xffc03ffeu,0xf0025e00u,0x003f800fu,0xce8cecfcu,0xde3dcfdcu,0xffffcec3u,0xaaaaaaffu,0x0000000au,
        0xfbbbbaabu,0xd3fcff7fu,0xf0fc3f0fu,0xfc3f0fc3u,0x3c0fc3f0u,0x0fc340f0u,0xc3f0fc3fu,0xfcff3f0fu,
        0xff7fdff3u,0x3c0f03fcu,0x8fc3c0c0u,0x3ff3fc3du,0xc80000dbu,0xfffffff6u,0x023333ffu,0x05573000u,
        0xf3df3100u,0xffffeff3u,0xe3f1f9ffu,0x3e1f0f87u,0xf1f8fc7eu,0xffffcfe3u,0x00009fffu,0x00000000u,
        0x00000000u,0xbb8f34f3u,0xfbbbb902u,0x00003f3fu,0xffffc000u,0xffffbfffu,0xffffffffu,0xffffffffu,
        0x3f3fffffu,0xfdfdfdffu,0xffffffffu,0xb8bbbf3fu,0x80bbbabbu,0xbaabb08au,0x7dff3f7fu,0xf2fdfdbeu,
        0x7f3f7fffu,0xffffffffu,0xc4ffffffu,0x3c300dccu,0x071c71c7u,0xf4fcfc00u,0x00000030u,0xf4bc0000u,
        0x000000f4u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,
    },
};
#endif
