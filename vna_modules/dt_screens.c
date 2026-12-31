/* VNAxis adaptation by SP6VWN. Modification reference date: 2026-12-27.
 * Notice added 2026-12-31; reference date is not a claim of the last edit.
 * Existing upstream attribution and license terms remain unchanged. */
/*
 * Dude Tested UI screens, see dt_screens.h
 * Portrait 320 x 480. GPL v3 or later, same as NanoVNA-D.
 */
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "dt_screens.h"
#ifdef SP6VWN_INT3B
#include "dt_plot_scale.h"
#endif
#ifdef DT_DEEPVNA
#include "dt_qr.h"
#include "dt_qr_project.h"
#else
#include "dt_qr.c"   // Original About screen QR codes
#endif


//------------------------------------------------------------------------------
// Themes (one font, one accent; green/yellow for good/warning)
//------------------------------------------------------------------------------
const dt_theme_t dt_themes[DT_THEME_COUNT] = {
  {
#ifdef DT_DEEPVNA
    "DARK",
#else
    "DT",
#endif
    DT_RGB(0,0,0),       DT_RGB(26,26,26),   DT_RGB(232,232,232), DT_RGB(255,255,255),
#ifdef DT_DEEPVNA
    DT_RGB(156,156,156),
#else
    DT_RGB(140,140,140),
#endif
    DT_RGB(207,207,207), DT_RGB(90,90,90),   DT_RGB(38,38,38),    DT_RGB(255,208,0),   DT_RGB(255,208,0),
    DT_RGB(0,0,0),       DT_RGB(46,224,127), DT_RGB(255,215,55),  DT_RGB(255,208,0),   DT_RGB(23,21,10),
    DT_RGB(47,122,85) },
#ifndef DT_DEEPVNA
  { "NIGHT",
    DT_RGB(0,0,0),       DT_RGB(22,4,4),     DT_RGB(200,70,58),   DT_RGB(255,90,74),   DT_RGB(122,42,34),
    DT_RGB(166,58,48),   DT_RGB(74,20,16),   DT_RGB(34,8,6),      DT_RGB(200,40,28),   DT_RGB(255,106,85),
    DT_RGB(0,0,0),       DT_RGB(255,138,112),DT_RGB(255,106,85),  DT_RGB(255,90,74),   DT_RGB(20,3,2),
    DT_RGB(90,26,20) },
#endif
  {
#ifdef DT_DEEPVNA
    "LIGHT",
#else
    "DAY",
#endif
    DT_RGB(255,255,255), DT_RGB(241,238,228),DT_RGB(26,26,26),    DT_RGB(0,0,0),       DT_RGB(94,94,94),
    DT_RGB(42,42,42),    DT_RGB(138,138,138),DT_RGB(214,210,198), DT_RGB(20,70,184),   DT_RGB(20,70,184),
    DT_RGB(255,255,255), DT_RGB(11,122,59),  DT_RGB(128,108,0),    DT_RGB(20,70,184),   DT_RGB(227,234,248),
    DT_RGB(74,154,108) },
#ifdef DT_DEEPVNA
  { "BLUE",
    DT_RGB(0,0,0), DT_RGB(26,26,26), DT_RGB(232,232,232), DT_RGB(255,255,255), DT_RGB(156,156,156),
    DT_RGB(207,207,207), DT_RGB(90,90,90), DT_RGB(38,38,38), DT_RGB(92,170,255), DT_RGB(92,170,255),
    DT_RGB(0,0,0), DT_RGB(46,224,127), DT_RGB(255,215,55), DT_RGB(92,170,255), DT_RGB(12,21,34),
    DT_RGB(47,122,85) },
#endif
#ifndef DT_DEEPVNA
  { "PHOSPHOR",
    DT_RGB(2,10,4),      DT_RGB(10,31,15),   DT_RGB(108,240,140), DT_RGB(184,255,200), DT_RGB(47,122,69),
    DT_RGB(88,200,116),  DT_RGB(31,90,48),   DT_RGB(14,42,22),    DT_RGB(51,255,102),  DT_RGB(51,255,102),
    DT_RGB(2,16,6),      DT_RGB(184,255,200),DT_RGB(51,255,102),  DT_RGB(51,255,102),  DT_RGB(6,24,11),
    DT_RGB(31,90,48) },
  { "CB SAFE",
    DT_RGB(0,0,0),       DT_RGB(20,26,36),   DT_RGB(232,232,232), DT_RGB(255,255,255), DT_RGB(140,148,158),
    DT_RGB(207,211,216), DT_RGB(86,96,108),  DT_RGB(35,42,51),    DT_RGB(255,158,27),  DT_RGB(255,179,71),
    DT_RGB(0,0,0),       DT_RGB(77,163,255), DT_RGB(255,158,27),  DT_RGB(255,158,27),  DT_RGB(26,20,10),
    DT_RGB(44,92,140) },
#endif
};

//------------------------------------------------------------------------------
// Number formatting (no printf)
//------------------------------------------------------------------------------
char *dt_fmt_uint(char *p, uint32_t v) {
  char tmp[12];
  int n = 0;
  do { tmp[n++] = '0' + v % 10; v /= 10; } while (v);
  while (n) *p++ = tmp[--n];
  *p = 0;
  return p;
}

char *dt_fmt_fixed(char *p, float v, int decimals) {
#ifdef DT_DEEPVNA
  if (isnan(v)) { memcpy(p, "--", 3); return p + 2; }
  if (isinf(v)) { if (v < 0) *p++ = '-'; memcpy(p, "INF", 4); return p + 3; }
#endif
#ifdef DT_DEEPVNA
  if(v>=99999.f){memcpy(p,">99999",7);return p+6;}
  if(v<=-99999.f){memcpy(p,"<-99999",8);return p+7;}
#endif
  if (v < 0) { *p++ = '-'; v = -v; }
  // Cap the size: an infinite or huge value (R and X near an open) would make the cast below
  // undefined and the text longer than the buffers it goes into. Nothing shown needs more.
  if (!(v < 99999.0f)) v = 99999.0f;               // (99999.99 would round up to 100000 in float)
  uint32_t scale = 1;
  for (int i = 0; i < decimals; i++) scale *= 10;
  uint32_t n = (uint32_t)(v * scale + 0.5f);
  p = dt_fmt_uint(p, n / scale);
  if (decimals) {
    *p++ = '.';
    uint32_t f = n % scale;
    for (uint32_t d = scale / 10; d; d /= 10) { *p++ = '0' + (f / d) % 10; }
    *p = 0;
  }
  return p;
}

static char *cat(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }

char *dt_fmt_freq(char *p, uint32_t hz) {
  if (hz >= 1000000) { p = dt_fmt_fixed(p, hz / 1e6f, hz >= 100000000 ? 2 : 3); return cat(p, " MHz"); }
  if (hz >= 1000)    { p = dt_fmt_fixed(p, hz / 1e3f, hz >= 100000 ? 0 : 1);    return cat(p, " kHz"); }
  p = dt_fmt_uint(p, hz);
  return cat(p, " Hz");
}

//------------------------------------------------------------------------------
// Shared pieces
//------------------------------------------------------------------------------
static const dt_theme_t *T;
/* Only measurement traces use native LCD width. All other primitives stay scaled. */
static int trace_width(const dt_model_t *m,int legacy){
#ifdef DT_DEEPVNA
  (void)legacy; return m->trace_px==2 ? -2 : -1;
#else
  (void)m; return legacy;
#endif
}
#ifdef DT_DEEPVNA
#include "dt_lang_pl.h"
#ifdef UI_AUDIT
#include <stdio.h>
#endif
static bool ui_polish;
void dt_ui_language(bool polish) { ui_polish = polish; }
const char *dt_ui_translate(const char *text) {
  if (!ui_polish || !text || !*text) return text;
  int lo=0, hi=(int)(sizeof ui_translations / sizeof ui_translations[0]);
  while (lo<hi) {
    int mid=lo+(hi-lo)/2, c=strcmp(text,ui_translations[mid].en);
    if (!c) return ui_translations[mid].pl;
    if (c<0) hi=mid; else lo=mid+1;
  }
#ifdef UI_AUDIT
  fprintf(stderr,"UNMAPPED: "); for(const unsigned char *p=(const unsigned char*)text;*p;p++) fprintf(stderr,"%02x",*p); fputc('\n',stderr);
#endif
  return text;
}
#define ui_tr(t) dt_ui_translate(t)
// All translated text is one byte per glyph, including Polish letters.
// Translate at the rendering boundary, not in the model or input handlers.
#define dt_text(x,y,f,c,a,t) dt_text(x,y,f,c,a,ui_tr(t))
#define dt_text_width(f,t) dt_text_width(f,ui_tr(t))
#define UI_GOOD (T == &dt_themes[DT_DAY_THEME] ? DT_RGB(0,115,45) : DT_RGB(46,224,127))
#define UI_WARN (T == &dt_themes[DT_DAY_THEME] ? DT_RGB(128,108,0) : DT_RGB(255,215,55))
#define UI_ERROR (T == &dt_themes[DT_DAY_THEME] ? DT_RGB(190,0,20) : DT_RGB(255,70,70))
int dt_ui_swr_grade(float swr) {
  if (!isfinite(swr) || swr < 1.0f || swr >= 100.0f) return 2;
  unsigned n = (unsigned)(swr*100.0f + 0.5f);
  return n <= 150 ? 0 : n < 200 ? 1 : 2;
}
static dt_color_t ui_swr(float swr, bool uncal) {
  int grade=dt_ui_swr_grade(swr);
  return uncal ? UI_WARN : grade==0 ? UI_GOOD : grade==1 ? UI_WARN : UI_ERROR;
}
#else
#define ui_tr(t) (t)
#define UI_GOOD T->good
#define UI_WARN T->warn
#define UI_ERROR T->warn
#endif
// Curve points for dt_polyline (it copies them), kept off the small UI thread stack
#ifdef SP6VWN_INT3B
static uint16_t smith_last_n;
static int16_t dt_pts[602]; // shared sequential scratch, including S21 (no new stack array)
static void chart_values(const dt_model_t*m,int i,float *a,float *b){
 if(m->chart_point){m->chart_point(m->chart,i,a,b);return;}
 *a=i<DT_CHART_MAX?m->ca[i]:NAN;*b=i<DT_CHART_MAX?m->cb[i]:NAN;
}
static float chart_a(const dt_model_t*m,int i){float a,b;chart_values(m,i,&a,&b);return a;}
static float curve_value(const dt_model_t*m,int i){float a,b;if(m->chart_point){m->chart_point(DT_CHART_SWR,i,&a,&b);return a;}return i<DT_CURVE_MAX?m->curve[i]:NAN;}
static bool smith_valid(float a,float b){return isfinite(a)&&isfinite(b)&&a*a+b*b<=1.000001f;}
static int plot_swr_y(float s,int top,int bot,float limit){
 if(!isfinite(s))return DT_PLOT_GAP; // no invented crossing to infinity
 return dt_plot_y((dt_plot_scale){1.f,limit,4},s,top,bot);
}
#else
static int16_t dt_pts[2 * (DT_CHART_MAX + 1)];
#endif

static int screen_width(const dt_model_t*m){
#ifdef SP6VWN_INT3B
 if(m->screen==DT_SCR_S21)return DT_H;
#endif
 (void)m;return DT_W;
}
static int keys_y(const dt_model_t*m){
#ifdef SP6VWN_INT3B
 if(m->screen==DT_SCR_S21)return DT_S21_KEYS_Y;
#endif
 (void)m;return DT_KEYS_Y;
}
static int keys_h(const dt_model_t*m){
#ifdef SP6VWN_INT3B
 if(m->screen==DT_SCR_S21)return DT_S21_KEYS_H;
#endif
 (void)m;return DT_KEYS_H;
}
static void status_bar(const dt_model_t *m) {
  char buf[8];
  int x = 0, h = DT_STATUS_H;
#ifdef DT_DEEPVNA
  x = dt_text_width(&dt_font_bodyb, "VNA") + 6;
  dt_rect(0, 0, x, h - 1, T->accent);
  dt_text(x / 2, 4, &dt_font_bodyb, T->on_accent, DT_CENTER, "VNA");
#else
  dt_rect(0, 0, 26, h - 1, T->accent);
  dt_text(13, 4, &dt_font_bodyb, T->on_accent, DT_CENTER, "DT");
  x = 26;
#endif
  const char *bar_title=m->title;
#ifdef SP6VWN_INT3A
  if(m->points && m->screen==DT_SCR_CHECK) {
    bar_title="S11";
    if(m->ref_curve) {const char *id=strchr(m->title,'#'); if(id) bar_title=id;}
  }
  if(m->points && m->screen==DT_SCR_CHART) bar_title=m->chart==DT_CHART_SWR?"SWR":m->chart==DT_CHART_SMITH?"SMITH":"R + jX";
#endif
  int w = dt_text_width(&dt_font_small, bar_title) + 14;
  dt_text(x + 7, 5, &dt_font_small, T->accent_text, DT_LEFT, bar_title);
  if (m->help) {                                      // "?" in a box: tap the title for help
    int hx = x + w - 2;
    dt_frame(hx, 3, 15, 15, 1, T->muted);
    dt_text(hx + 8, 4, &dt_font_small, T->muted, DT_CENTER, "?");
    w += 17;
  }
#if !DT_SMALL
  dt_vline(x + w, 0, h, 1, T->border);
#endif
  // 2.8": no divider after the title. The right-hand cells bring their own,
  // and on a narrow bar the two dividers framed a few empty pixels that read
  // as a blank cell ("ANTENNA CHECK ? | | 20m")
  // right side cells, laid out from the right edge
#ifdef DT_DEEPVNA
  int title_end=x+w;
#endif
  int r = screen_width(m);
  if (m->battery >= 0) {
    char *e = dt_fmt_uint(buf, m->battery); e[0] = '%'; e[1] = 0;
    w = dt_text_width(&dt_font_small, buf) + 12;
    r -= w;
    dt_text(r + 6, 5, &dt_font_small, T->text, DT_LEFT, dt_strdup(buf));
    dt_vline(r, 0, h, 1, T->border);
  }
#ifdef SP6VWN_INT3A
  if(m->points) {
    buf[0]='P';buf[1]=':';dt_fmt_uint(buf+2,m->points);
    w=dt_text_width(&dt_font_small,buf)+10;r-=w;
    dt_text(r+5,5,&dt_font_small,T->text,DT_LEFT,dt_strdup(buf));dt_vline(r,0,h,1,T->border);
  }
#endif
  if (m->z75) {
    w = dt_text_width(&dt_font_small, "75 " OHM) + 12;
    r -= w;
    dt_text(r + 6, 5, &dt_font_small, T->accent_text, DT_LEFT, "75 " OHM);
    dt_vline(r, 0, h, 1, T->border);
  }
  if (m->cal >= 0) {
#ifdef DT_DEEPVNA
    const char *s = m->cal == 2 ? "LIMITED CAL" : m->cal ? "CAL OK" : "NO CAL";
#ifdef SP6VWN_INT3B
    if(m->screen==DT_SCR_S21||m->s21_cal_context)s=m->s21_cal_error?"CAL ERROR":m->cal==1||m->cal==3?"CAL OK":m->cal==2&&m->cal_panel!=2?"PART CAL":"RAW";
#endif
    if(m->cal_panel==2&&m->cal==2)s="RAW";
    int available=r-title_end-(m->band?dt_text_width(&dt_font_small,m->band)+12:0);
    if (dt_text_width(&dt_font_small,s)+12>available && m->cal==2) s="CAL LIMITED";
    if (dt_text_width(&dt_font_small,s)+12>available) s=m->cal==2?"CAL?":m->cal?"CAL+":"CAL!";
#else
    const char *s = m->cal == 2 ? "STARTER" : m->cal ? "CAL OK" : "NO CAL";
#endif
    w = dt_text_width(&dt_font_small, s) + 12;
    r -= w;
    dt_text(r + 6, 5, &dt_font_small, m->cal == 1 ?
#ifdef DT_DEEPVNA
            UI_GOOD
#else
            T->text
#endif
#ifdef DT_DEEPVNA
            :
#ifdef SP6VWN_INT3B
              (m->screen==DT_SCR_S21||m->s21_cal_context)?(m->s21_cal_error?UI_ERROR:m->cal==3?UI_GOOD:UI_WARN):
#endif
              m->cal==0?UI_ERROR:UI_WARN, DT_LEFT, s);
#else
            : UI_WARN, DT_LEFT, s);
#endif
    dt_vline(r, 0, h, 1, T->border);
  }
  if (m->band) {
    w = dt_text_width(&dt_font_small, m->band) + 12;
    r -= w;
    dt_text(r + 6, 5, &dt_font_small, T->text, DT_LEFT, m->band);
    dt_vline(r, 0, h, 1, T->border);
  }
  dt_hline(0, h - 1, screen_width(m), 1, T->border);
}

static void tri_down(int cx, int cy, int s, dt_color_t c);
static void tri_up(int cx, int cy, int s, dt_color_t c);

static int key_count(const dt_model_t *m) {
  int n = 0;
  while (n < 5 && m->keys[n]) n++;
  return n;
}

// Where the keys sit. keys[] lists the way out first (MENU, BACK or CANCEL) and
// the main action last. On screen the way out is always the far right key and
// the main action is the one just left of it; the rest keep their order.
static int key_index(int n, int pos) { return n > 1 ? (pos + 1) % n : pos; }   // screen position -> index in keys[]

#if !DT_SMALL
// 4": every key an equal share, the main action twice that (kept as upstream has it)
static void key_geometry(const dt_model_t *m, int pos, int *x, int *w) {
  int n = key_count(m);
  int wide = (m->key_wide_last && n > 1) ? n - 2 : -1;   // the main action takes double width
  int units = n + (wide >= 0 ? 1 : 0);
  int u = screen_width(m) / (units ? units : 1);
  *x = (pos + (wide >= 0 && pos > wide ? 1 : 0)) * u;
  *w = (pos == n - 1) ? screen_width(m) - *x : (pos == wide ? 2 * u : u);
#ifdef SP6VWN_INT3A
  int minw[5],total=0;bool fits=true;
  for(int q=0;q<n;q++){
    const char *s=m->keys[key_index(n,q)];
    if(ui_polish&&!strcmp(s,"OPEN"))s="OTW\223RZ";
    int lw=(s[0]==DT_KEY_DOWN[0]||s[0]==DT_KEY_UP[0])?18:dt_text_width(&dt_font_smallb,s);
    minw[q]=lw+12;if(minw[q]<36)minw[q]=36;total+=minw[q];
    if(minw[q]>(q==wide?2*u:u))fits=false;
  }
  if(!fits&&total<=screen_width(m)){
    int extra=screen_width(m)-total;*x=0;
    for(int q=0;q<pos;q++)*x+=minw[q]+extra/n;
    *w=pos==n-1?screen_width(m)-*x:minw[pos]+extra/n;
  }
#endif
}
#else
static void key_geometry_equal(const dt_model_t *m, int pos, int *x, int *w) {
  int n = key_count(m);
  int wide = (m->key_wide_last && n > 1) ? n - 2 : -1;   // the main action takes double width
  int units = n + (wide >= 0 ? 1 : 0);
  int u = screen_width(m) / (units ? units : 1);
  *x = (pos + (wide >= 0 && pos > wide ? 1 : 0)) * u;
  *w = (pos == n - 1) ? screen_width(m) - *x : (pos == wide ? 2 * u : u);
}

#define KEY_PAD 10                      // button inset (4) plus a few pixels each side
static int key_label_w(const dt_model_t *m, int k) {
  const char *s = m->keys[k];
  if (s[0] == DT_KEY_DOWN[0] || s[0] == DT_KEY_UP[0]) return 18;
  return dt_text_width(&dt_font_bodyb, s);
}

static void key_geometry(const dt_model_t *m, int pos, int *x, int *w) {
  key_geometry_equal(m, pos, x, w);
  // 2.8": if a label overflows its equal share (Cable Check: MENU, COAX, M,
  // TABLE, MEASURE in 240 px), each key gets its label's width plus an equal
  // share of what is left. Screens whose labels fit keep the equal layout.
  int n = key_count(m), total = 0;
  bool fits = true;
  for (int p = 0; p < n; p++) {
    int px, pw, lw = key_label_w(m, key_index(n, p));
    key_geometry_equal(m, p, &px, &pw);
    if (lw + KEY_PAD > pw) fits = false;
    total += lw;
  }
  int extra = screen_width(m) - total;
  if (fits || extra < n * KEY_PAD) return;
  int kx = 0;
  for (int p = 0; p < pos; p++) kx += key_label_w(m, key_index(n, p)) + extra / n;
  *x = kx;
  *w = (pos == n - 1) ? screen_width(m) - kx : key_label_w(m, key_index(n, pos)) + extra / n;
}
#endif

// Which key (index in keys[]) is drawn at this x
int dt_key_at(const dt_model_t *m, int x) {
  int n = key_count(m);
  for (int pos = 0; pos < n; pos++) {
    int kx, kw;
    key_geometry(m, pos, &kx, &kw);
    if (x >= kx && x < kx + kw) return key_index(n, pos);
  }
  return -1;
}

static void soft_keys(const dt_model_t *m) {
  int n = key_count(m);
  if (!n) return;
  dt_hline(0, keys_y(m), screen_width(m), 1, T->accent);
  for (int pos = 0; pos < n; pos++) {
    int x, w, k = key_index(n, pos);
    key_geometry(m, pos, &x, &w);
    bool disabled=(m->key_disabled&(1u<<k))!=0;
    bool main = (k == n - 1)&&!disabled;
    // Every key is drawn as a button (filled, outlined, a gap between keys) so it
    // reads as one in every theme; the main action is filled with the accent color
    int bx = x + 2, bw = w - 4, by = keys_y(m) + 4, bh = keys_h(m) - 7;
    if (main) dt_rect(bx, by, bw, bh, T->accent);
    else { dt_rect(bx, by, bw, bh, T->panel); dt_frame(bx, by, bw, bh, 1, T->border); }
    dt_color_t c = disabled?T->muted:main ? T->on_accent : T->accent_text;
#ifdef DT_DEEPVNA
    if (!disabled && m->nav_key == k + 1) dt_frame(bx + 2, by + 2, bw - 4, bh - 4, 3, main ? T->on_accent : T->accent);
#endif
    if (m->keys[k][0] == DT_KEY_DOWN[0])    tri_down(x + w / 2, keys_y(m) + keys_h(m) / 2, 9, c);
    else if (m->keys[k][0] == DT_KEY_UP[0]) tri_up(x + w / 2, keys_y(m) + keys_h(m) / 2, 9, c);
    else {
#ifdef DT_DEEPVNA
      const char *key=ui_polish && !strcmp(m->keys[k],"OPEN") ? "OTW\223RZ" : m->keys[k];
      const dt_font_t *kf = dt_text_width(&dt_font_bodyb,key) > bw - 6 ? &dt_font_smallb : &dt_font_bodyb;
#ifdef SP6VWN_INT3A
      if(dt_text_width(kf,key)>bw-6)kf=&dt_font_small;
#endif
      int ty=keys_y(m)+(keys_h(m)-kf->height)/2;
#ifdef SP6VWN_INT3B
      if(m->screen==DT_SCR_S21)ty=by+(bh-kf->height)/2;
#endif
      dt_text(x + w / 2, ty, kf, c, DT_CENTER, key);
#else
      dt_text(x + w / 2, keys_y(m) + 11 + (keys_h(m) - 36) / 2, &dt_font_bodyb, c, DT_CENTER, m->keys[k]);
#endif
    }
  }
}

