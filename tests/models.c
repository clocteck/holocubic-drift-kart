/* Rebuild the rear-camera visibility mask after changing the player mesh.
   From the game root, compile this test with the SoftGPU sources using
   Zig cc -O3 -ffast-math -ffp-contract=fast -fno-strict-aliasing
   -march=x86_64 -fno-lto -fno-sanitize=undefined
   -DS3R_RENDER_ONLY -DS3R_PROFILE_PIXELS -DKART_BAKE_MASKS -Isrc and
   the matching engine include path. Redirect stdout to a temporary file
   and replace only the three generated arrays at the end of coachwork.h.
   The offline camera sweeps farther than the live angle gate, including
   full steering, drift, boost, and 224/256/320-wide worker splits. */
#ifdef KART_BAKE_MASKS
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "karts.c"
uint16_t owner[S3R_MAX_PIXELS];
unsigned workPixels[MAX_TRIS];
static uint16_t atlas[16][1024];
static uint32_t fb[S3R_MAX_PIXELS/2],zb[S3R_MAX_PIXELS/2];
static uintptr_t scratch[2][STREAM_BYTES/sizeof(uintptr_t)];
static Target target;
static unsigned bits[5][(PLAYER_T+31)/32],hashes[5],counts[5],rng;
static float random_unit(void){rng=rng*1664525+1013904223;return (rng>>8)*(1.f/16777216.f);}
static int capture(int car){
    rng=21571;
    kart_config(car,car);karts_build();
    if(overflow)return 2;
    Model *m=models+1;
    local_faces=indices+m->faces;
    counts[car]=m->body_t;hashes[car]=topology(m);
    const int base=MAX_TRIS-RACERS_T;
    for(int i=0;i<64000;i++){
        int w=(int[]){256,224,320,256}[i&3];
        if(s3r_target_set_resolution(&target,w,w*3/4))return 3;
        Race r={0};r.screen=UI_RACE;r.mode=MODE_TIME;
        float rot=TAU*random_unit(),a=(random_unit()*2-1)*.72f;
        float steer=2*random_unit()-1,drift=2*random_unit()-1;
        if(!(i%11))a=0;
        if(!(i%19))steer=drift=0;
        if(!(i%7))a=a>0?.72f:-.72f;
        if(!(i%5))steer=steer>0?1:-1;
        float d=5.64f+1.38f*random_unit(),h=2.76f+random_unit()*.23f;
        float x=random_unit()*450.f,z=random_unit()*390.f;
        r.car[0]=(Car){x,0,z,rot+a,steer,i&1,drift,0};
        s3r_camera(x-d*rsin(rot),h,z-d*rcos(rot),rot,.165f+.008f*random_unit());
        s3r_batches(0,1,1,100,6);view.seam=w/4+4*(i%(w/8+1));
        s3r_light(&target,.7f);karts_move(&r);
        memset(owner,255,sizeof owner);
        prepare_stream(&target);target.nt=MAX_TRIS;
        stream_draw(0);stream_draw(1);finish_counts();
        if(view.dropped)return 4;
        for(int p=0;p<w*w*3/4;p++){
            unsigned id=owner[p]-base;
            if(id<counts[car])bits[car][id>>5]|=1u<<(id&31);
        }
    }
    return 0;
}
int main(void){
    if(s3r_set_resolution(256,192)||s3r_init(atlas,0)||
       s3r_target_init(&target,(uint16_t*)fb,sizeof fb,(uint16_t*)zb,sizeof zb,
                       scratch[0],scratch[1],sizeof *scratch)||s3r_mesh_end(0))return 1;
    for(int i=0;i<5;i++){
        if(capture(i))return 5;
    }
    puts("static const uint16_t chase_count[NCARS]={");
    for(int i=0;i<5;i++)printf("%u,",counts[i]);
    puts("};\nstatic const unsigned chase_hash[NCARS]={");
    for(int i=0;i<5;i++)printf("0x%08xu,",hashes[i]);
    puts("};\nstatic const unsigned chase_mask[NCARS][(PLAYER_T+31)/32]={");
    for(int i=0;i<5;i++){
        printf("    { /* %s */",kart_name(i));
        for(unsigned j=0;j<(counts[i]+31)/32;j++){
            if(!(j%8))printf("\n        ");
            printf("0x%08xu,",bits[i][j]);
        }
        puts("\n    },");
    }
    puts("};");
    return 0;
}
#else
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "karts.c"
static Target tgt;
static uint16_t atlas[TEX_COUNT][1024];
static _Alignas(16) uint16_t frame[320*240],reference[320*240],depth[320*240];
static _Alignas(16) unsigned char scratch[2][STREAM_BYTES];
static uint32_t sheet[320*240*10];
static uint32_t tail[KART_WIDTH*KART_HEIGHT*10];
static int width,which,pass;
static long long visits,saved,peak_batch,checks;
#define TEST(x) do{if(!(x)){fprintf(stderr,"FAILED line %d: %s k=%d width=%d pass=%d\n",__LINE__,#x,which,width,pass);exit(3);}}while(0)
static int cmp(const void *a,const void *b){return memcmp(a,b,sizeof(V));}
typedef struct {V xyz[3];} Triangle;
static Triangle geometry[SHOW_T];
static int cmp3(const void*a,const void*b){return memcmp(a,b,sizeof(Triangle));}
static void validate(int k,int id){
    /* Counts exclude the two six-face boost plumes. */
    const int show[]={39310,40770,40158,40264,42138},race[]={7798,8498,8202,7970,8626};
    int kind=(k+id/2)%5;
    const Model *m=&models[id];
    int target=id==0?show[k]:id==1?race[k]:id>=8?236:(id&1?857:1753)+(kind>=3?90:0);
    TEST(m->body_t==target && m->nt==target+12 && m->nv==m->body_v+14);
    TEST(m->nv<=(id==0?SHOW_V:id==1?PLAYER_V:RIVAL_V));
    TEST(m->nt<=(id==0?SHOW_T:id==1?PLAYER_T:RIVAL_T));
    TEST(m->parts>0 && m->parts<=MAX_PARTS);
    TEST(m->cut_t[m->parts-1]==m->nt && m->cut_v[m->parts-1]==m->nv);
    Node *v=mesh_nodes(m);
    int batch=0,lo=0;
    for(int i=0;i<m->nt;i++){
        if(i>=m->cut_t[batch])lo=m->cut_v[batch++];
        int hi=m->cut_v[batch];if(hi-lo>peak_batch)peak_batch=hi-lo;
        TEST(hi-lo<=(id?208:1024));
        Face f=mesh_faces(m)[i];TEST(f.tex<NC && f.a>=lo && f.b>=lo && f.c>=lo && f.a<hi && f.b<hi && f.c<hi);
        V a=v[f.a].p,b=v[f.b].p,c=v[f.c].p;
        V ab=pt(b.x-a.x,b.y-a.y,b.z-a.z),ac=pt(c.x-a.x,c.y-a.y,c.z-a.z);
        V cross=pt(ab.y*ac.z-ab.z*ac.y,ab.z*ac.x-ab.x*ac.z,ab.x*ac.y-ab.y*ac.x);
        TEST(cross.x*cross.x+cross.y*cross.y+cross.z*cross.z>1e-16f);
        geometry[i]=(Triangle){{a,b,c}};
        qsort(geometry[i].xyz,3,sizeof(V),cmp);
    }
    qsort(geometry,m->nt,sizeof(Triangle),cmp3);
    for(int i=1;i<m->nt;i++)TEST(cmp3(geometry+i,geometry+i-1));
}
static void export_mesh(int k,int id){
    const Model *m=models+id;
    char name[48];sprintf(name,"%s_%s",kart_name(k),id==0?"garage":"race");
    char fn[80];sprintf(fn,"%s.obj",name);
    FILE *f=fopen(fn,"w");TEST(f);
    fprintf(f,"mtllib %s.mtl\no %s\n",name,name);
    for(int i=0;i<m->body_v;i++){
        V p=mesh_nodes(m)[i].p;fprintf(f,"v %.8f %.8f %.8f\n",p.x,p.y,p.z);
    }
    int last=-1;
    for(int i=0;i<m->body_t;i++){
        Face t=mesh_faces(m)[i];
        if(last!=t.tex){last=t.tex;fprintf(f,"usemtl m%d\n",last);}
        fprintf(f,"f %d %d %d\n",t.a+1,t.b+1,t.c+1);
    }
    fclose(f);sprintf(fn,"%s.mtl",name);f=fopen(fn,"w");TEST(f);
    for(int i=0;i<NC;i++){
        unsigned c=paint[0][i];
        fprintf(f,"newmtl m%d\nKd %.5f %.5f %.5f\nillum 1\n",i,(c>>11)/31.,((c>>5)&63)/63.,(c&31)/31.);
    }fclose(f);
}
static void draw(Race *r,int reference_run){
    s3r_batches(0,1,1,100,6);s3r_light(&tgt,.7f);
    karts_move(r);TEST(!view.dropped && view.n>0);
    for(int j=0;j<view.n;j++){
        Range b=view.batches[j];Bounds *box=&view.boxes[j];
        if(reference_run){box->x0=0;box->x1=W;}
        else {
            visits+=2*(b.t1-b.t0);
            if(box->x0>=view.seam || box->x1<=view.seam)saved+=b.t1-b.t0;
        }
    }
    prepare_stream(&tgt);tgt.nt=MAX_TRIS;
    stream_draw(0);stream_draw(1);Counts cnt=finish_counts();
    TEST(cnt.passed && cnt.submitted && !view.dropped);
    if(reference_run){TEST(!memcmp(frame,reference,W*H*2));checks++;}
    else memcpy(reference,frame,W*H*2);
}
static void check_view_lods(void){
    Race r={0};r.screen=UI_RACE;r.mode=MODE_TIME;r.brake=1;r.car[0].boost=1;
    s3r_camera(0,2.84f,-5.79f,0,.168f);
    draw(&r,0);TEST(view.submitted<models[1].nt-2000);
    chase_valid=0;draw(&r,1);TEST(view.submitted==models[1].nt);
    chase_valid=1;
    r.car[0].yaw=.9f;draw(&r,0);TEST(view.submitted==models[1].nt);
    r.screen=UI_RESULTS;r.car[0].yaw=0;draw(&r,0);TEST(view.submitted==models[1].nt);
    r.mode=MODE_RACE;r.screen=UI_RACE;
    /* Traverse both hysteresis bands in each direction, then jump straight
       back from the far mesh to the inner band as after a respawn. */
    const int depth[]={9,11,12,22,24,22,20,11,9,24,11};
    const int wanted[]={0,0,1,1,2,2,1,1,0,2,1};
    for(unsigned i=0;i<sizeof depth/sizeof depth[0];i++){
        for(int j=1;j<=3;j++)r.car[j]=(Car){(j-2)*2.22f,0,(depth[i]-2*view.forward)/view.up-5.79f,0,0,1,0,0};
        draw(&r,0);draw(&r,1);
        for(int j=1;j<=3;j++)TEST(cached_lod[j]==(wanted[i]==2?7+j:j*2+wanted[i]));
    }
}
int main(void){
    setvbuf(stdout,NULL,_IONBF,0);
    textures=atlas;s3r_init(atlas,0xefff);
    TEST(!s3r_target_init(&tgt,frame,sizeof frame,depth,sizeof depth,scratch[0],scratch[1],STREAM_BYTES));
    TEST(!s3r_mesh_end(0));
    puts("car,garage_vertices,garage_faces,race_vertices,race_faces,packed_vertices,packed_faces");
    for(int k=0;k<5;k++){
        which=k;
        kart_config(k,(int[]){0,7,2,5,4}[k]);karts_build();TEST(!overflow);
        for(int j=0;j<11;j++)validate(k,j);
        TEST(chase_valid);
        for(int j=0;j<2;j++)export_mesh(k,j);
        printf("%s,%d,%d,%d,%d,%d,%d\n",kart_name(k),models[0].body_v,models[0].body_t,models[1].body_v,models[1].body_t,models[0].nv+models[10].start+models[10].nv,models[0].nt+models[10].faces+models[10].nt);
        static const int widths[]={192,224,256,320};
        for(unsigned size=0;size<sizeof widths/sizeof widths[0];size++){
            width=widths[size];
            TEST(!s3r_target_set_resolution(&tgt,width,width*3/4));
            for(int y=0;y<H;y++)for(int x=0;x<W;x++)s3r_background[y][x]=y<H*.53f?0x10c6:0x316c;
            if(width==256)check_view_lods();
            for(pass=0;pass<48;pass++){
                float a=pass==0?2.44f:pass==1?.73f:pass*TAU/48;
                Race r={0};r.screen=UI_GARAGE;
                r.car[0]=(Car){0,0,0,a,rsin(a*3),pass%7==3,rcos(4*a),0};
                s3r_camera(0,1.94f,-3.49f,0,.332f);
                view.seam=W/4+4*(pass%(1+W/8));draw(&r,0);draw(&r,1);
                TEST(view.submitted==models[0].body_t+12*(pass%7==3));
                if(pass<2 && W==320)for(int y=0;y<H;y++)for(int x=0;x<W;x++){
                    unsigned c=frame[y*W+x];sheet[(pass*H+y)*5*W+k*W+x]=0xff000000|((c&0xf800)<<8)|((c&0x7e0)<<5)|((c&31)<<3);
                }
                r.screen=UI_RACE;r.backwards=(pass>>1)&1;
                float heading=r.backwards?TAU*.5f:0.f;
                float gap=(r.backwards?-1.f:1.f)*(pass&1?15:3);
                r.car[0].yaw=heading+.48f*rsin(a);
                for(int d=1;d<4;d++)r.car[d]=(Car){(d-2)*2.22f,0,gap,0,0,1,0,gap};
                s3r_camera(0,2.56f,r.backwards?5.1f:-5.1f,heading,.168f);
                draw(&r,0);draw(&r,1);
                TEST(view.submitted==models[1].body_t+12*(pass%7==3)+models[2+(pass&1)].nt+models[4+(pass&1)].nt+models[6+(pass&1)].nt);
                if(pass<4){
                    int first=MAX_TRIS-RACERS_T;
                    for(int braking=1;braking>=0;braking--){
                        r.brake=(float)braking;
                        draw(&r,0);draw(&r,1);
                        for(int j=0;j<2;j++)for(int q=0;q<LENS_RACE;q++)
                            TEST(face_colors[first+models[1].lens[j]+q]==(braking?rgb(0xffb39a):paint[0][RED]));
                        if(W==KART_WIDTH && H==KART_HEIGHT && !pass){
                            int different=0;
                            for(int y=0;y<H;y++)for(int x=0;x<W;x++){
                                unsigned c=frame[y*W+x];
                                int pos=(braking*H+y)*5*W+k*W+x;
                                tail[pos]=0xff000000|((c&0xf800)<<8)|((c&0x7e0)<<5)|((c&31)<<3);
                                if(!braking && tail[pos]!=tail[pos+5*W*H])different++;
                            }
                            if(!braking)TEST(different>0);
                        }
                    }
                }
            }
        }
    }
    FILE *out=fopen("detail.bin","wb");TEST(out && fwrite(sheet,sizeof sheet,1,out)==1);fclose(out);
    char name[32];snprintf(name,sizeof name,"tail%d.bin",KART_WIDTH);
    out=fopen(name,"wb");TEST(out && fwrite(tail,sizeof tail,1,out)==1);fclose(out);
    printf("PASS comparisons=%lld max_batch_v=%lld skipped_face_visits=%lld all_visits=%lld\n",checks,peak_batch,saved,visits);
}
#endif
