/* SP6VWN VNA INTERNAL, GPL-3.0-or-later. Index-only markers, no RF/IO. */
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
static inline bool dt_marker_values(const float z[2], float *db,float *deg){
 float a=hypotf(z[0],z[1]); if(!(a>0.f)||!isfinite(a))return false;
 *db=20.f*log10f(a); *deg=atan2f(z[1],z[0])*57.295779513f;return isfinite(*db)&&isfinite(*deg);
}
static inline int dt_marker_extreme(const float z[][2],unsigned n,bool phase,bool max){
 int k=-1;float best=0;
 for(unsigned i=0;i<n;i++){float db,deg;if(!dt_marker_values(z[i],&db,&deg))continue;float v=phase?deg:db;if(k<0||(max?v>best:v<best)){k=(int)i;best=v;}}
 return k;
}
static inline float dt_marker_delta_phase(float a,float b){float d=a-b;if(d>180.f)d-=360.f;if(d<-180.f)d+=360.f;return d;}
