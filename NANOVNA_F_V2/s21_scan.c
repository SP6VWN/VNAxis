/* VNAxis adaptation by SP6VWN. Modification reference date: 2026-12-27.
 * Notice added 2026-12-31; reference date is not a claim of the last edit.
 * Existing upstream attribution and license terms remain unchanged. */
/* SP6VWN VNA — GPL-3.0-or-later. */
#include "s21_scan.h"
#include "hw.h"
s21_scan_result s21_scan_observed(uint32_t lo,uint32_t hi,uint16_t n,bool both,
 float s11[][2],float s21[][2],bool (*poll)(void),s21_observer observe,void*ctx,s21_first_trace*first) {
 s21_scan_result r={.failed_index=UINT16_MAX,.error=S21_INVALID,.restore_ok=true};
 if(lo<50000u||hi>1500000000u||lo>hi||n<2||n>S21_MAX_POINTS||(!observe&&(!s21||(both&&!s11)))||
 (both&&s11&&s21&&((uintptr_t)s11>(uintptr_t)s21?(uintptr_t)s11-(uintptr_t)s21:(uintptr_t)s21-(uintptr_t)s11)<n*sizeof(*s21)))return r;
 r.error=S21_OK;
 for(uint16_t i=0;i<n;++i){
  if(poll&&poll()){r.cancelled=true;break;}
  uint32_t f=lo+(uint32_t)((uint64_t)(hi-lo)*i/(n-1)),start=observe?now_ms():0;
  cf_t a={0},b={0};
  s21_point_result p=i==0?rf_s21_first(f,both,&a,&b,first,poll):rf_s21_point(f,both,128,&a,&b);
  if(observe)observe(ctx,i,f,p,a,b,now_ms()-start);
  if(p.status!=S21_OK){r.error=p.status;r.failed_index=i;if(poll&&poll())r.cancelled=true;break;}
  if(both&&s11){s11[i][0]=a.re;s11[i][1]=a.im;}
  if(s21){s21[i][0]=b.re;s21[i][1]=b.im;}
  r.weak_rx+=p.weak_rx;if(i==n/2)r.mid_weak=p.weak_rx;++r.count;
 }
 if(r.count==n&&poll&&poll())r.cancelled=true;
 r.restore_ok=rf_s21_restore();r.valid=r.count==n&&r.error==S21_OK&&!r.cancelled&&r.restore_ok;
 return r;
}
s21_scan_result s21_raw_scan(uint32_t lo,uint32_t hi,uint16_t n,bool both,float s11[][2],float s21[][2],bool(*poll)(void)){
 return s21_scan_observed(lo,hi,n,both,s11,s21,poll,0,0,0);
}
