/*
 * Dude Tested UI drawing layer, see dt_gfx.h
 * GPL v3 or later, same as NanoVNA-D.
 */
#include <string.h>
#include "dt_gfx.h"
#ifdef SP6VWN_INT3B
#include "dt_plot_scale.h"
#endif
#ifdef DT_DEEPVNA
#include "dt_compact_font.h"
#endif

#define DT_MAX_PRIMS   150
#ifdef SP6VWN_INT3B
#define DT_MAX_POINTS  1300 /* two 301-point traces or full Smith grid + 301 trace */
#else
#define DT_MAX_POINTS  1200
#endif
//                     // Smith chart: grid circles plus a 101-point trace
#define DT_TEXT_POOL  2048

enum { P_RECT, P_TEXT, P_POLY, P_LINE, P_HDASH, P_VDASH, P_BITS, P_GAP, P_CLIP };

typedef struct {
  uint8_t  type;
  uint8_t  a, b;               // dash on/off, line thickness
  dt_color_t c;
  int16_t  x, y, w, h;         // bounding box (rect / dash) or text origin
  union {
    struct { const dt_font_t *f; const char *s; } t;
    struct { uint16_t first, n; } p;
    struct { const uint8_t *b; uint8_t n, stride; } m;   // 1-bit image; a = scale
  } u;
} dt_prim_t;

// Display list storage lives in caller-provided memory (on the H4 it borrows the
// classic graph's point cache, so it costs no RAM of its own)
static dt_prim_t *prims;
static int16_t   *points;
static char      *text_pool;
static int        max_prims, max_points, max_text;
static int        n_prims, n_points, n_text, overflow;

void dt_gfx_set_memory(void *mem, uint32_t size) {
  uint8_t *m = (uint8_t *)mem;
  uint32_t pr = DT_MAX_PRIMS * sizeof(dt_prim_t), pt = DT_MAX_POINTS * sizeof(int16_t);
  if (size < pr + pt + 256) { prims = NULL; return; }
  prims  = (dt_prim_t *)m;                  max_prims = DT_MAX_PRIMS;
  points = (int16_t *)(m + pr);             max_points = DT_MAX_POINTS;
  text_pool = (char *)(m + pr + pt);
  max_text = size - pr - pt;
  if (max_text > DT_TEXT_POOL) max_text = DT_TEXT_POOL;
}
static dt_color_t bg_color;
static int render_width=DT_DW;

static dt_prim_t *add(uint8_t type, dt_color_t c) {
  if (!prims || n_prims >= max_prims) { overflow = 1; return NULL; }
  dt_prim_t *p = &prims[n_prims++];
  p->type = type;
  p->c = c;
  return p;
}

void dt_gfx_begin(dt_color_t background) {
  n_prims = n_points = n_text = overflow = 0;
  bg_color = background;
}

int dt_gfx_prim_count(void) { return n_prims; }
int dt_gfx_overflow(void)   { return overflow; }

const char *dt_strdup(const char *s) {
  int len = strlen(s) + 1;
  if (!prims || n_text + len > max_text) { overflow = 1; return ""; }
  char *d = &text_pool[n_text];
  memcpy(d, s, len);
  n_text += len;
  return d;
}

// Everything below is stored in real pixels. At one to one DT_PX() changes nothing.
#define DT_THICK(t) (((t) * DT_SCALE2 + 1) >> 1)   // line thickness: 1 -> 2 and 2 -> 3 at one and a half
#define DT_HAIR     ((DT_SCALE2 + 1) >> 1)         // thinnest line that still looks even

static void rect_px(int x, int y, int w, int h, dt_color_t c) {
  if (w <= 0 || h <= 0) return;
  dt_prim_t *p = add(P_RECT, c);
  if (!p) return;
  p->x = x; p->y = y; p->w = w; p->h = h;
}

void dt_rect(int x, int y, int w, int h, dt_color_t c) {
  if (w <= 0 || h <= 0) return;
  // Edges, not sizes, are scaled: boxes that touch on the layout grid still touch on the screen
  int x0 = DT_PX(x), y0 = DT_PX(y), dw = DT_PX(x + w) - x0, dh = DT_PX(y + h) - y0;
  if (dw < DT_HAIR) dw = DT_HAIR;
  if (dh < DT_HAIR) dh = DT_HAIR;
  rect_px(x0, y0, dw, dh, c);
}