// Row with a label on the left and a value on the right
static void row_at(int y, int h, int lx, const char *label, const char *value, dt_color_t vc) {
  dt_text(lx, y + (h - dt_font_body.height) / 2, &dt_font_body, T->muted, DT_LEFT, label);
#if DT_SMALL || defined(DT_DEEPVNA)
  // A value that would touch its label is drawn in the small type ("1000.00 MHz - 3000.00 MHz")
  const dt_font_t *f = value && lx + dt_text_width(&dt_font_body, label) + 4 + dt_text_width(&dt_font_body, value) > DT_W - 14
                       ? &dt_font_small : &dt_font_body;
  if (value) dt_text(DT_W - 14, y + (h - f->height) / 2, f, vc, DT_RIGHT, value);
#else
  if (value) dt_text(DT_W - 14, y + (h - dt_font_body.height) / 2, &dt_font_body, vc, DT_RIGHT, value);
#endif
  dt_hline(0, y + h - 1, DT_W, 1, T->rule);
}
static void row(int y, int h, const char *label, const char *value, dt_color_t vc) {
  row_at(y, h, 18, label, value, vc);
}

// Highlighted row background with the accent bar on the left
static void highlight(int y, int h, dt_color_t bar) {
  dt_rect(0, y, DT_W, h - 1, T->panel);
  dt_rect(0, y, 6, h - 1, bar);
}

// Word-wrapped text, returns the height used
static int wrap(int x, int y, int w, const dt_font_t *f, dt_color_t c, const char *s, int line_h) {
  s = ui_tr(s);
  char line[64];
  int lines = 0;
  while (*s) {
    int len = 0, fit = 0;
    while (s[len] && len < 63) {
      if (s[len] == ' ') {
        memcpy(line, s, len); line[len] = 0;
        if (dt_text_width(f, line) > w) break;
        fit = len;
      }
      len++;
    }
    if (!s[len]) {                                   // rest of the string
      memcpy(line, s, len); line[len] = 0;
      if (dt_text_width(f, line) <= w || !fit) fit = len;
    }
    if (!fit) fit = len;
    memcpy(line, s, fit); line[fit] = 0;
#if DT_SMALL
    // 2.8": never run a paragraph under the key row (the panel is half the area).
    // Behind DT_SMALL so the 4" builds stay byte for byte those of upstream.
    if (y + lines * line_h + line_h > DT_KEYS_Y - 2) { dt_help_clipped = 1; break; }
#endif
    dt_text(x, y + lines * line_h, f, c, DT_LEFT, dt_strdup(line));
    lines++;
    s += fit;
    while (*s == ' ') s++;
  }
  return lines * line_h;
}

// Number of lines wrap() would use
static int wrap_lines(int w, const dt_font_t *f, const char *s) {
  s = ui_tr(s);
  char line[64];
  int lines = 0;
  while (*s) {
    int len = 0, fit = 0;
    while (s[len] && len < 63) {
      if (s[len] == ' ') {
        memcpy(line, s, len); line[len] = 0;
        if (dt_text_width(f, line) > w) break;
        fit = len;
      }
      len++;
    }
    if (!s[len]) {
      memcpy(line, s, len); line[len] = 0;
      if (dt_text_width(f, line) <= w || !fit) fit = len;
    }
    if (!fit) fit = len;
    lines++;
    s += fit;
    while (*s == ' ') s++;
  }
  return lines;
}

static void tri_down(int cx, int cy, int s, dt_color_t c) {
  int16_t p[6] = {cx - s, cy - s / 2, cx + s, cy - s / 2, cx, cy + s - s / 4};
  dt_poly(p, 3, c);
}
static void tri_up(int cx, int cy, int s, dt_color_t c) {
  int16_t p[6] = {cx - s, cy + s / 2, cx + s, cy + s / 2, cx, cy - s + s / 4};
  dt_poly(p, 3, c);
}
static void tri_right(int cx, int cy, int s, dt_color_t c) {
  int16_t p[6] = {cx - s / 2, cy - s, cx - s / 2, cy + s, cx + s - s / 4, cy};
  dt_poly(p, 3, c);
}
static void check_mark(int x, int y, int s, int t, dt_color_t c) {
  int16_t p[6] = {x, y + s / 2, x + s / 3, y + s - s / 6, x + s, y};
  dt_polyline(p, 3, t, c);
}

//------------------------------------------------------------------------------
// Main menu and other lists
//------------------------------------------------------------------------------
int dt_stars(float swr) {                               // by the SWR as shown, to 2 decimals
#ifdef DT_DEEPVNA
  if (!isfinite(swr) || swr < 1.0f || swr >= 3.005f) return 0;
  if (swr < 1.205f) return 5;
  if (dt_ui_swr_grade(swr)==0) return 4;
  if (dt_ui_swr_grade(swr)==1) return 3;
  return swr < 2.505f ? 2 : 1;
#else
  if (!(swr < 3.005f)) return 0;
  return swr < 1.205f ? 5 : swr < 1.505f ? 4 : swr < 2.005f ? 3 : swr < 2.505f ? 2 : 1;
#endif
}

// The rating: five squares, as on DipStick Lite, ending at x_right with their top at y. Each is s
// wide and the first n are filled: always yellow (a deeper gold on the white Day theme), the rest dim.
static void rating(int x_right, int y, int s, int n) {
  int pitch = s + s / 2 - 1;                           // 14 px squares step 20, 9 px ones step 12
  int x = x_right - 4 * pitch - s;
#ifdef DT_DEEPVNA
  dt_color_t on = n>=4 ? UI_GOOD : n==3 ? UI_WARN : UI_ERROR;
#else
  dt_color_t on = T == &dt_themes[DT_DAY_THEME] ? DT_RGB(230, 165, 0) : DT_RGB(255, 208, 0);
#endif
  dt_color_t off = T->rule == T->border ? T->muted : T->border;
  for (int i = 0; i < 5; i++) dt_rect(x + i * pitch, y, s, s, i < n ? on : off);
}

#ifdef DT_DEEPVNA
static void build_cal_status(const dt_model_t*m,int y){
 char range[48],points[12];int h=26;
 if(y+12+(m->cal_panel==2?6:5)*h>DT_KEYS_Y-4)h=22;
 y+=8;
 dt_hline(14,y,DT_W-28,1,T->rule);y+=4;
 dt_text(18,y+4,&dt_font_bodyb,T->accent_text,DT_LEFT,m->cal_panel==2?"S21 CAL STATUS":"S11 CAL STATUS");
 const char *state=m->cal==1?"OK":m->cal==2?"LIMITED":(m->cal_record==3||m->cal_record==4)?"ERROR":"NO CAL";
 if(m->cal_panel==2&&m->cal==2)state=m->cal_record==4?"RAW / ERROR":"GRID MISMATCH";
 dt_text(DT_W-14,y+4,&dt_font_small,m->cal==1?UI_GOOD:m->cal==2?UI_WARN:UI_ERROR,DT_RIGHT,state);y+=h;
 bool valid=m->cal_record==1||m->cal_record==2||m->cal_record==4;
 if(m->cal_panel==2){
  row(y,h,"THRU",valid?"OK":m->cal_record==3?"UNKNOWN":"MISSING",valid?UI_GOOD:m->cal_record==3?UI_WARN:UI_ERROR);y+=h;
  row(y,h,"ISOLIN",valid?(m->cal_done_mask&2?"OK":"SKIPPED"):"--",valid&&(m->cal_done_mask&2)?UI_GOOD:T->muted);y+=h;
 }else{
  row(y,h,"OSL (OPEN/SHORT/LOAD)",valid?(m->cal_record==2?"STARTER":"OK"):"NO CAL",valid?(m->cal_record==2?UI_WARN:UI_GOOD):UI_ERROR);y+=h;
  row(y,h,"SOURCE",valid&&m->cal_source?m->cal_source:"--",valid&&m->cal_record==2?UI_WARN:T->text);y+=h;
 }
 dt_fmt_freq(cat(dt_fmt_freq(range,m->cal_lo)," - "),m->cal_hi);
 dt_fmt_uint(points,m->cal_points);
 row(y,h,"SAVED RANGE",valid?dt_strdup(range):"--",T->text);y+=h;
 row(y,h,"CAL POINTS",valid?dt_strdup(points):"--",T->text);
#ifdef SP6VWN_INT3B
 if(m->cal_panel==2){dt_fmt_uint(points,m->s21_n);row(y+h,h,"MEAS. POINTS",dt_strdup(points),m->cal==2?UI_WARN:T->text);}
#endif
}
#endif
static void build_list(const dt_model_t *m, int row_h) {
  int y = DT_STATUS_H;
  // Lists don't scroll: if this one would run under the keys, tighten the rows
  // (12 rows still leave 35 px each, room for the 25 px big text)
  if (m->n_items * row_h > DT_KEYS_Y - DT_STATUS_H) row_h = (DT_KEYS_Y - DT_STATUS_H) / m->n_items;
  char num[4];
  for (int i = 0; i < m->n_items; i++, y += row_h) {
    const dt_item_t *it = &m->items[i];
    bool sel = (i == m->sel);
    if (sel) highlight(y, row_h, T->accent);
    else dt_hline(0, y + row_h - 1, DT_W, 1, T->rule);
    int x = 18;
    if (m->numbered) {
      char *e = dt_fmt_uint(num, i + 1);
      if (i + 1 < 10) { num[1] = num[0]; num[0] = '0'; num[2] = 0; (void)e; }
      dt_text(x, y + (row_h - dt_font_small.height) / 2, &dt_font_small, T->muted, DT_LEFT, dt_strdup(num));
      x += 22;
    }
#if DT_SMALL
    // 2.8": "press again" must be seen. With no room beside the label, it takes the label's place
    if (sel && it->value && it->value_warn &&
        x + dt_text_width(&dt_font_big, it->label) + 8 + dt_text_width(&dt_font_small, it->value) > DT_W - 30) {
      dt_text(x, y + (row_h - dt_font_big.height) / 2, &dt_font_big, UI_WARN, DT_LEFT, it->value);
      tri_right(DT_W - 18, y + row_h / 2, 6, T->accent_text);
      continue;
    }
#endif
#ifdef DT_DEEPVNA
    int right = DT_W - 14 - (sel ? 16 : 0);
    int avail = right - x - (it->value ? dt_text_width(&dt_font_small, it->value) + 10 + (it->stars ? 67 : 0) : 0);
    const dt_font_t *lf = dt_text_width(&dt_font_big,it->label) > avail ? &dt_font_body : &dt_font_big;
    if (dt_text_width(lf,it->label) > avail) lf = &dt_font_small;
    dt_text(x, y + (row_h - lf->height) / 2, lf, sel ? T->accent_text : T->text, DT_LEFT, it->label);
#else
    dt_text(x, y + (row_h - dt_font_big.height) / 2, &dt_font_big, sel ? T->accent_text : T->text, DT_LEFT, it->label);
#endif
    int r = DT_W - 14;
    if (sel) { tri_right(r - 4, y + row_h / 2, 6, T->accent_text); r -= 16; }
#if DT_SMALL
    // 2.8": a value (and its rating) that would run into the label is left out
    // (the band groups: "Other services" leaves no room for "Air . Marine . GMRS . CB")
    // (rating: 5 squares of 9 px at a 12 px pitch, 10 px before the value = 67)
    if (it->value && x + dt_text_width(&dt_font_big, it->label) + 8 +
        dt_text_width(&dt_font_small, it->value) + (it->stars ? 67 : 0) <= r) {
#else
    if (it->value) {
#endif
#ifdef DT_DEEPVNA
      dt_color_t vc = it->value_good ? UI_GOOD : it->value_warn >= 2 ? UI_ERROR : it->value_warn ? UI_WARN : (sel ? T->accent_text : T->muted);
#else
      dt_color_t vc = it->value_good ? T->good : it->value_warn ? T->warn : (sel ? T->accent_text : T->muted);
#endif
      dt_text(r, y + (row_h - dt_font_small.height) / 2, &dt_font_small, vc, DT_RIGHT, it->value);
      if (it->stars) rating(r - dt_text_width(&dt_font_small, it->value) - 10, y + (row_h - 9) / 2, 9, it->stars);
    }
  }
#ifdef DT_DEEPVNA
  if(m->cal_panel){build_cal_status(m,y);return;}
#endif
  // The note only if all of it fits above the keys (long lists leave no room)
  if (m->note && y + 18 + 18 * wrap_lines(DT_W - 36, &dt_font_body, m->note) <= DT_KEYS_Y - 4) {
    int ny = y + 10;
    dt_hline(14, ny, DT_W - 28, 1, T->rule);
    wrap(18, ny + 8, DT_W - 36, &dt_font_body, T->para, m->note, 18);
  }
}

#ifdef DT_FV2
// The owner's call sign, on one line between the menu and the keys
static void build_owner(const dt_model_t *m) {
  int y = DT_STATUS_H + m->n_items * DT_MENU_ROW_H, w = DT_W - 36;
  if (!m->owner || DT_KEYS_Y - y < dt_font_body.height + 4) return;
  const dt_font_t *f = &dt_font_body;
  const char *s = m->owner;
  if ((dt_text_width)(f, s) > w) f = &dt_font_small;
  if ((dt_text_width)(f, s) > w) {               // still too wide: cut the end
    char cut[56];
    int n = strlen(s);
    if (n > (int)sizeof cut - 3) n = sizeof cut - 3;
    memcpy(cut, s, n);
    do { strcpy(cut + n, ".."); } while ((dt_text_width)(f, cut) > w && --n > 0);
    s = dt_strdup(cut);
  }
  // On the last line above the keys: the menu's note takes the space under the list
  (void)y;
  (dt_text)(DT_W / 2, DT_KEYS_Y - f->height - 6, f, T->muted, DT_CENTER, s);
}
#else
static void build_owner(const dt_model_t *m) { (void)m; }
#endif

//------------------------------------------------------------------------------
// Antenna check
//------------------------------------------------------------------------------
#define G_X 12
#define G_Y 336                              // room for the MODE sub-row above the graph
#define G_W 296
#define G_H 92

static int graph_x(const dt_model_t *m, uint32_t f) {
  if (m->f1 <= m->f0) return G_X;
  if (f < m->f0) f = m->f0;
  if (f > m->f1) f = m->f1;
  return G_X + (int)((float)(f - m->f0) * G_W / (float)(m->f1 - m->f0));
}

#ifdef DT_DEEPVNA
/* Render only real overlap; never stretch a clipped band across the graph. */
static dt_color_t shade_lighter(dt_color_t c){
 unsigned r=(c>>11)&31,g=(c>>5)&63,b=c&31;
 /* 20% towards white, including LIGHT. RGB565 rounding. */
 return (dt_color_t)(((r+(31-r+2)/5)<<11)|((g+(63-g+2)/5)<<5)|(b+(31-b+2)/5));
}
static void shade_one(uint32_t f0,uint32_t f1,uint32_t lo,uint32_t hi,int x,int y,int w,int h,dt_color_t fill){
 if(f1<=f0||hi<=lo||hi<=f0||lo>=f1||w<1)return;
 if(lo<f0)lo=f0;
 if(hi>f1)hi=f1;
 uint64_t span=f1-f0;
 int a=(int)((uint64_t)(lo-f0)*w/span),b=(int)(((uint64_t)(hi-f0)*w+span-1)/span);
 if(b>w)b=w;
 if(b>a)dt_rect(x+a,y,b-a,h,fill);
}
static void shade_bands(const dt_model_t*m,uint32_t f0,uint32_t f1,int x,int y,int w,int h){
 if(f1<=f0)return;
 dt_color_t base=T==&dt_themes[DT_DAY_THEME]?DT_RGB(224,228,232):T->panel;
 dt_color_t fill=T==&dt_themes[DT_DAY_THEME]?DT_RGB(249,252,255):shade_lighter(base);
 /* Same base with shading on and off, including LIGHT. */
 dt_rect(x,y,w,h,base);
 if(m->shade_count){for(unsigned i=0;i<m->shade_count&&i<27;i++)shade_one(f0,f1,m->shade[i].lo,m->shade[i].hi,x,y,w,h,fill);}
 else shade_one(f0,f1,m->band_lo,m->band_hi,x,y,w,h,fill);
}
#endif
static int graph_y(float swr) {
  if (!(swr < 4.0f)) swr = 4.0f;                    // scale 1..4
  if (swr < 1.0f) swr = 1.0f;
  return G_Y + G_H - (int)((swr - 1.0f) * G_H / 3.0f);
}

static void build_check(const dt_model_t *m) {
  char b1[32], b2[32];
  // Hero row: big SWR
  int y = DT_STATUS_H, h = DT_HERO_H;
  highlight(y, h, T->accent);
  dt_text(18, y + 8, &dt_font_small, T->muted, DT_LEFT, "SWR AT TARGET");
  if (!(m->flags & DTM_VALID)) {
    dt_text(18, y + 40, &dt_font_big, T->muted, DT_LEFT, "Sweeping...");
  } else if (m->flags & DTM_OPEN) {
#ifdef DT_DEEPVNA
    dt_text(18,y+26,&dt_font_title,UI_ERROR,DT_LEFT,isnan(m->swr)?"INVALID DATA":"SWR HIGH");
#else
    dt_text(18, y + 26, &dt_font_title, UI_ERROR, DT_LEFT, "No load");
#endif
    dt_text(18, y + 64, &dt_font_body, T->para, DT_LEFT, "Check coax and connector");
  } else {
    float ts = m->t_swr;                             // the big number: SWR where you'll operate
    if (ts < 9.995f) dt_fmt_fixed(b1, ts, 2); else strcpy(b1, "HI");
#ifdef DT_DEEPVNA
    dt_text(14, y + 4, &dt_font_huge, ui_swr(ts,m->uncal || m->cal==2), DT_LEFT, dt_strdup(b1));
#else
    dt_text(14, y + 4, &dt_font_huge, T->strong, DT_LEFT, dt_strdup(b1));
#endif
    const char *tag; dt_color_t tc;
    if (m->flags & DTM_FLAT)   { tag = "FLAT"; tc = UI_WARN; }
    else if (ts <= 1.5f)       { tag = "GOOD"; tc = UI_GOOD; }
    else if (ts <= 2.0f)       { tag = "OK";   tc = T->text; }
    else                       { tag = "HIGH"; tc = UI_WARN; }
#ifdef DT_DEEPVNA
    tc=ui_swr(ts,m->uncal || m->cal==2);
    if (m->uncal || m->cal==2) tag="NO CAL";
    else if (!(m->flags & DTM_FLAT)) tag=dt_ui_swr_grade(ts)==0 ? "GOOD" : dt_ui_swr_grade(ts)==1 ? "OK" : "HIGH";
#endif
    dt_text(DT_W - 14, y + 26, &dt_font_big, tc, DT_RIGHT, tag);
    dt_text(DT_W - 14, y + 56, &dt_font_small, T->muted, DT_RIGHT, m->ref_label ? m->ref_label :
        #ifdef DT_DEEPVNA
            dt_ui_swr_grade(ts)==0 ? "SWR <= 1.50" : dt_ui_swr_grade(ts)==1 ? "SWR < 2.00" : "SWR >= 2.00");
#else
            ts <= 1.5f ? "under 1.5 : 1" : ts <= 2.0f ? "under 2 : 1" : "over 2 : 1");
#endif
    if (m->stars && !(m->flags & DTM_FLAT)) rating(DT_W - 14, y + 75, 14, m->stars);
  }
  y += h;
  // Detail rows
  int rh = DT_CHECK_ROW_H;
  bool ok = (m->flags & DTM_VALID) && !(m->flags & DTM_OPEN);
  // Best SWR in the sweep and where it is; at the sweep edge the real dip is further out
  dt_color_t bc = T->text;
  if (ok) {
    char *p = m->swr < 9.995f ? dt_fmt_fixed(b1, m->swr, 2) : cat(b1, "HI");
    if (m->flags & DTM_DIP_BELOW)      { cat(p, ui_tr(" at low edge"));  bc = UI_WARN; }
    else if (m->flags & DTM_DIP_ABOVE) { cat(p, ui_tr(" at high edge")); bc = UI_WARN; }
    else { p = cat(p, ui_tr(" at ")); dt_fmt_freq(p, m->f_dip); }
  }
#ifdef DT_DEEPVNA
  if(ok) bc=ui_swr(m->swr,m->uncal || m->cal==2);
#endif
  row(y, rh, "BEST SWR", ok ? dt_strdup(b1) : "-", bc); y += rh;
  if (ok) {
    char *p = dt_fmt_fixed(b1, m->t_r, 1);
    p = cat(p, m->t_x < 0 ? " " MINUS " j" : " + j");
    p = dt_fmt_fixed(p, m->t_x < 0 ? -m->t_x : m->t_x, 1);
    cat(p, " " OHM);
  }
  row(y, rh, "Z AT TARGET", ok ? dt_strdup(b1) : "-", T->text); y += rh;
  if (m->flags & DTM_BW_VALID) {
    char *p = b1;
    if (m->flags & (DTM_BW_EDGE_LO | DTM_BW_EDGE_HI)) *p++ = '>';
    dt_fmt_freq(p, m->bw);
  } else strcpy(b1, "none");
  row(y, rh, "2:1 WIDTH", ok ? dt_strdup(b1) : "-", T->text); y += rh;
#if !DT_SMALL        // 2.8": dropped, the sweep graph carries the edges
  if (ok && m->band_hi > m->band_lo) {
    // "HI" from 10:1 up, as on the SWR rows: an open or shorted port gives a huge or infinite SWR
    char *p = m->swr_edge_lo < 9.995f ? dt_fmt_fixed(b1, m->swr_edge_lo, 2) : cat(b1, "HI");
    p = cat(p, "  " MDOT "  ");
    if (m->swr_edge_hi < 9.995f) dt_fmt_fixed(p, m->swr_edge_hi, 2); else cat(p, "HI");
    row(y, rh, "BAND EDGES", dt_strdup(b1), T->text);
  } else row(y, rh, "BAND EDGES", "-", T->text);
  y += rh;
#endif
  dt_fmt_freq(b2, m->target);
  { // drawn as a field, so it reads as something to tap
    const char *tv = dt_strdup(b2);
    int tw = dt_text_width(&dt_font_body, tv) + 16;
    dt_frame(DT_W - 6 - tw, y + 3, tw, rh - 7, 1, T->accent);
    #ifdef DT_DEEPVNA
    row(y, rh, "TARGET", tv, T->accent_text);
#else
    row(y, rh, DT_SMALL ? "TARGET" : "TARGET (TAP TO TYPE)", tv, T->accent_text);
#endif
    y += rh;
  }
  // MODE is a sub of TARGET: indented, snaps the target into that band-plan segment
  row_at(y, DT_CHECK_MODE_H, 32,
#ifdef DT_DEEPVNA
         "MODE",
#else
         DT_SMALL ? "MODE" : "MODE (TAP OR PUSH)",
#endif
         m->mode ? m->mode : "-", T->accent_text); y += DT_CHECK_MODE_H;
  // Action row: trim hint
  int ah = DT_SMALL ? 30 : 41;
  if (m->uncal) {
#if DT_SMALL
    dt_text(18, y + (ah - dt_font_bodyb.height) / 2, &dt_font_bodyb, UI_WARN, DT_LEFT, "NOT CALIBRATED \x81 PRESS CAL");
#else
    dt_text(18, y + 5, &dt_font_bodyb, UI_WARN, DT_LEFT, "NOT CALIBRATED");
    dt_text(18, y + 22, &dt_font_small, T->muted, DT_LEFT, "Readings are rough. Press CAL to calibrate.");
#endif
  } else if (ok && !(m->flags & DTM_FLAT)) {
    float ratio = (float)m->f_dip / (float)m->target;
    float pct = (ratio < 1.0f ? 1.0f - ratio : ratio - 1.0f) * 100.0f;
    const char *what; int dir = 0;
    if (m->flags & DTM_DIP_BELOW)      { what = "SHORTEN"; dir = -1; b1[0] = 0; }
    else if (m->flags & DTM_DIP_ABOVE) { what = "LENGTHEN"; dir = 1; b1[0] = 0; }
    else if (pct < 0.3f)               { what = "ON TARGET"; b1[0] = 0; }
    else { what = ratio < 1.0f ? ui_tr("SHORTEN ") : ui_tr("LENGTHEN "); dir = ratio < 1.0f ? -1 : 1;
           char *p = dt_fmt_fixed(b1, pct, 1); cat(p, "%"); }
    char line[24]; strcpy(line, ui_tr(what)); strcat(line, b1);
    int tx = 18;
    if (dir < 0) { tri_down(26, y + ah / 2, 8, T->accent_text); tx = 40; }
    if (dir > 0) { tri_up(26, y + ah / 2, 8, T->accent_text); tx = 40; }
    if (!dir)    { check_mark(16, y + ah / 2 - 7, 14, 3, UI_GOOD); tx = 40; }
    dt_text(tx, y + (ah - dt_font_big.height) / 2, &dt_font_big, dir ? T->accent_text : UI_GOOD, DT_LEFT, dt_strdup(line));
#if !DT_SMALL        // 2.8": no room beside the hint
    if (m->flags & (DTM_DIP_BELOW | DTM_DIP_ABOVE)) {
      dt_text(DT_W - 14, y + 7, &dt_font_small, T->muted, DT_RIGHT, "dip is outside");
      dt_text(DT_W - 14, y + 21, &dt_font_small, T->muted, DT_RIGHT, "the sweep");
    } else if (dir) {
      uint32_t diff = m->f_dip > m->target ? m->f_dip - m->target : m->target - m->f_dip;
      char *p = cat(b2, ui_tr("dip is ")); dt_fmt_freq(p, diff);
      dt_text(DT_W - 14, y + 7, &dt_font_small, T->muted, DT_RIGHT, dt_strdup(b2));
      dt_text(DT_W - 14, y + 21, &dt_font_small, T->muted, DT_RIGHT, dir < 0 ? "below target" : "above target");
    }
#endif
  } else if (ok) {
#if DT_SMALL
    // 2.8": a single 30 px row, so the reason goes beside NO DIP in two short lines
    dt_text(18, y + (ah - dt_font_bodyb.height) / 2, &dt_font_bodyb, T->para, DT_LEFT, "NO DIP");
    dt_text(DT_W - 14, y + 1, &dt_font_small, T->muted, DT_RIGHT, "Broadband antenna,");
    dt_text(DT_W - 14, y + 14, &dt_font_small, T->muted, DT_RIGHT, "dummy load or lossy coax.");
#else
    dt_text(18, y + 5, &dt_font_bodyb, T->para, DT_LEFT, "NO DIP");
    dt_text(18, y + 22, &dt_font_small, T->muted, DT_LEFT, "Broadband antenna, dummy load or lossy coax.");
#endif
  }
  dt_hline(0, y + ah - 1, DT_W, 2, T->border);
#if !DT_SMALL        // 2.8": the sweep graph lives on the SWR Chart screen
#ifdef DT_DEEPVNA
  shade_bands(m,m->f0,m->f1,G_X,G_Y,G_W,G_H);
#else
  if (m->band_hi > m->band_lo) {
    int bx0 = graph_x(m, m->band_lo), bx1 = graph_x(m, m->band_hi);
    dt_rect(bx0, G_Y, bx1 - bx0, G_H, T->band_fill);
  }
#endif
  dt_hdash(G_X, graph_y(2.0f), G_W, 1, 4, 3, T->two_line);
  dt_frame(G_X, G_Y, G_W, G_H, 1, T->border);
  if (m->band_hi > m->band_lo) {
#ifndef DT_DEEPVNA
    dt_vline(graph_x(m, m->band_lo), G_Y, G_H, 1, T->accent);
    dt_vline(graph_x(m, m->band_hi), G_Y, G_H, 1, T->accent);
#endif
    if (m->band) dt_text(graph_x(m, m->band_lo) + 4, G_Y + 3, &dt_font_small, T->accent_text, DT_LEFT, m->band);
  }
  dt_vdash(graph_x(m, m->target), G_Y, G_H, 1, 2, 3, T->accent);
  dt_text(G_X + 4, graph_y(2.0f) - 13, &dt_font_small, T->two_line, DT_LEFT, "2:1");
  if (m->ref_curve && m->ref_n >= 2) {             // saved result, thin and muted under the live curve
    int16_t *pts = dt_pts;
    for (int i = 0; i < m->ref_n; i++) {
      pts[2 * i] = graph_x(m, m->ref_f0 + (uint32_t)((uint64_t)(m->ref_f1 - m->ref_f0) * i / (m->ref_n - 1)));
#ifdef SP6VWN_INT3B
      pts[2*i+1]=plot_swr_y(m->ref_curve[i]/100.f,G_Y,G_Y+G_H-1,4.f);
#else
      pts[2 * i + 1] = graph_y(m->ref_curve[i] / 100.0f);
#endif
    }
#ifdef SP6VWN_INT3B
    dt_polyline_clipped(pts,m->ref_n,trace_width(m,1),T->text,G_X,G_Y,G_X+G_W-1,G_Y+G_H-1);
#else
    dt_polyline(pts, m->ref_n, trace_width(m,1), T->text);
#endif
  }
  if (m->curve_n >= 2) {
#ifdef SP6VWN_INT3B
    unsigned limits=0;
#endif
    int16_t *pts = dt_pts;
    for (int i = 0; i < m->curve_n; i++) {
      pts[2 * i] = G_X + i * (G_W - 1) / (m->curve_n - 1);
#ifdef SP6VWN_INT3B
      float val=curve_value(m,i);limits|=isnan(val)||val<1.f?2u:val>4.f?1u:0u;
      pts[2*i+1]=plot_swr_y(val,G_Y,G_Y+G_H-1,4.f);
#else
      pts[2 * i + 1] = graph_y(m->curve[i]);
#endif
    }
#ifdef SP6VWN_INT3B
    dt_polyline_clipped(pts,m->curve_n,trace_width(m,2),T->trace_color,G_X,G_Y,G_X+G_W-1,G_Y+G_H-1);
    if(limits)dt_text(G_X+G_W-4,G_Y+3,&dt_font_small,UI_WARN,DT_RIGHT,limits==3?"OFF SCALE / INVALID DATA":limits==2?"INVALID DATA":"OFF SCALE");
#else
    dt_polyline(pts, m->curve_n, trace_width(m,2), T->trace_color);
#endif
  }
  if (ok) dt_vline(graph_x(m, m->f_dip) - 1, G_Y, G_H, 2, T->strong);
  dt_fmt_fixed(b1, m->f0 / 1e6f, 3);
  dt_fmt_fixed(b2, m->f1 / 1e6f, 3);
  dt_text(G_X, G_Y + G_H + 4, &dt_font_small, T->muted, DT_LEFT, dt_strdup(b1));
  dt_text(DT_W / 2, G_Y + G_H + 4, &dt_font_small, T->muted, DT_CENTER, "MHz");
  dt_text(G_X + G_W, G_Y + G_H + 4, &dt_font_small, T->muted, DT_RIGHT, dt_strdup(b2));
#endif
}

