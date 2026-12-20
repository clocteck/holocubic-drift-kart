/* Offline geometry QA. Inspect the generated road mesh before the
   standalone decorations pass repacks the shared renderer arena. */
#include "kart.h"
#include "tracks.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

enum { LIMIT=16384, WIDTH=KART_WIDTH, HEIGHT=KART_HEIGHT };
static uint16_t atlas[16][1024];
static _Alignas(16) uint16_t rgb[WIDTH*HEIGHT],depth[WIDTH*HEIGHT];
static uintptr_t ws[2][STREAM_BYTES/sizeof(uintptr_t)];
static unsigned char bmp[HEIGHT*NTRACK][WIDTH*4*3];
static V center[LIMIT+1];
static float widths[LIMIT+1];
typedef struct { V p[8]; int n; float xmin,xmax,zmin,zmax; } Poly;
static Poly road[LIMIT];
static int metres[LIMIT], sections;

static float orient(V a,V b,V c){
    return (b.x-a.x)*(c.z-a.z)-(b.z-a.z)*(c.x-a.x);
}
static float distance2(V a,V b){
    float x=a.x-b.x,z=a.z-b.z;
    return x*x+z*z;
}
static void bounds(Poly *p){
    p->xmin=p->xmax=p->p[0].x;
    p->zmin=p->zmax=p->p[0].z;
    for(int i=1;i<p->n;i++){
        V v=p->p[i];
        if(v.x<p->xmin)p->xmin=v.x;
        if(v.x>p->xmax)p->xmax=v.x;
        if(v.z<p->zmin)p->zmin=v.z;
        if(v.z>p->zmax)p->zmax=v.z;
    }
}
static int separated(const Poly *a,const Poly *b){
    for(int i=0,j=a->n-1;i<a->n;j=i++){
        V p=a->p[j],q=a->p[i];
        if(distance2(p,q)<1e-10f)continue;
        float lo=0,hi=0,otherlo=1.e20f,otherhi=-1.e20f;
        for(int k=0;k<a->n;k++){
            float d=orient(p,q,a->p[k]);
            if(d<lo)lo=d;
            if(d>hi)hi=d;
        }
        for(int k=0;k<b->n;k++){
            float d=orient(p,q,b->p[k]);
            if(d<otherlo)otherlo=d;
            if(d>otherhi)otherhi=d;
        }
        if(hi<otherlo || otherhi<lo)return 1;
    }
    return 0;
}
static int intersects(const Poly *a,const Poly *b){
    return a->xmin<=b->xmax && b->xmin<=a->xmax && a->zmin<=b->zmax && b->zmin<=a->zmax &&
           !separated(a,b) && !separated(b,a);
}
/* Exclude buried geometry and high bridges by clipping, rather than
   discarding a whole triangle when just one vertex is high or low. */