void dt_frame(int x, int y, int w, int h, int t, dt_color_t c) {
  int x0 = DT_PX(x), y0 = DT_PX(y), x1 = DT_PX(x + w), y1 = DT_PX(y + h), d = DT_THICK(t);
  rect_px(x0, y0, x1 - x0, d, c);
  rect_px(x0, y1 - d, x1 - x0, d, c);
  rect_px(x0, y0 + d, d, y1 - y0 - 2 * d, c);
  rect_px(x1 - d, y0 + d, d, y1 - y0 - 2 * d, c);
}

/* A physical-pixel sample matching the trace brush. */
void dt_trace_sample(int x,int y,int w,int px,dt_color_t c) {
  rect_px(DT_PX(x), DT_PX(y)-px/2, DT_PX(x+w)-DT_PX(x), px, c);
}

void dt_hline(int x, int y, int w, int t, dt_color_t c) { dt_rect(x, y, w, t, c); }
void dt_vline(int x, int y, int h, int t, dt_color_t c) { dt_rect(x, y, t, h, c); }

void dt_hdash(int x, int y, int w, int t, int on, int off, dt_color_t c) {
  dt_prim_t *p = add(P_HDASH, c);
  if (!p) return;
  p->x = DT_PX(x); p->y = DT_PX(y); p->w = DT_PX(x + w) - p->x; p->h = DT_THICK(t);
  p->a = DT_PX(on) ? DT_PX(on) : 1; p->b = DT_PX(off) ? DT_PX(off) : 1;
}

void dt_vdash(int x, int y, int h, int t, int on, int off, dt_color_t c) {
  dt_prim_t *p = add(P_VDASH, c);
  if (!p) return;
  p->x = DT_PX(x); p->y = DT_PX(y); p->w = DT_THICK(t); p->h = DT_PX(y + h) - p->y;
  p->a = DT_PX(on) ? DT_PX(on) : 1; p->b = DT_PX(off) ? DT_PX(off) : 1;
}

static dt_prim_t *add_points(uint8_t type, const int16_t *xy, int n, dt_color_t c) {
  if (n < 2 || n_points + 2 * n > max_points) { overflow = 1; return NULL; }
  dt_prim_t *p = add(type, c);
  if (!p) return NULL;
  int minx = 32767, miny = 32767, maxx = -32768, maxy = -32768;
  for (int i = 0; i < n; i++) {
    int x = DT_PX(xy[2 * i]), y = DT_PX(xy[2 * i + 1]);
    points[n_points + 2 * i] = x; points[n_points + 2 * i + 1] = y;
    if (x < minx) minx = x;
    if (x > maxx) maxx = x;
    if (y < miny) miny = y;
    if (y > maxy) maxy = y;
  }
  p->u.p.first = n_points; p->u.p.n = n;
  n_points += 2 * n;
  p->x = minx; p->y = miny; p->w = maxx - minx + 1; p->h = maxy - miny + 1;
  return p;
}

void dt_poly(const int16_t *xy, int n, dt_color_t c) { add_points(P_POLY, xy, n, c); }

void dt_bits(int x, int y, const uint8_t *bits, int n, int stride, int scale, dt_color_t c) {
  if (n <= 0 || scale <= 0) return;
  dt_prim_t *p = add(P_BITS, c);
  if (!p) return;
  p->x = DT_PX(x); p->y = DT_PX(y); p->w = p->h = DT_PX(n * scale); p->a = scale;   // a stays in layout pixels
  p->u.m.b = bits; p->u.m.n = n; p->u.m.stride = stride;
}

void dt_polyline(const int16_t *xy, int n, int thick, dt_color_t c) {
  dt_prim_t *p = add_points(P_LINE, xy, n, c);
  if (!p) return;
  thick = thick < 0 ? -thick : DT_THICK(thick);
  p->a = thick;
  p->x -= thick; p->y -= thick; p->w += 2 * thick; p->h += 2 * thick;
}

