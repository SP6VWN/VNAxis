/* SP6VWN VNA: independent small-signal ferrite point measurement. GPL-3.0-or-later. */
#pragma once
#include <math.h>
#include <stdint.h>
enum { FE_IDLE, FE_BUSY, FE_OK, FE_NOCAL, FE_STARTER, FE_RF, FE_RANGE, FE_CAP, FE_RESTORE, FE_STORAGE };
typedef struct { float r,x,z,l_nh,al_nh,q; } dt_ferrite_result_t;
/* Guard rails are conservative numerical bounds, NOT a calibrated accuracy specification. */
static inline uint8_t dt_ferrite_calc(uint32_t f, unsigned n, float r, float x, dt_ferrite_result_t *o) {
  *o = (dt_ferrite_result_t){0};
  if (!f || n<1 || n>99 || !isfinite(r) || !isfinite(x) || r<0) return FE_RANGE;
  float z = sqrtf(r*r+x*x);
  if (!isfinite(z) || z<0.25f || z>10000.f) return FE_RANGE;
  o->r=r; o->x=x; o->z=z;
  if (x<=0) return FE_CAP;
  o->l_nh = x * (1e9f / (6.28318530718f * (float)f));
  o->al_nh = o->l_nh / ((float)n*(float)n);
  o->q = r>0.01f ? x/r : -1.f;
  return isfinite(o->al_nh) && o->al_nh>0 ? FE_OK : FE_RANGE;
}