static Poly clip_y(Poly a,float plane,int sign){
    Poly b={0};
    for(int i=0,j=a.n-1;i<a.n;j=i++){
        V u=a.p[j],v=a.p[i];
        int p=sign*(u.y-plane)>=0,q=sign*(v.y-plane)>=0;
        if(p!=q){
            float t=(plane-u.y)/(v.y-u.y);
            b.p[b.n++]=pt(u.x+t*(v.x-u.x),plane,u.z+t*(v.z-u.z));
        }
        if(q)b.p[b.n++]=v;
    }
    return b;
}
static V position(int index,Range r){
    Vertex v=read_vertex(index,r.packed?r.v0:-1);
    return pt(v.x,v.y,v.z);
}
static int inspect_mesh(int len,int decor){
    int errors=0,checked=0,overlaps=0,first=-1000;
    if(!decor)sections=0;
    if(decor==2){
        /* Check the scenery alone against both shoulders, out to the
           outside face of each low barrier. Use the rendered chords. */
        for(int j=0;j<sections;j++){
            Poly *q=road+j;
            for(int k=0;k<=2;k+=2){
                V a=q->p[k],b=q->p[k+1];
                float r=1.025f/sqrtf(distance2(a,b));
                q->p[k].x+=r*(a.x-b.x);q->p[k].z+=r*(a.z-b.z);
                q->p[k+1].x-=r*(a.x-b.x);q->p[k+1].z-=r*(a.z-b.z);
            }
            bounds(q);
        }
    }
    s3r_camera(0,0,-2.f*len,0,0);
    s3r_batches(1,1,1,100,0);
    for(int b=0;b<view.n;b++){
        Range r=view.batches[b];
        for(int i=r.t0;i<r.t1;i++){
            Face f=faces[i];
            checked++;
            if(f.a<r.v0||f.a>=r.v1||f.b<r.v0||f.b>=r.v1||f.c<r.v0||f.c>=r.v1){
                if(!errors++)printf("    Invalid triangle %d in range %d\n",i,b);
                continue;
            }
            if(!decor){
                if((f.tex&15)>1)continue;
                if(i+1>=r.t1 || sections==LIMIT){errors++;continue;}
                Face g=faces[++i];
                checked++;
                if(g.a!=f.a || g.b!=f.c || g.c<r.v0 || g.c>=r.v1 || g.tex!=f.tex){errors++;continue;}
                Poly *p=road+sections;
                p->n=4;
                p->p[0]=position(f.a,r);p->p[1]=position(f.b,r);
                p->p[2]=position(f.c,r);p->p[3]=position(g.c,r);
                bounds(p);
                for(int k=0;k<4;k++){
                    if(!(orient(p->p[k],p->p[(k+1)%4],p->p[(k+2)%4])>0)){
                        if(!errors++)printf("    Inverted or folded road panel %d\n",sections);
                        break;
                    }
                }
                V mid=pt((p->p[0].x+p->p[1].x)*.5f,0,(p->p[0].z+p->p[1].z)*.5f);
                int at=0;
                for(int k=1;k<len;k++)if(distance2(center[k],mid)<distance2(center[at],mid))at=k;
                metres[sections++]=at;
                if(distance2(center[at],mid)>.27f || fabsf(.5f*sqrtf(distance2(p->p[0],p->p[1]))-widths[at])>.16f){
                    if(!errors++)printf("    Surface and physics disagree near %dm\n",at);
                }
                continue;
            }
            Poly q={.p={position(f.a,r),position(f.b,r),position(f.c,r)},.n=3};
            q=clip_y(clip_y(q,.01f,1),decor==2?.72f:3.0f,-1);
            if(!q.n)continue;
            bounds(&q);
            for(int j=0;j<sections;j++)if(intersects(road+j,&q)){
                if(overlaps<16 && abs(metres[j]-first)>10){
                    first=metres[j];
                    printf("    Road intrusion at ~%dm scenery face %d group %d point (%.1f,%.1f,%.1f)\n",
                           first,i,b,q.p[0].x,q.p[0].y,q.p[0].z);
                }
                overlaps++;
                break;
            }
        }
    }
    if(s3r_cancel_frame())errors++;
    if(!checked || checked!=view.nt){
        printf("    Incomplete mesh scan: inspected %d of %d\n",checked,view.nt);
        errors++;
    }
    if(!decor){
        if(sections<3)errors++;
        for(int i=0;i<sections;i++){
            int next=(i+1)%sections;
            if(distance2(road[i].p[2],road[next].p[1])>1.e-6f || distance2(road[i].p[3],road[next].p[0])>1.e-6f){
                if(!errors++)printf("    Disconnected road at ~%dm\n",metres[i]);
            }
            for(int j=i+2;j<sections;j++){
                if(!i&&j==sections-1)continue;
                if(intersects(road+i,road+j)){
                    if(overlaps++<5)printf("    Self-intersection at ~%dm and ~%dm\n",metres[i],metres[j]);
                }
            }
        }
        printf("    Road panels %d, intersecting non-neighbour pairs %d\n",sections,overlaps);
    }else if(decor==2)printf("    Scenery faces %d, shoulder and barrier intrusions %d\n",checked,overlaps);
    else printf("    Scenery/roadside/tunnel faces %d, intrusions in 0.01-3.0m clearance %d\n",checked,overlaps);
    return errors+overlaps;
}
static int check_track(int id,Target *t){
    int len=track_length(id);
    printf("%02d %-14s L%d\n",id,track_name(id),len);
    if(len<100 || len>LIMIT){fprintf(stderr,"    unsupported length %d\n",len);return 1;}
    track_select(id);
    int init=circuit_init(),bad=0;
    int nv=view.stored_vertices,nt=view.storage,groups=view.groups;
    int invalid_mesh=init || view.nt<=0 || view.nv<=0 || nt<view.nt || nv<view.nv ||
       nt>MAX_TRIS-RACERS_T || nv>MAX_VERTS-RACERS_V || groups<=0 || groups>1188;
    if(invalid_mesh){
        printf("    Mesh capacity failure init=%d vertices=%d/%d triangles=%d/%d groups=%d/1188\n",
               init,nv,MAX_VERTS-RACERS_V,nt,MAX_TRIS-RACERS_T,groups);
        bad++;
    }
    float kmin=1000,kmax=-1000,rad=0,prev=0,local=1.e20f,mmin=100,mmax=0;
    int corners=0,sharpest=0,narrowest=0,peak_at=0;
    float minwidth=99,maxwidth=0,grad=0,actual=0;
    for(int i=0;i<=len;i++){
        center[i]=road_pt(i,0,0);
        widths[i]=road_width(i);
        if(!isfinite(center[i].x)||!isfinite(center[i].z)||!isfinite(widths[i])||!isfinite(road_heading(i))){
            fprintf(stderr,"    Non-finite geometry at %dm\n",i);return 1;
        }
        if(widths[i]<minwidth){minwidth=widths[i];narrowest=i%len;}
        if(widths[i]>maxwidth){maxwidth=widths[i];peak_at=i%len;}
    }
    /* Count distinct narrowing and widening runs around the entire lap.
       A reversal must move a full 20 cm in total width to count. */
    int rising=0,falling=0,dir=0;
    float extreme=widths[peak_at];
    for(int i=0;i<len;i++){
        float w=widths[(i+peak_at+1)%len];
        if(dir>=0 && w<=extreme-.10f){falling++;dir=-1;extreme=w;}
        else if(dir<0 && w>=extreme+.10f){rising++;dir=1;extreme=w;}
        else if((dir>=0&&w>extreme)||(dir<0&&w<extreme))extreme=w;
        float rate=fabsf(widths[i+1]-widths[i]);
        if(rate>grad)grad=rate;
        float k=road_heading(i+1)-road_heading(i);
        if(k<kmin)kmin=k;
        if(k>kmax){kmax=k;sharpest=i;}
        if(k<-.005f&&prev>0)corners++;
        if(k>.005f&&prev<0)corners++;
        if(fabsf(k)>.005f)prev=k;
        rad+=fabsf(k);
        float m=sqrtf(distance2(center[i],center[i+1]));
        actual+=m;
        if(m<mmin)mmin=m;
        if(m>mmax)mmax=m;
        for(int j=i+32;j<len && j<=len+i-32;j++){
            float sq=distance2(center[i],center[j]);
            if(sq<local)local=sq;
        }
    }
    printf("    Width %.2f..%.2fm (half %.2f..%.2f) narrowest %dm, narrowing %d widening %d changes %d maxRate %.3fm/m\n",
        minwidth*2,maxwidth*2,minwidth,maxwidth,narrowest,falling,rising,falling+rising,2*grad);
    printf("    K %.4f..%.4f mean %.4f C %d nonLocal32 %.2fm step %.5f..%.5f length %.3fm\n",
        kmin,kmax,rad/len,corners,sqrtf(local),mmin,mmax,actual);
    static const float narrow[NTRACK]={14,13.8f,13.6f,13.1f,12.8f,12.5f,12.2f,11.6f,11.3f,11};
    if(!rising || !falling || fabsf(2*minwidth-narrow[id])>.02f || fabsf(2*maxwidth-18.8f)>.02f){
        printf("    Width range or transition count out of specification\n");bad++;
    }
    float radius=1.f/fmaxf(kmax,-kmin);
    printf("    Tightest radius %.2fm, start width %.2fm\n",radius,widths[0]*2);
    static const float min_radius[NTRACK]={70,80,63,43,38,35,33,26,24,21};
    if(radius<min_radius[id]){
        fprintf(stderr,"    Too tight for the drift profile\n");bad++;
    }
    if(id>=JADE){
        /* Count independent U-turns. The locked apex must turn through
           at least 165 degrees within 90 metres along the centreline. */
        int pins=0;
        for(int i=0;i<len;i++){
            if(road_heading(i+90)-road_heading(i)>2.88f){pins++;i+=120;}
        }
        printf("    Hairpins %d\n",pins);
        if(pins<(id==ORBIT?4:2)){fprintf(stderr,"    Missing hairpins\n");bad++;}
    }
    for(int i=0;i<len;i++){
        if((i<=20 || i>=len-20 || inside_tunnel(i)) && fabsf(widths[i]-8.2f)>.005f){
            fprintf(stderr,"    Grid or tunnel width differs at %dm\n",i);bad++;break;
        }
    }
    if(distance2(center[0],center[len])>1.e-6f || fabsf(widths[0]-widths[len])>.001f ||
       fabsf(road_heading(len)-road_heading(0)-6.2831853f)>.001f ||
       mmin<.96f || mmax>1.04f || fabsf(actual-len)>.002f*len){
        printf("    Lap seam or length mismatch\n");bad++;
    }
    if(invalid_mesh){
        printf("    FAIL (%d errors, mesh tests skipped)\n",bad);
        return 1;
    }
    bad+=inspect_mesh(len,0);
    int max=0,sub=0,steps=0;
    int shots[]={peak_at,narrowest,(sharpest+len-25)%len,sharpest};
    for(int i=0;i<len;i+=12){
        V p=road_pt(i,0,2.58f);
        float a=road_heading(i);
        daylight_pan(a);
        s3r_camera(p.x-5*rsin(a),p.y,p.z-5*rcos(a),a,.17f);
        track_batches();
        sub+=view.submitted;steps++;
        if(view.submitted>max)max=view.submitted;
        s3r_light(t,.71f);
        prepare_stream(t);stream_draw(0);stream_draw(1);
        Counts c=finish_counts();
        if(view.dropped || !c.covered || !c.passed || !view.n ||
            !c.submitted || c.submitted>(unsigned)nt || c.covered>c.submitted){
            printf("    Invalid frame at %dm: submitted %u covered %u passed %u dropped %d\n",
                    i,c.submitted,c.covered,c.passed,view.dropped);
            bad++;break;
        }
        for(int col=0;col<4;col++)if(i==shots[col]/12*12)
            for(int y=0;y<H;y++)for(int x=0;x<W;x++){
                int color=rgb[y*W+x],u=3*(x+col*W),v=(NTRACK-id)*HEIGHT-1-y;
                bmp[v][u]=(color&31)*8;bmp[v][u+1]=((color>>5)&63)*4;bmp[v][u+2]=((color>>11)&31)*8;
            }
    }
    printf("    Vertices %d triangles %d groups %d avg %d peak %d frames %d\n",nv,nt,groups,steps?sub/steps:0,max,steps);
    s3r_mesh_begin();
    scenery();tunnel();tunnel_trim();roadside();
    if(s3r_mesh_end(0)){printf("    Decoration mesh build failed\n");bad++;}
    else bad+=inspect_mesh(len,1);
    s3r_mesh_begin();
    scenery();
    if(s3r_mesh_end(0)){printf("    Scenery mesh build failed\n");bad++;}
    else bad+=inspect_mesh(len,2);
    printf("    %s (%d errors)\n",bad?"FAIL":"PASS",bad);
    return bad!=0;
}
int main(void){
    textures=atlas;
    Target t={0};
    if(s3r_set_resolution(WIDTH,HEIGHT)||
       s3r_target_init(&t,rgb,sizeof rgb,depth,sizeof depth,ws[0],ws[1],sizeof ws[0]))return 2;
    int errors=0;
    for(int id=0;id<NTRACK;id++){errors+=check_track(id,&t);fflush(stdout);}
    FILE *f=fopen("scenes.bmp","wb");
    if(!f)return 3;
    unsigned words[]={54+sizeof bmp,0,54,40,WIDTH*4,HEIGHT*NTRACK,1+(24<<16),0,sizeof bmp,0,0,0,0};
    if(fwrite("BM",1,2,f)!=2 || fwrite(words,sizeof words,1,f)!=1 || fwrite(bmp,sizeof bmp,1,f)!=1 || fclose(f))return 3;
    printf("Tracks %d passed, %d failed\n",NTRACK-errors,errors);
    return errors?1:0;
}