//------------------------------------------------------------------------------
// Calibration wizard
//------------------------------------------------------------------------------
// SWR meter position for swr (1 at the left, 3 and up at the right)
static int meter_x(float swr, int x0, int w) {
  float v = swr <= 1.0f ? 0.0f : (swr >= 3.0f ? 1.0f : (swr - 1.0f) / (swr + 1.0f) * 2.0f);   // |gamma| scaled: 3:1 -> 1
  return x0 + (int)(v * (w - 1));
}

#ifdef DT_DEEPVNA
// Exact requested frequency; don't round an editable field to the usual band label.
static void dt_exact_freq(char *b, uint32_t f) {
  if(f<1000){cat(dt_fmt_uint(b,f)," Hz");return;}
  const unsigned unit=f>=1000000?1000000:1000;
  char *p=dt_fmt_uint(b,f/unit); unsigned rem=f%unit;
  if (rem) {
    *p++='.';
    for (unsigned d=unit/10;d;d/=10) { *p++='0'+rem/d; rem%=d; }
    while (p[-1]=='0') --p;
  }
  cat(p,unit==1000000?" MHz":" kHz");
}
static float dt_rl_from_swr(float s){
  if(isnan(s)||s<=1.f)return NAN; // rounded SWR=1 cannot resolve finite RL
  if(isinf(s))return 0.f;
  return -20.f*log10f((s-1.f)/(s+1.f));
}
#endif
static void build_tune(const dt_model_t *m) {
  char b1[48];
  int y = DT_STATUS_H, h = DT_HERO_H;
  bool ok = (m->flags & DTM_VALID) && !(m->flags & DTM_OPEN);
#ifdef DT_DEEPVNA
  bool z_ok=(m->flags&DTM_VALID)&&!isnan(m->swr)&&isfinite(m->r)&&isfinite(m->x)&&m->r>=0;
#else
  bool z_ok=ok;
#endif
  // Hero: SWR, verdict, best seen
  highlight(y, h, T->accent);
  dt_text(18, y + 8, &dt_font_small, T->muted, DT_LEFT, "SWR");
  if (!(m->flags & DTM_VALID)) dt_text(18, y + 40, &dt_font_big, T->muted, DT_LEFT, "Measuring...");
  else if (m->flags & DTM_OPEN) {
#ifdef DT_DEEPVNA
    dt_text(18,y+26,&dt_font_title,UI_ERROR,DT_LEFT,isnan(m->swr)?"INVALID DATA":"SWR HIGH");
#else
    dt_text(18, y + 26, &dt_font_title, UI_ERROR, DT_LEFT, "No load");
#endif
#ifdef DT_DEEPVNA
    dt_text(18, y + 64, &dt_font_body, T->para, DT_LEFT, isnan(m->swr)?"Invalid RF data. No result.":"Total reflection");
#else
    dt_text(18, y + 64, &dt_font_body, T->para, DT_LEFT, "Check coax and connector");
#endif
  } else {
    if (m->swr < 9.995f) dt_fmt_fixed(b1, m->swr, 2); else strcpy(b1, "HI");
#ifdef DT_DEEPVNA
    dt_text(14, y + 4, &dt_font_huge, ui_swr(m->swr,m->uncal || m->cal==2), DT_LEFT, dt_strdup(b1));
#else
    dt_text(14, y + 4, &dt_font_huge, T->strong, DT_LEFT, dt_strdup(b1));
#endif
    const char *tag = m->swr <= 1.5f ? "GOOD" : m->swr <= 2.0f ? "OK" : "HIGH";
    dt_color_t tc = m->swr <= 1.5f ? UI_GOOD : m->swr <= 2.0f ? T->text : UI_WARN;
#ifdef DT_DEEPVNA
    tc=ui_swr(m->swr,m->uncal || m->cal==2);
    tag=m->uncal || m->cal==2 ? "NO CAL" : dt_ui_swr_grade(m->swr)==0 ? "GOOD" : dt_ui_swr_grade(m->swr)==1 ? "OK" : "HIGH";
#endif
#if DT_SMALL
    // 2.8": no room for the warning under the meter, so it takes the verdict's place
    // (a verdict on uncalibrated readings means little, as with the stars)
    if (m->uncal) { tag = "NO CAL"; tc = UI_WARN; }
#endif
    dt_text(DT_W - 14, y + 26, &dt_font_big, tc, DT_RIGHT, tag);
    if (m->tune_best > 0.0f && m->tune_best < 9.995f) {
      char *p = cat(b1, ui_tr("best ")); dt_fmt_fixed(p, m->tune_best, 2);
      dt_text(DT_W - 14, y + 56, &dt_font_small, T->muted, DT_RIGHT, dt_strdup(b1));
    }
    if (m->stars) rating(DT_W - 14, y + 75, 14, m->stars);
  }
  y += h;
  // Detail rows
  int rh = 29;
#ifdef DT_DEEPVNA
  dt_exact_freq(b1,m->tune_f);
#else
  dt_fmt_freq(b1, m->tune_f);
#endif
  row(y, rh, "FREQUENCY", dt_strdup(b1), T->accent_text); y += rh;
#ifdef DT_DEEPVNA
  dt_exact_freq(b1,m->tune_step);
#else
  dt_fmt_freq(b1, m->tune_step);
#endif
  row(y, rh, "STEP", dt_strdup(b1), T->text); y += rh;
  if (z_ok) {
    char *p = dt_fmt_fixed(b1, m->r, 1);
    p = cat(p, m->x < 0 ? " " MINUS " j" : " + j");
    p = dt_fmt_fixed(p, m->x < 0 ? -m->x : m->x, 1);
    cat(p, " " OHM);
  }
  row(y, rh, "IMPEDANCE", z_ok ? dt_strdup(b1) : "-", T->text); y += rh;
#if !DT_SMALL        // 2.8": dropped, no room
  const char *lc_label = "SERIES L / C";
  if (z_ok) {
    float w = 6.2831853f * (float)m->tune_f, ax = m->x < 0 ? -m->x : m->x;
    if (ax < 0.5f) {
#ifdef DT_DEEPVNA
      strcpy(b1,"|X| < 0.5 " OHM);
#else
      strcpy(b1,"resonant");
#endif
    }
    else if (m->x > 0) {                               // inductive
      float l = m->x / w * 1e9f; lc_label = "SERIES L";
      char *p = dt_fmt_fixed(b1, l >= 1000.0f ? l / 1000.0f : l, l >= 1000.0f ? 2 : 0); cat(p, l >= 1000.0f ? " uH" : " nH");
    } else {                                           // capacitive
      float c = 1e12f / (w * ax); lc_label = "SERIES C";
      char *p = dt_fmt_fixed(b1, c >= 1000.0f ? c / 1000.0f : c, c >= 1000.0f ? 2 : 0); cat(p, c >= 1000.0f ? " nF" : " pF");
    }
  }
  row(y, rh, lc_label, z_ok ? dt_strdup(b1) : "-", T->text); y += rh;
#endif
#ifdef DT_DEEPVNA
  float rl=(m->flags&DTM_VALID)?dt_rl_from_swr(m->swr):NAN;
  if(isfinite(rl))cat(dt_fmt_fixed(b1,rl,1)," dB");
  row(y,rh,"RETURN LOSS",isfinite(rl)?dt_strdup(b1):"-",T->text);
#else
  if (ok) {
    float g = (m->swr - 1.0f) / (m->swr + 1.0f);
    if (g > 0.0001f) { char *p = dt_fmt_fixed(b1, -20.0f * log10f(g), 1); cat(p, " dB"); } else strcpy(b1, "> 80 dB");
  }
  row(y, rh, "RETURN LOSS", ok ? dt_strdup(b1) : "-", T->text);
#endif
  y += rh;
#if !DT_SMALL        // 2.8": dropped, no room
  if (z_ok) {                                           // |Z|, phase and Q of the impedance
    float z = sqrtf(m->r * m->r + m->x * m->x), ph = atan2f(m->x, m->r) * 57.29578f;
    char *p = dt_fmt_fixed(b1, z, z < 100 ? 1 : 0); p = cat(p, " " OHM "  ");
    if (ph < 0) { p = cat(p, MINUS); ph = -ph; }
#ifdef DT_DEEPVNA
    p = z==0.f?cat(p,"--"):dt_fmt_fixed(p,ph,1);
#else
    p = dt_fmt_fixed(p,ph,1);
#endif
    p = cat(p, "\x82  Q ");
    float q = m->r > 0.01f ? fabsf(m->x)/m->r : NAN;
    dt_fmt_fixed(p,q,q < 10 ? 2 : 1);
  }
  row(y, rh, "|Z|  PHASE  Q", z_ok ? dt_strdup(b1) : "-", T->text); y += rh;
#endif
  // SWR meter
  y += 8;
  int x0 = 18, w = DT_W - 36, bh = 22;
#if !DT_SMALL
  dt_text(x0, y, &dt_font_small, T->muted, DT_LEFT, "SWR METER");
  y += 20;
#else
  y += 2;                                   // 2.8": the bar speaks for itself
#endif
  dt_rect(x0, y, w, bh, T->panel);
#ifdef DT_DEEPVNA
  // Total reflection is a valid, saturated SWR reading, unlike invalid RF data.
  if ((m->flags & DTM_VALID) && !isnan(m->swr) && m->swr >= 1.f) {
#else
  if (ok) {
#endif
    int xe = meter_x(m->swr, x0, w);
    dt_rect(x0, y, xe - x0 + 1, bh,
#ifdef DT_DEEPVNA
            ui_swr(m->swr,m->uncal || m->cal==2));
#else
            m->swr <= 1.5f ? UI_GOOD : m->swr <= 2.0f ? T->accent : UI_WARN);
#endif
    if (m->tune_best > 0.0f) dt_vline(meter_x(m->tune_best, x0, w), y - 4, bh + 8, 2, T->strong);
  }
  static const float ticks[] = {1.0f, 1.5f, 2.0f, 3.0f};
  static const char *const tick_txt[] = {"1", "1.5", "2", "3+"};
  for (int i = 0; i < 4; i++) {
    int tx = meter_x(ticks[i], x0, w);
    dt_vline(tx, y + bh, 5, 1, T->muted);
    dt_text(tx, y + bh + 7, &dt_font_small, T->muted, i == 0 ? DT_LEFT : i == 3 ? DT_RIGHT : DT_CENTER, tick_txt[i]);
  }
  y += bh + 30;
#if !DT_SMALL
  if (m->uncal) {
    dt_text(18, y, &dt_font_bodyb, UI_WARN, DT_LEFT, "NOT CALIBRATED HERE");
    dt_text(18, y + 18, &dt_font_small, T->muted, DT_LEFT, "No calibration covers this frequency.");
  } else
#ifdef DT_DEEPVNA
    wrap(18, y, DT_W - 36, &dt_font_small, T->para, "Select frequency to edit. FREQ to type it. STEP sets increment. White line: best SWR.", 15);
#else
    wrap(18, y, DT_W - 36, &dt_font_small, T->para, "FREQ or tap the frequency to type one. Jog or " MINUS " / + moves it, STEP sets the step. White line: best SWR seen.", 15);
#endif
#endif                // 2.8": the warning is in the hero, in place of the verdict
}

#ifdef DT_DEEPVNA
#include "dt_ferrite.h"
#include "dt_fe55_digits.h"
static char *fe_number(char *b, float v) {
  if (v>0 && v<0.01f) return cat(b,"<0.01");
  return dt_fmt_fixed(b,v,v<10?2:v<1000?1:0);
}
static void fe_al_unit(int x,int y,const char *unit,dt_color_t color) {
  dt_text(x,y,&dt_font_body,color,DT_LEFT,unit);
  dt_text(x+dt_text_width(&dt_font_body,unit)+1,y-4,&dt_font_small,color,DT_LEFT,"2");
}
/* Logical focus IDs match the existing soft_keys() and dt_nav_model(). */
static const char *fe_hint(const dt_model_t *m) {
  if (m->nav_body==1) return "Set the AL measurement frequency.";
  if (m->nav_body==2) return "Enter the number of turns.";
  switch (m->nav_key) {
    case 1: return "Return to Advanced.";
    case 2: return "Set the frequency step.";
    case 3: return "Set the AL measurement frequency.";
    case 4: return "Enter the number of turns.";
    case 5: return "Measure winding and core parameters.";
    case 6: return "Open help for this test.";
    default: return "Set the AL measurement frequency.";
  }
}
static void build_ferrite(const dt_model_t *m) {
  char b[40]; int y=DT_STATUS_H, rh=DT_CHECK_ROW_H;
  bool ok=m->fe_state==FE_OK, impedance=ok || m->fe_state==FE_CAP;
  highlight(y,DT_FE_HERO_H,T->accent);
  const int cx[2]={85,235};
  char value[2][40]; const char *unit[2];
  for(int i=0;i<2;i++) {
    float v=i?m->fe_l:m->fe_al;
    unit[i]=i?"nH":"nH/N";
    if(v>=1000.f){v/=1000;unit[i]=i?"uH":"uH/N";}
    if(v>=1000.f){v/=1000;unit[i]=i?"mH":"mH/N";}
    if(ok) fe_number(value[i],v); else strcpy(value[i],"-");
  }
  const dt_font_t *nf=&fe55_font;
  int ny=y+72-nf->ascent;
  dt_text(cx[0],y+8,&dt_font_small,T->muted,DT_CENTER,"AL FACTOR");
  dt_text(cx[1],y+8,&dt_font_small,T->muted,DT_CENTER,"INDUCTANCE L");
  dt_rect(DT_W/2,y+7,1,DT_FE_HERO_H-15,T->border);
  for(int i=0;i<2;i++) {
    if (value[i][0]=='<') {
      int sw=dt_text_width(&dt_font_body,"<"), nw=dt_text_width(nf,value[i]+1);
      int left=cx[i]-(sw+3+nw)/2;
      dt_text(left,ny+nf->ascent-dt_font_body.ascent,&dt_font_body,T->strong,DT_LEFT,"<");
      dt_text(left+sw+3,ny,nf,T->strong,DT_LEFT,dt_strdup(value[i]+1));
    } else dt_text(cx[i],ny,nf,ok?T->strong:T->muted,DT_CENTER,dt_strdup(value[i]));
    if(i) dt_text(cx[i],y+81,&dt_font_body,T->text,DT_CENTER,unit[i]);
    else fe_al_unit(cx[i]-(dt_text_width(&dt_font_body,unit[i])+1+dt_text_width(&dt_font_small,"2"))/2,y+81,unit[i],T->text);
  }
  y+=DT_FE_HERO_H;
  dt_exact_freq(b,m->fe_f); row(y,rh,"FREQUENCY",dt_strdup(b),T->accent_text); y+=rh;
  dt_fmt_uint(b,m->fe_turns); row(y,rh,"NUMBER OF TURNS",dt_strdup(b),T->accent_text); y+=rh;
  dt_exact_freq(b,m->fe_step); row(y,rh,"STEP",dt_strdup(b),T->text); y+=rh;
  if (impedance) cat(dt_fmt_fixed(b,m->r,m->r<100?2:1)," " OHM);
  row(y,rh,"RESISTANCE R",impedance?dt_strdup(b):"-",T->text); y+=rh;
  if (impedance) cat(dt_fmt_fixed(b,m->x,fabsf(m->x)<100?2:1)," " OHM);
  row(y,rh,"REACTANCE X",impedance?dt_strdup(b):"-",T->text); y+=rh;
  if (impedance) cat(dt_fmt_fixed(b,m->fe_z,m->fe_z<100?2:1)," " OHM);
  row(y,rh,"IMPEDANCE |Z|",impedance?dt_strdup(b):"-",T->text); y+=rh;
  if (ok && m->fe_q>=0) { if (m->fe_q>9999) strcpy(b,">9999"); else fe_number(b,m->fe_q); }
  row(y,rh,"QUALITY Q",ok&&m->fe_q>=0?dt_strdup(b):"-",T->text); y+=rh+8;
  const char *msg=fe_hint(m);
  dt_color_t color=T->para;
  switch(m->fe_state) {
    case FE_OK: break;
    case FE_BUSY: msg="MEASURING"; break;
    case FE_NOCAL: msg="No calibration covers this frequency."; color=UI_WARN; break;
    case FE_STARTER: msg="Real OSL calibration required."; color=UI_WARN; break;
    case FE_RF: msg="RF ERROR: measure again."; color=UI_ERROR; break;
    case FE_RANGE: msg="Impedance outside test range. Check winding or frequency."; color=UI_ERROR; break;
    case FE_CAP: msg="Not inductive. Choose a lower frequency."; color=UI_WARN; break;
    case FE_RESTORE: msg="Previous calibration could not be restored."; color=UI_ERROR; break;
    case FE_STORAGE: msg="Resolve the storage warning before measuring."; color=UI_ERROR; break;
    default: if(m->cal!=1) { msg=m->cal==2?"Real OSL calibration required.":"No calibration covers this frequency."; color=UI_WARN; } break;
  }
  wrap(18,y,DT_W-36,&dt_font_small,color,msg,15);
  soft_keys(m);
}
#endif

