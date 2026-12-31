/* SP6VWN VNA, GPL-3.0-or-later. DeepVNA S11 presentation helpers. */
#pragma once
#include <math.h>
static inline void dt_s11_z50(const float *v,float *r,float *x) {
 float a=v[0], b=v[1], dr=1.f-a, d=dr*dr+b*b;
 if(!isfinite(d)||!isfinite(a)||!isfinite(b)){*r=*x=NAN;return;}
 if(d==0.f){*r=(a==1.f&&b==0.f)?INFINITY:NAN;*x=NAN;return;}
 *r=50.f*((1.f+a)*dr-b*b)/d;
 *x=100.f*b/d;
 if(!isfinite(*r))*r=NAN;
 if(!isfinite(*x))*x=NAN;
}
static inline float dt_s11_swr(float gr,float gi) {
 float g=sqrtf(gr*gr+gi*gi);
 if(!isfinite(g)||g>1.f)return NAN;
 return g==1.f?INFINITY:(1.f+g)/(1.f-g);
}