/* Gap sentinel: y<0 means invalid, bit 14 in x starts a new segment. */
void dt_polyline_gaps(const int16_t *xy,int n,int thick,dt_color_t c){
 if(n<2||n_points+2*n>max_points){overflow=1;return;}
 dt_prim_t *p=add(P_GAP,c);if(!p)return;
 p->u.p.first=n_points;p->u.p.n=n;p->a=thick < 0 ? -thick : DT_THICK(thick);
 p->x=p->y=0;p->w=DT_DH;p->h=DT_DW;
 for(int i=0;i<n;i++){int x=xy[2*i],y=xy[2*i+1];points[n_points++]=DT_PX(x&0x3fff)|(x&0x4000);points[n_points++]=y<0?-1:DT_PX(y);}
}
#ifdef SP6VWN_INT3B
/* Signed y and explicit gap sentinel; bounds stored in existing primitive. */
void dt_polyline_clipped(const int16_t *xy,int n,int thick,dt_color_t c,int left,int top,int right,int bottom){
 if(n<2||n_points+2*n>max_points){overflow=1;return;}
 dt_prim_t *p=add(P_CLIP,c);if(!p)return;
 p->u.p.first=n_points;p->u.p.n=n;p->a=thick < 0 ? -thick : DT_THICK(thick);
 p->x=DT_PX(left);p->y=DT_PX(top);p->w=DT_PX(right+1)-p->x;p->h=DT_PX(bottom+1)-p->y;
 for(int i=0;i<n;i++){int x=xy[2*i],y=xy[2*i+1];points[n_points++]=DT_PX(x&0x1fff)|(x&0xe000);points[n_points++]=y==DT_PLOT_GAP?DT_PLOT_GAP:DT_PX(y);}
}
static void clipped_brush(const dt_prim_t *p,int x,int y,int t);
#endif
static const dt_glyph_t *glyph(const dt_font_t *f, uint8_t ch) {
  if (ch < f->first || ch > f->last) ch = '?';
  if (ch < f->first || ch > f->last) return NULL;
  return &f->g[ch - f->first];
}

static int text_width_px(const dt_font_t *f, const char *s) {
  int w = 0;
  for (; *s; s++) {
    const dt_glyph_t *g = glyph(f, (uint8_t)*s);
    if (g) w += g->adv;
  }
  return w;
}

// In layout pixels, rounded up, so anything laid out beside the text clears it
int dt_text_width(const dt_font_t *f, const char *s) {
  return (text_width_px(f, s) * 2 + DT_SCALE2 - 1) / DT_SCALE2;
}

void dt_text(int x, int y, const dt_font_t *f, dt_color_t c, int align, const char *s) {
  if (!s || !*s) return;
  int w = text_width_px(f, s);
  x = DT_PX(x);
  if (align == DT_CENTER) x -= w / 2;
  else if (align == DT_RIGHT) x -= w;
  dt_prim_t *p = add(P_TEXT, c);
  if (!p) return;
  // A font's height is in layout pixels; scaled glyphs can round a pixel or two past it
  p->x = x; p->y = DT_PX(y); p->w = w; p->h = DT_SCALE2 == 2 ? f->height : DT_PX(f->height) + 2;
  p->u.t.f = f; p->u.t.s = s;
}

//------------------------------------------------------------------------------
// Rendering
//------------------------------------------------------------------------------
static uint16_t *band;          // current band buffer
static int band_y, band_h;

#define SWAP16(v) ((uint16_t)(((v) >> 8) | ((v) << 8)))

static inline void put(int x, int y, dt_color_t c) {
  if ((unsigned)x >= (unsigned)render_width) return;
  y -= band_y;
  if ((unsigned)y >= (unsigned)band_h) return;
  band[y * render_width + x] = SWAP16(c);
}

static void fill(int x, int y, int w, int h, dt_color_t c) {
  int x1 = x + w, y1 = y + h;
  if (x < 0) x = 0;
  if (x1 > render_width) x1 = render_width;
  if (y < band_y) y = band_y;
  if (y1 > band_y + band_h) y1 = band_y + band_h;
  uint16_t v = SWAP16(c);
  for (; y < y1; y++) {
    uint16_t *row = &band[(y - band_y) * render_width];
    for (int i = x; i < x1; i++) row[i] = v;
  }
}