static const char *const cal_part[3] = {"OPEN", "SHORT", "LOAD"};

#if defined(DT_HOST_PORT_ARROW) && !DT_SMALL
#include "dt_port_arrow.h"   // 4" host picture; the 2.8" build names the port in words instead   // the host's own picture of its ports: port_arrow() and DT_PORT1_HINT
#elif defined(DT_FV2) || DT_SMALL
static void port_arrow(void) {
  // NanoVNA-F V2: say which port, without pointing (the unit can be held more than one way)
  dt_text(DT_W / 2, 26, &dt_font_big, T->accent_text, DT_CENTER, "PORT 1");
  dt_text(DT_W / 2, 54, &dt_font_small, T->muted, DT_CENTER, "S11 " MDOT " PORT 2 is not used");
}
#define DT_PORT1_HINT "Screw the OPEN onto PORT 1. Finger-tight is enough."
#else
#define DT_PORT1_HINT "Screw the OPEN onto PORT 1, the connector the arrow points at. Finger-tight is enough."
static void port_arrow(void) {
  // H4 held with the ports on top: PORT 1 (S11) top right, PORT 2 top left
  static const int16_t arrow[] = {281, 2, 305, 32, 291, 32, 291, 84, 271, 84, 271, 32, 257, 32};
  dt_poly(arrow, 7, T->accent);
  dt_text(250, 34, &dt_font_big, T->accent_text, DT_RIGHT, "PORT 1");
  dt_text(250, 60, &dt_font_small, T->muted, DT_RIGHT, "S11 " MDOT " top right");
  dt_rect(53, 0, 16, 9, T->border);
  dt_rect(57, 9, 8, 5, T->border);
  dt_text(61, 20, &dt_font_small, T->muted, DT_CENTER, "PORT 2");
  dt_text(61, 34, &dt_font_small, T->muted, DT_CENTER, "not used");
}
#endif

static void cal_header(const dt_model_t *m, int y, const char *right) {
  char b[48], *p;
  dt_hline(0, y, DT_W, 1, T->border);
  p = cat(b, ui_tr("CALIBRATE " MDOT " "));
  p = cat(p, ui_tr(m->cal_name ? m->cal_name : ""));
  dt_text(14, y + 6, &dt_font_small, T->accent_text, DT_LEFT, dt_strdup(b));
  dt_text(DT_W - 14, y + 6, &dt_font_small, T->muted, DT_RIGHT, right);
  dt_hline(0, y + 23, DT_W, 1, T->border);
}

#ifdef SP6VWN_INT3B
/* S21 uses the same calibration screens, header, row highlight, check mark,
 * text, palette and keys as the OSL wizard. Port drawing is schematic. */
static void build_s21_cal_step(const dt_model_t *m){
  bool iso=m->s21_cal_stage==SC_ISO, verify=m->s21_cal_stage==SC_VERIFY, save=m->s21_cal_stage==SC_SAVE;
  char b[48];
  if(!save){
    const int lx=76,rx=244;
    if(iso){
      dt_frame(lx-24,4,48,30,1,T->border);dt_frame(rx-24,4,48,30,1,T->border);
      dt_text(lx,10,&dt_font_body,T->accent_text,DT_CENTER,"50 " OHM);
      dt_text(rx,10,&dt_font_body,T->accent_text,DT_CENTER,"50 " OHM);
    }else{
      dt_rect(lx-2,10,4,26,T->accent);dt_rect(rx-2,10,4,26,T->accent);
      dt_hline(lx,10,rx-lx,4,T->accent);
    }
    dt_rect(lx-9,34,18,14,T->border);dt_rect(rx-9,34,18,14,T->border);
    dt_text(lx,54,&dt_font_big,T->accent_text,DT_CENTER,"PORT 2");
    dt_text(rx,54,&dt_font_big,T->accent_text,DT_CENTER,"PORT 1");
  }else dt_text(DT_W/2,36,&dt_font_big,T->accent_text,DT_CENTER,"S21");
  cal_header(m,92,verify?"VERIFY":save?"SAVE":iso?"STEP 2 OF 2":"STEP 1 OF 2");
  const char *title=save?"Save calibration":iso?"Attach two loads":"Connect THRU";
  dt_text(18,126,&dt_font_title,T->strong,DT_LEFT,title);
  const char *hint=save?"Standards measured. Saving to disk.":iso?"Remove THRU. Fit a 50 ohm LOAD to each port. Press MEASURE or SKIP.":"Connect the calibration cable between PORT 1 and PORT 2. Press MEASURE.";
  if(save&&m->cal_warn)hint="Save failed. Check disk and press SAVE to retry.";
  wrap(18,168,DT_W-36,&dt_font_body,T->para,hint,18);
  int y=244,rh=38;
  if(!verify){
    for(int i=0;i<2;i++,y+=rh){
      bool cur=!save&&i==m->cal_step,done=(m->cal_done_mask>>i)&1;
      if(cur)highlight(y,rh,m->cal_warn?UI_ERROR:T->accent);else dt_hline(0,y+rh-1,DT_W,1,T->rule);
      dt_text(18,y+(rh-dt_font_body.height)/2,&dt_font_body,T->muted,DT_LEFT,i?"2":"1");
      dt_text(40,y+(rh-dt_font_big.height)/2,&dt_font_big,cur?T->accent_text:done?T->muted:T->text,DT_LEFT,i?"ISOLIN":"THRU");
      const char *state=cur?(m->cal_busy?"measuring...":m->cal_warn?"Retry":"now"):done?"done":i?"OPTIONAL":"--";
      dt_text(DT_W-14,y+(rh-dt_font_small.height)/2,&dt_font_small,cur?(m->cal_warn?UI_ERROR:T->accent_text):done?UI_GOOD:T->muted,DT_RIGHT,state);
      if(done)check_mark(DT_W-68,y+rh/2-5,10,2,UI_GOOD);
      else if(cur&&!m->cal_busy&&!m->cal_warn)tri_right(DT_W-62,y+rh/2,5,T->accent_text);
    }
  }else {row(y,rh,"THRU","VERIFY",T->accent_text);y+=2*rh;}
  char *p=dt_fmt_uint(b,m->s21_count);p=cat(p," / ");dt_fmt_uint(p,m->cal_points);
  row(326,28,"POINTS",dt_strdup(b),m->cal_warn?UI_ERROR:T->text);
  dt_rect(18,357,DT_W-36,6,T->panel);
  if(m->cal_points&&m->s21_count)dt_rect(18,357,(DT_W-36)*(unsigned)m->s21_count/m->cal_points,6,m->cal_warn?UI_ERROR:T->accent);
  if(m->cal_warn&&m->note){wrap(18,374,DT_W-36,&dt_font_body,UI_ERROR,m->note,17);if(m->cal_bands)row(415,27,"FAILED AT",m->cal_bands,UI_ERROR);}
  else if(iso&&!m->cal_busy)wrap(18,374,DT_W-36,&dt_font_small,T->muted,"SKIP saves THRU only. MEASURE saves THRU and ISOLIN.",16);
  p=dt_fmt_freq(b,m->cal_lo);p=cat(p," - ");dt_fmt_freq(p,m->cal_hi);
  dt_text(DT_W/2,444,&dt_font_small,T->muted,DT_CENTER,dt_strdup(b));
  soft_keys(m);
}
static void build_s21_cal_done(const dt_model_t *m){
  bool verify=m->s21_cal_stage==SC_RESULT;
  status_bar(m);
  dt_color_t c=m->cal_warn?UI_ERROR:UI_GOOD;
  dt_frame(18,40,48,48,3,c);
  if(!m->cal_warn)check_mark(28,52,28,5,c);else{dt_rect(39,50,6,18,c);dt_rect(39,73,6,6,c);}
  dt_text(80,40,&dt_font_title,c,DT_LEFT,verify?(m->cal_warn?"Check failed":"Check passed"):"Calibrated");
  dt_text(80,76,&dt_font_small,T->muted,DT_LEFT,m->s21_isolin?"THRU + ISOLIN":"THRU");
  char b[48],*p=dt_fmt_freq(b,m->cal_lo);p=cat(p," - ");dt_fmt_freq(p,m->cal_hi);
  int y=112,rh=32;
  row(y,rh,"RANGE",dt_strdup(b),T->text);y+=rh;
  p=dt_fmt_uint(b,m->s21_count);p=cat(p," / ");dt_fmt_uint(p,m->cal_points);
  row(y,rh,"POINTS",dt_strdup(b),c);y+=rh;
  if(verify){
    row(y,rh,"MAX ERROR dB",m->items[0].value?m->items[0].value:"--",c);y+=rh;
    row(y,rh,"MAX ERROR PHASE",m->items[1].value?m->items[1].value:"--",c);y+=rh;
    if(m->cal_bands){row(y,rh,"FAILED AT",m->cal_bands,UI_ERROR);y+=rh;}
    if(m->note)wrap(18,y+16,DT_W-36,&dt_font_body,c,m->note,18);
  }else{
    highlight(y,rh,T->accent);row(y,rh,"SAVED S21",m->s21_isolin?"THRU + ISOLIN":"THRU",T->accent_text);y+=rh;
    wrap(18,y+18,DT_W-36,&dt_font_body,T->para,"Calibration saved. Use VERIFY for a new THRU check or BACK to exit.",18);
  }
  soft_keys(m);
}
#endif

#if DT_SMALL
// 2.8" V2_2: same steps, packed into 240 x 320. No arrow (the V2's ports sit
// differently from the H4's), one instruction line, and the wrong-part warning
// is a single row instead of a boxed paragraph.
static void build_cal_step(const dt_model_t *m) {
  char b[80], step[16];
  dt_text(DT_W / 2, 26, &dt_font_big, T->accent_text, DT_CENTER, "PORT 1");
  char *p = cat(step, ui_tr("STEP ")); p = dt_fmt_uint(p, m->cal_step + 1); cat(p, ui_tr(" OF 3"));
  cal_header(m, 54, dt_strdup(step));
  p = cat(b, ui_tr("Attach the ")); cat(p, cal_part[m->cal_step]);
  dt_text(18, 82, &dt_font_big, T->strong, DT_LEFT, dt_strdup(b));
  if (m->cal_step == 0)
    wrap(18, 112, DT_W - 36, &dt_font_small, T->para, "Screw the OPEN onto PORT 1. Finger-tight is enough.", 15);
  else {
    p = cat(b, ui_tr("Swap in the ")); p = cat(p, cal_part[m->cal_step]); cat(p, " on PORT 1, then MEASURE.");
    wrap(18, 112, DT_W - 36, &dt_font_small, T->para, dt_strdup(b), 15);
  }
  int y = 150, rh = 30;
  for (int i = 0; i < 3; i++, y += rh) {
    char n[2] = {(char)('1' + i), 0};
    bool cur = (i == m->cal_step), done = (m->cal_done_mask >> i) & 1;
    if (cur) highlight(y, rh, m->cal_warn ? UI_ERROR : T->accent);
    else dt_hline(0, y + rh - 1, DT_W, 1, T->rule);
    dt_text(18, y + (rh - dt_font_body.height) / 2, &dt_font_body, T->muted, DT_LEFT, dt_strdup(n));
    dt_text(40, y + (rh - dt_font_big.height) / 2, &dt_font_big, cur ? T->accent_text : done ? T->muted : T->text, DT_LEFT, cal_part[i]);
    if (cur && m->cal_busy)
      dt_text(DT_W - 14, y + (rh - dt_font_small.height) / 2, &dt_font_small, T->accent_text, DT_RIGHT, "measuring...");
    else if (cur && m->cal_warn)
      dt_text(DT_W - 14, y + (rh - dt_font_small.height) / 2, &dt_font_small, UI_ERROR, DT_RIGHT, "check part");
    else if (cur) {
      dt_text(DT_W - 14, y + (rh - dt_font_small.height) / 2, &dt_font_small, T->accent_text, DT_RIGHT, "now");
      tri_right(DT_W - 44, y + rh / 2, 5, T->accent_text);
    } else if (done) {
      dt_text(DT_W - 14, y + (rh - dt_font_small.height) / 2, &dt_font_small, UI_GOOD, DT_RIGHT, "done");
      check_mark(DT_W - 56, y + rh / 2 - 5, 10, 2, UI_GOOD);
    } else if (i == 2)
      dt_text(DT_W - 14, y + (rh - dt_font_small.height) / 2, &dt_font_small, T->muted, DT_RIGHT, "50 " OHM);
  }
  if (m->cal_warn) {                               // body type: bodyb has capitals only
    int warn = m->cal_warn;
    y += 2;
    dt_frame(14, y, DT_W - 28, 40, 2, UI_ERROR);
    if (warn == 4 || warn == 5) {                  // 4: OPEN like the LOAD, 5: OPEN and SHORT the same part
      dt_text(24, y + 4, &dt_font_body, UI_ERROR, DT_LEFT,
              warn == 5 ? "OPEN and SHORT match" : m->cal_step == 2 ? "OPEN and LOAD match" : "OPEN read like a LOAD");
      dt_text(24, y + 21, &dt_font_small, T->muted, DT_LEFT, "Put the OPEN on PORT 1, press REDO.");
    } else {
      p = cat(b, ui_tr("That reads like "));
      cat(p, warn == 1 ? "an OPEN" : warn == 2 ? "a SHORT" : "a LOAD");
      dt_text(24, y + 4, &dt_font_body, UI_ERROR, DT_LEFT, dt_strdup(b));
      p = cat(b, ui_tr("Step ")); p = dt_fmt_uint(p, m->cal_step + 1); p = cat(p, ui_tr(" needs the "));
      p = cat(p, cal_part[m->cal_step]); cat(p, ".");
      dt_text(24, y + 21, &dt_font_small, T->muted, DT_LEFT, dt_strdup(b));
    }
  } else
    dt_text(18, y + 20, &dt_font_small, T->muted, DT_LEFT, "Parts are stamped O, S and L.");
  soft_keys(m);
}
#else
static void build_cal_step(const dt_model_t *m) {
  char b[80], step[16];   // longest line: "Step 2 needs the SHORT. Check the part on PORT 1 and measure again." (68 with the NUL)
  port_arrow();
  char *p = cat(step, ui_tr("STEP ")); p = dt_fmt_uint(p, m->cal_step + 1); cat(p, ui_tr(" OF 3"));
  cal_header(m, 92, dt_strdup(step));
  p = cat(b, ui_tr("Attach the ")); cat(p, cal_part[m->cal_step]);
  dt_text(18, 126, &dt_font_title, T->strong, DT_LEFT, dt_strdup(b));
  if (m->cal_step == 0)
    wrap(18, 168, DT_W - 36, &dt_font_body, T->para,
         DT_PORT1_HINT, 18);
  else {
    p = cat(b, ui_tr("Swap in the ")); p = cat(p, cal_part[m->cal_step]); cat(p, ui_tr(" on PORT 1, then press MEASURE."));
    wrap(18, 168, DT_W - 36, &dt_font_body, T->para, dt_strdup(b), 18);
  }
  int y = 224, rh = 38;
  for (int i = 0; i < 3; i++, y += rh) {
    char n[2] = {(char)('1' + i), 0};
    bool cur = (i == m->cal_step), done = (m->cal_done_mask >> i) & 1;
    if (cur) highlight(y, rh, m->cal_warn ? UI_ERROR : T->accent);
    else dt_hline(0, y + rh - 1, DT_W, 1, T->rule);
    dt_text(18, y + (rh - dt_font_body.height) / 2, &dt_font_body, T->muted, DT_LEFT, dt_strdup(n));
    dt_text(40, y + (rh - dt_font_big.height) / 2, &dt_font_big, cur ? T->accent_text : done ? T->muted : T->text, DT_LEFT, cal_part[i]);
    if (cur && m->cal_busy)
      dt_text(DT_W - 14, y + (rh - dt_font_small.height) / 2, &dt_font_small, T->accent_text, DT_RIGHT, "measuring...");
    else if (cur && m->cal_warn)
      dt_text(DT_W - 14, y + (rh - dt_font_small.height) / 2, &dt_font_small, UI_ERROR, DT_RIGHT, "check part");
    else if (cur) {
      dt_text(DT_W - 14, y + (rh - dt_font_small.height) / 2, &dt_font_small, T->accent_text, DT_RIGHT, "now");
      tri_right(DT_W - 48, y + rh / 2, 5, T->accent_text);
    } else if (done) {
      dt_text(DT_W - 14, y + (rh - dt_font_small.height) / 2, &dt_font_small, UI_GOOD, DT_RIGHT, "done");
      check_mark(DT_W - 60, y + rh / 2 - 5, 10, 2, UI_GOOD);
    } else if (i == 2)
      dt_text(DT_W - 14, y + (rh - dt_font_small.height) / 2, &dt_font_small, T->muted, DT_RIGHT, "50 " OHM);
  }
  y += 18;
  if (m->cal_warn) {
    int bh = 86;
    dt_frame(14, y, DT_W - 28, bh, 2, UI_ERROR);
    int16_t t[6] = {36, (int16_t)(y + 14), 48, (int16_t)(y + 36), 24, (int16_t)(y + 36)};
    dt_poly(t, 3, UI_ERROR);
    dt_rect(35, y + 21, 2, 8, T->bg);
    dt_rect(35, y + 31, 2, 2, T->bg);
    const char *msg = NULL;
    int warn = m->cal_warn;
#ifdef DT_DEEPVNA
    if (warn == 6 || warn == 7) {
      dt_text(60, y + 12, &dt_font_big, UI_ERROR, DT_LEFT, warn == 6 ? "Measurement failed" : "Invalid calibration");
      msg = warn == 6 ? "Check the connection and measure again." : "Redo OPEN and repeat all three steps.";
    } else
#endif
    if (warn == 4) {
      bool alike = m->cal_step == 2;                 // found at the LOAD step: which of the two was wrong is not known
      dt_text(60, y + 12, &dt_font_big, UI_ERROR, DT_LEFT, alike ? "OPEN and LOAD match" : "OPEN read like a LOAD");
      msg = alike ? "One of them was the wrong part. Put the OPEN on PORT 1 and press REDO OPEN."
                  : "Put the OPEN back on PORT 1 and press REDO OPEN.";
    } else if (warn == 5) {                          // the OPEN and SHORT steps measured the same part
      dt_text(60, y + 12, &dt_font_big, UI_ERROR, DT_LEFT, "OPEN and SHORT match");
      msg = "One of them was the wrong part. Put the OPEN on PORT 1 and press REDO OPEN.";   // two lines: three ran over the frame
    } else {
      p = cat(b, ui_tr("That reads like "));
      p = cat(p, ui_tr(warn == 1 ? "an OPEN" : warn == 2 ? "a SHORT" : "a LOAD"));
      dt_text(60, y + 12, &dt_font_big, UI_ERROR, DT_LEFT, dt_strdup(b));
      p = cat(b, ui_tr("Step ")); p = dt_fmt_uint(p, m->cal_step + 1); p = cat(p, ui_tr(" needs the "));
      p = cat(p, cal_part[m->cal_step]); cat(p, ui_tr(". Check the part on PORT 1 and measure again."));
    }
    wrap(60, y + 40, DT_W - 88, &dt_font_body, T->para, msg ? msg : dt_strdup(b), 17);
  } else {
    dt_frame(18, y + 2, 20, 20, 2, T->muted);
    dt_rect(27, y + 6, 2, 2, T->muted);
    dt_rect(27, y + 10, 2, 8, T->muted);
    wrap(50, y, DT_W - 68, &dt_font_body, T->muted,
         "The parts are usually stamped O, S and L. A wrong part is caught at the next step.", 18);
  }
  soft_keys(m);
}

#endif

static void build_cal_done(const dt_model_t *m) {
  char b[48], *p;
  status_bar(m);
#ifdef DT_DEEPVNA
  if (m->cal_save_bad == 2) {
    dt_frame(18, 40, 48, 48, 3, UI_WARN);
    dt_text(80, 40, &dt_font_title, UI_WARN, DT_LEFT, "Recovery pending");
    wrap(18, 112, DT_W - 36, &dt_font_body, T->para,
         "New calibration is safe in the journal. Restart to retry the slot write. Do not update firmware until recovery succeeds.", 18);
    soft_keys(m);
    return;
  }
#endif
  if (m->cal_save_bad) {                      // flash did not hold it: say so plainly
    dt_frame(18, 40, 48, 48, 3, UI_ERROR);
    dt_rect(39, 50, 6, 18, UI_ERROR);           // drawn "!" (the title font has no '!')
    dt_rect(39, 73, 6, 6, UI_ERROR);
    dt_text(80, 40, &dt_font_title, UI_ERROR, DT_LEFT, "Not saved");
#ifdef DT_DEEPVNA
    dt_text(80, 76, &dt_font_small, UI_ERROR, DT_LEFT, "Flash write or verify failed");
    wrap(18, 112, DT_W - 36, &dt_font_body, T->para,
         "Previous session restored. A pending journal may need recovery. REDO to retry calibration.", 18);
#else
    dt_text(80, 76, &dt_font_small, T->muted, DT_LEFT, DT_SMALL ? "Flash didn't keep it" : "Measured, but flash didn't keep it");
    wrap(18, 112, DT_W - 36, &dt_font_body, T->para, DT_SMALL
         ? "The calibration works until you switch off, but it did not save. Try once more; if it fails again, please open an issue on GitHub." :
         "The calibration works until you switch off, but it did not save. On H4s whose chip reports 128 KB of flash, "
         "the upper flash is not guaranteed. Try once more; if it fails again, please open an issue on GitHub.", 18);
#endif
    soft_keys(m);
    return;
  }
  dt_frame(18, 40, 48, 48, 3, UI_GOOD);
  check_mark(28, 52, 28, 5, UI_GOOD);
  dt_text(80, 40, &dt_font_title,
#ifdef DT_DEEPVNA
          UI_GOOD,
#else
          T->strong,
#endif
          DT_LEFT, "Calibrated");
  dt_text(80, 76, &dt_font_small, T->muted, DT_LEFT, "PORT 1 " MDOT " open, short, load");
  int y = 112, rh = DT_SMALL ? 28 : 32;
  dt_hline(0, y - 1, DT_W, 1, T->border);
  p = dt_fmt_freq(b, m->cal_lo); p = cat(p, " " NDASH " "); dt_fmt_freq(p, m->cal_hi);
  row(y, rh, "RANGE", dt_strdup(b), T->text); y += rh;
  dt_fmt_uint(b, m->cal_points);
  row(y, rh, "POINTS", dt_strdup(b), T->text); y += rh;
  highlight(y, rh, T->accent);
  dt_text(18, y + (rh - dt_font_body.height) / 2, &dt_font_body, T->muted, DT_LEFT, "SAVED AS");
  dt_text(DT_W - 14, y + (rh - dt_font_body.height) / 2, &dt_font_body, T->accent_text, DT_RIGHT, m->cal_name);
  y += rh;
  row(y, rh, "READY BANDS", m->cal_bands, T->text); y += rh;
  y += 14;
#if !DT_SMALL        // 2.8": the READY BANDS row already names the range
  // Five to a row; a long name ("GMRS/FRS") gets a wider box, and the row wraps when it is full
  int cw = 56, ch = 26, gap = 4, cx = 18, cy = y;
  for (int i = 0; i < m->cal_band_n; i++) {
    int w = dt_text_width(&dt_font_body, m->cal_band_list[i]) + 12;
    if (w < cw) w = cw;
    if (cx + w > DT_W - 6 && cx > 18) { cx = 18; cy += ch + gap; }
    dt_frame(cx, cy, w, ch, 1, UI_GOOD);
    dt_text(cx + w / 2, cy + (ch - dt_font_body.height) / 2, &dt_font_body, UI_GOOD, DT_CENTER, m->cal_band_list[i]);
    cx += w + gap;
  }
  y = cy + (m->cal_band_n ? ch + gap : 0) + 12;
#else
  y += 8;
#endif
  wrap(18, y, DT_W - 36, &dt_font_body, T->para, DT_SMALL
       ? "Every band preset in this range now uses it."
       : "Every band preset in this range now uses this calibration. Redo it only if you change cables or adapters.", 18);
  soft_keys(m);
}

