/* SP6VWN VNA: S21 acquisition. GPL-3.0-or-later. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "rf.h"
#include "s21_math.h"
#define S21_MAX_POINTS 301u
/* Weak RX is informational, never a substitute for a calibrated measurement limit. */
typedef struct { s21_result status; bool weak_rx; } s21_point_result;
s21_point_result rf_s21_point(uint32_t hz, bool both, uint32_t samples, cf_t *s11, cf_t *s21);
bool rf_s21_restore(void);
typedef struct {
    uint16_t count, weak_rx, failed_index;
    s21_result error;
    bool valid, cancelled, restore_ok, mid_weak;
} s21_scan_result;
/* Private working arrays. No consumer may read them unless result.valid is true.
 * No calibration, storage, UI, or USB side effects. */
s21_scan_result s21_raw_scan(uint32_t lo, uint32_t hi, uint16_t n, bool both,
                             float s11[][2], float s21[][2], bool (*abort_poll)(void));
/* Optional trace only on first S21 acquisition, not an extra capture. */
typedef struct {
 cf_t ref,rx; float ref_rms,rx_rms,ref_res,rx_res;
 uint32_t prep_ms,target_ms,mark_tune,mark_port,mark_gain,mark_capture;
 uint16_t frames; uint8_t before_gain,before_port,after_gain,after_port;
 bool clipped,captured; int16_t samples[256];
} s21_first_trace;
bool rf_s21_untouched(void);
s21_point_result rf_s21_first(uint32_t hz,bool both,cf_t*s11,cf_t*s21,s21_first_trace*t,bool(*poll)(void));
typedef void (*s21_observer)(void *ctx,uint16_t index,uint32_t hz,s21_point_result p,cf_t s11,cf_t s21,uint32_t ms);
/* Same scan engine; diagnostic observer runs between points, no I/O. */
s21_scan_result s21_scan_observed(uint32_t lo,uint32_t hi,uint16_t n,bool both,float s11[][2],float s21[][2],bool(*poll)(void),s21_observer observe,void*ctx,s21_first_trace*first);
