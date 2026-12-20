/* Conservative skyline proxies. Preserve the negative space beneath the
   viaducts, the bore of the collector, and the local spires and roof forms. */
static unsigned darken(unsigned c){return blend(c,0x102038,62);}
static void slab(float x,float y,float z,float w,float h,float l,unsigned c){
    int a[8];
    for(int i=0;i<8;i++)a[i]=vp(x+(i&1?w:-w),y+(i&2?h:0),z+(i&4?l:-l));
    vq(a[0],a[1],a[3],a[2],c);
    vq(a[4],a[5],a[7],a[6],blend(c,0x23263a,29));
    vq(a[0],a[2],a[6],a[4],darken(c));
    vq(a[1],a[3],a[7],a[5],blend(c,0xffefd2,22));
    vq(a[2],a[3],a[7],a[6],blend(c,0xffefd2,52));
    if(y>2.6f)vq(a[0],a[1],a[5],a[4],darken(c));
}
static void peak_lod(float x,float y,float z,float r,float h,unsigned c){
    int apex=vp(x+.12f*r,y+h,z-.12f*r);
    int a[6];
    for(int i=0;i<6;i++)a[i]=vp(x+r*rcos(i*1.04719755f),y,z+r*rsin(i*1.04719755f));
    for(int i=0;i<6;i++)vf(apex,a[i],a[(i+1)%6],i>1&&i<4?darken(c):c);
}
static void pine_lod(float x,float z,float h,float w,int snow){
    peak_lod(x,-.49f,z,w,h*.75f,snow?0x435f68:0x28453a);
    peak_lod(x,h*.35f,z,w*.82f,h*.46f,snow?0x79989e:0x3c6348);
    peak_lod(x,h*.6f,z,w*.57f,h*.4f,snow?0xd5e4e7:0x54754d);
}
static void shoulder_lod(float x,float z,float w,float h,unsigned side,unsigned crest){
    int low[5],high[5],top=vp(x-.13f*w,h,z+.09f*w);
    for(int i=0;i<5;i++){
        float a=1.2566371f*i+.27f*x,u=w*rcos(a),v=w*rsin(a);
        low[i]=vp(x+u,-.68f,z+v);
        high[i]=course_id==MESA?vp(x+.74f*u-.12f*w,h*.95f,z+.66f*v):
            vp(x+.54f*u-.12f*w,h*(.61f+.08f*(i%3)),z+.48f*v);
    }
    for(int i=0;i<5;i++){
        int j=(i+1)%5;
        vq(low[i],low[j],high[j],high[i],i==1||i==2?darken(side):side);
        vf(high[i],high[j],top,i==2?darken(crest):crest);
    }
}
static void gable_lod(float y,float w,float l,float rise,unsigned tile,unsigned fascia){
    int a[2][3];
    for(int i=0;i<2;i++){
        float z=i?l:-l;
        a[i][0]=vp(-w,y,z);a[i][1]=vp(0,y+rise,z);a[i][2]=vp(w,y,z);
        vf(a[i][0],a[i][1],a[i][2],fascia);
    }
    for(int i=0;i<2;i++)
        vq(a[0][i],a[0][i+1],a[1][i+1],a[1][i],i?tile:darken(tile));
    vq(a[0][0],a[0][2],a[1][2],a[1][0],darken(fascia));
}
static void bank_lod(int snow,int ridge,unsigned rock){
    float h=ridge?(course_id==FROST?30.39f:20.86f):20.07f;
    unsigned crest=snow?0xe2ecef:course_id==MESA?0xe2ad72:0xac5938;
    shoulder_lod(.38f,.31f,3.39f,h,rock,crest);
    shoulder_lod(-2.65f,.83f,2.27f,14.89f,darken(rock),crest);
    shoulder_lod(-.94f,-2.52f,2.38f,10.f,rock,crest);
    shoulder_lod(-2.95f,-.44f,1.93f,.74f*h,rock,crest);
    shoulder_lod(2.61f,1.79f,1.85f,ridge&&course_id==FROST?16.47f:11.3f,darken(rock),crest);
}
static void portico_lod(int garden){
    unsigned stone=garden?0x757468:0x93877c,beam=garden?0x874235:0x805944;
    /* Split the arch into a spring course, a crown and the two piers. */
    for(int j=-1;j<=1;j+=2){
        slab(0,-.68f,3.85f*j,1.71f,4.2f,.51f,stone);
        slab(0,3.72f,3.66f*j,1.72f,3.56f,.16f,beam);
        for(int i=-1;i<=1;i+=2){
            float x=i*1.61f;
            vf(vp(x,.04f,j*3.45f),vp(x,2.95f,j*3.45f),vp(x,2.95f,j*1.37f),darken(stone));
            float u=i*1.55f;
            if(j>0)vq(vp(u-.21f,3.66f,0),vp(u+.21f,3.66f,0),
               vp(u+.21f,7.27f,0),vp(u-.21f,7.27f,0),beam);
        }
    }
    slab(0,2.81f,0,1.87f,.97f,4.43f,stone);
    gable_lod(7.21f,2.35f,4.53f,1.76f,garden?0x2e4748:0x724832,beam);
}
static void light_lod(void){
    unsigned white=0xebe1c7,red=0xa84534;
    const float levels[]={-.7f,1.61f,6.4f,8.42f,12.05f,13.46f};
    const float radius[]={3.63f,3.28f,2.74f,2.52f,2.12f,3.17f};
    int row[2][6];
    for(int i=0;i<6;i++){
        int *v=row[i&1],*old=row[(i+1)&1];
        for(int j=0;j<6;j++){
            float a=j*1.04719755f;
            v[j]=vp(radius[i]*rcos(a),levels[i],radius[i]*rsin(a));
        }
        if(i){
            unsigned c=i==3?red:i==1||i==5?darken(white):white;
            for(int j=0;j<6;j++){
                int k=(j+1)%6;
                vq(old[j],old[k],v[k],v[j],j==2||j==3?darken(c):c);
            }
        }
    }
    slab(0,13.42f,0,1.72f,3.23f,1.72f,0xffdb86);
    peak_lod(0,16.65f,0,2.47f,1.88f,red);
    slab(0,18.3f,0,.23f,1.43f,.23f,0xb8965e);
}
static void vista_far(int k){
    int ice=course_id==FROST||course_id==AURORA;
    int city=course_id==NEON||course_id==ORBIT;
    int arid=course_id==MESA||course_id==EMBER;
    int coast=course_id==LAGOON,garden=course_id==SAKURA||course_id==JADE;
    unsigned rock=ice?0x687c90:course_id==MESA?0xbd805a:course_id==EMBER?0x634644:0x827d70;
    unsigned green=course_id==JADE?0x426852:course_id==SAKURA?0xce8596:0x587346;
    switch(k){
    case 0:
        if(coast){
            slab(0,-.66f,0,.19f,5.34f,.19f,0x826043);
            for(int i=0;i<9;i++){
                float x=rcos(i*.6981317f),z=rsin(i*.6981317f);
                int a=vp(0,4.65f,0),b=vp(x-.33f*z,5.3f,z+.33f*x);
                int c=vp(1.83f*x,4,1.83f*z),d=vp(x+.33f*z,5.3f,z-.33f*x);
                vf(a,b,d,0x506c3f);vf(b,c,d,0x799156);
            }
            vq(vp(.09f,-.61f,.26f),vp(.29f,-.61f,.31f),vp(.94f,2.94f,.54f),vp(.71f,2.94f,.49f),0x765440);
            peak_lod(.79f,2.39f,.51f,.99f,.96f,0x688441);
        }else if(city){
            slab(0,-.67f,0,.8f,3.03f,1.31f,course_id==NEON?0x485277:0xa8b4c0);
            slab(0,.58f,0,.52f,1.36f,1.36f,0x292c33);
            slab(-.44f,2.32f,.32f,.34f,1.34f,.76f,0x43495e);
            slab(-.44f,3.42f,.32f,.41f,.34f,.84f,theme->accent);
        }else if(arid){
            shoulder_lod(0,0,1.52f,4.31f,rock,0xc58961);
            shoulder_lod(-.95f,.2f,.88f,3.84f,darken(rock),0xc28253);
            shoulder_lod(.43f,.91f,.87f,2.18f,rock,0xb57444);
        }else if(ice||course_id==JADE){
            pine_lod(0,0,6.36f,1.65f,ice);
            pine_lod(.34f,-.98f,3.52f,.78f,ice);
            pine_lod(-.22f,1,4.16f,.74f,ice);
        }else{
            slab(0,-.7f,0,.28f,4.65f,.28f,0x69503d);
            for(int i=0;i<4;i++){
                float a=i*1.5708f+.31f;
                peak_lod(.89f*rcos(a),2.76f,.89f*rsin(a),1.05f,2.6f+.25f*(i&1),i&1?green:darken(green));
            }
            peak_lod(-.19f,3.65f,-.25f,1.47f,2.55f,blend(green,0xfff0d8,71));
        }
        break;
    case 1:{
        float h=city?12:arid?7:9;
        unsigned steel=city?0x475066:arid?0x70504a:0x665342;
        for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
            vq(vp(i*2-.32f,-.68f,j*2),vp(i*2+.32f,-.68f,j*2),
               vp(i*2+.32f,h,j*2),vp(i*2-.32f,h,j*2),steel);
            vq(vp(j*2,.36f,i*2),vp(j*2,.93f,i*2),vp(j*2,h,-i*2),vp(j*2,h-.56f,-i*2),steel);
            vq(vp(i*2,.36f,j*2),vp(i*2,.93f,j*2),vp(-i*2,h,j*2),vp(-i*2,h-.56f,j*2),steel);
        }
        slab(0,h,0,3.14f,arid?5.46f:1.8f,3.14f,city?0x9ab3c4:arid?0xa86a53:0xd8bc95);
        if(arid){
            peak_lod(0,h+5.46f,0,3.23f,1.72f,0x76635c);
            slab(0,h+7.09f,0,.17f,.74f,.17f,steel);
        }else{
            slab(0,h+1.8f,0,2.6f,2,2.6f,0x405364);
            if(city){
                slab(0,h+3.8f,0,.33f,6.58f,.33f,0x737887);
                slab(0,h+6.68f,0,.94f,2.35f,.5f,theme->accent);
            }else peak_lod(0,h+3.65f,0,4,2.51f,ice?0xe5ecf3:coast?0x346368:0x664a43);
        }
        break;
    }
    case 2:
        if(city||coast){
            unsigned glass=coast?0x73a1aa:course_id==NEON?0xc69274:0x7c9ebd;
            slab(0,-.68f,0,3.28f,18.68f,3.13f,coast?0xd4c6b0:0x41485d);
            for(int i=0;i<6;i++)for(int j=-1;j<=1;j+=2){
                float y=i*3.f+.68f,z=j*3.2f,x=j*3.36f;
                vq(vp(-2.9f,y,z),vp(2.9f,y,z),vp(2.9f,y+1.76f,z),vp(-2.9f,y+1.76f,z),
                   i%3?glass:darken(glass));
                if(i%2)vq(vp(x,y,-2.7f),vp(x,y,2.7f),vp(x,y+1.76f,2.7f),vp(x,y+1.76f,-2.7f),glass);
            }
            slab(.47f,18,0,1.91f,2.53f,2.13f,coast?0xc2a489:0x363d50);
            slab(-2.61f,-.62f,-2.27f,1.14f,21.51f,1.09f,coast?0xdbbc96:0x67617d);
            if(coast)gable_lod(20.51f,2.54f,2.39f,1.35f,0x954b35,0xb69065);
        }else if(arid||course_id==AURORA)bank_lod(ice,0,rock);
        else{
            pine_lod(-1.8f,.81f,10.92f,2.77f,ice);
            pine_lod(1.47f,1.85f,8.62f,2.38f,ice);
            pine_lod(.08f,-2,6.91f,2.36f,ice);
            peak_lod(2.16f,.23f,-.88f,1.52f,5.76f,green);
        }
        break;
    case 3:
        shoulder_lod(.33f,0,1.47f,1.17f,rock,ice?0xc8dbe7:0xab9477);
        for(int i=-1;i<=1;i+=2)
            shoulder_lod(-.57f,i*.78f,.91f,1.76f,arid?0x895848:ice?0x728b9c:green,
                         arid?0xca8851:ice?0xe4edf0:blend(green,0xffefd6,56));
        if(city){
            slab(.3f,-.69f,0,.29f,2.66f,.31f,0x41495a);
            slab(.3f,1.89f,0,.38f,.5f,.35f,theme->accent);
        }
        break;
    case 4:
        if(city||course_id==EMBER){
            slab(0,-.67f,0,.79f,3.03f,1.32f,course_id==NEON?0x485277:0x78838a);
            slab(-.35f,2.36f,-.56f,.16f,3.57f,.16f,0x898e9b);
            slab(-.35f,4,-.56f,.08f,.29f,.72f,theme->accent);
            slab(.68f,4.1f,-.56f,.18f,1.37f,.31f,theme->accent);
        }else if(course_id==CLOVER||course_id==MESA){
            slab(0,-.69f,0,1.1f,2.03f,1.09f,rock);
            for(int i=-1;i<=1;i+=2)slab(0,1.34f,i*1.22f,.13f,2.31f,.13f,0x71482d);
            slab(0,2.57f,0,.15f,.27f,1.52f,0x71482d);
            gable_lod(3.52f,1.12f,1.5f,.78f,arid?0xb95b38:0x39554d,0x71482d);
        }else{
            float h=garden?2.18f:coast?3.95f:3.32f;
            slab(0,-.72f,0,.46f,h+.87f,.46f,coast?0xc7b699:0x707982);
            slab(0,-.71f,0,.69f,1.42f,.69f,0x565a63);
            slab(0,h+.15f,0,.56f,1,.56f,course_id==AURORA?0x9ee6dc:0xffce77);
            peak_lod(0,h+1.14f,0,garden?1.15f:.92f,1.01f,coast?0xb44131:0x414a56);
        }
        break;
    case 5:
        if(ice||coast){
            float y=coast?1.19f:.48f;
            slab(0,-.71f,0,2.53f,y+4.86f,2.69f,coast?0xd8c3a2:0x905741);
            gable_lod(y+4.15f,3.16f,3.2f,coast?1.41f:2.68f,coast?0xa85739:0xd2e1e8,0xb38665);
            for(int i=-1;i<=1;i+=2)slab(0,y+1.33f,i*2.75f,2,1.26f,.11f,coast?0x598899:0xe3b57f);
            if(coast){
                slab(.39f,5.89f,1.3f,.1f,2.8f,.1f,0x456767);
                vf(vp(.39f,8.69f,1.31f),vp(.39f,7.79f,1.31f),vp(1.91f,8.24f,1.31f),0xd7493d);
            }else slab(1.45f,4.6f,-1.68f,.34f,3.44f,.36f,0x765447);
        }else if(city||arid){
            for(int i=-1;i<=1;i+=2){
                float h=i>0?10.7f:9;
                slab(i*1.78f,-.61f,0,1.42f,h+.61f,1.42f,arid?0x9b7763:0x8597a8);
                slab(i*1.78f,h,0,.45f,2.91f,.45f,0x5c6269);
                slab(i*1.78f,h-1.59f,0,1.49f,.39f,1.49f,theme->accent);
            }
            slab(0,5.87f,2.27f,2.64f,.34f,.33f,0x7e8382);
        }else portico_lod(garden);
        break;
    case 6:
        if(city){
            slab(0,-.66f,0,3.48f,3.3f,3.47f,0x606779);
            slab(0,2.62f,0,1,6.4f,1.24f,0x474961);
            int row[14][2];
            for(int i=0;i<14;i++)for(int j=0;j<2;j++){
                float a=i*.44879895f,r=j?4.73f:3.74f;
                row[i][j]=vp(.63f*r*rcos(a),12.67f+r*rsin(a),.77f*r*rcos(a));
            }
            for(int i=0;i<14;i++)vq(row[i][0],row[i][1],row[(i+1)%14][1],row[(i+1)%14][0],
                i%3?0x939eab:theme->accent);
            for(int i=-1;i<=1;i+=2)
                slab(1.81f*i,1.67f,2.21f*i,.29f,8.36f,.31f,0x7a8899);
            int blades=course_id==NEON?6:8;
            for(int i=0;i<blades;i++){
                float a=i*(6.28318531f/blades);
                float t=a+(course_id==NEON?.02f:.34f);
                vf(vp(0,12.67f,0),vp(2.4f*rcos(t),12.67f+3.79f*rsin(t),2.92f*rcos(t)),
                   vp(2.4f*rcos(t+.21f),12.67f+3.79f*rsin(t+.21f),2.92f*rcos(t+.21f)),theme->accent);
            }
        }else if(arid||ice)bank_lod(ice,1,rock);
        else if(coast)light_lod();
        else if(!garden){
            for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
                float x=2.53f*i,z=2.51f*j;
                vq(vp(x-.36f,-.7f,z),vp(x+.36f,-.7f,z),vp(x+.36f,9.39f,z),vp(x-.36f,9.39f,z),0x495d56);
                vq(vp(x,1.18f,z),vp(x,1.84f,z),vp(-x,9.37f,z),vp(-x,8.71f,z),0x495d56);
            }
            slab(0,-.7f,0,2.63f,2.29f,2.4f,0x9e8360);
            slab(0,9.37f,0,3.58f,.46f,3.58f,0x495d56);
            slab(0,9.83f,0,3.04f,6.62f,3.04f,0x906543);
            peak_lod(0,16.45f,0,3.78f,3.28f,0x47655f);
        }
        else{
            for(int i=0;i<3;i++){
                float y=1+4.24f*i,r=3.47f-.49f*i;
                slab(0,i?y:-.7f,0,r-.73f,i?3.43f:5.13f,r-.73f,course_id==JADE?0x936444:0xad4b3c);
                int a[4],b[4],top=vp(0,y+(i==2?7.53f:5.90f),0);
                for(int j=0;j<4;j++){
                    float x=j==0||j==3?-r:r,z=j<2?-r:r;
                    a[j]=vp(x,y+3.43f,z);b[j]=vp(x,y+3.03f,z);
                }
                for(int j=0;j<4;j++){
                    int k=(j+1)%4;
                    vf(a[j],a[k],top,j&1?0x374f51:0x283641);
                    vq(b[j],b[k],a[k],a[j],0x553b2c);
                }
            }
            slab(0,16.45f,0,.21f,3.28f,.21f,0xc6a367);
        }
        break;
    case 7:
        if(city||coast){
            slab(0,-.68f,0,1.07f,1.85f,1.24f,0x797a78);
            for(int i=-1;i<=1;i+=2)slab(i*.53f,1.17f,0,.44f,1.48f,.44f,
                coast?0x267880:course_id==NEON?0x934c6f:0xb36948);
            for(int i=-1;i<=1;i+=2)slab(-1.14f,.11f,i*1.18f,.11f,2.74f,.097f,0x3d474a);
            slab(-1.14f,2.85f,0,.11f,.12f,1.26f,0xceb372);
        }else{
            shoulder_lod(0,0,1.49f,1.13f,rock,0x9f907a);
            for(int i=0;i<3;i++){
                float x=.95f*rcos(i*2.0943951f),z=.95f*rsin(i*2.0943951f);
                if(ice)pine_lod(x,z,2.21f+i*.76f,.83f,1);
                else peak_lod(x,.1f,z,.83f,2.14f,arid?0x857453:green);
            }
        }
        break;
    }
}
