/* SP6VWN VNA, independent S21 calibration, GPL-3.0-or-later. */
#pragma once
#include "s21_scan.h"
#define S21_CAL_LO 50000u
#define S21_CAL_HI 1500000000u
#define S21_CAL_N 201u /* immutable v1 on-disk calibration grid */
#define S21_CAL_MAGIC 0x32433153u /* S1C2 */
#define S21_CAL_ISOLIN 1u
/* Fixed format, little-endian STM32 floats. CRC covers header excluding CRC, and both arrays.
 * T and I are RAW complex ratios, not error terms. Absent I is all zero. */
typedef struct { uint32_t magic, version, generation, lo, hi, n, flags, crc; } s21_cal_header;
typedef enum { S21_CAL_NONE, S21_CAL_SAVED, S21_CAL_DISK_ERROR } s21_cal_disk;
/* All grid points must be finite. THRU 0.1..2 in ratio; ISOLIN <= -20 dB relative to THRU.
 * |THRU - ISOLIN| >= 0.1.
 * These are provisional standard sanity guards, not measurement limits. */
bool s21_cal_thru_ok(const float t[][2]);
bool s21_cal_pair_ok(const float t[][2], const float x[][2], bool isolation);
/* Correction only on exactly matching grid; no interpolation/extrapolation. */
s21_result s21_cal_correct_point(const s21_cal_header *h,uint32_t lo,uint32_t hi,uint16_t n,uint16_t i,const float t[][2],const float x[][2],s21_complex m,s21_complex *out);
/* Output arrays are private; use only after S21_CAL_SAVED. */
s21_cal_disk s21_cal_load(s21_cal_header *h,float t[][2],float x[][2]);
/* Caller lends 4096 bytes of exclusive NOR scratch; no display drawing until return. */
bool s21_cal_save(s21_cal_header *h,const float t[][2],const float x[][2],bool isolation,void *scratch);

/* Grid-specific v2 bank preserves the legacy v1 files. No interpolation. */
bool s21_cal_thru_grid_ok(const float t[][2],uint16_t n);
bool s21_cal_pair_grid_ok(const float t[][2],const float x[][2],bool isolation,uint16_t n);
uint32_t s21_grid_hz(uint32_t lo,uint32_t hi,uint16_t n,uint16_t i);
bool s21_cal_covers(const s21_cal_header*h,uint32_t lo,uint32_t hi,uint16_t n);
s21_result s21_cal_correct_grid_point(const s21_cal_header*h,uint32_t lo,uint32_t hi,uint16_t n,uint16_t i,const float t[][2],const float x[][2],s21_complex m,s21_complex*out);
s21_cal_disk s21_cal_load_grid(s21_cal_header*h,float t[][2],float x[][2],uint32_t lo,uint32_t hi,uint16_t n);
/* Validated latest record of each bank: grid v2 [0], legacy v1 [1].
 * Does not load data, write, or select a measurement grid. */
void s21_cal_summary(s21_cal_header h[2],s21_cal_disk state[2]);
bool s21_cal_save_grid(s21_cal_header*h,const float t[][2],const float x[][2],bool isolation,void*scratch,uint32_t lo,uint32_t hi,uint16_t n);

#ifdef SP6VWN_CAL_STORAGE
void s21_cal_summary_grid(s21_cal_header h[2],s21_cal_disk state[2],uint32_t lo,uint32_t hi,uint16_t n);
#endif
