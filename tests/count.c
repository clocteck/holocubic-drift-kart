#include "tracks.h"
#include "vista.h"
#include <stdio.h>
Race race;
static uint16_t atlas[TEX_COUNT][1024];
int main(void){
  if(s3r_set_resolution(KART_WIDTH,KART_HEIGHT)||s3r_init(atlas,0))return 3;
  puts("id,vertices,raw,stored_v,stored_t,groups,plots,expanded,total");
  for(int i=0;i<NTRACK;i++){
     track_select(i); if(circuit_init())return 1;
     if(vista_init())return 2;
     printf("%d,%d,%d,%d,%d,%d,%d,%d,%d\n",i,view.nv,view.nt,view.stored_vertices,view.storage,view.groups,
       vista_instances(),vista_faces(),view.nt+vista_faces());
  }
  return 0;
}