// Blend color c over the band pixel with alpha a (0..15)
static inline void blend(int x, int y, dt_color_t c, int a) {
  if (a <= 0 || (unsigned)x >= (unsigned)render_width) return;
  y -= band_y;
  if ((unsigned)y >= (unsigned)band_h) return;
  uint16_t *d = &band[y * render_width + x];
  if (a >= 15) { *d = SWAP16(c); return; }
  uint16_t b = SWAP16(*d);
  int br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;
  int fr = c >> 11, fg = (c >> 5) & 63, fb = c & 31;
  int r = (fr * a + br * (15 - a) + 7) / 15;
  int g = (fg * a + bg * (15 - a) + 7) / 15;
  int bl = (fb * a + bb * (15 - a) + 7) / 15;
  *d = SWAP16((uint16_t)((r << 11) | (g << 5) | bl));
}

#ifdef DT_DEEPVNA
/* Decode one independently compressed glyph. History is local, so no extra
 * static RAM, no cross-glyph state, and no allocation. The generator verifies
 * the decoded 4-bit pixels against the original bitmap. */
static __attribute__((noinline)) void draw_compact_glyph(int gx, int gy,
    const dt_font_t *f, const dt_glyph_t *g, dt_color_t c, int start, int end) {
  dt_compact_reader r;
  dt_compact_init(&r, f, g);
  int pos = 0, w = g->w;
  while (pos < end) {
    unsigned v = dt_compact_next(&r);
    if (r.kind & 1u) {
      int a = v >> 4, n = (v & 15u) + 1;
      if (a && pos + n > start) {
        int first = pos < start ? start : pos, last = pos + n < end ? pos + n : end;
        for (int j = first; j < last; ++j) blend(gx + j % w, gy + j / w, c, a);
      }
      pos += n;
    } else {
      int a = v >> 4;
      if (a && pos >= start) blend(gx + pos % w, gy + pos / w, c, a);
      ++pos; a = v & 15u;
      if (a && pos >= start && pos < end) blend(gx + pos % w, gy + pos / w, c, a);
      ++pos;
    }
  }
}
#endif

