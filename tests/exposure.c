/* Host-only. Count a plot on actual batch submission, before pixel occlusion.
   Include the real vista code to inspect all placements, even culled ones. */
#include <stddef.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "tracks.h"
Race race;
static int watch_submit(S3R_Model id, const S3R_Transform *t);
#define s3r_model_submit watch_submit
#include "vista.c"
#undef s3r_model_submit

enum { NSITES=sizeof plots/sizeof plots[0], NMESH=sizeof model/sizeof model[0] };
static uint16_t atlas[TEX_COUNT][1024];
static unsigned char seen[2][NSITES],full[2][NSITES];
static int travel_dir,station,errors,bad_plots,unseen,bounds_issues;
static unsigned long long near_points;

static int watch_submit(S3R_Model id,const S3R_Transform *t){
    int before=view.n;
    int rc=s3r_model_submit(id,t);
    if(rc){fprintf(stderr,"submit error track=%d d=%d rc=%d\n",course_id,station,rc);exit(4);}
    if(before==view.n)return rc; /* Offscreen skip is also a successful API call. */
    size_t idx=((uintptr_t)t-(uintptr_t)&plots[0].matrix)/sizeof(Plot);
    if(idx>=(size_t)slots || t!=&plots[idx].matrix || plots[idx].kind<0){
        fprintf(stderr,"invalid plot transform at track=%d d=%d\n",course_id,station);
        exit(5);
    }
    seen[travel_dir][idx]=1;
    if(id==model[plots[idx].kind].id)full[travel_dir][idx]=1;
    return rc;
}

/* Same axis order as s3r_model_submit. y includes the buried pavement
   footings, making the 2.5 m clearance test conservative. */
static V global_vertex(const S3R_Transform *m, Vertex p){
    float x=p.x*m->sx,y=p.y*m->sy,z=p.z*m->sz;
    float a=rsin(m->rx),b=rsin(m->ry),c=rsin(m->rz);
    float d=m->rx?rcos(m->rx):1,e=m->ry?rcos(m->ry):1,f=m->rz?rcos(m->rz):1;
    return pt(m->x+f*e*x+(f*b*a-c*d)*y+(f*b*d+c*a)*z,
              m->y+c*e*x+(c*b*a+f*d)*y+(c*b*d-f*a)*z,
              m->z-b*x+e*a*y+e*d*z);
}

/* Probe at 25 cm intervals around 4 m coarse stations only when a point
   could improve the current minimum. Distance and half-width together
   vary by <3 m between a fine sample and its nearest coarse station. */
static float clearance(int slot,int k,float *where){
    const S3R_Transform *t=&plots[slot].matrix;
    const Mesh *m=&model[k];
    float radius=0,least=1e6f,step=(float)race.metres/nroad;
    V points[m->nv];
    int n=0;
    for(int j=0;j<m->nv;j++){
        V p=global_vertex(t,m->v[j]);
        if(p.y>2.5f)continue;
        points[n++]=p;
        float r=hypotf(p.x-t->x,p.z-t->z);
        if(r>radius)radius=r;
    }
    near_points+=n;
    if(!n)return least;
    float center_gap=1e6f;
    for(int i=0;i<nroad;i++){
        float dx=road[i].x-t->x,dz=road[i].z-t->z;
        float g=sqrtf(dx*dx+dz*dz)-road[i].w;
        if(g<center_gap)center_gap=g;
    }
    for(int i=0;i<nroad;i++){
        float dx=road[i].x-t->x,dz=road[i].z-t->z;
        float threshold=road[i].w+center_gap+2*radius+3;
        if(dx*dx+dz*dz>threshold*threshold)continue;
        for(int j=0;j<n;j++){
            V p=points[j];
            dx=road[i].x-p.x;dz=road[i].z-p.z;
            float g=sqrtf(dx*dx+dz*dz)-road[i].w;
            if(g<least){least=g;*where=i*step;}
        }
    }
    for(int i=0;i<nroad;i++){
        float dx=road[i].x-t->x,dz=road[i].z-t->z;
        float gate=road[i].w+least+radius+3;
        if(dx*dx+dz*dz>gate*gate)continue;
        for(int q=-8;q<=8;q++){
            float d=(i+q*(1.f/16))*step, w=road_width(d);
            V a=road_pt(d,0,0);
            for(int j=0;j<n;j++){
                dx=a.x-points[j].x;dz=a.z-points[j].z;
                float r2=dx*dx+dz*dz;
                if(r2<(w+least)*(w+least) && w+least>0){
                    least=sqrtf(r2)-w;*where=d;
                }
            }
        }
    }
    return least;
}

