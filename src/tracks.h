#pragma once
#include "kart.h"

enum { LAGOON, CLOVER, FROST, MESA, SAKURA, NEON, EMBER, JADE, ORBIT, AURORA, THEMES };
typedef struct {
    const char *name;
    unsigned accent, asphalt, edge, ground, rim, zenith, horizon, ridge, fog;
    int tunnel_start;
} CourseTheme;
extern const CourseTheme *theme;
extern int course_id;
extern float course_scale;
static inline int sun_column(void){return (course_id*23+40)%111+12;}

static inline int inside_tunnel(float d) {
    return theme->tunnel_start && d>=theme->tunnel_start && d<theme->tunnel_start+64;
}
static inline unsigned blend(unsigned a,unsigned b,int weight) {
    unsigned u=256u-weight;
    unsigned rb=(((a&0xff00ffu)*u+(b&0xff00ffu)*weight)>>8)&0xff00ffu;
    return rb|((((a&0xff00u)*u+(b&0xff00u)*weight)>>8)&0xff00u);
}
static inline uint16_t to565(unsigned c){
    return (uint16_t)(((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31));
}
void tunnel(void);
void tunnel_trim(void);
void daylight_init(void);
void scenery(void);
void roadside(void);
float road_heading(float d);
