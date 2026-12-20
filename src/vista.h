#pragma once
#include "tracks.h"
enum { VISTA_MAX_TRIANGLES=4540, VISTA_REACH=240 };
int vp(float x,float y,float z);
void vf(int a,int b,int c,unsigned rgb);
void vq(int a,int b,int c,int d,unsigned rgb);
void vista_make(int kind);
void vista_upgrade(int kind);
int vista_init(void);
void vista_draw(float d,int vertices,int triangles);
int vista_faces(void);
int vista_instances(void);
void vista_budget(unsigned usec);
void vista_shadows(uint16_t *pixels,Target *t,float d);