static void inspect_course(int id,unsigned cost){
    track_select(id);
    race.track_id=id;race.metres=track_length(id);race.screen=UI_RACE;
    if(circuit_init() || details_init()){
        fprintf(stderr,"load error track=%d\n",id);exit(2);
    }
    memset(seen,0,sizeof seen);memset(full,0,sizeof full);
    int n=0,visible[2]={0},high[2]={0},any=0,both=0,high_any=0,bad=0,near_count=0,new_count=0;
    int peak=0,bounds=0,frames=0,tot=0,total_faces=0;
    float worst=1e6f;
    for(travel_dir=0;travel_dir<2;travel_dir++){
        race.backwards=travel_dir;
        /* Settle the automatic scene budget before measuring either pass. */
        for(int i=0;i<96;i++)vista_budget(cost);
        for(int j=0;j<race.metres;j+=5){
            station=travel_dir?(race.metres-j)%race.metres:j;
            race.progress=(float)station/race.metres;
            float yaw=road_heading(station)+travel_dir*3.14159265f;
            V v=road_pt(station,0,2.84f);
            s3r_camera(v.x-5.79f*rsin(yaw),v.y,v.z-5.79f*rcos(yaw),yaw,.168f);
            track_batches();
            int first=view.n;
            vista_budget(cost);
            details_draw(station); /* includes vista_draw with game budgets */
            for(int k=first;k<view.n;k++){
                Range r=view.batches[k];
                if(r.v1>MAX_VERTS-RACERS_V || r.t1>MAX_TRIS-RACERS_T){
                    if(bounds_issues++<20)fprintf(stderr,"bounds track=%d d=%d v1=%d t1=%d\n",id,station,r.v1,r.t1);
                    bounds++;
                }
            }
            if(peak<view.submitted)peak=view.submitted;
            tot+=view.submitted;frames++;
            s3r_cancel_frame();
        }
    }
    for(int i=0;i<slots;i++){
        const Plot *p=plots+i;
        if(p->kind<0)continue;
        int k=p->kind;
        if(k>=NMESH){fprintf(stderr,"invalid kind track=%d slot=%d kind=%d\n",id,i,k);exit(3);}
        total_faces+=model[k].nt;n++;
        for(int dir=0;dir<2;dir++){visible[dir]+=seen[dir][i];high[dir]+=full[dir][i];}
        int hit=seen[0][i]||seen[1][i];
        any+=hit;both+=seen[0][i]&&seen[1][i];
        high_any+=full[0][i]||full[1][i];
        if(k==8||k==9){new_count++;near_count+=hit;}
        if(!hit && unseen++<20)
            fprintf(stderr,"never-submitted track=%d slot=%d k=%d x=%.2f z=%.2f\n",id,i,k,p->matrix.x,p->matrix.z);
        float d=0,g=clearance(i,k,&d);
        int lod=0;
        for(int m=k+KINDS;m<NMESH;m+=KINDS){
            if(!model[m].id)continue;
            float d2=0,g2=clearance(i,m,&d2);
            if(g2<g){d=d2;g=g2;lod=m/KINDS;}
        }
        if(g<worst)worst=g;
        if(g<=0){
            bad++;
            if(bad_plots++<20)fprintf(stderr,"road-overlap track=%d slot=%d k=%d lod=%d x=%.2f z=%.2f d=%.2f gap=%.3f\n",id,i,k,lod,p->matrix.x,p->matrix.z,d,g);
        }
    }
    if(!n || n!=vista_instances() || total_faces!=vista_faces()){
        fprintf(stderr,"mismatch track=%d instances=%d/%d faces=%d/%d\n",id,n,vista_instances(),total_faces,vista_faces());
        errors++;
    }
    printf("%d,%d,%d,%d,%d,%.2f,%d,%.2f,%d,%.2f,%d,%d,%d,%d,%d,%d,%.3f,%d,%d,%d,%d\n",
           id,n,view.nt+total_faces,frames,visible[0],visible[0]*100./n,visible[1],visible[1]*100./n,any,any*100./n,both,
           high[0],high[1],high_any,new_count,near_count,worst,bad,bounds,tot/frames,peak);
}

int main(int argc,char **argv){
    unsigned cost=argc>1?(unsigned)atoi(argv[1]):30000;
    if(s3r_set_resolution(KART_WIDTH,KART_HEIGHT)||s3r_init(atlas,0))return 1;
    puts("id,plots,map_tri,frames,forward,fwd_pct,reverse,rev_pct,either,any_pct,both,hq_fwd,hq_rev,hq_any,new_plots,new_seen,min_clearance_m,road_overlaps,overflow,scene_avg_tri,scene_max_tri");
    for(int i=0;i<NTRACK;i++)inspect_course(i,cost);
    fprintf(stderr,"draw_cost_us=%u checked_vertices=%llu road_overlaps=%d overflow=%d unseen=%d mismatches=%d\n",cost,near_points,bad_plots,bounds_issues,unseen,errors);
    return bad_plots||bounds_issues||errors;
}
