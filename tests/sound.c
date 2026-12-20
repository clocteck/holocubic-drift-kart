#include "sfx.h"
#include "sfx_pcm.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>
enum { N=640, FRAMES=375 };
static int16_t pcm[N*FRAMES],chunks[N*FRAMES];
static float clip(float x){return x<0?0:x>1?1:x;}
static Race setup(int frame){
    float t=(frame-25)/25.f;
    Race r={0};
    if(t<0){r.screen=UI_TITLE;r.cursor=frame<4?0:frame<9?1:3;if(frame>16)r.screen=UI_GARAGE;return r;}
    if(t>=13){r.screen=UI_PAUSE;return r;}
    r.screen=UI_RACE;
    if(t<3){r.count=3-(int)t;return r;}
    t-=3;
    r.speed=t<4?t*36:t<6.5f?145+(t-4)*18:t<8.2f?190-(t-6.5f)*55:96-(t-8.2f)*36;
    r.throttle=t<6.5f?1.f:0.f;
    r.brake=t>=6.5f && t<=7.7f;
    r.skid=clip((t-2.65f)*4)*clip((4.4f-t)*4)-clip((t-6.45f)*3)*clip((7.6f-t)*5);
    r.boost=clip((t-4.48f)*3)*clip((6.28f-t)*3);
    if(t>=7.24f && t<8.31f){
        r.wall_hit=clip(1-(t-7.24f)*3.3f);
        r.wall_slide=.8f;r.flash=.83f*r.wall_hit;
    }
    if(t>=8.85f)r.flash=clip(.45f-(t-8.85f)*4);
    return r;
}
static void play(int16_t *out,int split){
    sfx_reset();
    for(int i=0;i<FRAMES;i++){
        Race r=setup(i);
        sfx_update(&r);
        if(!split)sfx_render(out+i*N,N);
        else for(int k=0;k<N;){
            int n=1+(i*17+k*31)%337;
            if(k+n>N)n=N-k;
            sfx_render(out+i*N+k,n);
            k+=n;
        }
    }
}
int main(int argc,char **argv){
    static SfxBank bank;
    FILE *input=argc>1?fopen(argv[1],"rb"):NULL;
    if(!input || fread(&bank,1,sizeof bank,input)!=sizeof bank)return 5;
    fclose(input);sfx_bank=&bank;
    play(pcm,0);play(chunks,1);
    if(memcmp(pcm,chunks,sizeof pcm))return 1;
    for(int i=0;i<N*3;i++)if(pcm[i])return 2;
    for(int i=N*351;i<N*FRAMES;i++)if(pcm[i])return 3;
    FILE *f=fopen("preview.raw","wb");if(!f)return 4;
    fwrite(pcm,sizeof pcm,1,f);fclose(f);
    int peak=0;double total=0;
    clock_t t=clock();
    Race s={0};s.screen=UI_RACE;s.speed=200;s.wall_slide=s.throttle=s.brake=s.skid=s.boost=1;
    for(int i=0;i<16000;i++){
        s.wall_hit=(i%9==0)?1:0;
        sfx_update(&s);sfx_render(chunks,N);
        for(int j=0;j<N;j++){int a=abs(chunks[j]);if(a>peak)peak=a;total+=a*a;}
    }
    printf("PASS chunk parity + silent tails. Stress PCM %.1f s, max %d, rms %.1f\n",16000.*N/SFX_RATE,peak,sqrt(total/(16000.*N)));
    printf("elapsed %.3f s\n",(clock()-t)/(double)CLOCKS_PER_SEC);
    return peak>21000;
}
