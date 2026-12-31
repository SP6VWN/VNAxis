/* VNAxis adaptation by SP6VWN. Modification reference date: 2026-12-27.
 * Notice added 2026-12-31; reference date is not a claim of the last edit.
 * Existing upstream attribution and license terms remain unchanged. */
/* SP6VWN VNA: S21 calculations. GPL-3.0-or-later. */
#include "s21_math.h"
#include <math.h>
#include <stdint.h>
static bool finite_c(s21_complex z) { return isfinite(z.re) && isfinite(z.im); }
static bool limit_ok(float a) { return isfinite(a) && a>0.0f; }
static bool divide(s21_complex a, s21_complex b, s21_complex *out) {
    if (!finite_c(a) || !finite_c(b)) return false;
    float scale=fmaxf(fabsf(b.re),fabsf(b.im));
    if (!(scale>0.0f)) return false;
    float br=b.re/scale, bi=b.im/scale, ar=a.re/scale, ai=a.im/scale;
    float d=br*br+bi*bi;
    s21_complex v={(ar*br+ai*bi)/d,(ai*br-ar*bi)/d};
    if (!finite_c(v)) return false;
    *out=v; return true;
}
s21_result s21_ratio(s21_complex rx,s21_complex ref,bool acquired,bool clipped,float min_ref,s21_complex *out) {
    if (!out || !limit_ok(min_ref)) return S21_INVALID;
    if (!acquired) return S21_RF_FAILURE;
    if (clipped) return S21_OVERLOAD;
    if (!finite_c(rx)||!finite_c(ref)) return S21_INVALID;
    float amplitude=hypotf(ref.re,ref.im);
    if (!isfinite(amplitude)) return S21_INVALID;
    if (amplitude<min_ref) return S21_WEAK_REF;
    return divide(rx,ref,out)?S21_OK:S21_INVALID;
}
static s21_result tracking(s21_complex h,s21_complex x,float min_h,float min_tracking,s21_complex *et) {
    if (!finite_c(h)||!finite_c(x)) return S21_INVALID;
    s21_complex d={h.re-x.re,h.im-x.im};
    if (!finite_c(d)) return S21_INVALID;
    float ah=hypotf(h.re,h.im), ad=hypotf(d.re,d.im);
    if (!isfinite(ah)||!isfinite(ad)) return S21_INVALID;
    if (ah<min_h || ad<min_tracking) return S21_WEAK_TRACKING;
    if (!divide((s21_complex){1,0},d,et)) return S21_INVALID;
    if (et->re==0 && et->im==0) return S21_INVALID;
    return S21_OK;
}
s21_result s21_prepare_tracking(s21_complex *h,const s21_complex *x,size_t n,float min_h,float min_tracking,size_t *bad_index) {
    if (bad_index) *bad_index=(size_t)-1;
    if (!h || n<2 || n>201 || !limit_ok(min_h) || !limit_ok(min_tracking) ) return S21_INVALID;
    if (x) {
        uintptr_t a=(uintptr_t)h,b=(uintptr_t)x;
        if ((a>b?a-b:b-a)<n*sizeof(*h)) return S21_INVALID;
    }
    /* Workspace is private to the calibration task; no ISR/UI may write it. */
    for (size_t i=0;i<n;++i) {
        s21_complex et;
        s21_result r=tracking(h[i],x?x[i]:(s21_complex){0,0},min_h,min_tracking,&et);
        if (r!=S21_OK) { if (bad_index) *bad_index=i; return r; }
    }
    for (size_t i=0;i<n;++i) {
        s21_complex et={0,0};
        /* Same immutable inputs; all points validated above. */
        (void)tracking(h[i],x?x[i]:(s21_complex){0,0},min_h,min_tracking,&et);
        h[i]=et;
    }
    return S21_OK;
}
s21_result s21_correct(s21_complex m,s21_complex x,s21_complex et,s21_complex *out) {
    if (!out || !finite_c(m)||!finite_c(x)||!finite_c(et)||(et.re==0&&et.im==0)) return S21_INVALID;
    float a=m.re-x.re,b=m.im-x.im;
    s21_complex v={a*et.re-b*et.im,a*et.im+b*et.re};
    if (!finite_c(v)) return S21_INVALID;
    *out=v;return S21_OK;
}