static void draw_glyph(int gx, int gy, const dt_font_t *f, const dt_glyph_t *g, dt_color_t c) {
  int w = g->w, h = g->h;
  if (w == 0 || h == 0) return;
  int r0 = band_y - gy, r1 = band_y + band_h - gy;    // rows inside this band
  if (r0 < 0) r0 = 0;
  if (r1 > h) r1 = h;
  if (r0 >= r1) return;
#ifdef DT_DEEPVNA
  unsigned format = f->rle, off = g->off;
  if (format == 2) {
    format = off >> 14;
    if (format >= 2) { draw_compact_glyph(gx, gy, f, g, c, r0 * w, r1 * w); return; }
    off &= 0x3fffu;
  }
  const uint8_t *d = f->bits + off;
  if (!format) {
#else
  const uint8_t *d = f->bits + g->off;
  if (!f->rle) {
#endif
    for (int r = r0; r < r1; r++)
      for (int col = 0; col < w; col++) {
        int i = r * w + col;
        int a = (i & 1) ? (d[i >> 1] & 15) : (d[i >> 1] >> 4);
        if (a) blend(gx + col, gy + r, c, a);
      }
    return;
  }
  // Run-length: byte = value << 4 | (run - 1); decode from the start, skip rows above the band
  int pos = 0, end = r1 * w, start = r0 * w;
  while (pos < end) {
    uint8_t v = *d++;
    int a = v >> 4, n = (v & 15) + 1;
    if (a && pos + n > start) {
      for (int k = 0; k < n; k++) {
        int i = pos + k;
        if (i < start || i >= end) continue;
        blend(gx + i % w, gy + i / w, c, a);
      }
    }
    pos += n;
  }
}

static void draw_text(const dt_prim_t *p) {
  int x = p->x;
  for (const char *s = p->u.t.s; *s; s++) {
    const dt_glyph_t *g = glyph(p->u.t.f, (uint8_t)*s);
    if (!g) continue;
    draw_glyph(x + g->xo, p->y + g->yo, p->u.t.f, g, p->c);
    x += g->adv;
  }
}

// Even-odd scanline fill, sampling each row at its center
static void draw_poly(const dt_prim_t *p) {
  const int16_t *xy = &points[p->u.p.first];
  int n = p->u.p.n;
  int ya = p->y > band_y ? p->y : band_y;
  int yb = p->y + p->h < band_y + band_h ? p->y + p->h : band_y + band_h;
  for (int y = ya; y < yb; y++) {
    float sy = y + 0.5f, xs[16];
    int k = 0;
    for (int i = 0; i < n && k < 16; i++) {
      float x0 = xy[2 * i], y0 = xy[2 * i + 1];
      float x1 = xy[2 * ((i + 1) % n)], y1 = xy[2 * ((i + 1) % n) + 1];
      if ((y0 <= sy && y1 > sy) || (y1 <= sy && y0 > sy))
        xs[k++] = x0 + (sy - y0) * (x1 - x0) / (y1 - y0);
    }
    for (int i = 1; i < k; i++)                         // sort (k is tiny)
      for (int j = i; j > 0 && xs[j] < xs[j - 1]; j--) { float t = xs[j]; xs[j] = xs[j - 1]; xs[j - 1] = t; }
    for (int i = 0; i + 1 < k; i += 2) {
      int xa = (int)(xs[i] + 0.5f), xb = (int)(xs[i + 1] + 0.5f);
      fill(xa, y, xb - xa, 1, p->c);
    }
  }
}

#ifdef SP6VWN_INT3B
static void clipped_brush(const dt_prim_t *p,int x,int y,int t){
 int l=x>p->x?x:p->x,r=x+t<p->x+p->w?x+t:p->x+p->w;
 int a=y>p->y?y:p->y,b=y+t<p->y+p->h?y+t:p->y+p->h;
 if(l<r&&a<b)fill(l,a,r-l,b-a,p->c);
}
#endif
// Thick line: step along the major axis, square brush
static void draw_line(const dt_prim_t *p) {
  const int16_t *xy = &points[p->u.p.first];
  int t = p->a, h0 = t / 2;
  for (int i = 0; i + 1 < p->u.p.n; i++) {
    int x0 = xy[2 * i], y0 = xy[2 * i + 1], x1 = xy[2 * i + 2], y1 = xy[2 * i + 3];
#ifdef SP6VWN_INT3B
    bool raw=false;
#endif
    if(p->type==P_GAP){bool cut=x1&0x4000;x0&=0x3fff;x1&=0x3fff;if(y0>=0)fill(x0-h0,y0-h0,t,t,p->c);if(y1>=0)fill(x1-h0,y1-h0,t,t,p->c);if(y0<0||y1<0||cut)continue;}
#ifdef SP6VWN_INT3B
    if(p->type==P_CLIP){bool cut=x1&0x4000,wrap=x1&0x2000,raw0=x0&0x8000;raw=x1&0x8000;x0&=0x1fff;x1&=0x1fff;int top=p->y,bot=p->y+p->h-1;
      /* Phase wrap annotation, not measured data. Uses existing point flags,
       * one physical pixel, fixed dash period, and no display-list entries. */
      if(wrap&&cut&&y0!=DT_PLOT_GAP&&y1!=DT_PLOT_GAP&&y0>=top&&y0<=bot&&y1>=top&&y1<=bot){
        int hi=top,lo=bot; /* lower plotted edge to within one physical pixel */
        int dy=y1-y0,den=lo-hi-(dy<0?-dy:dy),num=dy<0?lo-y0:y0-hi;
        int x=den>0?x0+((x1-x0)*num+den/2)/den:(x0+x1)/2;
        if(x<x0)x=x0;
        if(x>x1)x=x1;
        int start=band_y>top?band_y:top,end=band_y+band_h<bot+1?band_y+band_h:bot+1;
        for(int y=start;y<end;y++)if((y-top)%12<6)clipped_brush(p,x,y,1);
      }
      if(y0!=DT_PLOT_GAP&&y0>=top&&y0<=bot&&(!raw0||(x0-p->x)%12<6))clipped_brush(p,x0-h0,y0-h0,t);
      if(y1!=DT_PLOT_GAP&&y1>=top&&y1<=bot&&(!raw||(x1-p->x)%12<6))clipped_brush(p,x1-h0,y1-h0,t);
      if(y0==DT_PLOT_GAP||y1==DT_PLOT_GAP||cut||raw0!=raw||!dt_plot_clip(&x0,&y0,&x1,&y1,top,bot))continue;
    }
#endif
    int ymin = (y0 < y1 ? y0 : y1) - t, ymax = (y0 > y1 ? y0 : y1) + t;
    if (ymax < band_y || ymin >= band_y + band_h) continue;
    int dx = x1 - x0, dy = y1 - y0;
    int steps = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy);
    if (steps == 0) steps = 1;
    for (int s = 0; s <= steps; s++) {
      int x = x0 + (dx * s + (dx >= 0 ? steps / 2 : -steps / 2)) / steps;
      int y = y0 + (dy * s + (dy >= 0 ? steps / 2 : -steps / 2)) / steps;
#ifdef SP6VWN_INT3B
      if(p->type==P_CLIP){if(!raw||(x-p->x)%12<6)clipped_brush(p,x-h0,y-h0,t);}else
#endif
      fill(x - h0, y - h0, t, t, p->c);
    }
  }
}

