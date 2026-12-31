/* SP6VWN VNA INTERNAL, GPL-3.0-or-later. Shared S21 display geometry. */
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <limits.h>
typedef struct {float lo,hi;unsigned divisions;} dt_plot_scale;
static inline dt_plot_scale dt_plot_bounds(bool phase,unsigned mode,float mn,float mx){
 if(phase){float lim=mode==1?90.f:mode==2?40.f:180.f;return (dt_plot_scale){-lim,lim,4};}
 if(mode){float span=mode==1?20.f:mode==2?40.f:80.f;return (dt_plot_scale){-span,span/4.f,5};}
 /* Include the 0 dB reference. Round outward with clearance on both sides. */
 mn=fminf(mn,0.f);mx=fmaxf(mx,0.f);
 float step=5.f,hi,lo;
 do {float pad=fmaxf(1.f,step*.2f);hi=step*ceilf((mx+pad)/step);lo=hi-4.f*step;
  if(lo<=mn-pad)break;
  step*=2.f;
 }while(step<=1280.f);
 return (dt_plot_scale){lo,hi,4};
}
#define DT_PLOT_GAP INT16_MIN
/* Unclamped signed ordinate. Preserve which side of the axis the sample is on. */
static inline int16_t dt_plot_y(dt_plot_scale s,float v,int top,int bot){
 if(!isfinite(v))return DT_PLOT_GAP;
 float y=top+(s.hi-v)*(bot-top)/(s.hi-s.lo);
 int z=(int)lroundf(fminf(12000.f,fmaxf(-12000.f,y)));
 if(v>s.hi&&z>=top)z=top-1;
 if(v<s.lo&&z<=bot)z=bot+1;
 return (int16_t)z;
}
/* Clip a segment to the vertical range, never clamp an entire off-screen segment. */
static inline bool dt_plot_clip(int *x0,int *y0,int *x1,int *y1,int top,int bot){
 int a=*x0,b=*y0,c=*x1,d=*y1;
 if((b<top&&d<top)||(b>bot&&d>bot))return false;
 if(b<top||b>bot){int e=b<top?top:bot;*x0=a+(int)(((int64_t)(c-a)*(e-b))/(d-b));*y0=e;}
 if(d<top||d>bot){int e=d<top?top:bot;*x1=a+(int)(((int64_t)(c-a)*(e-b))/(d-b));*y1=e;}
 return true;
}
