/* Shared lossless glyph byte reader for the band renderer and direct LCD text.
 * Generated tables only; the 256-byte history belongs to one glyph on stack. */
#pragma once
#include "dt_fonts.h"
typedef struct {
  const uint8_t *d;
  unsigned produced, left, dist, kind;
  uint8_t history[256];
} dt_compact_reader;
static inline void dt_compact_init(dt_compact_reader *r, const dt_font_t *f, const dt_glyph_t *g) {
  r->kind = g->off >> 14;
  r->d = f->bits + (g->off & 0x3fffu);
  r->produced = r->left = r->dist = 0;
}
static inline unsigned dt_compact_next(dt_compact_reader *r) {
  if (r->kind < 2) return *r->d++;
  if (!r->left) {
    unsigned token = *r->d++;
    if (token < 128) { r->left = token + 1; r->dist = 0; }
    else { r->left = token - 128 + 3; r->dist = (unsigned)*r->d++ + 1; }
  }
  /* Valid for every stream generated and verified by optimize_fonts.py. */
  if (r->dist > r->produced) return 0;
  unsigned v = r->dist ? r->history[(r->produced - r->dist) & 255u] : *r->d++;
  r->history[r->produced++ & 255u] = (uint8_t)v;
  --r->left;
  return v;
}