// A QR code, always dark on white with a 2-module quiet zone, so phones can
// scan it on any theme; label centred underneath

#ifndef DT_DEEPVNA
static void qr_block(int x, int y, const dt_qr_t *q, int scale, const char *label) {
  int side = (q->n + 4) * scale;
  dt_rect(x, y, side, side, DT_RGB(255, 255, 255));
  dt_bits(x + 2 * scale, y + 2 * scale, q->bits, q->n, q->stride, scale, DT_RGB(0, 0, 0));
  dt_text(x + side / 2, y + side + 4, &dt_font_small, T->muted, DT_CENTER, label);
}

#endif
#ifdef DT_DEEPVNA
#include "dt_qr_github.h"
#include "sp6vwn_version.h"
static void about_row(int y,const char *label,const char *value) {
  dt_text(13,y,&dt_font_smallb,T->muted,DT_LEFT,label);
  dt_text(DT_W-13,y,&dt_font_small,T->text,DT_RIGHT,value);
}
static void about_qr(int cx,int cy,const dt_qr_t *q,const char *label) {
  int scale=3,side=(q->n+8)*scale,x=cx-side/2,y=cy-side/2;
  const int panel=123;
  dt_rect(cx-panel/2,cy-panel/2,panel,panel,DT_RGB(255,255,255));
  dt_bits(x+4*scale,y+4*scale,q->bits,q->n,q->stride,scale,DT_RGB(0,0,0));
  dt_text(cx,451,&dt_font_smallb,T->accent_text,DT_CENTER,label);
}
static void build_about(const dt_model_t *m) {
  status_bar(m);
  dt_text(160,24,&dt_font_title,T->accent_text,DT_CENTER,SP6VWN_FW_NAME);
  dt_text(160,60,&dt_font_title,T->strong,DT_CENTER,"SP6VWN");
  dt_text(160,97,&dt_font_small,T->text,DT_CENTER,"Jaroslaw \x80 Poland");
  dt_text(160,113,&dt_font_smallb,T->accent_text,DT_CENTER,SP6VWN_FW_VERSION);
  dt_hline(12,132,296,1,T->rule);
  dt_text(160,136,&dt_font_smallb,T->accent_text,DT_CENTER,"Source projects");
  dt_text(160,151,&dt_font_body,T->strong,DT_CENTER,"DipStick / NanoVNA");
  dt_text(160,169,&dt_font_small,T->text,DT_CENTER,"HamRadioDude, inksmudge16");
  dt_text(160,184,&dt_font_small,T->text,DT_CENTER,"edy555, DiSlord, BH5HNU");
  dt_text(13,201,&dt_font_smallb,T->text,DT_LEFT,"License: GPL v3 or later");
  dt_text(307,201,&dt_font_small,T->muted,DT_RIGHT,"No warranty");
  dt_hline(12,218,296,1,T->rule);
  dt_text(160,222,&dt_font_smallb,T->accent_text,DT_CENTER,ui_polish?"Diagnostyka":"Diagnostics");
  about_row(238,ui_polish?"Zgodno\213\206 HW / BL":"HW / BL target","3.2 / 1.1.0");
  about_row(254,"LCD",m->about_lcd[0] ? m->about_lcd : "--");
  char value[36];
  if (m->battery >= 0 && m->about_bat_raw >= 0 && m->about_bat_mv) {
    char *p = dt_fmt_fixed(cat(value,"~"),m->about_bat_mv/1000.f,2);
    p = dt_fmt_uint(cat(p," V / "),m->battery); cat(p,"%");
    about_row(270,ui_polish?"Bateria":"Battery",dt_strdup(value));
  } else about_row(270,ui_polish?"Bateria":"Battery","-- / --");
  if (m->about_bat_raw >= 0 && m->about_bat_raw <= 4095) {
    char *p = dt_fmt_uint(value,m->about_bat_raw);
    p = dt_fmt_uint(cat(p," / ~"),(uint32_t)m->about_bat_raw*3300/4095); cat(p," mV");
    about_row(286,"BAT RAW / PC0",dt_strdup(value));
  } else about_row(286,"BAT RAW / PC0","-- / --");
  about_row(302,"VDDA / VREFINT","-- / --");
  dt_hline(12,319,296,1,T->rule);
  about_qr(80,385,&dt_qr_project,"sp6vwn.pages.dev");
  about_qr(240,385,&dt_qr_github,"GitHub");
  soft_keys(m);
}
#else
static void build_about(const dt_model_t *m) {
  status_bar(m);
#if DT_SMALL
  dt_rect(18, 32, 44, 44, T->accent);
  dt_text(40, 42, &dt_font_big, T->on_accent, DT_CENTER, "DT");
  dt_text(74, 30, &dt_font_title, T->strong, DT_LEFT, "DipStick");
  dt_text(74, 57, &dt_font_small, T->accent_text, DT_LEFT, "by Dude Tested and Friends");   // small: smallb would add 3 KB
  dt_text(74, 71, &dt_font_small, T->muted, DT_LEFT, m->version ? m->version : "");
  int y = 88;
#else
  dt_rect(18, 44, 60, 60, T->accent);
  dt_text(48, 60, &dt_font_big, T->on_accent, DT_CENTER, "DT");
  dt_text(92, 42, &dt_font_title, T->strong, DT_LEFT, "DipStick");
  dt_text(92, 73, &dt_font_smallb, T->accent_text, DT_LEFT, "Community built");    // for everyone who tests, reports and sends code
  dt_text(92, 87, &dt_font_body, T->text, DT_LEFT, "by Dude Tested and Friends");
#ifdef DT_DEEPVNA
  // Use the full display width for the long version and LCD identifier.
  int y = 112;
  y += wrap(18, y, DT_W - 36, &dt_font_small, T->muted, m->version ? m->version : "", 15) + 6;
#else
  dt_text(92, 104, &dt_font_small, T->muted, DT_LEFT, m->version ? m->version : "");
  int y = 120;
#endif
#endif
  dt_hline(0, y, DT_W, 1, T->border);
  y += 10;
  y += wrap(18, y, DT_W - 36, &dt_font_body, T->para,
#if defined(DT_DEEPVNA)
            "Free and open source (GPL). Experimental build of the NanoVNA-F V2 port for the DeepVNA 101; DipStick was built on NanoVNA-D by DiSlord, from the original NanoVNA by edy555.", 18) + 8;
#elif defined(DT_F1)
            "Free and open source (GPL). Experimental build for the original NanoVNA-F, using its maker's published drivers (BH5HNU); DipStick was built on NanoVNA-D by DiSlord, from the original NanoVNA by edy555.", 18) + 8;
#elif defined(DT_FV3)
            "Free and open source (GPL). Experimental build of the NanoVNA-F V2 port for the NanoVNA-F V3; DipStick was built on NanoVNA-D by DiSlord, from the original NanoVNA by edy555.", 18) + 8;
#elif defined(DT_FV2)
            "Free and open source (GPL). This port is its own firmware for the NanoVNA-F V2; DipStick was built on NanoVNA-D by DiSlord, from the original NanoVNA by edy555.", 18) + 8;
#elif defined(DT_V2)
            DT_SMALL ? "Free and open source (GPL). Runs on the NanoVNA V2 firmware."
                     : "Free and open source (GPL). This port runs on the NanoVNA V2 firmware (nanovna-v2); DipStick was built on NanoVNA-D by DiSlord, from the original NanoVNA by edy555.", DT_SMALL ? 16 : 18) + 8;
#else
            DT_SMALL ? "Free and open source (GPL). Built on NanoVNA-D by DiSlord."
                     : "Free and open source (GPL). Built on NanoVNA-D by DiSlord, from the original NanoVNA by edy555.", DT_SMALL ? 16 : 18) + 8;
#endif
#if !DT_SMALL
  y += wrap(18, y, DT_W - 36, &dt_font_small, T->muted,
            "Text: Atkinson Hyperlegible, Braille Institute (SIL OFL). Presets: ideas from NanoAnalyzer by pcpackrat.", 15) + 10;
#else
  y += 6;
#endif
  dt_text(DT_W / 2, y, &dt_font_body, T->strong, DT_CENTER, DT_SMALL ? "Scan to say thanks:" : "Enjoying DipStick? Scan to say thanks:");
  y += DT_SMALL ? 20 : 22;
  const int scale = DT_SMALL ? 3 : 4, side = (dt_qr_coffee.n + 4) * scale, gap = (DT_W - 2 * side) / 3;
  qr_block(gap, y, &dt_qr_coffee, scale, "Buy me a coffee");
  qr_block(DT_W - gap - side, y, &dt_qr_youtube, scale, "YouTube: Dude Tested");
  if (m->stamp) {                              // easter egg: 5 taps on this screen
    int sw = DT_W - 16, sh = 64, sx = 8, sy = 124;   // over the credits text
    dt_rect(sx, sy, sw, sh, T->bg);
    dt_frame(sx, sy, sw, sh, 3, T->accent);
    dt_frame(sx + 6, sy + 6, sw - 12, sh - 12, 1, T->accent);
    dt_text(DT_W / 2, sy + (sh - dt_font_big.height) / 2, &dt_font_big, T->accent_text, DT_CENTER, "DUDE APPROVED");
  }
  soft_keys(m);
}
#endif


//------------------------------------------------------------------------------
// Charts: SWR, Smith and R + jX across the band view, with a marker
//------------------------------------------------------------------------------
#define SM_CX  (DT_W / 2)
#define SM_R   (DT_SMALL ? 88 : 146)
#ifdef DT_DEEPVNA
// Smith gets its own frame: preserve radius, move center down 10 layout pixels.
#define SM_BOX_X 5
#define SM_BOX_Y DT_CHART_Y
#define SM_BOX_W (DT_W - 2 * SM_BOX_X)
#define SM_BOX_H (2 * SM_R + 24)
#define SM_CY (SM_BOX_Y + SM_BOX_H / 2)
_Static_assert(SM_BOX_Y + SM_BOX_H <= DT_KEYS_Y - 16, "Smith frame overlaps chart note");
_Static_assert(SM_BOX_W >= 2 * SM_R + 12, "Smith frame too narrow");
#else
#define SM_CY  (DT_CHART_Y + DT_CHART_H / 2)
#endif

static int smith_px(float gr) { return SM_CX + (int)(gr * SM_R + (gr < 0 ? -0.5f : 0.5f)); }
static int smith_py(float gi) { return SM_CY - (int)(gi * SM_R + (gi < 0 ? -0.5f : 0.5f)); }

// Point of the Smith chart for normalised impedance r + jx
static void smith_z(float r, float x, int16_t *p) {
  float dr = (r + 1) * (r + 1) + x * x;              // gamma = (z - 1) / (z + 1)
  float gr = (r * r + x * x - 1) / dr, gi = 2 * x / dr;
  p[0] = smith_px(gr); p[1] = smith_py(gi);
}

// Circle by rotation (no trig in the firmware): n points, closed
#ifdef DT_DEEPVNA
static void smith_emit(int n, dt_color_t c, bool splash) {
  if (splash) for (int i=0; i<n; i++) {
    dt_pts[2*i] = 174 + (dt_pts[2*i] - SM_CX) * 118 / SM_R;
    dt_pts[2*i+1] = 366 + (dt_pts[2*i+1] - SM_CY) * 118 / SM_R;
  }
  dt_polyline(dt_pts, n, 1, c);
}
#define SM_SPLASH_ARG , bool splash
#define SM_SPLASH_PASS , splash
#define SM_SPLASH_FALSE , false
#define SM_EMIT(n,c) smith_emit(n,c,splash)
#else
#define SM_SPLASH_ARG
#define SM_SPLASH_PASS
#define SM_SPLASH_FALSE
#define SM_EMIT(n,c) dt_polyline(dt_pts,n,1,c)
#endif
static void smith_circle(float cx, float cy, float rad, int n, dt_color_t c SM_SPLASH_ARG) {
  const float cs = 0.99144486f, sn = 0.13052619f;    // cos, sin of 7.5 degrees: n = 48 is a full circle
  float x = rad, y = 0;
  int16_t *p = dt_pts;
  int k = 0;
  for (int i = 0; i <= n; i++) {
    p[2 * k] = smith_px(cx + x); p[2 * k + 1] = smith_py(cy + y); k++;
    float nx = x * cs - y * sn; y = x * sn + y * cs; x = nx;
    if (k > DT_CHART_MAX) break;
  }
  SM_EMIT(k,c);
}

static void smith_grid(dt_color_t grid, dt_color_t rim SM_SPLASH_ARG) {
  smith_circle(0, 0, 1, 48, rim SM_SPLASH_PASS);
  static const float rs[3] = {0.5f, 1, 2};
  for (int i = 0; i < 3; i++) smith_circle(rs[i] / (rs[i] + 1), 0, 1 / (rs[i] + 1), 48, grid SM_SPLASH_PASS);
  static const float xs[3] = {0.5f, 1, 2};
  static const float rr[12] = {0, 0.1f, 0.25f, 0.45f, 0.7f, 1, 1.5f, 2.3f, 3.5f, 6, 12, 40};
  for (int i = 0; i < 3; i++)
    for (int sgn = -1; sgn <= 1; sgn += 2) {
      for (int k = 0; k < 12; k++) smith_z(rr[k], sgn * xs[i], &dt_pts[2 * k]);
      SM_EMIT(12,grid);
    }
#ifdef DT_DEEPVNA
  if (splash) dt_hline(56,366,236,1,grid);
  else
#endif
    dt_hline(SM_CX - SM_R, SM_CY, 2 * SM_R, 1, grid);
}
#ifdef DT_DEEPVNA
#include "sp6vwn_version.h"
void dt_splash_build(void) {
  const dt_color_t bg=DT_RGB(17,32,49), blue=DT_RGB(145,198,236), white=DT_RGB(248,250,252);
  dt_gfx_begin(bg);
  dt_text(160,139,&dt_font_title,blue,DT_CENTER,SP6VWN_FW_NAME);
  dt_text(160,186,&dt_font_title,white,DT_CENTER,"SP6VWN");
  dt_text(160,240,&dt_font_body,white,DT_CENTER,"Vector Network Analyzer Firmware");
  dt_text(160,278,&dt_font_big,blue,DT_CENTER,SP6VWN_FW_VERSION);
  dt_text(160,316,&dt_font_bodyb,blue,DT_CENTER,"PUBLIC BETA");
  dt_text(160,346,&dt_font_body,white,DT_CENTER,"DeepVNA 101 HW3.2");
  dt_text(160,493,&dt_font_body,blue,DT_CENTER,"Starting...");
}
#endif
static unsigned build_smith(const dt_model_t *m) {
  unsigned outside=0;
  // Grid: outer circle, R = 0.5, 1, 2 circles, X = +-0.5, 1, 2 arcs, real axis
#ifdef DT_DEEPVNA
  const dt_color_t grid = T == &dt_themes[DT_DAY_THEME] ? DT_RGB(184,184,184) : DT_RGB(80,80,80);
  const dt_color_t rim = T == &dt_themes[DT_DAY_THEME] ? DT_RGB(136,136,136) : DT_RGB(120,120,120);
  const dt_color_t two = DT_RGB(32,152,80);
#else
  const dt_color_t grid = T->rule, rim = T->border, two = T->two_line;
#endif
  smith_grid(grid,rim SM_SPLASH_FALSE);
  // 2:1 SWR circle
  smith_circle(0, 0, 1.0f / 3, 48, two SM_SPLASH_FALSE);
  dt_text(smith_px(0.33f) + 3, SM_CY - 15, &dt_font_small, two, DT_LEFT, "2:1");
  dt_text(SM_CX - SM_R + 2, SM_CY + 3, &dt_font_small, T->muted, DT_LEFT, "short");
  dt_text(SM_CX + SM_R - 2, SM_CY + 3, &dt_font_small, T->muted, DT_RIGHT, "open");
  // Trace and marker
  if (m->chart_n >= 2) {
#ifdef SP6VWN_INT3B
    for(int i=0;i<m->chart_n;i++){float a,b;chart_values(m,i,&a,&b);bool ok=smith_valid(a,b);outside|=!isfinite(a)||!isfinite(b)?2u:!ok?1u:0u;dt_pts[2*i]=ok?smith_px(a):0;dt_pts[2*i+1]=ok?smith_py(b):DT_PLOT_GAP;}
    dt_polyline_clipped(dt_pts,m->chart_n,trace_width(m,2),T->trace_color,SM_CX-SM_R-1,SM_CY-SM_R-1,SM_CX+SM_R+1,SM_CY+SM_R+1);
    smith_last_n=m->chart_n;
    float a,b;chart_values(m,m->mk,&a,&b);
    if(!smith_valid(a,b))return outside;
    int mx=smith_px(a),my=smith_py(b);
#else
    for (int i = 0; i < m->chart_n; i++) { dt_pts[2 * i] = smith_px(m->ca[i]); dt_pts[2 * i + 1] = smith_py(m->cb[i]); }
    dt_polyline(dt_pts, m->chart_n, trace_width(m,2), T->trace_color);
    int mx = smith_px(m->ca[m->mk]), my = smith_py(m->cb[m->mk]);
#endif
    dt_rect(mx - 4, my - 4, 9, 9, T->strong);
    dt_rect(mx - 2, my - 2, 5, 5, T->bg);
  }
  return outside;
}

static int chart_x(const dt_model_t *m, int i) {
  return DT_CHART_PX + (m->chart_n > 1 ? i * (DT_CHART_PW - 1) / (m->chart_n - 1) : 0);
}

// Frame, band shading, band edges and frequency labels shared by SWR and R/X
static void chart_frame(const dt_model_t *m) {
  int x0 = DT_CHART_PX, y0 = DT_CHART_PY, w = DT_CHART_PW, h = DT_CHART_PH;
#ifdef DT_DEEPVNA
  shade_bands(m,m->f0,m->f1,x0,y0,w,h);
#else
  if (m->band_hi > m->band_lo) {
    int bx0 = graph_x(m, m->band_lo) - G_X + x0, bx1 = graph_x(m, m->band_hi) - G_X + x0;
    dt_rect(bx0, y0, bx1 - bx0, h, T->band_fill);
    dt_vline(bx0, y0, h, 1, T->accent);
    dt_vline(bx1, y0, h, 1, T->accent);
    if (m->band) dt_text(bx0 + 4, y0 + 3, &dt_font_small, T->accent_text, DT_LEFT, m->band);
  }
#endif
  dt_frame(x0, y0, w, h, 1, T->border);
  char b[16];
  dt_fmt_fixed(b, m->f0 / 1e6f, 3); dt_text(x0, y0 + h + 4, &dt_font_small, T->muted, DT_LEFT, dt_strdup(b));
  dt_text(DT_W / 2, y0 + h + 4, &dt_font_small, T->muted, DT_CENTER, "MHz");
  dt_fmt_fixed(b, m->f1 / 1e6f, 3); dt_text(x0 + w, y0 + h + 4, &dt_font_small, T->muted, DT_RIGHT, dt_strdup(b));
}

static void chart_marker(const dt_model_t *m) {
  if (m->chart_n < 2) return;
  dt_vline(chart_x(m, m->mk), DT_CHART_PY, DT_CHART_PH, 1, T->strong);
}

static int swr_chart_y(float v, float top) {
  if (!(v < top)) v = top;                            // also catches NaN
  if (v < 1) v = 1;
  return DT_CHART_PY + DT_CHART_PH - 1 - (int)((v - 1) * (DT_CHART_PH - 1) / (top - 1));
}

static int rx_chart_y(float v, float s) {
  if (!(v < s)) v = s;
  if (v < -s) v = -s;
  return DT_CHART_PY + DT_CHART_PH / 2 - (int)(v * (DT_CHART_PH / 2 - 1) / s);
}

static unsigned build_swr_chart(const dt_model_t *m) {
  unsigned outside=0;
  chart_frame(m);
  float top = 2;                                      // scale 1..top
  for(int i=0;i<m->chart_n;i++){
#ifdef SP6VWN_INT3B
   float a=chart_a(m,i);
#else
   float a=m->ca[i];
#endif
   if(a>top)top=a;
  }
  top = top <= 2 ? 2 : top <= 3 ? 3 : top <= 5 ? 5 : 10;
  int y0 = DT_CHART_PY;
  #define SY(v) swr_chart_y(v, top)
  for (int g = 2; g < top; g += top > 5 ? 2 : 1) {
    if (g != 2) dt_hline(DT_CHART_PX, SY(g), DT_CHART_PW, 1, T->rule);
    char b[4] = {(char)('0' + g), 0};
    dt_text(DT_CHART_PX + 4, SY(g) - 13, &dt_font_small, T->muted, DT_LEFT, dt_strdup(b));
  }
  dt_hdash(DT_CHART_PX, SY(2), DT_CHART_PW, 1, 4, 3, T->two_line);
#if DT_SMALL
  // 2.8": the marker card ends right above the frame. With the scale topping out
  // at 2 the label would sit on it: put it inside, top right (the band name is top left)
  if (top <= 2) dt_text(DT_CHART_PX + DT_CHART_PW - 4, y0 + 3, &dt_font_small, T->two_line, DT_RIGHT, "2:1");
  else {
#endif
  dt_text(DT_CHART_PX + 4, SY(2) - 13, &dt_font_small, T->two_line, DT_LEFT, "2:1");
  char b[6]; dt_fmt_uint(b, (uint32_t)top);
  dt_text(DT_CHART_PX + 4, y0 + 3, &dt_font_small, T->muted, DT_LEFT, dt_strdup(b));
#if DT_SMALL
  }
#endif
  if (m->chart_n >= 2) {
#ifdef SP6VWN_INT3B
    for(int i=0;i<m->chart_n;i++){float a=chart_a(m,i);outside|=isnan(a)||a<1.f?2u:a>top?1u:0u;dt_pts[2*i]=chart_x(m,i);dt_pts[2*i+1]=plot_swr_y(a,DT_CHART_PY,DT_CHART_PY+DT_CHART_PH-1,top);}
    dt_polyline_clipped(dt_pts,m->chart_n,trace_width(m,2),T->trace_color,DT_CHART_PX,DT_CHART_PY,DT_CHART_PX+DT_CHART_PW-1,DT_CHART_PY+DT_CHART_PH-1);
#else
    for (int i = 0; i < m->chart_n; i++) { dt_pts[2 * i] = chart_x(m, i); dt_pts[2 * i + 1] = SY(m->ca[i]); }
    dt_polyline(dt_pts, m->chart_n, trace_width(m,2), T->trace_color);
#endif
  }
  #undef SY
  chart_marker(m);
  return outside;
}

