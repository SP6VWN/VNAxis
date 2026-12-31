/* SP6VWN VNA INTERNAL / GPL-3.0-or-later. Analysis only; no RF or storage. */
#pragma once
#include "dt_markers.h"
/* Same three-term one-port algebra and interpolation as the existing S11 sweep.
 * Separate immutable calibration input, no change to the active S11 properties. */
static inline bool dt_filter_correct(float d[2],const float c[][2],const float es[][2],const float er[][2],uint32_t lo,uint32_t hi,unsigned n,uint32_t f){
 if(n<2||hi<=lo||f<lo||f>hi)return false;
 uint64_t pos=(uint64_t)(f-lo)*(n-1);uint32_t span=hi-lo;
 unsigned i=pos/span;float t=(float)(pos%span)/span;
 unsigned j=(pos+span-1)/span;
 if(j<n&&lo+(uint32_t)((uint64_t)span*j/(n-1))==f){i=j;t=0.f;}
 if(i>=n-1){i=n-2;t=1.f;}
 float edr=c[i][0]+(c[i+1][0]-c[i][0])*t,edi=c[i][1]+(c[i+1][1]-c[i][1])*t;
 float sr=es[i][0]+(es[i+1][0]-es[i][0])*t,si=es[i][1]+(es[i+1][1]-es[i][1])*t;
 float tr=er[i][0]+(er[i+1][0]-er[i][0])*t,ti=er[i][1]+(er[i+1][1]-er[i][1])*t;
 float mr=d[0]-edr,mi=d[1]-edi,dr=tr+mr*sr-mi*si,di=ti+mr*si+mi*sr;
 float sq=dr*dr+di*di;if(!(sq>0)||!isfinite(sq))return false;
 d[0]=(mr*dr+mi*di)/sq;d[1]=(mi*dr-mr*di)/sq;return isfinite(d[0])&&isfinite(d[1]);
}
static inline bool dt_series_z(const float z[2],float *mag){
 /* 50-ohm source/load, series two-terminal DUT, THRU plane at fixture.
  * Z = 2 Z0 (1/S21 - 1). Caller requires calibrated, qualified S21. */
 float sq=z[0]*z[0]+z[1]*z[1];if(!(sq>0)||!isfinite(sq))return false;
 *mag=100.f*hypotf(z[0]/sq-1.f,-z[1]/sq);return isfinite(*mag);
}
typedef struct {float min,max;unsigned peak;bool valid;} dt_rf_stats;
static inline dt_rf_stats dt_rf_get_stats(const float z[][2],unsigned n){
 dt_rf_stats r={0};for(unsigned i=0;i<n;i++){float db,ph;if(!dt_marker_values(z[i],&db,&ph))return (dt_rf_stats){0};
 if(!r.valid||db>r.max){r.max=db;r.peak=i;}if(!r.valid||db<r.min)r.min=db;r.valid=true;}return r;
}
/* Width of the contiguous lobe around the highest measured sample. No extrapolation;
 * threshold crossings are linear estimates in dB, not additional RF samples. */
static inline bool dt_filter_width(const float z[][2],unsigned n,uint32_t lo,uint32_t hi,dt_rf_stats s,float *bw){
 if(!s.valid||n<3||s.peak==0||s.peak>=n-1||hi<=lo)return false;
 float threshold=s.max-3.f,a,b,ph;unsigned l=s.peak,r=s.peak;
 while(l>0){if(!dt_marker_values(z[l-1],&a,&ph))return false;if(a<threshold)break;l--;}
 while(r+1<n){if(!dt_marker_values(z[r+1],&a,&ph))return false;if(a<threshold)break;r++;}
 if(l==0||r==n-1)return false;
 dt_marker_values(z[l-1],&a,&ph);dt_marker_values(z[l],&b,&ph);float left=l-1+(threshold-a)/(b-a);
 dt_marker_values(z[r],&a,&ph);dt_marker_values(z[r+1],&b,&ph);float right=r+(threshold-a)/(b-a);
 *bw=(right-left)*(float)(hi-lo)/(n-1);return isfinite(*bw)&&*bw>0;
}

