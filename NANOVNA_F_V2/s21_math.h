/* SP6VWN VNA: S21 calculations. GPL-3.0-or-later. */
#ifndef SP6VWN_S21_MATH_H
#define SP6VWN_S21_MATH_H
#include <stdbool.h>
#include <stddef.h>
typedef struct { float re, im; } s21_complex;
typedef enum { S21_OK=0, S21_INVALID, S21_RF_FAILURE, S21_OVERLOAD, S21_WEAK_REF, S21_WEAK_TRACKING } s21_result;
/* min_ref: positive amplitude in the same units as REF. No production default.
 * Acquisition/overload flags are supplied by RF driver. Zero RX is not an RF failure. */
s21_result s21_ratio(s21_complex rx, s21_complex ref, bool acquired, bool clipped, float min_ref, s21_complex *out);
/* H = raw THRU, X = raw ISOLN or NULL. H becomes ET=1/(H-X) only after
 * every point has passed. H and X must be separate, stable RAM arrays.
 * No hardware acquisition or persistent commit here. Thresholds in ratio units. */
s21_result s21_prepare_tracking(s21_complex *h, const s21_complex *x, size_t n, float min_h, float min_tracking, size_t *bad_index);
/* T=(M-X)*ET. X=0 for calibration without ISOLN. */
s21_result s21_correct(s21_complex m, s21_complex x, s21_complex et, s21_complex *out);
#endif