static unsigned build_rx_chart(const dt_model_t *m) {
  unsigned outside=0;
  chart_frame(m);
  float mx = 10;
  for (int i = 0; i < m->chart_n; i++) {
#ifdef SP6VWN_INT3B
    float a,c;chart_values(m,i,&a,&c);a=fabsf(a);c=fabsf(c);
#else
    float a = m->ca[i] < 0 ? -m->ca[i] : m->ca[i], c = m->cb[i] < 0 ? -m->cb[i] : m->cb[i];
#endif
    if (a > mx) mx = a;
    if (c > mx) mx = c;
  }
  static const uint16_t scales[] = {25, 50, 100, 200, 500, 1000, 2000, 5000};
  float s = 5000;
  for (unsigned i = 0; i < sizeof scales / sizeof scales[0]; i++) if (mx <= scales[i]) { s = scales[i]; break; }
  int y0 = DT_CHART_PY, h = DT_CHART_PH, mid = y0 + h / 2;
  #define RY(v) rx_chart_y(v, s)
  dt_hline(DT_CHART_PX, mid, DT_CHART_PW, 1, T->border);
  dt_hline(DT_CHART_PX, RY(s / 2), DT_CHART_PW, 1, T->rule);
  dt_hline(DT_CHART_PX, RY(-s / 2), DT_CHART_PW, 1, T->rule);
  char b[12], *p = b;
  *p++ = '+'; p = dt_fmt_uint(p, (uint32_t)s); cat(p, " " OHM);
  dt_text(DT_CHART_PX + DT_CHART_PW - 4, y0 + 3, &dt_font_small, T->muted, DT_RIGHT, dt_strdup(b));
  b[0] = '-'; dt_text(DT_CHART_PX + DT_CHART_PW - 4, y0 + h - 16, &dt_font_small, T->muted, DT_RIGHT, dt_strdup(b));
  dt_text(DT_CHART_PX + DT_CHART_PW - 4, mid - 14, &dt_font_small, T->muted, DT_RIGHT, "0");
  // Legend
  int ly = y0 + h - 16;                               // legend, bottom left
#ifdef DT_DEEPVNA
  dt_trace_sample(DT_CHART_PX + 6, ly + 7, 14, -trace_width(m,2), T->trace_color);
#else
  dt_rect(DT_CHART_PX + 6, ly + 6, 14, 3, T->trace_color);
#endif
  dt_text(DT_CHART_PX + 24, ly, &dt_font_small, T->trace_color, DT_LEFT, "R");
#ifdef DT_DEEPVNA
  dt_trace_sample(DT_CHART_PX + 42, ly + 7, 14, -trace_width(m,2), T->text);
#else
  dt_rect(DT_CHART_PX + 42, ly + 6, 14, 3, T->text);
#endif
  dt_text(DT_CHART_PX + 60, ly, &dt_font_small, T->text, DT_LEFT, "X");
  if (m->chart_n >= 2) {
#ifdef SP6VWN_INT3B
    for(int ch=1;ch>=0;ch--){for(int i=0;i<m->chart_n;i++){float a,b;chart_values(m,i,&a,&b);float value=ch?b:a;outside|=isnan(value)?2u:fabsf(value)>s?1u:0u;dt_pts[2*i]=chart_x(m,i);dt_pts[2*i+1]=dt_plot_y((dt_plot_scale){-s,s,4},value,DT_CHART_PY,DT_CHART_PY+DT_CHART_PH-1);}
      dt_polyline_clipped(dt_pts,m->chart_n,trace_width(m,2),ch?T->text:T->trace_color,DT_CHART_PX,DT_CHART_PY,DT_CHART_PX+DT_CHART_PW-1,DT_CHART_PY+DT_CHART_PH-1);}
#else
    for (int i = 0; i < m->chart_n; i++) { dt_pts[2 * i] = chart_x(m, i); dt_pts[2 * i + 1] = RY(m->cb[i]); }
    dt_polyline(dt_pts, m->chart_n, trace_width(m,2), T->text);
    for (int i = 0; i < m->chart_n; i++) { dt_pts[2 * i] = chart_x(m, i); dt_pts[2 * i + 1] = RY(m->ca[i]); }
    dt_polyline(dt_pts, m->chart_n, trace_width(m,2), T->trace_color);
#endif
  }
  #undef RY
  chart_marker(m);
  return outside;
}

int dt_chart_hit(const dt_model_t *m, int x, int y) {
#ifdef DT_DEEPVNA
  if (m->chart_n < 2) return -1;
  if (m->chart == DT_CHART_SMITH) {
    if (x < SM_BOX_X || x >= SM_BOX_X + SM_BOX_W || y < SM_BOX_Y || y >= SM_BOX_Y + SM_BOX_H) return -1;
  } else if (y < DT_CHART_Y || y >= DT_CHART_Y + DT_CHART_H) return -1;
#else
  if (m->chart_n < 2 || y < DT_CHART_Y || y >= DT_CHART_Y + DT_CHART_H) return -1;
#endif
  if (m->chart != DT_CHART_SMITH) {
    if (x < DT_CHART_PX || x >= DT_CHART_PX + DT_CHART_PW) return -1;
    return ((x - DT_CHART_PX) * (m->chart_n - 1)+(DT_CHART_PW-1)/2) / (DT_CHART_PW - 1);
  }
  int best = -1; int32_t bd = 30 * 30;                // within 30 px of the trace
  for (int i = 0; i < m->chart_n; i++) {
#ifdef SP6VWN_INT3B
    float a,b;chart_values(m,i,&a,&b);if(!smith_valid(a,b))continue;
    int32_t dx=smith_px(a)-x,dy=smith_py(b)-y,d=dx*dx+dy*dy;
#else
    int32_t dx = smith_px(m->ca[i]) - x, dy = smith_py(m->cb[i]) - y, d = dx * dx + dy * dy;
#endif
    if (d < bd) { bd = d; best = i; }
  }
  return best;
}

#ifdef SP6VWN_INT3B
/* During input after a cut/new sweep, hit-test last displayed geometry only. */
int dt_smith_hit_last(const dt_model_t*m,int x,int y){
 if(m->chart!=DT_CHART_SMITH||smith_last_n<2||smith_last_n!=m->chart_n||x<SM_BOX_X||x>=SM_BOX_X+SM_BOX_W||y<SM_BOX_Y||y>=SM_BOX_Y+SM_BOX_H)return -1;
 int best=-1,bd=30*30;
 for(int i=0;i<smith_last_n;i++){if(dt_pts[2*i+1]==DT_PLOT_GAP)continue;int dx=dt_pts[2*i]-x,dy=dt_pts[2*i+1]-y,d=dx*dx+dy*dy;if(d<bd){bd=d;best=i;}}
 return best;
}
#endif
static void build_chart(const dt_model_t *m) {
  char b1[32], b2[32];
  // Marker readout
#if DT_SMALL
  // 2.8": the card ends where the chart starts (it ran 16 px into it)
  int y = DT_STATUS_H, h = DT_CHART_Y - DT_STATUS_H, ty = 18, zy = 54;
#else
  int y = DT_STATUS_H, h = 90, ty = 22, zy = 62;
#endif
  highlight(y, h, T->accent);
  bool ok = m->chart_n >= 2;
  dt_text(18, y + 6, &dt_font_small, T->muted, DT_LEFT, "MARKER");
  if (ok) {
#ifdef DT_DEEPVNA
    dt_exact_freq(b1,m->mk_f);char *p;
#else
    char *p = dt_fmt_fixed(b1, m->mk_f / 1e6f, m->mk_f < 100000000U ? (DT_SMALL ? 3 : 4) : 3);
    cat(p, " MHz");
#endif
    dt_text(18, y + ty, &dt_font_title, T->strong, DT_LEFT, dt_strdup(b1));
    if (isnan(m->swr)) strcpy(b2,"--"); else if (m->swr < 9.995f) dt_fmt_fixed(b2, m->swr, 2); else strcpy(b2, "HI");
    dt_text(DT_W - 14, y + (DT_SMALL ? ty + 6 : 22), DT_SMALL ? &dt_font_big : &dt_font_title,
#ifdef DT_DEEPVNA
            ui_swr(m->swr,m->cal != 1),
#else
            m->swr <= 1.5f ? UI_GOOD : m->swr <= 2 ? T->text : UI_WARN,
#endif
            DT_RIGHT, dt_strdup(b2));
    dt_text(DT_W - 14, y + 6, &dt_font_small, T->muted, DT_RIGHT, "SWR");
    p = cat(b1, "Z ");
    p = dt_fmt_fixed(p, m->r, 1);
    p = cat(p, m->x < 0 ? " " MINUS " j" : " + j");
    p = dt_fmt_fixed(p, m->x < 0 ? -m->x : m->x, 1);
    cat(p, " " OHM);
    dt_text(18, y + zy, &dt_font_body, !isfinite(m->r)||!isfinite(m->x)||m->r<0?UI_WARN:T->text, DT_LEFT, dt_strdup(b1));
#if DT_SMALL
    // 2.8": no free line under the chart, so the warning takes the return loss's place
    if (!m->cal) dt_text(DT_W - 14, y + zy, &dt_font_body, UI_WARN, DT_RIGHT, "NO CAL");
    else
#endif
#ifdef DT_DEEPVNA
    float rl=dt_rl_from_swr(m->swr);
    if (isfinite(rl)) {
      p=cat(b2,"RL ");p=dt_fmt_fixed(p,rl,1);cat(p," dB");
#else
    if (m->swr > 1.0005f && m->swr < 99) {             // return loss from SWR
      float g = (m->swr - 1) / (m->swr + 1);
      p = cat(b2, "RL "); p = dt_fmt_fixed(p, -20.0f * log10f(g), 1); cat(p, " dB");
#endif
      if(18+dt_text_width(&dt_font_body,b1)+8<=DT_W-14-dt_text_width(&dt_font_body,b2))dt_text(DT_W - 14, y + zy, &dt_font_body, T->muted, DT_RIGHT, dt_strdup(b2));
    }
  } else
    dt_text(18, y + 30, &dt_font_body, T->para, DT_LEFT, "Sweeping...");
  unsigned outside;
  switch (m->chart) {
    case DT_CHART_SMITH: outside=build_smith(m); break;
    case DT_CHART_RX:    outside=build_rx_chart(m); break;
    default:             outside=build_swr_chart(m); break;
  }
#if !DT_SMALL          // 2.8": the axis labels sit on this line (NO CAL is in the marker card)
  if (m->note||outside)
    dt_text(DT_W / 2, DT_KEYS_Y - 16, &dt_font_small, outside?UI_WARN:T->muted, DT_CENTER, outside==3?"OFF SCALE / INVALID DATA":outside==2?"INVALID DATA":outside==1?"OFF SCALE":m->note);
#endif
  soft_keys(m);
}


//------------------------------------------------------------------------------
// Cable Check
//------------------------------------------------------------------------------
static char *fmt_len(char *p, float m, bool feet) {
  float v = feet ? m * 3.28084f : m;
  p = dt_fmt_fixed(p, v, v < 10 ? 2 : 1);
  return cat(p, feet ? " ft" : " m");
}

// Box of every coax type, sitting just above the keys. Same geometry as dt_coax_hit.
static int coax_box(const dt_model_t *m, int *head, int *row_h, int *bx, int *bw) {
  int n = m->coax_n < 1 ? 1 : m->coax_n;
  int head_h = 28, gap = 6;
  int top_min = DT_CABLE_COAX_Y + 4;             // keep the length card clear of the box
  int room = DT_KEYS_Y - gap - top_min;
  int rh = (room - head_h) / n;
  if (rh > 36) rh = 36;
  if (rh < 22) rh = 22;
  int top = DT_KEYS_Y - gap - (head_h + rh * n);
  if (top < top_min) top = top_min;
  *head = head_h; *row_h = rh; *bx = 8; *bw = DT_W - 16;
  return top;
}

static void build_coax_sheet(const dt_model_t *m) {
  int head, rh, x, w;
  int top = coax_box(m, &head, &rh, &x, &w);
  int n = m->coax_n;
  int box_h = head + rh * n;
  dt_rect(x, top, w, box_h, T->panel);
  dt_rect(x, top, w, 3, T->accent);              // lip: the box is pushed up off the keys
  dt_frame(x, top, w, box_h, 1, T->border);
  dt_text(x + 14, top + (head - dt_font_bodyb.height) / 2, &dt_font_bodyb, T->accent_text, DT_LEFT, "COAX TYPE");
  dt_text(x + w - 14, top + (head - dt_font_small.height) / 2, &dt_font_small, T->muted, DT_RIGHT, "VF");
  dt_hline(x + 1, top + head - 1, w - 2, 1, T->rule);
  const dt_font_t *nf = rh >= dt_font_big.height + 2 ? &dt_font_big : &dt_font_bodyb;
  int y = top + head;
  for (int i = 0; i < n; i++, y += rh) {
    bool sel = (i == m->coax_sel);
    int rh_draw = (i + 1 == n) ? rh - 1 : rh;    // leave the box's bottom edge
    if (sel) {
      dt_rect(x + 1, y, w - 2, rh_draw, T->bg);
      dt_rect(x + 1, y, 5, rh_draw, T->accent);
    } else if (i + 1 < n)
      dt_hline(x + 14, y + rh - 1, w - 28, 1, T->rule);
    dt_text(x + 16, y + (rh - nf->height) / 2, nf, sel ? T->accent_text : T->text, DT_LEFT, m->coax_name[i]);
    char b[8];
    dt_fmt_fixed(b, m->coax_vf[i], 2);
    dt_text(x + w - 14, y + (rh - dt_font_body.height) / 2, &dt_font_body, sel ? T->accent_text : T->muted, DT_RIGHT, dt_strdup(b));
  }
}

int dt_coax_hit(const dt_model_t *m, int x, int y) {
  if (!m->coax_open || m->coax_n < 1) return -2;
  int head, rh, bx, bw;
  int top = coax_box(m, &head, &rh, &bx, &bw);
  int bot = top + head + rh * m->coax_n;
  if (x < bx || x >= bx + bw || y < top || y >= bot) return -2;
  if (y < top + head) return -1;
  int i = (y - top - head) / rh;
  return i < m->coax_n ? i : -1;
}

#ifdef DT_DEEPVNA
#define DT_KP_COL(x) (((x+1)*3-1)/DT_W)
#else
#define DT_KP_COL(x) ((x)*3/DT_W)
#endif
// 1 2 3 / 4 5 6 / 7 8 9 / backspace 0 OK. The "0." in the box cannot be edited.
int dt_vf_key_at(int x, int y) {
  if (y < DT_KP_Y || y >= DT_KP_Y + 4 * DT_KP_ROW_H || x < 0 || x >= DT_W) return -1;
  return (y - DT_KP_Y) / DT_KP_ROW_H * 3 + DT_KP_COL(x);
}

static void build_vf(const dt_model_t *m) {
  int y = DT_STATUS_H + 8, h = DT_KP_Y - y - 10;
  highlight(y, h, T->accent);
  const dt_font_t *f = &dt_font_title;
  char pfx[] = "0.";
  char dig[2] = {0, 0};
  int dw = dt_text_width(f, "0");
  int x = (DT_W - (dt_text_width(f, pfx) + dw + dw)) / 2;
  int ty = y + 10;
  dt_text(x, ty, f, T->muted, DT_LEFT, dt_strdup(pfx));
  x += dt_text_width(f, pfx);
  for (int i = 0; i < 2; i++) {                 // empty slots are lines: this font has no underscore
    if (m->vf_n > i) {
      dig[0] = (char)('0' + (i ? m->vf_d1 : m->vf_d0));
      dt_text(x, ty, f, T->strong, DT_LEFT, dt_strdup(dig));
    } else
      dt_rect(x + 2, ty + f->ascent - 4, dw - 4, 3, T->muted);
    x += dw;
  }
  dt_text(18, y + h - 22, &dt_font_small, m->vf_err ? UI_WARN : T->muted, DT_LEFT,
          m->vf_err == 2 ? "0.30 or more: check the coax's spec" : m->vf_err ? "Enter both digits" : "The 0. stays. Type two digits, then OK.");
  static const char *lbl[12] = {"1","2","3","4","5","6","7","8","9","<","0","OK"};
  for (int i = 0; i < 12; i++) {
    int c = i % 3, r = i / 3;
    int kx = c * DT_W / 3, kw = (c + 1) * DT_W / 3 - kx, ky = DT_KP_Y + r * DT_KP_ROW_H;
    bool sel = (i == m->vf_key);
    if (sel) dt_rect(kx + 3, ky + 3, kw - 6, DT_KP_ROW_H - 6, T->accent);
    else dt_frame(kx + 3, ky + 3, kw - 6, DT_KP_ROW_H - 6, 1, T->border);
    if (lbl[i][0] == '<') {
      int cx = kx + kw / 2, cy = ky + DT_KP_ROW_H / 2;
      dt_color_t ac = sel ? T->on_accent : T->accent_text;
      int16_t p[6] = {(int16_t)(cx - 14), (int16_t)cy, (int16_t)(cx + 2), (int16_t)(cy - 12), (int16_t)(cx + 2), (int16_t)(cy + 12)};
      dt_poly(p, 3, ac);
      dt_rect(cx + 2, cy - 5, 14, 10, ac);
    } else
      dt_text(kx + kw / 2, ky + (DT_KP_ROW_H - dt_font_title.height) / 2, &dt_font_title,
              sel ? T->on_accent : T->text, DT_CENTER, lbl[i]);
  }
  soft_keys(m);
}

static void build_cable(const dt_model_t *m) {
  if (m->vf_edit) { build_vf(m); return; }
  char b1[32], b2[24];
  int y = DT_STATUS_H, h = DT_CABLE_LEN_H;
  bool ok = (m->cab_flags & 0x01) && !(m->cab_flags & 0x04) && !m->cab_busy;   // valid, not loaded
  bool alias = m->cab_flags & 0x08, shorted = m->cab_flags & 0x02;
  highlight(y, h, T->accent);
#if DT_SMALL
  const char *lab = shorted ? "DISTANCE" : "LENGTH";
  dt_text(18, y + 8, &dt_font_small, T->muted, DT_LEFT, lab);
#else
  dt_text(18, y + 8, &dt_font_small, T->muted, DT_LEFT, shorted ? "DISTANCE TO SHORT" : "LENGTH");
#endif
  if (m->cab_busy) dt_text(18, y + 34, &dt_font_big, T->accent_text, DT_LEFT, "Measuring...");
  else if (ok && !alias) {
    float v = m->cab_feet ? m->cab_len * 3.28084f : m->cab_len;
#if DT_SMALL
    // 2.8": the number gets the whole width. The verdict moves up beside the
    // label and the other unit follows the label ("212.4" ft ran into both)
    dt_fmt_fixed(b1, v, v < 10 ? 2 : v < 1000 ? 1 : 0);
    int w = dt_text_width(&dt_font_huge, b1);
    dt_text(14, y + 22, &dt_font_huge, T->strong, DT_LEFT, dt_strdup(b1));
    dt_text(14 + w + 6, y + 62, &dt_font_big, T->text, DT_LEFT, m->cab_feet ? "ft" : "m");
    fmt_len(b2, m->cab_len, !m->cab_feet);
    dt_text(18 + dt_text_width(&dt_font_small, lab) + 8, y + 8, &dt_font_small, T->text, DT_LEFT, dt_strdup(b2));
    dt_text(DT_W - 14, y + 3, &dt_font_big, shorted ? UI_ERROR : UI_GOOD, DT_RIGHT, shorted ? "SHORT" : "OPEN END");
#elif defined(DT_DEEPVNA)
    // Dedicated footer: the termination verdict and secondary unit never share
    // the primary reading's vertical area. Keep the large number when it fits.
    dt_fmt_fixed(b1, v, v < 10 ? 2 : 1);
    const char *unit = m->cab_feet ? "ft" : "m";
    const dt_font_t *nf = &dt_font_huge;
    if (14 + dt_text_width(nf, b1) + 6 + dt_text_width(&dt_font_big, unit) > DT_W - 14)
      nf = &dt_font_title;
    int w = dt_text_width(nf, b1);
    dt_text(14, y + (nf == &dt_font_huge ? 22 : 42), nf, T->strong, DT_LEFT, dt_strdup(b1));
    dt_text(14 + w + 6, y + (nf == &dt_font_huge ? 62 : 50), &dt_font_big, T->text, DT_LEFT, unit);
    fmt_len(b2, m->cab_len, !m->cab_feet);
    dt_text(18, y + 98, &dt_font_big, shorted ? UI_ERROR : UI_GOOD, DT_LEFT, shorted ? "SHORT END" : "OPEN END");
    dt_text(DT_W - 14, y + 102, &dt_font_body, T->muted, DT_RIGHT, dt_strdup(b2));
#else
    dt_fmt_fixed(b1, v, v < 10 ? 2 : 1);
    int w = dt_text_width(&dt_font_huge, b1);
    dt_text(14, y + 22, &dt_font_huge, T->strong, DT_LEFT, dt_strdup(b1));
    dt_text(14 + w + 6, y + 62, &dt_font_big, T->text, DT_LEFT, m->cab_feet ? "ft" : "m");
    fmt_len(b2, m->cab_len, !m->cab_feet);
    dt_text(DT_W - 14, y + 66, &dt_font_body, T->muted, DT_RIGHT, dt_strdup(b2));
    dt_text(DT_W - 14, y + 26, &dt_font_big, shorted ? UI_ERROR : UI_GOOD, DT_RIGHT, shorted ? "SHORT" : "OPEN END");
#endif
  } else
#ifdef DT_DEEPVNA
    dt_text(18, y + 40, &dt_font_big, m->cab_nocal==2 ? UI_ERROR : m->cab_flags ? UI_WARN : T->muted, DT_LEFT, m->cab_nocal==2 ? "RF ERROR" : m->cab_flags ? (alias ? "Too long" : "Far end loaded") : "-");
#else
    dt_text(18, y + 40, &dt_font_big, T->muted, DT_LEFT, m->cab_flags ? (alias ? "Too long" : "Far end loaded") : "-");
#endif
  y += h;
  if (m->coax_open) { build_coax_sheet(m); soft_keys(m); return; }
  int rh = DT_CHECK_ROW_H;
  char *p = cat(b1, m->cab_coax); p = cat(p, "  VF "); dt_fmt_fixed(p, m->cab_vf, 2);
  row(y, rh, "COAX", dt_strdup(b1), T->accent_text); y += rh;
  row(y, rh, "FAR END", !ok ? "-" : shorted ? "short: a fault?" : "open", shorted ? UI_ERROR : T->text); y += rh;
  // Loss on the band in use, then the other side (146 MHz for an HF band, 28 MHz
  // for a VHF/UHF one); TABLE lists every band
  bool loss_ok = m->cab_flags && !(m->cab_flags & 0x04);
  bool want_hf = true, want_vhf = true;
  if (m->cab_band) {
    p = cat(b2, ui_tr("LOSS ON ")); cat(p, m->cab_band);
    p = dt_fmt_fixed(b1, m->cab_loss_band, 2); cat(p, " dB");
    row(y, rh, dt_strdup(b2), loss_ok ? dt_strdup(b1) : "-", T->accent_text); y += rh;
    if (m->cab_band_hf) want_hf = false; else want_vhf = false;
  }
  if (want_hf) {
    if (m->cab_loss_hf >= 0) { p = dt_fmt_fixed(b1, m->cab_loss_hf, 2); cat(p, " dB"); }
    row(y, rh, "LOSS AT 28 MHz", m->cab_loss_hf >= 0 && loss_ok ? dt_strdup(b1) : "-", T->text); y += rh;
  }
  if (want_vhf) {
    if (m->cab_loss_vhf >= 0) { p = dt_fmt_fixed(b1, m->cab_loss_vhf, 2); cat(p, " dB"); }
    row(y, rh, "LOSS AT 146 MHz", m->cab_loss_vhf >= 0 && loss_ok ? dt_strdup(b1) : "-", T->text); y += rh;
  }
  y += 12;
  const char *msg =
#if DT_SMALL
      // 2.8": two lines fit above the keys; wrap() drops the rest
#ifdef DT_DEEPVNA
      m->cab_nocal == 2 ? "RF ERROR: measure again." :
#endif
      m->cab_nocal ? "Calibrate first: Calibrate > HF all bands." :
      (m->cab_flags & 0x04) ? "The far end is loaded: disconnect the antenna or load and measure again." :
      alias ? "Too long for this sweep. Check very long runs in sections." :
      !m->cab_flags ? "Cable on PORT 1, far end open. Pick COAX, then press MEASURE." :
      shorted ? "Reads as a short. If the far end is open, look for a fault at this distance." :
      "Loss is one way, through the whole cable.";
#else
#ifdef DT_DEEPVNA
      m->cab_nocal == 2 ? "RF ERROR: measurement failed. Try again." :
#endif
      m->cab_nocal ? "Needs a calibration first: Calibrate > HF all bands (and VHF/UHF for short cables and 146 MHz loss)." :
      (m->cab_flags & 0x04) ? "Most of the signal is soaked up at the far end: an antenna or load is still connected. Disconnect it and measure again." :
      alias ? "Longer than this sweep can follow. Try again: very long runs may need to be checked in sections." :
      !m->cab_flags ? "Connect the cable to PORT 1 and leave the far end open (nothing on it). Press COAX, tap a cable or press CUSTOM, then press MEASURE." :
      shorted ? "The far end reads as a short. If it should be open, there is a short (or crushed spot) at this distance." :
      "Length uses the coax type's velocity factor. Loss is one way, through the whole cable. TABLE: loss on every band.";
#endif
  wrap(18, y, DT_W - 36, DT_SMALL ? &dt_font_small : &dt_font_body,
#ifdef DT_DEEPVNA
       m->cab_nocal==2 ? UI_ERROR : T->para,
#else
       T->para,
#endif
       msg, DT_SMALL ? 15 : 18);
  soft_keys(m);
}


//------------------------------------------------------------------------------
// Help: paragraphs of m->note, split at '\n'
//------------------------------------------------------------------------------
uint8_t dt_help_clipped;     // the last help page lost text: a paragraph too long for the buffer, or more than a page

#if DT_SMALL
// 2.8": the help comes in pages (m->sel is the page). A paragraph is never split across
// two pages, and a heading stays with the paragraph under it.
#define HELP_Y0   (DT_STATUS_H + 14)
#define HELP_YMAX (DT_KEYS_Y - 2)                 // as wrap(): no line runs into the keys
static char help_para[200];                       // static: the UI thread stack is small

// Next paragraph of *ps into help_para; returns the height it takes, 0 at the end
static int help_next(const char **ps) {
  const char *s = *ps;
  if (!*s) return 0;
  int n = 0;
  while (s[n] && s[n] != '\n' && n < (int)sizeof help_para - 1) n++;
  if (s[n] && s[n] != '\n') {                     // longer than the buffer: stop at a space, never inside a word
    dt_help_clipped = 1;
    int k = n;
    while (k > 0 && s[k] != ' ') k--;
    if (k > 0) n = k;
  }
  memcpy(help_para, s, n); help_para[n] = 0;
  s += n;
  while (*s == ' ') s++;
  if (*s == '\n') s++;
  *ps = s;
  return help_para[0] == '#' ? 22 : wrap_lines(DT_W - 36, &dt_font_body, help_para) * 18 + 10;
}

// Lays the text out in pages and draws page `page` (none if -1); returns the number of pages
static int help_walk(const char *s, int page) {
  int pg = 0, y = HELP_Y0;
  for (;;) {
    const char *p0 = s;
    int h = help_next(&s);
    if (!h) break;
    int need = h - 10;                            // the last line's bottom, without the gap after it
    if (help_para[0] == '#') {                    // a heading needs room for the paragraph under it too
      const char *t = s;
      int hn = help_next(&t);
      need = 22 + (hn ? hn - 10 : 0);
      help_next(&p0);                             // the heading back into the buffer
    }
    if (y > HELP_Y0 && y + need > HELP_YMAX) { pg++; y = HELP_Y0; }
    if (pg == page) {
      if (help_para[0] == '#') dt_text(18, y, &dt_font_bodyb, T->accent_text, DT_LEFT, dt_strdup(help_para + 1));
      else wrap(18, y, DT_W - 36, &dt_font_body, T->para, dt_strdup(help_para), 18);
    }
    y += h;
  }
  return pg + 1;
}

int dt_help_pages(const char *note) { return help_walk(note ? note : "", -1); }

static void build_help(const dt_model_t *m) {
  dt_help_clipped = 0;
  help_walk(m->note ? m->note : "", m->sel);
  soft_keys(m);
}
#else
static void build_help(const dt_model_t *m) {
  int y = DT_STATUS_H + 14;
  const char *s = m->note ? m->note : "";
  static char para[200];                            // static: the UI thread stack is small
  dt_help_clipped = 0;
  while (*s && y < DT_KEYS_Y - 20) {
    int n = 0;
    while (s[n] && s[n] != '\n' && n < (int)sizeof para - 1) n++;
    if (s[n] && s[n] != '\n') {                       // longer than the buffer: stop at a space, never inside a word
      dt_help_clipped = 1;
      int k = n;
      while (k > 0 && s[k] != ' ') k--;
      if (k > 0) n = k;
    }
    memcpy(para, s, n); para[n] = 0;
    bool head = para[0] == '#';                       // "#TITLE" lines are headings
    if (head) dt_text(18, y, &dt_font_bodyb, T->accent_text, DT_LEFT, dt_strdup(para + 1)), y += 22;
    else y += wrap(18, y, DT_W - 36, &dt_font_body, T->para, dt_strdup(para), 18) + 10;
    s += n;
    while (*s == ' ') s++;
    if (*s == '\n') s++;
  }
  if (*s || y > DT_KEYS_Y) dt_help_clipped = 1;      // text left over, or the last paragraph ran under the keys
  soft_keys(m);
}
#endif

//------------------------------------------------------------------------------
// Frequency keypad
//------------------------------------------------------------------------------
static const char dt_kp_keys[12] = {'1','2','3','4','5','6','7','8','9','.','0','<'};

char dt_kp_key_at(int x, int y) {
  if (y < DT_KP_Y || y >= DT_KP_Y + 4 * DT_KP_ROW_H || x < 0 || x >= DT_W) return 0;
  return dt_kp_keys[(y - DT_KP_Y) / DT_KP_ROW_H * 3 + DT_KP_COL(x)];
}

static void build_keypad(const dt_model_t *m) {
  // Entry box
  int y = DT_STATUS_H + 8, h = DT_KP_Y - y - 10;
  highlight(y, h, T->accent);
  const char *t = m->kp_text && *m->kp_text ? m->kp_text : NULL;
  dt_text(DT_W - 18, y + 10, &dt_font_title, t ? T->strong : T->muted, DT_RIGHT, t ? t : "0");
  if (m->kp_err) dt_text(18, y + h - 24, &dt_font_body, UI_ERROR, DT_LEFT, m->kp_err);
  else dt_text(18, y + h - 24, &dt_font_small, T->muted, DT_LEFT,
#ifdef DT_DEEPVNA
      m->kp_integer?"Enter 1 to 99 turns.":
#endif
      "Type it, then press kHz or MHz");
  // Keys
  for (int i = 0; i < 12; i++) {
    int c = i % 3, r = i / 3;
#ifdef DT_DEEPVNA
    if (m->kp_integer && dt_kp_keys[i]=='.') continue;
#endif
    int kx = c * DT_W / 3, kw = (c + 1) * DT_W / 3 - kx, ky = DT_KP_Y + r * DT_KP_ROW_H;
    dt_frame(kx + 3, ky + 3, kw - 6, DT_KP_ROW_H - 6, 1, T->border);
#ifdef DT_DEEPVNA
    if (m->nav_body == i + 1) dt_frame(kx + 4, ky + 4, kw - 8, DT_KP_ROW_H - 8, 3, T->accent);
#endif
    char s[2] = {dt_kp_keys[i], 0};
    if (s[0] == '<') {                                 // backspace: arrow pointing left
      int cx = kx + kw / 2, cy = ky + DT_KP_ROW_H / 2;
      int16_t p[6] = {cx - 14, cy, cx + 2, cy - 12, cx + 2, cy + 12};
      dt_poly(p, 3, T->accent_text);
      dt_rect(cx + 2, cy - 5, 14, 10, T->accent_text);
    } else
      dt_text(kx + kw / 2, ky + (DT_KP_ROW_H - dt_font_title.height) / 2, &dt_font_title, T->text, DT_CENTER, dt_strdup(s));
  }
}

// Coax Test: the real length (optional), then the far end open, then shorted;
// the results card shows Z0 big, with VF and delay under it
static void build_coaxt(const dt_model_t *m) {
  char b1[32];
  int y = DT_STATUS_H, h = 100;
  if (m->cx_step == 0) {
    highlight(y, h, T->accent);
    dt_text(18, y + 8, &dt_font_small, T->muted, DT_LEFT, "REAL LENGTH (OPTIONAL)");
    if (m->cx_len) {
      int w = dt_text_width(&dt_font_huge, m->cx_len);
      dt_text(14, y + 4, &dt_font_huge, T->strong, DT_LEFT, m->cx_len);
      dt_text(14 + w + 6, y + 62, &dt_font_big, T->text, DT_LEFT, m->cx_unit);
    } else dt_text(18, y + 40, &dt_font_big, T->muted, DT_LEFT, "Not given");
    y += h;
    row(y, DT_CHECK_ROW_H, "STEP", m->cx_stepv, T->accent_text); y += DT_CHECK_ROW_H + 14;
    wrap(18, y, DT_W - 36, &dt_font_body, T->para,
         "Coax Test measures a cable with its far end open, then shorted, and works out its impedance (Z0): no length or velocity factor needed.", 18);
    y += 4 * 18 + 8;
    wrap(18, y, DT_W - 36, &dt_font_body, T->para,
#ifdef DT_DEEPVNA
         "Select real length to edit it, or use - and +. This also calculates VF. Leave 0 to skip. Then select NEXT.", 18);
#else
         "Know the cable's real length? Enter it with the jog or - and +, and it works out the velocity factor (VF) too. Leave it at 0 to skip. Then press NEXT.", 18);
#endif
    soft_keys(m);
    return;
  }
  if (m->cx_step == 1 || m->cx_step == 2) {
    highlight(y, h, T->accent);
    dt_text(18, y + 8, &dt_font_small, T->muted, DT_LEFT, m->cx_step == 1 ? "STEP 1 OF 2" : "STEP 2 OF 2");
    if (m->cx_busy) dt_text(18, y + 40, &dt_font_big, T->accent_text, DT_LEFT, "Measuring...");
    else {
      dt_text(18, y + 30, &dt_font_body, T->text, DT_LEFT, m->cx_step == 1 ? "Far end of the cable:" : "Now put on the far end:");
      dt_text(18, y + 52, &dt_font_title, T->accent_text, DT_LEFT, m->cx_step == 1 ? "OPEN" : "A SHORT");
    }
    y += h + 14;
    wrap(18, y, DT_W - 36, &dt_font_body, T->para, m->cx_step == 1
         ? "Connect the cable to PORT 1 (CH0) and leave the far end open, with nothing on it. Then press MEASURE."
         : "Put a short on the far end: a shorting plug, or the centre pin tied to the shield. Then press MEASURE.", 18);
    if (m->cx_msg && !m->cx_busy) wrap(18, y + 4 * 18 + 12, DT_W - 36, &dt_font_body, UI_ERROR, m->cx_msg, 18);
    soft_keys(m);
    return;
  }
  // Results
  highlight(y, h, T->accent);
  dt_text(18, y + 8, &dt_font_small, T->muted, DT_LEFT, "IMPEDANCE (Z0)");
  if (m->cx_z0 > 0) {
    dt_fmt_fixed(b1, m->cx_z0, m->cx_z0 < 100 ? 1 : 0);
    int w = dt_text_width(&dt_font_huge, b1);
    dt_text(14, y + 4, &dt_font_huge, T->strong, DT_LEFT, dt_strdup(b1));
    dt_text(14 + w + 6, y + 62, &dt_font_big, T->text, DT_LEFT, OHM);
  } else {
    dt_text(18, y + 34, &dt_font_big, UI_ERROR, DT_LEFT, "Couldn't tell");
    dt_text(18, y + 66, &dt_font_body, T->para, DT_LEFT, "Try a longer cable, or check both ends.");
  }
  y += h;
  int rh = DT_CHECK_ROW_H;
  bool vf_odd = m->cx_vf > 0 && (m->cx_vf < 0.3f || m->cx_vf > 1.0f);
  if (m->cx_vf > 0) dt_fmt_fixed(b1, m->cx_vf, 2);
  row(y, rh, "VELOCITY FACTOR", m->cx_vf > 0 ? dt_strdup(b1) : "enter a length", m->cx_vf > 0 ? (vf_odd ? UI_WARN : T->accent_text) : T->muted); y += rh;
  if (m->cx_len) { char *p = cat(b1, m->cx_len); p = cat(p, " "); cat(p, m->cx_unit); }
  row(y, rh, "LENGTH (YOURS)", m->cx_len ? dt_strdup(b1) : "-", T->text); y += rh;
  { char *p = dt_fmt_fixed(b1, m->cx_delay * 1e9f, 1); cat(p, " ns"); }
  row(y, rh, "DELAY (ONE WAY)", dt_strdup(b1), T->text); y += rh + 12;
  wrap(18, y, DT_W - 36, DT_SMALL ? &dt_font_small : &dt_font_body, vf_odd ? UI_WARN : T->para,
       vf_odd ? (DT_SMALL ? "That VF is unlikely (real coax is 0.60 to 0.95): check the length."
                          : "That velocity factor is unlikely (real coax is about 0.60 to 0.95): check the length you entered.")
              : m->cx_vf > 0 ? (DT_SMALL ? "USE VF saves this velocity factor for Cable Check."
                                         : "Z0 comes from the open and short readings, so it needs no VF. USE VF saves this velocity factor for Cable Check.")
                             : (DT_SMALL ? "Most coax is 50 or 75 " OHM "; ladder line is higher."
                                         : "Z0 comes from the open and short readings, so it needs no VF. Most coax is 50 or 75 " OHM "; twin-lead and ladder line are higher."), DT_SMALL ? 15 : 18);
  soft_keys(m);
}

