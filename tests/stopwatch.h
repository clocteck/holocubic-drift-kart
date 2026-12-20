/* Only for the measurement build. Same movement and opponent policy up
   to the finish. Then let the remaining CPU drivers finish on the clock. */
static unsigned times[4],test_clock,hits,contact_frames;
static float previous_wall;
static void watch_reset(void){
    test_clock=hits=contact_frames=0;previous_wall=0;
    for(int i=0;i<4;i++)times[i]=0;
}
static int watch_step(unsigned dt){
    if(race.screen==UI_RACE || (race.screen==UI_RESULTS && !times[0])){
        test_clock=race.elapsed;
        if(wall_cd>previous_wall+.15f)hits++;
        previous_wall=wall_cd;
        if(race.wall_slide)contact_frames++;
        if(race.screen==UI_RESULTS)times[0]=test_clock;
    }else if(race.screen==UI_RESULTS){
        while(dt){
            unsigned step=dt>10?10:dt;
            test_clock+=step;
            for(int i=1;i<=3;i++)rival_step(i,.001f*step,.001f*test_clock);
            dt-=step;
        }
    }
    for(int i=1;i<=3;i++){
        if(!times[i] && cpu_d[i]>=race.laps*race.metres)times[i]=test_clock;
    }
    return times[0] && times[1] && times[2] && times[3];
}