/* Classify the measured response at peak - 3 dB. Require >=6 dB contrast,
 * >=3 samples per run and no extrapolation; validate manual selection. */
enum { DT_F_AUTO, DT_F_LPF, DT_F_HPF, DT_F_BPF, DT_F_BSF };
enum { DT_F_OK, DT_F_NODATA, DT_F_RAW, DT_F_BAD, DT_F_AMBIG, DT_F_MISMATCH };
typedef struct {
 uint8_t type,status; bool has_l,has_h; uint16_t peak,edge_l,edge_h;
 uint32_t fl,fh; float peak_db,threshold;
} dt_filter_result;
static inline uint32_t dt_filter_hz(uint32_t lo,uint32_t hi,unsigned n,unsigned i){return lo+(uint32_t)((uint64_t)(hi-lo)*i/(n-1));}
static inline bool dt_filter_db(const float z[2],float *db){
 float a=hypotf(z[0],z[1]);if(!(a>0.f)||!isfinite(a))return false;
 *db=20.f*log10f(a);return isfinite(*db);
}
static inline dt_filter_result dt_filter_analyze(const float z[][2],unsigned n,uint32_t lo,uint32_t hi,unsigned mode,bool cal,bool complete){
 dt_filter_result r={.status=DT_F_NODATA};
 if(!z||n<3||n>301||hi<=lo||hi-lo<n-1)return r;
 if(!complete){r.status=DT_F_BAD;return r;}if(!cal){r.status=DT_F_RAW;return r;}
 float min=0,db;for(unsigned i=0;i<n;i++){
   if(!dt_filter_db(z[i],&db)){r.status=DT_F_BAD;return r;}
   if(!i||db>r.peak_db){r.peak_db=db;r.peak=i;}if(!i||db<min)min=db;
 }
 r.threshold=r.peak_db-3.f;r.status=DT_F_AMBIG;
 if(r.peak_db-min<6.f)return r;
 unsigned runs=1,run=0,edges[2]={0},nearest[2]={0};uint32_t freq[2]={0};
 float prev=0;bool first=false,above=false;
 for(unsigned i=0;i<n;i++){
   dt_filter_db(z[i],&db);bool a=db>=r.threshold;
   if(!i){first=above=a;run=1;prev=db;continue;}
   if(a!=above){
     if(run<3||runs>=3)return r;
     unsigned e=runs-1;float t=(r.threshold-prev)/(db-prev);
     uint32_t fa=dt_filter_hz(lo,hi,n,i-1),fb=dt_filter_hz(lo,hi,n,i);
     freq[e]=fa+(uint32_t)((fb-fa)*t+0.5f);nearest[e]=t<.5f?i-1:i;edges[e]=i;
     runs++;above=a;run=0;
   }run++;prev=db;
 }
 if(run<3)return r;
 r.type=runs==2?(first?DT_F_LPF:DT_F_HPF):runs==3?(first?DT_F_BSF:DT_F_BPF):DT_F_AUTO;
 if(!r.type)return r;
 /* Both BSF flanks must have adequate contrast relative to the notch. */
 if(r.type==DT_F_BSF){float a=-INFINITY,b=-INFINITY,v=INFINITY;
   for(unsigned i=0;i<n;i++){dt_filter_db(z[i],&db);if(i<edges[0])a=fmaxf(a,db);else if(i>=edges[1])b=fmaxf(b,db);else v=fminf(v,db);}
   if(fminf(a,b)-v<6.f){r.type=DT_F_AUTO;return r;}
 }
 if(mode&&mode!=r.type){r.status=DT_F_MISMATCH;return r;}
 if(r.type==DT_F_LPF){r.has_h=true;r.fh=freq[0];r.edge_h=nearest[0];}
 else if(r.type==DT_F_HPF){r.has_l=true;r.fl=freq[0];r.edge_l=nearest[0];}
 else {r.has_l=r.has_h=true;r.fl=freq[0];r.fh=freq[1];r.edge_l=nearest[0];r.edge_h=nearest[1];if(r.fh<=r.fl){r.has_l=r.has_h=false;r.type=DT_F_AUTO;return r;}}
 r.status=DT_F_OK;return r;
}
/* Explicit marker-defined intervals: no claim about an unspecified filter mask. */
typedef struct {bool valid,rl_valid;float min,max,rl;} dt_filter_band;
static inline dt_filter_band dt_filter_interval(const float tx[][2],const float rx[][2],unsigned n,unsigned a,unsigned b,bool txok,bool rxok){
 dt_filter_band r={0};if(a>=b||b>=n||n>301)return r;
 float db,gm=0;bool tok=tx&&txok,rok=rx&&rxok;
 for(unsigned i=a;i<=b;i++){
   if(tok){if(!dt_filter_db(tx[i],&db))tok=false;
     else {if(i==a||db<r.min)r.min=db;if(i==a||db>r.max)r.max=db;}}
   if(rok){float g=hypotf(rx[i][0],rx[i][1]);if(!isfinite(g)||g>1.f)rok=false;else gm=fmaxf(gm,g);}
 }r.valid=tok;if(!tok)r.min=r.max=0;
 if(rok&&gm>0){r.rl=-20.f*log10f(gm);r.rl_valid=isfinite(r.rl);}return r;
}
static inline bool dt_filter_complete(unsigned n,unsigned count,unsigned drawable,unsigned weak,bool error){return n>=3&&n<=301&&count==n&&drawable==n&&!weak&&!error;}