//------------------------------------------------------------------------------
#ifdef SP6VWN_INT3B
#include "dt_markers.h"
#include "dt_rf_analysis.h"
static char *marker_freq(char *p,uint32_t hz){
 uint32_t div=hz>=1000000?1000000:hz>=1000?1000:1;
 p=dt_fmt_uint(p,hz/div);uint32_t rem=hz%div;
 if(rem){*p++='.';for(uint32_t d=div/10;d&&rem;d/=10){*p++='0'+rem/d;rem%=d;}*p=0;}
 return cat(p,div==1000000?" MHz":div==1000?" kHz":" Hz");
}
static float s21_plot_value(const float z[2],bool phase){
 float db,deg;return dt_marker_values(z,&db,&deg)?(phase?deg:db):NAN;
}
#include "dt_plot_scale.h"
static bool s11_sample_cal(const uint8_t*mask,unsigned i){return (mask[i/8]&(1u<<(i%8)))!=0;}
static bool s21_trace(const float (*data)[2],unsigned n,bool phase,unsigned zv,bool zok,dt_plot_scale sc,int16_t *xy,dt_color_t color,int thick,const uint8_t*mask){
 bool clipped=false,prev=false;float last=0;
 for(unsigned i=0;i<n;i++){
   float v=zv?(zok?dt_choke_value(data[i],zv):NAN):s21_plot_value(data[i],phase);bool ok=isfinite(v);
   if(ok&&(v<sc.lo||v>sc.hi))clipped=true;
   xy[2*i]=DT_S21_GRAPH_L+(DT_S21_GRAPH_R-DT_S21_GRAPH_L)*i/(n-1);
   xy[2*i+1]=dt_plot_y(sc,v,DT_S21_GRAPH_T,DT_S21_GRAPH_B);
   if(ok&&prev&&phase&&fabsf(v-last)>180.f)xy[2*i]|=sc.lo==-180.f&&sc.hi==180.f?0x6000:0x4000;
   if(mask){if(!s11_sample_cal(mask,i))xy[2*i]=(int16_t)(xy[2*i]|0x8000u);
     if(i&&s11_sample_cal(mask,i)!=s11_sample_cal(mask,i-1))xy[2*i]|=0x4000;}

   prev=ok;last=v;
 }
 dt_polyline_clipped(xy,n,thick,color,DT_S21_GRAPH_L,DT_S21_GRAPH_T,DT_S21_GRAPH_R,DT_S21_GRAPH_B);
 return clipped;
}
/* Results use existing fonts and landscape key geometry; no extra RF buffers. */
static dt_filter_result filter_result(const dt_model_t*m){
 return dt_filter_analyze(m->s21_data,m->s21_n,m->s21_lo,m->s21_hi,m->filter_type,m->s21_trans_cal,
   dt_filter_complete(m->s21_n,m->s21_count,m->s21_drawable,m->s21_weak,m->s21_cal_error));
}
static void filter_cell(int col,int y,const char*label,const char*value){
 int x=col*DT_H/2;dt_text(x+10,y,&dt_font_small,T->muted,DT_LEFT,label);
 dt_text(x+DT_H/2-10,y,&dt_font_smallb,T->text,DT_RIGHT,value);
}
static void filter_freq_cell(int col,int y,const char*label,bool ok,uint32_t hz,uint32_t quantum){
 char b[32];if(ok){if(quantum>1)hz=(uint32_t)(((uint64_t)hz+quantum/2)/quantum*quantum);marker_freq(b,hz);}filter_cell(col,y,label,ok?dt_strdup(b):"--");
}
static void filter_db_cell(int col,int y,const char*label,bool ok,float v){
 char b[32];if(ok)cat(dt_fmt_fixed(b,fabsf(v)<.005f?0.f:v,2)," dB");filter_cell(col,y,label,ok?dt_strdup(b):"--");
}
static dt_filter_band filter_marked_band(const dt_model_t*m,unsigned a,bool txok){
 if((m->s21_marker_mask&(3u<<a))!=(3u<<a))return (dt_filter_band){0};
 unsigned lo=m->s21_marker[a],hi=m->s21_marker[a+1];
 bool rxok=m->s21_count==m->s21_n&&m->s21_s11_cal==1;
 if(m->s11_cal_mask&&m->s21_count==m->s21_n&&lo<hi&&hi<m->s21_n){rxok=true;for(unsigned i=lo;i<=hi;i++)if(!s11_sample_cal(m->s11_cal_mask,i)){rxok=false;break;}}
 return dt_filter_interval(m->s21_data,m->s11_data,m->s21_n,lo,hi,txok,rxok);
}
static void build_filter_results(const dt_model_t*m){
 static const char *const types[]={"AUTO","LPF","HPF","BPF","BSF"};
 static const char *const status[]={"Estimated edges at peak -3 dB","No complete measurement","S21 THRU required","Invalid or incomplete samples","Ambiguous response / range","Type does not match response"};
 dt_filter_result r=filter_result(m);bool ok=r.status==DT_F_OK,peak=ok||r.status==DT_F_AMBIG||r.status==DT_F_MISMATCH;
 bool txok=peak;
 dt_filter_band pb=filter_marked_band(m,0,txok),sb=filter_marked_band(m,2,txok);
 filter_cell(0,30,"Filter type",types[m->filter_type<=4?m->filter_type:0]);
 filter_cell(1,30,"Detected type",r.type?types[r.type]:"--");
 dt_text(10,48,&dt_font_small,ok?T->text:UI_WARN,DT_LEFT,status[r.status]);
 dt_text(DT_H-10,48,&dt_font_small,T->muted,DT_RIGHT,m->s21_trans_cal?(m->s21_s11_cal==1?"S21 THRU / S11 CAL":m->s21_s11_cal==2?"S21 THRU / S11 PART":"S21 THRU / S11 RAW"):(m->s21_s11_cal==1?"S21 RAW / S11 CAL":m->s21_s11_cal==2?"S21 RAW / S11 PART":"S21 RAW / S11 RAW"));
 dt_hline(10,65,DT_H-20,1,T->rule);
 /* Display estimated crossing precision no finer than roughly 1/10 sweep step
  * (decimal unit rounded down); exact interpolated values remain for markers. */
 uint32_t step=m->s21_n>=2&&m->s21_hi>m->s21_lo?(m->s21_hi-m->s21_lo)/(m->s21_n-1):0,quantum=1;
 while(quantum<=step/100)quantum*=10;
 filter_freq_cell(0,70,"fL",ok&&r.has_l,r.fl,quantum);filter_freq_cell(1,70,"fH",ok&&r.has_h,r.fh,quantum);
 bool two=ok&&r.has_l&&r.has_h;
 filter_freq_cell(0,88,"BW -3dB",two,r.fh-r.fl,quantum);filter_freq_cell(1,88,"fC (mean)",two,r.fl+(r.fh-r.fl)/2,quantum);
 filter_freq_cell(0,106,"fMAX",peak,peak?dt_filter_hz(m->s21_lo,m->s21_hi,m->s21_n,r.peak):0,1);
 filter_db_cell(1,106,"S21 MAX",peak,r.peak_db);
 filter_db_cell(0,124,"Threshold",peak,r.threshold);filter_freq_cell(1,124,"Grid step",step>0,step,1);
 dt_hline(10,141,DT_H-20,1,T->rule);
 dt_text(10,146,&dt_font_smallb,T->accent_text,DT_LEFT,"Passband (M1-M2)");
 filter_db_cell(0,164,"IL min",pb.valid,-pb.max);filter_db_cell(1,164,"IL max",pb.valid,-pb.min);
 filter_db_cell(0,182,"Ripple",pb.valid,pb.max-pb.min);filter_db_cell(1,182,"S11 RL min",pb.rl_valid,pb.rl);
 dt_hline(10,199,DT_H-20,1,T->rule);
 dt_text(10,204,&dt_font_smallb,T->accent_text,DT_LEFT,"Stopband (M3-M4)");
 filter_db_cell(0,222,"Rejection min",sb.valid,-sb.max);filter_db_cell(1,222,"Rejection max",sb.valid,-sb.min);
 dt_text(10,242,&dt_font_small,T->para,DT_LEFT,"Set M1-M4 in graph for band statistics.");

}
static bool choke_ok(const dt_model_t*m){return m->s21_data&&m->s21_trans_cal&&dt_filter_complete(m->s21_n,m->s21_count,m->s21_drawable,m->s21_weak,m->s21_cal_error);}
static void choke_fmt(char*b,float v){if(!isfinite(v)){strcpy(b,"--");return;}float a=fabsf(v);cat(dt_fmt_fixed(b,a>=1000.f?v/1000.f:fabsf(v)<.05f?0.f:v,a>=1000.f?2:1),a>=1000.f?" k" OHM:" " OHM);}
static void build_choke_results(const dt_model_t*m){
 bool ok=choke_ok(m);char b[32];
 dt_text(10,30,&dt_font_smallb,T->text,DT_LEFT,"Band");dt_text(DT_H*40/100,30,&dt_font_smallb,T->text,DT_RIGHT,"Samples");dt_text(DT_H*68/100,30,&dt_font_smallb,T->text,DT_RIGHT,"Min |Z|");dt_text(DT_H-10,30,&dt_font_smallb,T->text,DT_RIGHT,"Min R");
 dt_hline(10,48,DT_H-20,1,T->rule);
 for(unsigned i=0;i<m->n_items&&i<8;i++){int y=54+22*i;dt_choke_band r=dt_choke_interval(m->s21_data,m->s21_n,m->s21_lo,m->s21_hi,m->shade[i].lo,m->shade[i].hi,ok);
 dt_text(10,y,&dt_font_smallb,T->text,DT_LEFT,m->items[i].label);dt_fmt_uint(b,r.count);dt_text(DT_H*40/100,y,&dt_font_small,T->muted,DT_RIGHT,dt_strdup(b));choke_fmt(b,r.valid?r.min_z:NAN);dt_text(DT_H*68/100,y,&dt_font_small,T->text,DT_RIGHT,dt_strdup(b));choke_fmt(b,r.valid?r.min_r:NAN);dt_text(DT_H-10,y,&dt_font_small,T->text,DT_RIGHT,dt_strdup(b));}
 if(!m->n_items)dt_text(DT_H/2,120,&dt_font_small,T->muted,DT_CENTER,"No full amateur band in range.");
 dt_text(10,236,&dt_font_small,T->para,DT_LEFT,ok?"Minima of samples; at least 3 per band.":"Complete THRU measurement required.");
 dt_text(10,254,&dt_font_small,T->para,DT_LEFT,"Series 50 ohm estimate; -- = no result.");dt_fmt_uint(b,m->choke_page+1);cat(b+strlen(b),"/");dt_fmt_uint(b+strlen(b),m->choke_pages);dt_text(DT_H-10,254,&dt_font_small,T->muted,DT_RIGHT,dt_strdup(b));
}
static dt_plot_scale choke_bounds(unsigned view,unsigned mode,float mx){
 static const unsigned limits[]={100,200,500,1000,2000,5000,10000,20000,50000,100000,200000};
 float lim=mode==1?1000.f:mode==2?5000.f:mode==3?20000.f:100.f;
 if(!mode)for(unsigned i=0;i<sizeof limits/sizeof limits[0];i++){lim=limits[i];if(mx<=lim*.9f)break;}
 return (dt_plot_scale){view==3?-lim:0.f,lim,4};
}
static void build_s21(const dt_model_t*m){
 if(m->choke_view==4){build_choke_results(m);return;}
 if(m->filter_results){build_filter_results(m);return;}
 const int left=DT_S21_GRAPH_L,right=DT_S21_GRAPH_R,top=DT_S21_GRAPH_T,bot=DT_S21_GRAPH_B;
 char b[48];
 const float (*tx)[2]=m->s21_data;
 const bool filter=m->s21_function==1,choke=m->s21_function==2;
 const bool refl_only=filter&&!m->s21_phase&&m->s21_filter_view==2,overlay=filter&&!m->s21_phase&&m->s21_filter_view==0;
 const float (*data)[2]=refl_only?m->s11_data:tx;
 const bool txcal=filter?m->s21_trans_cal:m->cal==1;unsigned zv=choke?m->choke_view:0;bool zok=zv&&choke_ok(m);
 dt_color_t refl_color=T->strong,primary_color=refl_only?refl_color:T->trace_color;
 dt_trace_sample(10,36,10,-trace_width(m,2),primary_color);
 dt_text(24,30,&dt_font_smallb,primary_color,DT_LEFT,zv?(zv==1?"|Z| (" OHM ")":zv==2?"R (" OHM ")":"X (" OHM ")"):refl_only?"S11 LOGMAG (dB)":m->s21_phase?"S21 PHASE (deg)":"S21 LOGMAG (dB)");
 dt_text(DT_H-10,30,&dt_font_small,m->s21_cal_error?UI_ERROR:txcal?UI_GOOD:UI_WARN,DT_RIGHT,m->s21_cal_error?"S21 CAL ERROR":txcal?(m->s21_isolin?"S21 THRU + I":"S21 THRU"):"S21 RAW");
 float mn=0.f,mx=0.f;
 if(!zv&&!m->s21_phase&&!m->s21_scale){
   for(int ch=0;ch<(overlay?2:1);ch++){const float (*d)[2]=ch?m->s11_data:data;
     if(d)for(int i=0;i<m->s21_n;i++){float v=s21_plot_value(d[i],false);if(isfinite(v)){mn=fminf(mn,v);mx=fmaxf(mx,v);}}
   }
 }
 if(zv){mx=0;if(zok)for(unsigned i=0;i<m->s21_n;i++){float v=dt_choke_value(data[i],zv);if(isfinite(v))mx=fmaxf(mx,fabsf(v));}}
 dt_plot_scale sc=zv?choke_bounds(zv,m->choke_scale,mx):dt_plot_bounds(m->s21_phase,m->s21_scale,mn,mx);
 float ymin=sc.lo,ymax=sc.hi;
 const char *scale=zv?(m->choke_scale==1?"MAN 1k":m->choke_scale==2?"MAN 5k":m->choke_scale==3?"MAN 20k":"AUTO SCALE"):m->s21_phase?(m->s21_scale==1?"MAN +/-90":m->s21_scale==2?"MAN +/-40":"FULL +/-180"):
   m->s21_scale==1?"MAN -20 dB":m->s21_scale==2?"MAN -40 dB":m->s21_scale==3?"MAN -80 dB":"AUTO SCALE";
 dt_text((filter||choke)?DT_H*39/100:DT_H/2,30,&dt_font_small,T->muted,DT_CENTER,scale);
 if(filter){
   int x=DT_H*54/100;
   if(overlay){dt_trace_sample(x-12,36,10,-trace_width(m,2),refl_color);dt_text(x,30,&dt_font_smallb,refl_color,DT_LEFT,"S11 LOGMAG (dB)");x+=dt_text_width(&dt_font_smallb,"S11 LOGMAG (dB)")+4;}
   dt_text(x,30,&dt_font_small,m->s21_s11_cal==1?UI_GOOD:UI_WARN,DT_LEFT,overlay?(m->s21_s11_cal==1?"CAL":m->s21_s11_cal==2?"PART":"RAW"):(m->s21_s11_cal==1?"S11 CAL":m->s21_s11_cal==2?"S11 PART":"S11 RAW"));
 }else if(choke)dt_text(DT_H*59/100,30,&dt_font_small,T->muted,DT_LEFT,"SERIES 50 OHM");
 bool clipped=false;
 shade_bands(m,m->s21_lo,m->s21_hi,left,top,right-left+1,bot-top+1);
 for(unsigned i=0;i<=sc.divisions;i++){int y=top+(bot-top)*i/sc.divisions;dt_hline(left,y,right-left+1,1,T->rule);if(zv){float v=ymax-(ymax-ymin)*i/sc.divisions;if(fabsf(v)>=1000.f){unsigned a=(unsigned)fabsf(v);cat(dt_fmt_fixed(b,v/1000.f,a%1000==0?0:a%100==0?1:2),"k");}else dt_fmt_fixed(b,v,0);}else dt_fmt_fixed(b,ymax-(ymax-ymin)*i/sc.divisions,0);dt_text(left-4,y-7,&dt_font_small,T->muted,DT_RIGHT,dt_strdup(b));}
 for(int i=0;i<=4;i++){int x=left+(right-left)*i/4;dt_vline(x,top,bot-top+1,1,T->rule);}
 dt_frame(left,top,right-left+1,bot-top+1,1,T->border);
 dt_fmt_freq(b,m->s21_lo);dt_text(left,bot+5,&dt_font_small,T->text,DT_LEFT,dt_strdup(b));
 dt_fmt_freq(b,m->s21_hi);dt_text(right,bot+5,&dt_font_small,T->text,DT_RIGHT,dt_strdup(b));
 dt_fmt_freq(b,m->s21_lo+(m->s21_hi-m->s21_lo)/2);dt_text((left+right)/2,bot+5,&dt_font_small,T->muted,DT_CENTER,dt_strdup(b));
 if(data&&m->s21_n>=2&&m->s21_n<=301){
   int16_t *xy=dt_pts;
   if(overlay&&m->s11_data)clipped|=s21_trace(m->s11_data,m->s21_n,false,0,false,sc,xy,refl_color,trace_width(m,1),m->s11_cal_mask);
   clipped|=s21_trace(data,m->s21_n,m->s21_phase,zv,zok,sc,xy,primary_color,trace_width(m,refl_only?1:2),refl_only?m->s11_cal_mask:NULL);
   int lx[DT_MARKERS],ly[DT_MARKERS],used=0;
   for(unsigned j=0;j<DT_MARKERS;j++){
     unsigned i=m->s21_marker[j];if(!(m->s21_marker_mask&(1u<<j))||i>=m->s21_n||xy[2*i+1]<top||xy[2*i+1]>bot)continue;
     int x=xy[2*i]&0x1fff,y=xy[2*i+1];dt_color_t c=j==m->s21_marker_active?UI_WARN:T->strong;
     dt_rect(x-2<left?left:x-2>right-3?right-3:x-2,y-2<top?top:y-2>bot-3?bot-3:y-2,4,4,c);
     int tx=x-5;if(tx<left+1)tx=left+1;if(tx>right-11)tx=right-11;
     int ty=y-14;if(ty<top+1)ty=top+1;bool placed=false;
     for(int k=0;k<8;k++){int yy=ty+k*14;if(yy>bot-14)yy=top+1+(k-1)*14;if(yy<top||yy>bot-14)continue;bool free=true;
       for(int a=0;a<used;a++)if(abs(tx-lx[a])<12&&abs(yy-ly[a])<14){free=false;break;}
       if(free){ly[used]=yy;lx[used++]=tx;char t[2]={(char)('1'+j),0};dt_text(tx,yy,&dt_font_smallb,c,DT_LEFT,dt_strdup(t));placed=true;break;}
     }(void)placed;
   }
   float ref_db=0,ref_ph=0;bool delta=m->s21_delta>=0&&m->s21_delta<DT_MARKERS&&(m->s21_marker_mask&(1u<<m->s21_delta))&&m->s21_marker[m->s21_delta]<m->s21_n;
   bool ref_ok=delta&&dt_marker_values(data[m->s21_marker[m->s21_delta]],&ref_db,&ref_ph);
   uint32_t ref_f=delta?m->s21_lo+(uint32_t)((uint64_t)(m->s21_hi-m->s21_lo)*m->s21_marker[m->s21_delta]/(m->s21_n-1)):0;
   for(unsigned j=0;j<DT_MARKERS;j++){
     int x=(j/3)*DT_S21_MARK_COL+3,y=DT_S21_MARK_Y+(j%3)*DT_S21_MARK_H,w=DT_S21_MARK_COL-6;
     bool active=m->s21_marker_edit&&j==m->s21_marker_active,on=m->s21_marker_mask&(1u<<j);unsigned i=m->s21_marker[j];
     dt_rect(x,y,w,DT_S21_MARK_H-1,T->panel);
     if(active||m->nav_body==j+1)dt_frame(x,y,w,DT_S21_MARK_H-1,m->nav_edit&&active?2:1,active?UI_WARN:T->accent);
     char id[5]={'M',(char)('1'+j),0,0,0};if(delta&&j==(unsigned)m->s21_delta){id[2]='*';id[3]=0;}
     dt_text(x+4,y+2,&dt_font_smallb,active?UI_WARN:on?T->accent_text:T->muted,DT_LEFT,dt_strdup(id));
     if(!on){dt_text(x+w-4,y+2,&dt_font_small,T->muted,DT_RIGHT,"OFF");continue;}
     if(i>=m->s21_n)continue;
     uint32_t f=m->s21_lo+(uint32_t)((uint64_t)(m->s21_hi-m->s21_lo)*i/(m->s21_n-1));
     float db,ph;bool ok=dt_marker_values(data[i],&db,&ph),diff=delta&&j!=(unsigned)m->s21_delta;
     char *p=b;if(diff){*p++='d';int32_t df=(int32_t)f-(int32_t)ref_f;if(df<0){*p++='-';df=-df;}p=marker_freq(p,(uint32_t)df);}else p=marker_freq(p,f);
     dt_text(x+32,y+2,&dt_font_small,T->text,DT_LEFT,dt_strdup(b));
     if(diff&&!ref_ok)ok=false;
     bool raw_refl=m->s11_cal_mask&&!s11_sample_cal(m->s11_cal_mask,i);
     if(refl_only&&diff&&m->s11_cal_mask&&raw_refl==s11_sample_cal(m->s11_cal_mask,m->s21_marker[m->s21_delta]))ok=false;
     if(zv){float v=zok?dt_choke_value(data[i],zv):NAN;if(diff)v-=zok?dt_choke_value(data[m->s21_marker[m->s21_delta]],zv):NAN;choke_fmt(b,v);dt_text(x+w-4,y+2,&dt_font_small,isfinite(v)?primary_color:UI_WARN,DT_RIGHT,dt_strdup(b));}
     else if(overlay&&m->s11_data){
       float rd,rp,rdb,rph;bool rok=dt_marker_values(m->s11_data[i],&rd,&rp);
       if(diff){if(rok&&(!m->s11_cal_mask||raw_refl!=s11_sample_cal(m->s11_cal_mask,m->s21_marker[m->s21_delta]))&&dt_marker_values(m->s11_data[m->s21_marker[m->s21_delta]],&rdb,&rph))rd-=rdb;else rok=false;}
       if(rok)cat(dt_fmt_fixed(b,fabsf(rd)<.05f?0.f:rd,1),raw_refl?" dB*":" dB");else strcpy(b,"--");
       int rx=x+w-4,divider=rx-dt_text_width(&dt_font_small,b)-3;
       int split=divider-dt_text_width(&dt_font_small,"/")-3;
       dt_text(rx,y+2,&dt_font_small,rok&&!raw_refl?refl_color:UI_WARN,DT_RIGHT,dt_strdup(b));
       dt_text(divider,y+2,&dt_font_small,T->muted,DT_RIGHT,"/");
       if(ok)cat(dt_fmt_fixed(b,fabsf(diff?db-ref_db:db)<.005f?0.f:diff?db-ref_db:db,2)," dB");else strcpy(b,"--");
       dt_text(split,y+2,&dt_font_small,ok?T->trace_color:UI_WARN,DT_RIGHT,dt_strdup(b));
     }else{
       if(ok){if(diff){db-=ref_db;ph=dt_marker_delta_phase(ph,ref_ph);}p=dt_fmt_fixed(b,fabsf(db)<0.005f?0.f:db,2);p=cat(p," dB ");
         if(choke&&!m->s21_phase&&!delta){float mag;p=cat(p,"Z~ ");float r,x;if(choke_ok(m)&&dt_choke_z(data[i],&r,&x,&mag)){if(mag>=1000.f){p=dt_fmt_fixed(p,mag/1000.f,1);cat(p," k" OHM);}else{p=dt_fmt_fixed(p,mag,1);cat(p," " OHM);}}else cat(p,"--");}
         else if(!refl_only){p=dt_fmt_fixed(p,fabsf(ph)<0.05f?0.f:ph,1);cat(p," deg");}else if(raw_refl)cat(p,"*");}
       else strcpy(b,"--");
       dt_text(x+w-4,y+2,&dt_font_small,ok&&!(refl_only&&raw_refl)?primary_color:UI_WARN,DT_RIGHT,dt_strdup(b));
     }
   }
 }else dt_text(DT_H/2,224,&dt_font_small,T->muted,DT_CENTER,"Measure to enable markers.");
 const char *note=m->s21_marker_edit?"Jog/touch: move. DELTA: reference.":data&&m->s21_drawable&&!m->s21_weak&&!m->s21_cal_error?"Select M1-M6 to edit.":m->note?m->note:"";
 const char *bw_note="BW -3dB: N/A";
 if(filter){dt_filter_result r=filter_result(m);if(r.status==DT_F_OK&&r.has_l&&r.has_h){cat(b,"BW -3dB: ");dt_fmt_freq(b+strlen(b),r.fh-r.fl);bw_note=dt_strdup(b);}if(!m->s21_marker_edit&&r.status==DT_F_OK){cat(b,"fMAX: ");marker_freq(b+strlen(b),dt_filter_hz(m->s21_lo,m->s21_hi,m->s21_n,r.peak));note=dt_strdup(b);}}
 else if(!m->s21_marker_edit&&tx&&!m->s21_weak&&!m->s21_cal_error){
   dt_rf_stats st=dt_rf_get_stats(tx,m->s21_n);
   if(st.valid){char *p=b;
     if(choke)cat(p,ui_tr(choke_ok(m)?"Z~: series estimate (50 ohm)":txcal?"No impedance estimate":"RAW: no impedance estimate"));
     else {p=cat(p,"MIN ");p=dt_fmt_fixed(p,st.min,2);p=cat(p," MAX ");p=dt_fmt_fixed(p,st.max,2);p=cat(p," dB  d");p=cat(p,"=");p=dt_fmt_fixed(p,st.max-st.min,2);cat(p," dB");}
     if(!filter)note=dt_strdup(b);
   }
 }
 int note_r=DT_H-10;
 if(clipped)note_r-=dt_text_width(&dt_font_small,"OFF SCALE")+8;
 if(m->s21_weak)note_r-=100;
 else if(m->s21_count&&!clipped)note_r-=66;
 if(filter&&!m->s21_marker_edit&&m->s11_data&&m->s21_s11_cal!=1)note="* S11 RAW, dashed";
 if(filter){
   dt_text(10,260,&dt_font_small,T->para,DT_LEFT,bw_note);
   int note_l=10+dt_text_width(&dt_font_small,bw_note)+12;
   if(dt_text_width(&dt_font_small,note)<=note_r-note_l)dt_text(note_l,260,&dt_font_small,T->para,DT_LEFT,note);
 }else{
   if(dt_text_width(&dt_font_small,note)>note_r-10)note=clipped?"":m->note?m->note:"";
   dt_text(10,260,&dt_font_small,T->para,DT_LEFT,note);
 }
 if(m->s21_weak){char *p=cat(b,"RX: ");dt_fmt_uint(p,m->s21_weak);dt_text(clipped?DT_H-100:DT_H-10,260,&dt_font_small,UI_WARN,DT_RIGHT,dt_strdup(b));}
 if(clipped)dt_text(DT_H-10,260,&dt_font_small,UI_WARN,DT_RIGHT,"OFF SCALE");
 if(m->s21_count&&!clipped&&!m->s21_weak){char *p=dt_fmt_uint(b,m->s21_count);*p++='/';dt_fmt_uint(p,m->s21_n);dt_text(DT_H-10,260,&dt_font_small,T->muted,DT_RIGHT,dt_strdup(b));}
}
#endif