static void draw_dash(const dt_prim_t *p) {
  int period = p->a + p->b;
  if (p->type == P_HDASH) {
    for (int x = 0; x < p->w; x++)
      if (x % period < p->a) fill(p->x + x, p->y, 1, p->h, p->c);
  } else {
    int ya = p->y > band_y ? p->y : band_y;
    int yb = p->y + p->h < band_y + band_h ? p->y + p->h : band_y + band_h;
    for (int y = ya; y < yb; y++)
      if ((y - p->y) % period < p->a) fill(p->x, y, p->w, 1, p->c);
  }
}

// 1-bit image: runs of set modules in the rows that cross this band
static void draw_bits(const dt_prim_t *p) {
  int s = p->a, n = p->u.m.n;
  for (int r = 0; r < n; r++) {
    int y = p->y + DT_PX(r * s), sy = DT_PX((r + 1) * s) - DT_PX(r * s);
    if (y >= band_y + band_h || y + sy <= band_y) continue;
    const uint8_t *row = p->u.m.b + r * p->u.m.stride;
    for (int c = 0; c < n;) {
      if (!(row[c >> 3] & (0x80 >> (c & 7)))) { c++; continue; }
      int e = c;
      while (e < n && (row[e >> 3] & (0x80 >> (e & 7)))) e++;
      fill(p->x + DT_PX(c * s), y, DT_PX(e * s) - DT_PX(c * s), sy, p->c);
      c = e;
    }
  }
}

void dt_gfx_render_size(int w,int h,int y0,int y1,uint16_t *buf,int buf_pixels,dt_flush_t flush) {
  if(w<1||h<1||w>DT_H||h>DT_H)return;
  render_width=DT_PX(w);
  int bh = buf_pixels / render_width;
  if (bh < 1 || !prims) return;
  if (y0 < 0) y0 = 0;
  if (y1 > h) y1 = h;
  y0 = DT_PX(y0); y1 = DT_PX(y1);
  band = buf;
  for (band_y = y0; band_y < y1; band_y += bh) {
    band_h = (band_y + bh <= y1) ? bh : y1 - band_y;
    fill(0, band_y, render_width, band_h, bg_color);
    for (int i = 0; i < n_prims; i++) {
      const dt_prim_t *p = &prims[i];
      if (p->y >= band_y + band_h || p->y + p->h <= band_y) continue;   // not in this band
      switch (p->type) {
        case P_RECT:  fill(p->x, p->y, p->w, p->h, p->c); break;
        case P_TEXT:  draw_text(p); break;
        case P_POLY:  draw_poly(p); break;
        case P_LINE:
        case P_GAP:
        case P_CLIP: draw_line(p); break;
        case P_HDASH:
        case P_VDASH: draw_dash(p); break;
        case P_BITS:  draw_bits(p); break;
      }
    }
    flush(band_y, band_h, buf);
  }
}

void dt_gfx_render(int y0,int y1,uint16_t *buf,int buf_pixels,dt_flush_t flush){dt_gfx_render_size(DT_W,DT_H,y0,y1,buf,buf_pixels,flush);}
