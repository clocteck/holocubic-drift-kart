#include "tracks.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
Race race;
static int checked(S3R_Model id,const S3R_Transform *t);
#define s3r_model_submit checked
#include "details.c"
#undef s3r_model_submit
static uint16_t tiles[16][1024];
static int active,seen,wrong,maxFaces,minGuard=99999;
static int checked(S3R_Model id,const S3R_Transform *t){
    int before=view.n;
    int rc=s3r_model_submit(id,t);
    if(rc){fprintf(stderr,"submit fail %d\n",rc);exit(2);}
    if(before==view.n || (id!=props[LANDMARK].id && id!=props[FEATURE].id))return 0;
    Range b=view.batches[before];active+=b.t1-b.t0;seen++;
    static unsigned char visited[10][10000];
    int key=(int)(t->x*512.f+t->z*27.f)&8191;
    if(visited[course_id][key])return 0;
    visited[course_id][key]=1;
    for(int d=0;d<race.metres;d++){
        V a=road_pt(d,0,0);
        if(fabsf(a.x-t->x)>11 || fabsf(a.z-t->z)>11)continue;
        float width=road_width(d);
        for(int i=b.v0;i<b.v1;i++){
            Vertex v=read_vertex(i,b.packed?b.v0:-1);
            if(v.y>2.35f)continue;
            float guard=hypotf(a.x-v.x,a.z-v.z)-width;
            if(guard<=.05f)wrong++;
            if(guard*1000<minGuard)minGuard=guard*1000;
        }
    }
    return 0;
}
int main(void){
    if(s3r_set_resolution(KART_WIDTH,KART_HEIGHT)||s3r_init(tiles,0))return 1;
    for(int id=0;id<THEMES;id++){
        track_select(id);race.metres=track_length(id);
        int bad=circuit_init();if(bad){printf("static capacity failed %d\n",id);return 5;}
        if(details_init())return 6;
        int total=0,frames=0,peak=0,peakV=0;seen=maxFaces=0;minGuard=99999;
        int sum=0;for(int dir=0;dir<2;dir++)for(int d=0;d<race.metres;d+=5){race.backwards=dir;
            float yaw=road_heading(d)+dir*3.14159265f;
            V v=road_pt(d,0,2.84f);
            s3r_camera(v.x-5.79f*rsin(yaw),v.y,v.z-5.79f*rcos(yaw),yaw,.168f);
            track_batches();
            int a=view.n;active=0;
            vista_budget(27000);details_draw(d);
            int faces=0,nv=0;for(int k=a;k<view.n;k++){
                Range b=view.batches[k];
                if(b.v1>MAX_VERTS-RACERS_V || b.t1>MAX_TRIS-RACERS_T)return 7;
                faces+=b.t1-b.t0;nv+=b.v1-b.v0;
            }
            if(peak<faces)peak=faces;
            if(peakV<nv)peakV=nv;
            if(maxFaces<active)maxFaces=active;
            if(faces>1460+VISTA_MAX_TRIANGLES||nv>1990+4500||active>426)return 8;sum+=view.submitted;
            s3r_cancel_frame();frames++;total+=active;
        }
        printf("V%d T%d total %d ",view.stored_vertices,view.storage,sum/frames);printf("%2d %4d m count %d frames %d mean %d max %d total_dynamic %d/%d tri/vert clearance %d mm\n",id,race.metres,seen,frames,total/frames,maxFaces,peak,peakV,minGuard);
    }
    printf("collisions=%d\n",wrong);
    return wrong!=0;
}