void dt_screen_build(const dt_model_t *m) {
#ifdef SP6VWN_INT3B
  smith_last_n=0;
#endif
  T = &dt_themes[m->theme < DT_THEME_COUNT ? m->theme : 0];
  dt_gfx_begin(T->bg);
  switch (m->screen) {
    case DT_SCR_MENU:     status_bar(m); build_list(m, DT_MENU_ROW_H); build_owner(m); soft_keys(m); break;
    case DT_SCR_LIST:     status_bar(m);
#ifdef DT_DEEPVNA
      build_list(m, m->settings_list ? DT_SETTINGS_ROW_H : (m->cal_list ? 36 : DT_LIST_ROW_H));
#else
      build_list(m, DT_LIST_ROW_H);
#endif
      soft_keys(m); break;
    case DT_SCR_CHECK:    status_bar(m); build_check(m); soft_keys(m); break;
    case DT_SCR_CAL_STEP:
#ifdef SP6VWN_INT3B
      if(m->cal_s21){build_s21_cal_step(m);break;}
#endif
      build_cal_step(m); break;
    case DT_SCR_CAL_DONE:
#ifdef SP6VWN_INT3B
      if(m->cal_s21){build_s21_cal_done(m);break;}
#endif
      build_cal_done(m); break;
    case DT_SCR_ABOUT:    build_about(m); break;
    case DT_SCR_TUNE:     status_bar(m); build_tune(m); soft_keys(m); break;
    case DT_SCR_KEYPAD:   status_bar(m); build_keypad(m); soft_keys(m); break;
    case DT_SCR_CHART:    status_bar(m); build_chart(m); break;
    case DT_SCR_CABLE:    status_bar(m); build_cable(m); break;
    case DT_SCR_HELP:     status_bar(m); build_help(m); break;
    case DT_SCR_COAXT:    status_bar(m); build_coaxt(m); break;
#ifdef DT_DEEPVNA
    case DT_SCR_FERRITE: status_bar(m); build_ferrite(m); break;
#ifdef SP6VWN_INT3B
    case DT_SCR_S21: status_bar(m); build_s21(m); soft_keys(m); break;
#endif
#endif
  }
#ifdef DT_DEEPVNA
  if (m->nav_key==6) {
#ifdef SP6VWN_INT3B
    if(m->screen==DT_SCR_S21){int x=dt_text_width(&dt_font_bodyb,"VNA")+6;dt_frame(x,1,dt_text_width(&dt_font_small,m->title)+31,DT_STATUS_H-2,2,T->accent);}
    else
#endif
    dt_frame(28,1,DT_W/2-29,DT_STATUS_H-2,2,T->accent);
  }
  if (m->nav_body) {
    int y = -1, h = DT_CHECK_ROW_H;
    switch (m->screen) {
      case DT_SCR_CHECK: y = m->nav_body == 2 ? DT_CHECK_MODE_Y : DT_CHECK_TARGET_Y; h = m->nav_body == 2 ? DT_CHECK_MODE_H : h; break;
      case DT_SCR_TUNE: y = DT_STATUS_H + 100; break;
      case DT_SCR_FERRITE: y=m->nav_body==1?DT_FE_FREQ_Y:DT_FE_TURNS_Y; break;
      case DT_SCR_CHART:
        if (m->chart == DT_CHART_SMITH) {
          // Focus stays visible without covering the rim or the marker.
          dt_frame(SM_BOX_X, SM_BOX_Y, SM_BOX_W, SM_BOX_H, 1, m->nav_edit ? T->accent : T->muted);
        } else { y = DT_CHART_Y; h = DT_CHART_H; }
        break;
      case DT_SCR_COAXT: y = DT_STATUS_H; h = 100; break;
      case DT_SCR_CABLE: if (!m->coax_open && !m->vf_edit) y = DT_CABLE_COAX_Y; break;
    }
    if (y >= 0) {
      int x=2,w=DT_W-4;
      if (m->screen==DT_SCR_CHECK && m->nav_body!=2) { x=m->nav_body==3 ? DT_W/2 : 2; w=DT_W/2-2; }
      dt_frame(x,y+2,w,h-4,m->nav_edit ? 4 : 2,T->accent);
    }
  }
#endif
}