/* Choke estimates: passive two-terminal series DUT in 50 ohm. Numerical
 * admission floor, NOT a measured dynamic range. Reject negative R, never fold it.
 * Require complete calibrated sweep at call site. */
#define DT_CHOKE_MIN_S21 0.001f
static inline bool dt_choke_z(const float z[2],float *r,float *x,float *mag){
 float a=hypotf(z[0],z[1]);if(!isfinite(a)||a<DT_CHOKE_MIN_S21||a>1.f)return false;
 float sq=z[0]*z[0]+z[1]*z[1];*r=100.f*(z[0]/sq-1.f);*x=-100.f*z[1]/sq;*mag=hypotf(*r,*x);
 return isfinite(*mag)&&*r>=0.f;
}
static inline float dt_choke_value(const float z[2],unsigned view){float r,x,m;return dt_choke_z(z,&r,&x,&m)?view==1?m:view==2?r:x:NAN;}
static inline int dt_choke_extreme(const float z[][2],unsigned n,unsigned view,bool max){
 int k=-1;float best=0;for(unsigned i=0;i<n;i++){float v=dt_choke_value(z[i],view);if(isfinite(v)&&(k<0||(max?v>best:v<best))){best=v;k=i;}}return k;
}
typedef struct {float min_z,min_r;unsigned count;bool valid;} dt_choke_band;
static inline dt_choke_band dt_choke_interval(const float z[][2],unsigned n,uint32_t lo,uint32_t hi,uint32_t a,uint32_t b,bool ok){
 dt_choke_band t={0};if(!z||!ok||n<3||n>301||lo>a||hi<b||a>=b||hi<=lo)return t;
 bool good=true;for(unsigned i=0;i<n;i++){uint32_t f=dt_filter_hz(lo,hi,n,i);if(f<a||f>b)continue;
 float r,x,m;bool v=dt_choke_z(z[i],&r,&x,&m);if(v){if(!t.count||m<t.min_z)t.min_z=m;if(!t.count||r<t.min_r)t.min_r=r;}else good=false;t.count++;
 }t.valid=good&&t.count>=3;return t;
}
