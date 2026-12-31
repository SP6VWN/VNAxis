/* VNAxis adaptation by SP6VWN. Modification reference date: 2026-12-27.
 * Notice added 2026-12-31; reference date is not a claim of the last edit.
 * Existing upstream attribution and license terms remain unchanged. */
/*
 * DipStick for the NanoVNA-F V2 (SYSJOINT, 4.3 inch, 50 kHz - 3 GHz).
 *
 * The DipStick screens and analyzer (vna_modules/dt_*.c) are the same files the
 * NanoVNA-H4 build uses. On the H4 they sit on top of NanoVNA-D. This board has
 * no NanoVNA-D port, so this file supplies the part of it that DipStick needs,
 * under the same names: sweeps, the one-port calibration, storage, keys, touch,
 * the battery reading and the screen. Board details are in hw.c and rf.c.
 *
 * The calibration maths (cal_collect, cal_done, the error terms) follows
 * NanoVNA-D's main.c, by DiSlord, from the original NanoVNA by edy555.
 *
 * No interrupts and no RTOS: one loop sweeps, reads the keys and draws.
 *
 * GPL v3 or later, same as NanoVNA-D.
 */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "hw.h"
#include "rf.h"
#include "dt_gfx.h"
#ifdef SP6VWN_S21_INTERNAL
#include "s21_scan.h"
#ifdef SP6VWN_S21_CAL
#include "s21_cal.h"
#endif
#endif

//------------------------------------------------------------------------------
// The NanoVNA-D names DipStick is written against
//------------------------------------------------------------------------------
typedef uint32_t freq_t;
typedef uint32_t systime_t;
#define SWEEP_POINTS_MAX 201 /* persistent OSL format and fixed standard grids */
#ifdef SP6VWN_INT3A
#define MEASURE_POINTS_MAX 301
#else
#define MEASURE_POINTS_MAX SWEEP_POINTS_MAX
#endif
#define SWEEP_POINTS_MIN 21
#ifdef SP6VWN_CAL_STORAGE
#define SAVEAREA_MAX 7
#elif defined(DT_DEEPVNA)
#define SAVEAREA_MAX 6
#else
#define SAVEAREA_MAX 5
#endif
#define TRACES_MAX 4
#define LCD_WIDTH 480                       // the layout grid on its side: touch_position() answers in this
#define LCD_HEIGHT 320
#ifdef SP6VWN_INT3A
#define SPI_BUFFER_SIZE (480 * 12) /* 11520 bytes; >= 4096 NOR workspace */
#else
#define SPI_BUFFER_SIZE (480 * 16)
#endif
// Drawing band in real pixels.
#define FREQUENCY_MIN 50000U
#ifdef DT_F1
#define FREQUENCY_MAX 1300000000U   // original NanoVNA-F: Si5351 harmonics
#else
#ifdef DT_DEEPVNA
#define FREQUENCY_MAX 1500000000U           // the DeepVNA 101's top end (Si5351 harmonics)
#else
#define FREQUENCY_MAX 3000000000U
#endif
#endif
#define INFINITY_F INFINITY
#define vna_isinff(x) isinf(x)
#define vna_sqrtf(x) sqrtf(x)
#define vna_atan2f atan2f
#define VNA_PI 3.14159265358979323846f
#define vna_log10f_x_10(x) (10.0f * log10f(x))
#define MS2ST(ms) ((systime_t)(ms))
#define __DT_ANALYZER__
#define __DT_UI__
#define VNA_MODE(x) 0
#define DT_LOG(...) do {} while (0)

enum { ST_START, ST_STOP, ST_CENTER, ST_SPAN, ST_CW };
enum { TRC_LOGMAG = 0, TRC_SMITH = 3, TRC_SWR = 6, TRC_R = 9, TRC_X = 10 };
#define MEASURE_NONE 0
#define MEASURE_DT_ANALYZER 7
#define MEASURE_UPD_SWEEP 1
#define CAL_LOAD 0
#define CAL_OPEN 1
#define CAL_SHORT 2
#define CAL_THRU 3
#define CAL_ISOLN 4
#define ETERM_ED 0                          // directivity, kept where LOAD was read
#define ETERM_ES 1                          // source match, where OPEN was
#define ETERM_ER 2                          // reflection tracking, where SHORT was
#define CALSTAT_LOAD  0x001
#define CALSTAT_OPEN  0x002
#define CALSTAT_SHORT 0x004
#define CALSTAT_THRU  0x008
#define CALSTAT_ISOLN 0x010
#define CALSTAT_ED    CALSTAT_LOAD
#define CALSTAT_ES    0x020
#define CALSTAT_ER    0x040
#define CALSTAT_ET    0x080
#define CALSTAT_APPLY 0x100
#define REDRAW_PLOT 0x01
#define REDRAW_ALL  0x02
#define REDRAW_BATTERY 0x04
#define UI_NORMAL 0
#define OP_NONE  0
#define OP_LEVER 1
#define OP_TOUCH 2
#define EVT_BUTTON_SINGLE_CLICK 0x01
#define EVT_BUTTON_DOWN_LONG    0x04
#define EVT_UP   0x10
#define EVT_DOWN 0x20
#define EVT_TOUCH_NONE     0
#define EVT_TOUCH_DOWN     1
#define EVT_TOUCH_PRESSED  2
#define EVT_TOUCH_RELEASED 3
#define BUTTON_UP   1
#define BUTTON_DOWN 2
#define BUTTON_PUSH 4

// Bands, modes and results: as in nanovna.h
typedef struct { freq_t lo, hi; const char *name; } dt_band_t;
#define DT_BAND_COUNT     26   // with ADS-B 978 and 1090
#define DT_BAND_HF_FIRST    0
#define DT_BAND_VU_FIRST   10
#define DT_BAND_LORA_FIRST 16
#define DT_BAND_SVC_FIRST  19
enum { DT_MODE_BAND = 0, DT_MODE_CW, DT_MODE_DIGI, DT_MODE_SSB, DT_MODE_AM, DT_MODE_FM, DT_MODE_COUNT };
enum { DT_ITU_R1 = 1, DT_ITU_R2 = 2, DT_ITU_R3 = 3 };
typedef struct { uint8_t flags, stamp; float swr, r, x; freq_t f_dip, bw_lo, bw_hi; } dt_result_t;
extern const dt_band_t dt_bands[DT_BAND_COUNT];
extern int8_t dt_mode;
extern int8_t dt_itu;
freq_t dt_band_lo(int b);
freq_t dt_band_hi(int b);
freq_t dt_band_center(int b);
void dt_mode_apply(void);
void dt_itu_apply(int region);
typedef struct { uint8_t flags; float delay; float loss_lo, loss_hi; freq_t f_lo, f_hi; } dt_cable_t;
#define DT_CABLE_VALID   0x01
#define DT_CABLE_SHORT   0x02
#define DT_CABLE_LOADED  0x04
#define DT_CABLE_ALIAS   0x08
#define DT_CFG_FLAGS_RAW  config._reserved[1]
#define DT_FLAG_Z75       0x10
#define DT_CAL_IMPORTED 0xD1
#define DT_CAL_FROM_SD  0xD2
#define DT_CAL_STARTER  0xD3
float dt_port_z(void);

//------------------------------------------------------------------------------
// What is kept in flash (addresses in hw.h, clear of the stock firmware's own data)
//------------------------------------------------------------------------------
#define FV2_MAGIC      0x44543246u                  // "F2TD"
#define CONFIG_ADDR    (FLASH2_BASE)                // 1 sector
#define RESULTS_ADDR   (FLASH2_BASE + 0x0800u)      // 1 sector: saved results
#define LEGACY_SLOT_ADDR(i) (FLASH2_BASE + 0x1000u + (uint32_t)(i) * 0x2000u)
#ifdef DT_DEEPVNA
#define SLOT_ADDR(i) ((i) == 5 ? LW_CAL_BASE : LEGACY_SLOT_ADDR(i))
#else
#define SLOT_ADDR(i) LEGACY_SLOT_ADDR(i)
#endif
// Four sectors per calibration.
#define DT_RESULTS_SIZE 0x800
#ifdef DT_DEEPVNA
_Static_assert(FLASH2_BASE == 0x08053000u && FLASH2_BASE + FLASH2_SIZE == CAL_JOURNAL_BASE, "storage layout");
_Static_assert(CAL_JOURNAL_BASE + CAL_JOURNAL_SIZE == 0x08060000u, "stock data boundary");
_Static_assert(LEGACY_SLOT_ADDR(5) == CAL_JOURNAL_BASE && SAVEAREA_MAX >= 6 && LW_CAL_BASE + LW_CAL_SIZE == FLASH2_BASE, "slot count and size");
#endif

typedef struct {
  uint32_t magic;
  freq_t _cal_frequency0, _cal_frequency1, _frequency0, _frequency1;
  uint16_t _cal_status, _sweep_points, _cal_sweep_points;
  uint8_t _reserved, _spare;
  float _cal_data[5][SWEEP_POINTS_MAX][2];
  uint32_t checksum;
} properties_t;
_Static_assert(sizeof(properties_t) <= 0x2000, "a calibration fits its four sectors");

typedef struct {
  uint32_t magic;
  uint8_t _reserved[4];                             // DipStick's own settings (theme, flags, band)
  uint8_t _brightness, _band_mode;
  uint8_t touch_ok, _spare;
  int32_t touch[5];                                 // axes swapped, then x and y: reading at the first target, change to the next
  uint32_t checksum;
} config_t;

static properties_t current_props;
#ifdef DT_DEEPVNA
// Fresh configuration uses BLUE; config_load retains valid previously saved settings.
static config_t config = {FV2_MAGIC, {5}, 70, 0, 0, 0, {0}, 0};
static bool dv_ui_language_ready; // no saved language available before recovered config is loaded
#else
static config_t config = {FV2_MAGIC, {0}, 70, 0, 0, 0, {0}, 0};
#endif
#define frequency0       current_props._frequency0
#define frequency1       current_props._frequency1
#define sweep_points     current_props._sweep_points
#define cal_frequency0   current_props._cal_frequency0
#define cal_frequency1   current_props._cal_frequency1
#define cal_sweep_points current_props._cal_sweep_points
#define cal_status       current_props._cal_status
#define cal_data         current_props._cal_data

static float measured[2][MEASURE_POINTS_MAX][2];
// As main.c: true from a completed sweep until what is swept changes, so the DT screens
// (dt_ui_draw) never analyse the previous range's data as the new one's.
// set_sweep_frequency() and load_properties() always clear it, set_sweep_points() when the count changes.
static bool dt_sweep_fresh;
static struct { bool enabled; int type; } trace[TRACES_MAX];
static int ui_mode = UI_NORMAL;
static uint16_t operation_requested, redraw_request, last_button;
static systime_t last_button_down_ticks;
static uint16_t spi_buffer[SPI_BUFFER_SIZE] __attribute__((aligned(4)));

static uint32_t checksum(const void *p, uint32_t len) {
  const uint32_t *w = (const uint32_t *)p;
  uint32_t v = 0;
  for (uint32_t i = 0; i < len / 4; i++) v = ((v << 5) | (v >> 27)) + w[i];
  return v;
}

#ifdef DT_DEEPVNA
// One shared redo journal; IDs 0..4 retain the original calibration format.
#define JOURNAL_CONFIG 5u
#define JOURNAL_RESULTS 6u
#define JOURNAL_LW 7u
#define SLOT_JOURNAL_ID(i) ((i) == 5 ? JOURNAL_LW : (unsigned)(i))
#define JOURNAL_IS_CAL(i) ((i) < 5u || (i) == JOURNAL_LW)
#define LW_PROPS_OK(p) ((p)->_cal_frequency0 == 50000u && (p)->_cal_frequency1 == 1500000u && ((p)->_cal_status & CALSTAT_APPLY) && (p)->_cal_sweep_points >= 2 && (p)->_cal_sweep_points <= SWEEP_POINTS_MAX)
static int journal_write(unsigned id, const void *buf);
static const void *journal_read(unsigned id);
static uint8_t storage_error; // bit 0: settings, bit 1: results; cleared on successful retry
#endif
static int config_save(void) {
  config.magic = FV2_MAGIC;
  config.checksum = checksum(&config, offsetof(config_t, checksum));
#ifdef DT_DEEPVNA
  int status = journal_write(JOURNAL_CONFIG, &config);
  storage_error = (storage_error & ~1u) | (status != 0);
  return status;
#else
  return flash2_erase(CONFIG_ADDR, FLASH2_SECTOR) && flash2_write(CONFIG_ADDR, &config, sizeof config) ? 0 : -1;
#endif
}
static void config_load(void) {
#ifdef DT_DEEPVNA
  const config_t *c = journal_read(JOURNAL_CONFIG);
#else
  const config_t *c = (const config_t *)CONFIG_ADDR;
#endif
  if (c->magic == FV2_MAGIC && c->checksum == checksum(c, offsetof(config_t, checksum))) config = *c;
}

#ifdef DT_DEEPVNA
// One redo journal, in the explicitly reserved tail of the application area.
// A complete journal is the commit point. Never erase the primary before it.
// The original slot format is unchanged. No writes in stock settings or bootloader.
// An updater can erase the journal: recover pending writes before any FW update.
#define CAL_JOURNAL_MAGIC 0x4A43414Cu
#define CAL_JOURNAL_COMMIT 0xC05A39A6u
#ifndef CAL_JOURNAL_PTR
#define CAL_JOURNAL_PTR ((const cal_journal_t *)CAL_JOURNAL_BASE)
#endif
typedef struct {
  uint32_t magic, slot, crc, commit;
  properties_t props;
} cal_journal_t;
_Static_assert(sizeof(cal_journal_t) <= CAL_JOURNAL_SIZE, "journal fits reserved flash");
static int journal_pending = -1;
static uint32_t journal_crc_update(uint32_t c, const void *buf, size_t n) {
  const uint8_t *b = buf;
  while (n--) {
    c ^= *b++;
    for (unsigned j = 0; j < 8; j++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
  }
  return c;
}
// Type determines both exact payload size and destination. Never trust an address from Flash.
static size_t journal_size(unsigned id) {
#ifndef SP6VWN_CAL_STORAGE
  if (JOURNAL_IS_CAL(id)) return sizeof(properties_t);
#endif
  if (id == JOURNAL_CONFIG) return sizeof(config_t);
  if (id == JOURNAL_RESULTS) return DT_RESULTS_SIZE;
  return 0;
}
static uint32_t journal_dst(unsigned id) {
#ifdef SP6VWN_CAL_STORAGE
  return id == JOURNAL_CONFIG ? CONFIG_ADDR : id == JOURNAL_RESULTS ? RESULTS_ADDR : 0u;
#else
  return id == JOURNAL_CONFIG ? CONFIG_ADDR : id == JOURNAL_RESULTS ? RESULTS_ADDR : id == JOURNAL_LW ? LW_CAL_BASE : id < 5u ? LEGACY_SLOT_ADDR(id) : 0u;
#endif
}
static uint32_t journal_crc(uint32_t slot, const void *p) {
  return ~journal_crc_update(journal_crc_update(~0u, &slot, sizeof slot), p, journal_size(slot));
}
static bool journal_props_valid(const properties_t *p) {
  return p->magic == FV2_MAGIC && p->checksum == checksum(p, offsetof(properties_t, checksum));
}
static bool journal_valid(void) {
  const cal_journal_t *j = CAL_JOURNAL_PTR;
  if (j->magic != CAL_JOURNAL_MAGIC || j->commit != CAL_JOURNAL_COMMIT || !journal_size(j->slot)) return false;
  if (JOURNAL_IS_CAL(j->slot) && !journal_props_valid(&j->props)) return false;
  if (j->slot == JOURNAL_LW && !LW_PROPS_OK(&j->props)) return false;
  return j->crc == journal_crc(j->slot, &j->props);
}
// Erase only dirty pages (header first). A verified primary is required before cleanup.
// This also avoids wearing the remaining journal pages on each small settings save.
static bool journal_clear(void) {
  for (uint32_t a = CAL_JOURNAL_BASE; a < CAL_JOURNAL_BASE + CAL_JOURNAL_SIZE; a += FLASH2_SECTOR) {
    const uint32_t *p = (const uint32_t *)(uintptr_t)a;
    for (size_t i = 0; i < FLASH2_SECTOR / 4; i++)
      if (p[i] != UINT32_MAX) { if (!flash2_erase(a, FLASH2_SECTOR)) return false; break; }
  }
  return true;
}
static bool journal_replay(void) {
  const cal_journal_t *j = CAL_JOURNAL_PTR;
  if (!journal_valid()) { journal_pending = -1; return true; }
  journal_pending = (int)j->slot;
  uint32_t dst = journal_dst(j->slot);
  size_t n = journal_size(j->slot);
  const void *p = (const void *)(uintptr_t)dst;
  if (memcmp(p, &j->props, n)) {
    if (flash2_erase(dst, JOURNAL_IS_CAL(j->slot) ? 0x2000 : FLASH2_SECTOR)) flash2_write(dst, &j->props, n);
    if (memcmp(p, &j->props, n)) return false;
  }
  journal_pending = -1;
  return journal_clear();
}
static const void *journal_read(unsigned id) {
  return journal_pending == (int)id ? (const void *)&CAL_JOURNAL_PTR->props : (const void *)(uintptr_t)journal_dst(id);
}
static int journal_write(unsigned id, const void *buf) {
  size_t n = journal_size(id);
  if (!n || (id == JOURNAL_LW && (!journal_props_valid(buf) || !LW_PROPS_OK((const properties_t *)buf))) || !journal_replay() || !journal_clear()) return -1;
  uint32_t head[3] = {CAL_JOURNAL_MAGIC, id, journal_crc(id, buf)};
  const cal_journal_t *j = CAL_JOURNAL_PTR;
  if (!flash2_write(CAL_JOURNAL_BASE, head, sizeof head) ||
      !flash2_write(CAL_JOURNAL_BASE + offsetof(cal_journal_t, props), buf, n) ||
      memcmp(j, head, sizeof head) || memcmp(&j->props, buf, n)) return -1;
  const uint32_t commit = CAL_JOURNAL_COMMIT;
  flash2_write(CAL_JOURNAL_BASE + offsetof(cal_journal_t, commit), &commit, sizeof commit);
  if (!journal_valid()) return -1;
  // Durable commit, even if primary replay fails. All readers use the pending copy.
  journal_replay();
  return 0;
}
static int journal_save(int id) { return journal_write(SLOT_JOURNAL_ID(id), &current_props); }
#endif
#ifdef SP6VWN_CAL_STORAGE
#include "s11_store.inc"
#else
typedef properties_t cal_info_t;
#define get_cal_info get_properties
#endif
static const properties_t *get_properties(int id) {
  if (id < 0 || id >= SAVEAREA_MAX) return NULL;
#ifdef SP6VWN_CAL_STORAGE
  return s11_get(id);
#else
#ifdef DT_DEEPVNA
  if (journal_pending == (int)SLOT_JOURNAL_ID(id)) return &CAL_JOURNAL_PTR->props;
#endif
  const properties_t *p = (const properties_t *)(uintptr_t)SLOT_ADDR(id);
  if (p->magic != FV2_MAGIC || p->checksum != checksum(p, offsetof(properties_t, checksum))) return NULL;
#ifdef DT_DEEPVNA
  if (id == 5 && !LW_PROPS_OK(p)) return NULL;
#endif
  return p;
#endif
}
static bool caldata_verify(int id) { return get_properties(id) != NULL; }
static int caldata_save(int id) {
  if (id < 0 || id >= SAVEAREA_MAX) return -1;
  current_props.magic = FV2_MAGIC;
  current_props.checksum = checksum(&current_props, offsetof(properties_t, checksum));
#ifdef SP6VWN_CAL_STORAGE
  return s11_save(id);
#elif defined(DT_DEEPVNA)
  return journal_save(id);
#else
  return flash2_erase(SLOT_ADDR(id), 0x2000) && flash2_write(SLOT_ADDR(id), &current_props, sizeof current_props) ? 0 : -1;
#endif
}
static int load_properties(int id) {
  const properties_t *p = get_properties(id);
  if (!p) return -1;
  current_props = *p;
  dt_sweep_fresh = false;
  return 0;
}
#ifdef DT_DEEPVNA
// S11 OSL changes only the header, the first three calibration arrays and
// the checksum. Leave the unused THRU/ISOLN arrays in place. A full properties_t
// snapshot would exceed the reserved stack budget on this 64 KiB RAM target.
#define DT_OSL_PREFIX offsetof(properties_t, _cal_data[CAL_THRU])
static struct {
  uint8_t prefix[DT_OSL_PREFIX];
  uint32_t checksum;
  bool active;
} dt_osl_tx;
static void dt_osl_begin(void) {
  if (dt_osl_tx.active) return; // never replace the original on retry
  memcpy(dt_osl_tx.prefix, &current_props, DT_OSL_PREFIX);
  dt_osl_tx.checksum = current_props.checksum;
  dt_osl_tx.active = true;
}
static void dt_osl_abort(void) {
  if (!dt_osl_tx.active) return;
  memcpy(&current_props, dt_osl_tx.prefix, DT_OSL_PREFIX);
  current_props.checksum = dt_osl_tx.checksum;
  dt_osl_tx.active = false;
  dt_sweep_fresh = false; // measured[] contains raw or partial OSL data
}
static void dt_osl_commit(void) { dt_osl_tx.active = false; }
static bool dt_osl_saved_matches(int slot) {
  const properties_t *p = get_properties(slot);
  return p && memcmp(p, &current_props, sizeof current_props) == 0;
}
#endif
static int dt_import_old_cal(void) { return 0; }    // nothing from another firmware to bring in

#ifdef DT_DEEPVNA
static int dt_results_write(const void *buf) {
  int status = journal_write(JOURNAL_RESULTS, buf);
  storage_error = (storage_error & ~2u) | ((status != 0) ? 2u : 0u);
  return status;
}
#define DT_SAVED_AREA ((const dt_saved_t *)journal_read(JOURNAL_RESULTS))
#else
static void dt_results_write(const void *buf) {
  if (flash2_erase(RESULTS_ADDR, FLASH2_SECTOR)) flash2_write(RESULTS_ADDR, buf, DT_RESULTS_SIZE);
}
#define DT_SAVED_AREA ((const dt_saved_t *)RESULTS_ADDR)
#endif
#define DT_SAVED_WRITE(buf) dt_results_write(buf)

//------------------------------------------------------------------------------
// Time
//------------------------------------------------------------------------------
static systime_t chVTGetSystemTimeX(void) { return now_ms(); }
static void chThdSleepMilliseconds(int ms) {
  uint32_t t = now_ms();
  // the turn count is a backstop (about twice as long), so a stopped timer could never hang the unit
  for (uint32_t turns = (uint32_t)ms * 500u + 500u; turns && now_ms() - t < (uint32_t)ms; turns--) spin(200);
}

//------------------------------------------------------------------------------
// Sweep and calibration
//------------------------------------------------------------------------------
#if defined(DT_DEEPVNA)                     // codec frames at 48 kHz; whole 6 kHz cycles come in 8s
#define NSAMP_SWEEP 128u                    // 2.7 ms a reading
#define NSAMP_CAL   512u                    // 10.7 ms a reading while calibrating
#elif defined(DT_F1)                        // original NanoVNA-F: codec frames at 48 kHz, whole milliseconds
#define NSAMP_SWEEP 96u                     // 2 ms a reading
#define NSAMP_CAL   384u                    // 8 ms a reading while calibrating
#elif defined(DT_FV2_REVC)                  // half the sample rate
#define NSAMP_SWEEP 450u                    // 0.6 ms a reading
#define NSAMP_CAL   1500u                   // 2 ms a reading while calibrating
#else
#define NSAMP_SWEEP 900u
#define NSAMP_CAL   3000u
#endif
static uint32_t sweep_nsamp = NSAMP_SWEEP;
static void input_poll(void);

static freq_t getFrequency(int i) {
  int n = sweep_points > 1 ? sweep_points - 1 : 1;
  return frequency0 + (freq_t)((uint64_t)(frequency1 - frequency0) * (uint32_t)i / (uint32_t)n);
}
static freq_t getFrequencyStep(void) { return sweep_points > 1 ? (frequency1 - frequency0) / (sweep_points - 1) : 0; }
static freq_t get_sweep_frequency(int t) {
  return t == ST_CENTER ? frequency0 / 2 + frequency1 / 2 : t == ST_START ? frequency0 : t == ST_SPAN ? frequency1 - frequency0 : frequency1;
}
static void set_sweep_points(int n) {
  if (n < SWEEP_POINTS_MIN) n = SWEEP_POINTS_MIN;
  if (n > MEASURE_POINTS_MAX) n = MEASURE_POINTS_MAX;
  if (n != sweep_points) dt_sweep_fresh = false;
  sweep_points = (uint16_t)n;
}
static void set_sweep_frequency(int t, freq_t f) {
  if (f < FREQUENCY_MIN) f = FREQUENCY_MIN;
  if (f > FREQUENCY_MAX) f = FREQUENCY_MAX;
  dt_sweep_fresh = false;
  if (t == ST_CW) { frequency0 = frequency1 = f; return; }
  if (t == ST_START) { frequency0 = f; if (frequency1 < f) frequency1 = f; }
  else { frequency1 = f; if (frequency0 > f) frequency0 = f; }
}

// S11m' = S11m - Ed;  S11a = S11m' / (Er + Es S11m')
#ifdef DT_DEEPVNA
static bool apply_error_term(float d[2], float c[3][2]) {
  float mr = d[0] - c[ETERM_ED][0], mi = d[1] - c[ETERM_ED][1];
  float er = c[ETERM_ER][0] + mr * c[ETERM_ES][0] - mi * c[ETERM_ES][1];
  float ei = c[ETERM_ER][1] + mr * c[ETERM_ES][1] + mi * c[ETERM_ES][0];
  float sq = er * er + ei * ei;
  if (!(sq > 0) || !isfinite(sq)) return false;
  d[0] = (mr * er + mi * ei) / sq;
  d[1] = (mi * er - mr * ei) / sq;
  return isfinite(d[0]) && isfinite(d[1]);
}
#else
static void apply_error_term(float d[2], float c[3][2]) {
  float mr = d[0] - c[ETERM_ED][0], mi = d[1] - c[ETERM_ED][1];
  float er = c[ETERM_ER][0] + mr * c[ETERM_ES][0] - mi * c[ETERM_ES][1];
  float ei = c[ETERM_ER][1] + mr * c[ETERM_ES][1] + mi * c[ETERM_ES][0];
  float sq = er * er + ei * ei;
  if (sq <= 0) return;
  d[0] = (mr * er + mi * ei) / sq;
  d[1] = (mi * er - mr * ei) / sq;
}
#endif
// Error terms at f, from the stored calibration's own frequency grid
static void cal_interpolate(freq_t f, float c[3][2]) {
  int n = cal_sweep_points, i = 0;
  float t = 0;
  if (n < 2 || f <= cal_frequency0) i = 0;
  else if (f >= cal_frequency1) { i = n - 2; t = 1; }
  else {
    uint32_t span = cal_frequency1 - cal_frequency0;
    uint64_t pos = (uint64_t)(f - cal_frequency0) * (uint32_t)(n - 1);
    i = (int)(pos / span);
    t = (float)(uint32_t)(pos % span) / (float)span;
    if (i > n - 2) { i = n - 2; t = 1; }
  }
  for (int k = 0; k < 3; k++)
    for (int j = 0; j < 2; j++) {
      float a = cal_data[k][i][j], b = n > 1 ? cal_data[k][i + 1][j] : a;
      c[k][j] = a + (b - a) * t;
    }
}

// One sweep into measured[0]. Returns false if a key or touch cut it short.
#ifdef DT_DEEPVNA
#define DV_UI_ABORT 1
static bool dv_abort, dv_push_down;
static bool dt_sweep_cut;
static bool dt_sweep_presentation_input(void);
static uint32_t dv_push_start;
static bool dv_abort_poll(void);
#endif
static bool sweep(bool break_on_operation) {
#ifdef DT_DEEPVNA
  dt_sweep_fresh = false;
  dt_sweep_cut = false;
#endif
  int n = sweep_points;
  if (n < 2 || n > MEASURE_POINTS_MAX) return false;
  bool apply = (cal_status & CALSTAT_APPLY) != 0;
#ifdef DT_DEEPVNA
  if (apply && (cal_sweep_points < 2 || cal_sweep_points > SWEEP_POINTS_MAX ||
      cal_frequency0 > cal_frequency1 || frequency0 < cal_frequency0 || frequency1 > cal_frequency1)) return false;
#endif
  bool same_grid = cal_frequency0 == frequency0 && cal_frequency1 == frequency1 && cal_sweep_points == n;
  for (int i = 0; i < n; i++) {
#ifdef DV_UI_ABORT
    if (!break_on_operation && dv_abort_poll()) return false;
#endif
    freq_t f = getFrequency(i);
    cf_t g;
    rf_set_freq(f);
#ifdef DT_DEEPVNA
    if (!rf_measure_s11(&g, sweep_nsamp) || !isfinite(g.re) || !isfinite(g.im)) return false;
#else
    rf_measure_s11(&g, sweep_nsamp);
#endif
    float d[2] = {g.re, g.im};
    if (apply) {
      float c[3][2];
      if (same_grid) memcpy(c, (float[3][2]){{cal_data[0][i][0], cal_data[0][i][1]}, {cal_data[1][i][0], cal_data[1][i][1]},
                                             {cal_data[2][i][0], cal_data[2][i][1]}}, sizeof c);
      else cal_interpolate(f, c);
#ifdef DT_DEEPVNA
      if (!apply_error_term(d, c)) return false;
#else
      apply_error_term(d, c);
#endif
    }
    measured[0][i][0] = d[0]; measured[0][i][1] = d[1];
    if (break_on_operation) {
      input_poll();
#ifdef DT_DEEPVNA
      if (operation_requested && i + 1 < n && !dt_sweep_presentation_input()) {
        dt_sweep_cut = true; return false;
      }
#else
      if (operation_requested) return false;
#endif
    }
  }
#ifdef DV_UI_ABORT
  if (!break_on_operation && dv_abort_poll()) return false;
#endif
  return true;
}
static void dt_sweep_now(freq_t lo, freq_t hi, uint16_t points) {
  set_sweep_points(points);
  set_sweep_frequency(ST_START, lo);
  set_sweep_frequency(ST_STOP, hi);
#ifdef DT_DEEPVNA
  dt_sweep_fresh = sweep(false);
#else
  sweep(false);
#endif
}

static void eterm_set(int term, float re, float im) {
  for (int i = 0; i < sweep_points; i++) { cal_data[term][i][0] = re; cal_data[term][i][1] = im; }
}
// Es = (S11mo' + S11ms') / (S11mo' - S11ms'), with S11m' = S11m - Ed
static void eterm_calc_es(void) {
  for (int i = 0; i < sweep_points; i++) {
    float or_ = cal_data[CAL_OPEN][i][0] - cal_data[ETERM_ED][i][0], oi = cal_data[CAL_OPEN][i][1] - cal_data[ETERM_ED][i][1];
    float sr = cal_data[CAL_SHORT][i][0] - cal_data[ETERM_ED][i][0], si = cal_data[CAL_SHORT][i][1] - cal_data[ETERM_ED][i][1];
    float nr = sr + or_, ni = si + oi, dr = or_ - sr, di = oi - si, d = dr * dr + di * di;
    if (d <= 0) d = 1e-12f;
    cal_data[ETERM_ES][i][0] = (nr * dr + ni * di) / d;
    cal_data[ETERM_ES][i][1] = (ni * dr - nr * di) / d;
  }
  cal_status &= ~CALSTAT_OPEN;
  cal_status |= CALSTAT_ES;
}
// Er = sign * (1 - sign * Es) * S11ms'
static void eterm_calc_er(int sign) {
  for (int i = 0; i < sweep_points; i++) {
    float sr = cal_data[CAL_SHORT][i][0] - cal_data[ETERM_ED][i][0], si = cal_data[CAL_SHORT][i][1] - cal_data[ETERM_ED][i][1];
    float esr = cal_data[ETERM_ES][i][0], esi = cal_data[ETERM_ES][i][1];
    if (sign > 0) { esr = -esr; esi = -esi; }
    esr = 1 + esr;
    float err = esr * sr - esi * si, eri = esr * si + esi * sr;
    if (sign < 0) { err = -err; eri = -eri; }
    cal_data[ETERM_ER][i][0] = err;
    cal_data[ETERM_ER][i][1] = eri;
  }
  cal_status &= ~CALSTAT_SHORT;
  cal_status |= CALSTAT_ER;
}
#ifdef DT_DEEPVNA
static bool cal_collect(int type) {
  static const struct { uint16_t set, clr; } how[] = {
    [CAL_LOAD]  = {CALSTAT_LOAD,  (uint16_t)~(CALSTAT_APPLY)},
    [CAL_OPEN]  = {CALSTAT_OPEN,  (uint16_t)~(CALSTAT_ES | CALSTAT_ER | CALSTAT_APPLY)},
    [CAL_SHORT] = {CALSTAT_SHORT, (uint16_t)~(CALSTAT_ES | CALSTAT_ER | CALSTAT_APPLY)},
  };
  if (type < 0 || type > CAL_SHORT || sweep_points < 2 || sweep_points > SWEEP_POINTS_MAX) return false;            // one port: no THRU or ISOLATION here
  // Commit calibration only after a successful raw sweep.
  uint16_t saved_status = cal_status;
  uint32_t saved_nsamp = sweep_nsamp;
  cal_status &= ~CALSTAT_APPLY;
  sweep_nsamp = NSAMP_CAL;
  bool ok = sweep(false);                               // APPLY is off: raw readings
  sweep_nsamp = saved_nsamp;
  cal_status = saved_status;
  if (!ok) return false;
  if (cal_frequency0 != frequency0 || cal_frequency1 != frequency1 || cal_sweep_points != sweep_points) {
    cal_status = 0;
    cal_frequency0 = frequency0; cal_frequency1 = frequency1; cal_sweep_points = sweep_points;
  }
  cal_status &= how[type].clr;
  cal_status |= how[type].set;
  memcpy(cal_data[type], measured[0], sizeof cal_data[type]);
  return true;
}
#else
static void cal_collect(int type) {
  static const struct { uint16_t set, clr; } how[] = {
    [CAL_LOAD]  = {CALSTAT_LOAD,  (uint16_t)~(CALSTAT_APPLY)},
    [CAL_OPEN]  = {CALSTAT_OPEN,  (uint16_t)~(CALSTAT_ES | CALSTAT_ER | CALSTAT_APPLY)},
    [CAL_SHORT] = {CALSTAT_SHORT, (uint16_t)~(CALSTAT_ES | CALSTAT_ER | CALSTAT_APPLY)},
  };
  if (type < 0 || type > CAL_SHORT) return;            // one port: no THRU or ISOLATION here
  if (cal_frequency0 != frequency0 || cal_frequency1 != frequency1 || cal_sweep_points != sweep_points) {
    cal_status = 0;
    cal_frequency0 = frequency0; cal_frequency1 = frequency1; cal_sweep_points = sweep_points;
  }
  cal_status &= how[type].clr;
  cal_status |= how[type].set;
  sweep_nsamp = NSAMP_CAL;
  sweep(false);                                        // APPLY is off: raw readings
  sweep_nsamp = NSAMP_SWEEP;
  memcpy(cal_data[type], measured[0], sizeof cal_data[type]);
}
#endif
#ifdef DT_DEEPVNA
static bool cal_done(void) {
  // Require three standards on the same grid and a finite solution.
  const unsigned required = CALSTAT_LOAD | CALSTAT_OPEN | CALSTAT_SHORT;
  if ((cal_status & required) != required || sweep_points < 2 || sweep_points > SWEEP_POINTS_MAX ||
      cal_sweep_points != sweep_points || cal_frequency0 != frequency0 ||
      cal_frequency1 != frequency1 || frequency0 >= frequency1) return false;
  for (int i = 0; i < sweep_points; ++i) {
    float or_ = cal_data[CAL_OPEN][i][0] - cal_data[CAL_LOAD][i][0];
    float oi = cal_data[CAL_OPEN][i][1] - cal_data[CAL_LOAD][i][1];
    float sr = cal_data[CAL_SHORT][i][0] - cal_data[CAL_LOAD][i][0];
    float si = cal_data[CAL_SHORT][i][1] - cal_data[CAL_LOAD][i][1];
    float dr = or_ - sr, di = oi - si, den = dr*dr + di*di;
    if (!(den > 0) || !isfinite(den)) return false;
    float nr = or_ + sr, ni = oi + si;
    float er = (nr*dr + ni*di)/den, ei = (ni*dr - nr*di)/den;
    float tr = -((1+er)*sr - ei*si), ti = -((1+er)*si + ei*sr);
    float mag = tr*tr + ti*ti;
    if (!isfinite(er) || !isfinite(ei) || !(mag > 0) || !isfinite(mag)) return false;
  }
  if (!(cal_status & CALSTAT_LOAD)) eterm_set(ETERM_ED, 0, 0);
  if ((cal_status & CALSTAT_SHORT) && (cal_status & CALSTAT_OPEN)) { eterm_calc_es(); eterm_calc_er(-1); }
  else if (cal_status & CALSTAT_OPEN) {
    memcpy(cal_data[CAL_SHORT], cal_data[CAL_OPEN], sizeof cal_data[0]);
    cal_status &= ~CALSTAT_OPEN;
    eterm_set(ETERM_ES, 0, 0); eterm_calc_er(1);
  } else if (cal_status & CALSTAT_SHORT) { eterm_set(ETERM_ES, 0, 0); eterm_calc_er(-1); }
  cal_status |= CALSTAT_APPLY;
  return true;
}
#else
static void cal_done(void) {
  if (!(cal_status & CALSTAT_LOAD)) eterm_set(ETERM_ED, 0, 0);
  if ((cal_status & CALSTAT_SHORT) && (cal_status & CALSTAT_OPEN)) { eterm_calc_es(); eterm_calc_er(-1); }
  else if (cal_status & CALSTAT_OPEN) {
    memcpy(cal_data[CAL_SHORT], cal_data[CAL_OPEN], sizeof cal_data[0]);
    cal_status &= ~CALSTAT_OPEN;
    eterm_set(ETERM_ES, 0, 0); eterm_calc_er(1);
  } else if (cal_status & CALSTAT_SHORT) { eterm_set(ETERM_ES, 0, 0); eterm_calc_er(-1); }
  cal_status |= CALSTAT_APPLY;
}
#endif


// Readouts the analyzer asks the firmware for
#ifdef DT_DEEPVNA
#include "dt_s11_math.h"
#endif
static float linear(const float *v) { return sqrtf(v[0] * v[0] + v[1] * v[1]); }
static inline void vna_sincosf(float a, float *sn, float *cs) { a *= 2 * VNA_PI; *sn = sinf(a); *cs = cosf(a); }
static void dt_rereference(const float *v, float *o);   // in dt_analyzer.c
static float swr(int i, const float *v) {
  (void)i;
  float g[2]; dt_rereference(v, g);
#ifdef DT_DEEPVNA
  return dt_s11_swr(g[0],g[1]);
#else
  float x = linear(g);
  return x > 0.99f ? INFINITY : (1 + x) / (1 - x);
#endif
}
// Z = 50 (1 + G) / (1 - G)
static void z_of(const float *v, float *r, float *x) {
#ifdef DT_DEEPVNA
  dt_s11_z50(v,r,x);
#else
  float dr = 1 - v[0], di = -v[1], d = dr * dr + di * di;
  if (d < 1e-12f) d = 1e-12f;
  *r = 50 * ((1 + v[0]) * dr + v[1] * di) / d;
  *x = 50 * (v[1] * dr - (1 + v[0]) * di) / d;
#endif
}
static float resistance(int i, const float *v) { (void)i; float r, x; z_of(v, &r, &x); return r; }
static float reactance(int i, const float *v)  { (void)i; float r, x; z_of(v, &r, &x); return x; }

// Parts of NanoVNA-D that have nothing to do here
static void set_trace_type(int t, int ty, int ch) { (void)ch; trace[t].type = ty; }
static void set_trace_enable(int t, bool e) { trace[t].enabled = e; }
static void plot_set_measure_mode(int m) { (void)m; }
static void request_to_redraw(int f) { redraw_request |= (uint16_t)f; }
static void si5351_set_band_mode(uint16_t t) { (void)t; }
#ifdef DT_DEEPVNA
static void lcd_set_rotation(uint8_t r) { lcd_set_flipped(r == 1); }   // 1 = DT_ROT_PORTRAIT_ALT: turned over
static void lcd_set_flip(bool f) { (void)f; }
static void lcd_setBrightness(int b) { backlight_set(b); }
#else
static void lcd_set_rotation(uint8_t r) { (void)r; }
static void lcd_set_flip(bool f) { (void)f; }
static void lcd_setBrightness(int b) { (void)b; }        // backlight is simply on for now
#endif
static void ui_mode_normal(void) { ui_mode = UI_NORMAL; }

//------------------------------------------------------------------------------
// Battery, screen
//------------------------------------------------------------------------------
static int adc_vbat_read(void) {
  static uint32_t next; static int mv;
  uint32_t t = now_ms();
#ifdef DT_DEEPVNA
  // The DeepVNA's divider is about 1/11.1: the stock firmware turns the PC0 reading into
  // millivolts as counts x 10 x 3663 / 4095, i.e. pin millivolts x 11.1
  static bool sampled;
  if (!sampled || (int32_t)(t - next) >= 0) { mv = bat_pin_mv() * 111 / 10; next = t + 2000; sampled = true; }
#else
  if (!mv || (int32_t)(t - next) >= 0) {
    int pin = bat_pin_mv();
#ifdef DT_F1
    // Two dividers are in use. Hardware 2.2 puts half the battery on PC0 (1.5 to 2.1 V for a cell at
    // 3.0 to 4.2 V). Hardware 3.1 and 3.2 put about one eleventh on it: owners' probe readings were
    // 0.36 to 0.38 V on cells the stock firmware showed near 4.1 V (issue #52), which is why the gauge
    // read 0%. The two ranges cannot overlap, so the reading itself says which board this is. The
    // 11.3 is from those readings. On 3.2 it is 11.1, the factor the stock firmware 1.0.5 uses there
    // (found by inksmudge16, issue #52).
    int now_mv = pin < 800 ? pin * (hw_f1_is_32() ? 111 : 113) / 10 : pin * 2;
    // Owners saw the level wander by a few percent as screens changed (the cell sags a little under
    // load, and one eleventh of that is near the converter's step). Average over about 16 seconds.
    mv = mv ? (mv * 7 + now_mv + 4) / 8 : now_mv;
#else
    mv = pin * 2;                                    // PC0 sees half the battery
#endif
    next = t + 2000;
  }
#endif
  return mv;
}

// The layout is 480 x 798 real pixels on a 480 x 800 panel: centred, the edge colours carried into the one-line margins
#define UI_Y0 ((LCD_H - DT_DH) / 2)
static uint16_t unswap(uint16_t v) { return (uint16_t)((v >> 8) | (v << 8)); }
static void lcd_bulk(int x, int y, int w, int h) {
  if (y == 0) fill(0, 0, LCD_W, UI_Y0, unswap(spi_buffer[w - 1]));      // top right: the status bar's own colour
  lcd_blit_swapped(x, UI_Y0 + y, w, h, spi_buffer);
  if (y + h >= DT_DH) fill(0, UI_Y0 + DT_DH, LCD_W, LCD_H - UI_Y0 - DT_DH, unswap(spi_buffer[w * h - 1]));
}

//------------------------------------------------------------------------------
// Keys. Left, middle and right become the jog's up, push and down.
//------------------------------------------------------------------------------
#define KEY_DEBOUNCE_MS 20
#define KEY_LONG_MS     500
static int get_buttons(void) {
  int b = buttons();
  return (b & BTN_LEFT ? BUTTON_DOWN : 0) | (b & BTN_RIGHT ? BUTTON_UP : 0) | (b & BTN_MID ? BUTTON_PUSH : 0);
}
// A fresh press of each key since the last call
static uint16_t btn_check(void) {
  uint32_t now = now_ms();
  if (now - last_button_down_ticks < KEY_DEBOUNCE_MS) return 0;
  int cur = get_buttons(), down = cur & ~last_button;
  uint16_t st = 0;
  if (cur != last_button) last_button_down_ticks = now;
  last_button = (uint16_t)cur;
  if (down & BUTTON_PUSH) st |= EVT_BUTTON_SINGLE_CLICK;
  if (down & BUTTON_UP) st |= EVT_UP;
  if (down & BUTTON_DOWN) st |= EVT_DOWN;
  return st;
}
// After a push: a click when it is let go, or "long" once it has been held half a second
static uint16_t btn_wait_release(void) {
  uint32_t t0 = now_ms();
  for (;;) {
    chThdSleepMilliseconds(5);
    if (!(get_buttons() & BUTTON_PUSH)) { last_button &= (uint16_t)~BUTTON_PUSH; last_button_down_ticks = now_ms(); return EVT_BUTTON_SINGLE_CLICK; }
    if (now_ms() - t0 >= KEY_LONG_MS) return EVT_BUTTON_DOWN_LONG;
  }
}

//------------------------------------------------------------------------------
// Touch
//------------------------------------------------------------------------------
#define TC_X0 60                            // calibration targets, real pixels
#define TC_X1 420
#define TC_Y0 150
#define TC_Y1 650
static int touch_down, touch_px, touch_py;  // last position, real pixels
#ifdef DT_DEEPVNA
static bool touch_pending;
static int touch_event_x, touch_event_y;
#endif

static int touch_sample(void) {
  int rx, ry;
  if (!config.touch_ok || !touch_raw(&rx, &ry)) return 0;
#ifdef DT_DEEPVNA
  if ((unsigned)config.touch[0] > 1 || (unsigned)config.touch[1] > 4095 || (unsigned)config.touch[3] > 4095) return 0;
  for(int i=2;i<=4;i+=2) if(config.touch[i]<-4095 || config.touch[i]>4095 || (config.touch[i]>-400 && config.touch[i]<400)) return 0;
#endif
  int a = config.touch[0] ? ry : rx, b = config.touch[0] ? rx : ry;
  touch_px = TC_X0 + (a - config.touch[1]) * (TC_X1 - TC_X0) / config.touch[2];
  touch_py = TC_Y0 + (b - config.touch[3]) * (TC_Y1 - TC_Y0) / config.touch[4];
  return 1;
}
static bool dt_console_waiting(void) { return false; }   // this port has no console
static int touch_check(void) {
  int now = touch_sample();
  if (now && !touch_down) {                 // two readings that agree, so a glitch is not a tap
    int x = touch_px, y = touch_py;
    chThdSleepMilliseconds(3);
    if (!touch_sample() || abs(touch_px - x) > 24 || abs(touch_py - y) > 24) return EVT_TOUCH_NONE;
    touch_down = 1;
    return EVT_TOUCH_PRESSED;
  }
  if (!now && touch_down) {
#ifdef DT_DEEPVNA
    chThdSleepMilliseconds(3);
    if (touch_sample()) return EVT_TOUCH_DOWN;
#endif
    touch_down = 0; return EVT_TOUCH_RELEASED;
  }
  return now ? EVT_TOUCH_DOWN : EVT_TOUCH_NONE;
}
// DipStick wants the position on the H4's landscape grid and turns it upright itself
static void touch_position(int *x, int *y) {
#ifdef DT_DEEPVNA
  // Rotate real pixels before inverse scaling; DT_PX floors the physical boundary.
  int rx = lcd_flipped ? LCD_W-1-touch_px : touch_px;
  int ry = (lcd_flipped ? LCD_H-1-touch_py : touch_py) - UI_Y0;
  int px = rx<0 ? 0 : (2*(rx+1)-1)/DT_SCALE2;
  int py = ry<0 ? 0 : (2*(ry+1)-1)/DT_SCALE2;
#else
  int px = touch_px * 2 / DT_SCALE2, py = (touch_py - UI_Y0) * 2 / DT_SCALE2;
#endif
  if (px < 0) px = 0;
  if (px > 319) px = 319;
  if (py < 0) py = 0;
  if (py > DT_H - 1) py = DT_H - 1;
#ifdef DT_DEEPVNA
  if(lcd_flipped) { *x=DT_H-1-py; *y=px; return; }
#endif
  *x = py;
  *y = LCD_HEIGHT - 1 - px;
}

#ifdef DT_DEEPVNA
// Capture a debounced press once, before an RF sweep is interrupted. The UI
// consumes the original coordinates without re-reading a finger that may be gone.
static bool touch_event_poll(void) {
  if (!touch_pending && touch_check()==EVT_TOUCH_PRESSED) {
    touch_position(&touch_event_x,&touch_event_y);
    touch_pending=true;
  }
  return touch_pending;
}
static bool touch_event_take(int *x,int *y) {
  if (!touch_pending) return false;
  *x=touch_event_x; *y=touch_event_y; touch_pending=false;
  return true;
}
#endif

static void cross(int x, int y, uint16_t c) { fill(x - 24, y - 2, 49, 5, c); fill(x - 2, y - 24, 5, 49, c); }
// Three targets: top left, top right, bottom left. Any key skips (touch stays off until it is done).
#ifdef DT_DEEPVNA
void dt_ui_language(bool polish);
const char *dt_ui_translate(const char *text);
#define DV_UI_TEXT(s) (dt_ui_language(config._reserved[3] == 0xa1), dt_ui_translate(s))
#else
#define DV_UI_TEXT(s) (s)
#endif
static void ui_touch_cal_exec(void) {
#ifdef DT_DEEPVNA
  touch_pending=false;
  int was_flipped=lcd_flipped;
  lcd_set_flipped(0); // always calibrate raw coordinates in native portrait
  uint32_t start=now_ms();
  #define TC_CANCEL() (buttons() || now_ms()-start >= 30000u)
#endif
  static const int16_t tx[3] = {TC_X0, TC_X1, TC_X0}, ty[3] = {TC_Y0, TC_Y0, TC_Y1};
  int raw[3][2];
  fill(0, 0, LCD_W, LCD_H, C_BG);
  text(LCD_W / 2, 300, &dt_font_big, C_ACCENT, C_BG, 1, DV_UI_TEXT("Touch calibration"));
  text(LCD_W / 2, 350, &dt_font_body, C_TEXT, C_BG, 1, DV_UI_TEXT("Touch the centre of each yellow cross"));
  text(LCD_W / 2, 380, &dt_font_body, C_TEXT, C_BG, 1, DV_UI_TEXT("with a fingernail or stylus."));
  text(LCD_W / 2, 430, &dt_font_body, C_MUTED, C_BG, 1, DV_UI_TEXT("Any key: skip (keys still work everything)"));
#ifdef DT_DEEPVNA
  while (buttons()) { if(now_ms()-start>=1000u) goto out; chThdSleepMilliseconds(10); }
#else
  while (buttons()) chThdSleepMilliseconds(10);
#endif
  {
    // Opened by a tap on its Settings row: wait for that finger to lift, or the
    // first cross is taken from where the row was (a key still skips)
    int rx, ry;
    while (touch_raw(&rx, &ry) && !buttons()) {
#ifdef DT_DEEPVNA
      if(TC_CANCEL()) goto out;
#endif
      chThdSleepMilliseconds(10);
    }
#ifdef DT_DEEPVNA
    if(TC_CANCEL()) goto out;
#endif
    chThdSleepMilliseconds(150);
  }
  for (int s = 0; s < 3; s++) {
    cross(tx[s], ty[s], C_ACCENT);
    int held = 0, x = 0, y = 0;
    while (held < 8) {
#ifdef DT_DEEPVNA
      if(TC_CANCEL()) goto out;
#else
      if (buttons()) { while (buttons()) chThdSleepMilliseconds(10); goto out; }
#endif
      int rx, ry;
      if (touch_raw(&rx, &ry)) {
        if (held && (abs(rx - x) > 120 || abs(ry - y) > 120)) held = 0;
        x = rx; y = ry; held++;
      } else held = 0;
      chThdSleepMilliseconds(8);
    }
    raw[s][0] = x; raw[s][1] = y;
    cross(tx[s], ty[s], C_GOOD);
    int rx, ry;
    while (touch_raw(&rx, &ry)) {
#ifdef DT_DEEPVNA
      if(TC_CANCEL()) goto out;
#endif
      chThdSleepMilliseconds(10);
    }
    chThdSleepMilliseconds(150);
  }
  {
    // which raw axis moved between the two top targets?
    int swap = abs(raw[1][0] - raw[0][0]) < abs(raw[1][1] - raw[0][1]);
    int ux = swap ? 1 : 0, uy = swap ? 0 : 1;
    int bx = raw[1][ux] - raw[0][ux], by = raw[2][uy] - raw[0][uy];
    if (abs(bx) > 400 && abs(by) > 400) {
      config.touch[0] = swap; config.touch[1] = raw[0][ux]; config.touch[2] = bx;
      config.touch[3] = raw[0][uy]; config.touch[4] = by;
      config.touch_ok = 1;
#ifdef DT_DEEPVNA
      config._spare=0x71; // calibration normalized to native orientation
#endif
      config_save();
    }
  }
out:
#ifdef DT_DEEPVNA
  lcd_set_flipped(was_flipped);
  { int x,y; touch_down=touch_raw(&x,&y); }
  #undef TC_CANCEL
#endif
  last_button = (uint16_t)get_buttons();
  last_button_down_ticks = now_ms();
  request_to_redraw(REDRAW_ALL);
}

static void input_poll(void) {
  int rx, ry;
  if (get_buttons() != last_button) operation_requested |= OP_LEVER;
#ifdef DT_DEEPVNA
  if (encoder_pending()) operation_requested |= OP_LEVER;
#endif
#ifdef DT_DEEPVNA
  if(touch_event_poll()) operation_requested |= OP_TOUCH;
#else
  if (config.touch_ok && touch_raw(&rx, &ry)) operation_requested |= OP_TOUCH;
#endif
}

//------------------------------------------------------------------------------
// The DipStick modules themselves
//------------------------------------------------------------------------------
bool dt_ui_active(void);
bool dt_ui_draw(uint16_t redraw);
void dt_ui_start(void);
void dt_ui_enter(void);
#include "../vna_modules/dt_analyzer.c"
#include "../vna_modules/dt_ui.c"
#ifdef DT_DEEPVNA
// Only actions that cannot change the acquisition grid or RF configuration.
// Never build a model or draw while measured[] is being overwritten. Process
// bounded detents at point boundaries; their visual update follows the sweep.
// All ambiguous / simultaneous / button events use the normal abort path.
static bool dt_sweep_presentation_input(void) {
  if (!U.have || (U.view!=V_CHART && U.view!=V_CHECK) || get_buttons()!=0 || last_button!=0) return false;
  if ((U.view==V_CHART && (M.screen!=DT_SCR_CHART || M.chart_n<2)) ||
      (U.view==V_CHECK && (M.screen!=DT_SCR_CHECK || !M.curve_n))) return false;
  if (operation_requested==OP_LEVER) {
    int d=encoder_take(0);
    if (!d) return false;
    for (int n=0;n<4;n++) {
      int dir=d;
      if (DT_CFG_FLAGS & DT_FLAG_ROT_ALT) dir=-dir;
      if (DT_CFG_FLAGS & DT_FLAG_JOG_REV) dir=-dir;
      dt_nav_move_cached(dir);
      if (n==3 || get_buttons()!=0 || !(d=encoder_take(0))) break;
    }
    operation_requested &= ~OP_LEVER;
    return true;
  }
  if (operation_requested==OP_TOUCH && U.view==V_CHART && touch_pending) {
    int x,y;
    dt_touch_to_portrait(touch_event_x,touch_event_y,&x,&y);
    if (x<0 || x>=DT_W || y<DT_STATUS_H || y>=DT_H) return false;
    int mk=dt_chart_hit(&M,x,y); // last displayed geometry, not working samples
    bool chart_key=y>=DT_KEYS_Y && dt_key_at(&M,x)==3;
    if (mk<0 && !chart_key) return false;
    int lx,ly;
    if (!touch_event_take(&lx,&ly)) return false;
    encoder_take(1); // same touch priority as dt_ui_input()
    last_button=get_buttons(); last_button_down_ticks=now_ms();
    nav_pos=255; nav_edit=0;
    if (chart_key) U.chart=(U.chart+1)%DT_CHART_COUNT;
    else { U.mk=mk; U.mk_set=1; }
    U.dirty=true;
    operation_requested &= ~OP_TOUCH;
    return true;
  }
  return false;
}
#endif
#ifdef DV_UI_ABORT
// Cancel only between complete RF acquisitions, never during a Flash transaction.
// A touch that launched the measurement stays latched until released.
static bool dv_abort_poll(void) {
  if (dv_abort) return true;
  if (get_buttons() & BUTTON_PUSH) {
    if (!dv_push_down) { dv_push_down=true; dv_push_start=now_ms(); }
    else if (now_ms()-dv_push_start>=KEY_LONG_MS) dv_abort=true;
  } else dv_push_down=false;
  if (touch_check()==EVT_TOUCH_PRESSED) {
    int lx,ly,x,y;
    touch_position(&lx,&ly); dt_touch_to_portrait(lx,ly,&x,&y);
#ifdef SP6VWN_INT3B
    if(U.view==V_S21){if(DT_W-1-x>=DT_S21_KEYS_Y&&DT_W-1-x<DT_W&&y>=0&&y<DT_H&&dt_key_at(&M,y)==0)dv_abort=true;}
    else
#endif
    if (y>=DT_KEYS_Y && y<DT_H && dt_key_at(&M,x)==0) dv_abort=true;
  }
  return dv_abort;
}
#endif
#include "callsign.c"

static void drive_sector(uint32_t sector, uint8_t *buf) { spi_flash_read(sector * 512u, buf, 512); }

//------------------------------------------------------------------------------
#define SCB_VTOR     REG(0xE000ED08)
#define SYST_CSR     REG(0xE000E010)
#define NVIC_ICER(n) REG(0xE000E180 + 4 * (n))
#define NVIC_ICPR(n) REG(0xE000E280 + 4 * (n))

#ifdef DT_DEEPVNA
// Only the startup/crash screen uses direct LCD text. Fit every line to the panel.
static void dv_stop_line(int y, const dt_font_t *font, uint16_t color, const char *s) {
  const char *t = dt_ui_translate(s);
  if (text_width(font, t) > LCD_W - 16) font = &dt_font_small;
  text(LCD_W / 2, y, font, color, C_BG, 1, t);
}
static void dv_stop_message(int y, bool pl, const char *a, const char *b) {
  dt_ui_language(pl);
  dv_stop_line(y, &dt_font_big, C_BAD, a);
  dv_stop_line(y + 38, &dt_font_body, C_TEXT, b);
  dv_stop_line(y + 78, &dt_font_body, C_MUTED, "Hold the knob while powering on.");
  dv_stop_line(y + 104, &dt_font_body, C_MUTED, "Copy the stock update.bin to the drive.");
}
#endif
static void stop(const char *a, const char *b) {
  fill(0, 0, LCD_W, LCD_H, C_BG);
#ifdef DT_DEEPVNA
  if (dv_ui_language_ready) {
    dv_stop_message(320, config._reserved[3] == 0xa1, a, b);
  } else {
    // Fatal errors before config_load(): do not read/write Flash on a failing boot.
    // Both languages are shown because the stored preference is not available yet.
    dv_stop_message(220, false, a, b);
    dv_stop_message(410, true, a, b);
  }
  backlight_set(70); // fatal startup message must remain visible
#else
  text(LCD_W / 2, 320, &dt_font_big, C_BAD, C_BG, 1, a);
  text(LCD_W / 2, 370, &dt_font_body, C_TEXT, C_BG, 1, b);
  text(LCD_W / 2, 440, &dt_font_body, C_MUTED, C_BG, 1, "To go back to stock: power on holding the middle button");
  text(LCD_W / 2, 466, &dt_font_body, C_MUTED, C_BG, 1, "and copy the stock update.bin to the drive.");
#endif
  for (;;) delay_ms(100);
}

#ifdef DT_DEEPVNA
#define SCB_ICSR     REG(0xE000ED04)
#define EXTI_IMR_    REG(0x40010400)
#define EXTI_EMR_    REG(0x40010404)
#define EXTI_PR_     REG(0x40010414)
// Called from Default_Handler (startup.c) for an interrupt with no handler: switch its source off
uint32_t spurious_count;
void spurious_irq(uint32_t n) {
  n &= 0x1FF;
  spurious_count++;
  if (n == 15) { SYST_CSR &= ~2u; SCB_ICSR = 1u << 25; }        // SysTick: no tick interrupt, clear pending
  else if (n == 14) SCB_ICSR = 1u << 27;                       // PendSV
  else if (n >= 16) {
    uint32_t irq = n - 16;
    NVIC_ICER(irq / 32) = 1u << (irq % 32);
    NVIC_ICPR(irq / 32) = 1u << (irq % 32);
    if (irq == 23) EXTI_PR_ = 0xFFFFF;                         // EXTI 9..5 storm: clear and carry on
  }
}
#endif

#if defined(DT_FV2_REVC) || defined(DT_DEEPVNA)
// The processor hit a fault (startup.c comes here on a fresh stack): show where, to be photographed
__attribute__((noreturn)) void fault_show(const uint32_t *frame) {
#ifdef DT_DEEPVNA
  char b[32] = "PC ", *p = b + 3;
  if ((uint32_t)frame >= 0x20000000u && (uint32_t)frame <= 0x2000FFE0u) p = fmt_hex(p, frame[6], 8);
  memcpy(p, " CFSR ", 6);
  fmt_hex(p + 6, REG(0xE000ED28), 8);
  stop("Firmware fault", b);
#else
  char b[32] = "at ", *p = b + 3;
  if ((uint32_t)frame >= 0x20000000u && (uint32_t)frame <= 0x2000FFE0u) p = fmt_hex(p, frame[6], 8);
  memcpy(p, "  cause ", 8);
  fmt_hex(p + 8, REG(0xE000ED28), 8);
  stop("DipStick crashed", b);
#endif
  for (;;) {}
}
#endif

#ifdef DT_DEEPVNA
// Only the first transition out of a complete splash waits. RF and the normal
// menu preparation overlap the visible interval; diagnostic screens stay visible.
static void splash_finish(uint32_t started, bool *visible) {
  if (!*visible) return;
  while (now_ms() - started < SP6VWN_SPLASH_MS) delay_ms(5);
  *visible = false;
}
#endif
int main(void) {
  __asm volatile ("cpsid i");
  for (int n = 0; n < 3; n++) { NVIC_ICER(n) = 0xFFFFFFFF; NVIC_ICPR(n) = 0xFFFFFFFF; }
  SYST_CSR = 0;
#ifdef DT_DEEPVNA
  // the bootloader may leave interrupts pending that a plain NVIC clear does not reach
  for (int n = 3; n < 8; n++) { NVIC_ICER(n) = 0xFFFFFFFF; NVIC_ICPR(n) = 0xFFFFFFFF; }
  SCB_ICSR = (1u << 25) | (1u << 27);       // clear pending SysTick and PendSV
  EXTI_IMR_ = 0; EXTI_EMR_ = 0; EXTI_PR_ = 0xFFFFF;
#endif
  SCB_VTOR = 0x08010000;
#ifdef DT_DEEPVNA
  backlight_blank();
#endif
  int xtal = hw_clock_init();
  hw_gpio_init();
  lcd_init();
  dt_fv2_set_lcd(lcd_id);
  time_init();
  bat_init();
  touch_init();
#ifndef DT_DEEPVNA
  fill(0, 0, LCD_W, LCD_H, C_BG);
#endif
#ifdef DT_DEEPVNA
  if (!xtal) {
    extern int hw_xtal_khz;
    char b[56] = "f = ", *q = fmt_int(b + 4, hw_xtal_khz);
    strcpy(q, " kHz / 12288 kHz");
    stop(hw_xtal_khz ? "Unexpected clock crystal" : "Clock crystal not running", hw_xtal_khz ? b : "Measurement unavailable.");
  }
  encoder_init();
  __asm volatile ("cpsie i");               // only the encoder's interrupt is switched on
#else
  if (!xtal) stop("Clock crystal not running", "DipStick cannot measure without it.");
#endif
#ifdef DT_DEEPVNA
  // Recover persistent data before any RF initialization, which may fail.
  journal_replay();
  config_load();
  dv_ui_language_ready = true;
  dt_apply_rotation();
  dt_render_splash();
  backlight_set(config._brightness ? config._brightness : 70);
  uint32_t splash_start = now_ms();
  bool splash_visible = true;
#else
  text(LCD_W / 2, 380, &dt_font_big, C_ACCENT, C_BG, 1, "DipStick");
#endif
  int rf = rf_init();
#ifndef DT_DEEPVNA
  if (!(rf & RF_ADC_RUNNING)) stop("Receiver sampling did not start", "Please report this.");
#endif
#ifdef DT_FV3                               // never run on a real unit: say what was found, for reports
  text(LCD_W / 2, 440, &dt_font_body, C_MUTED, C_BG, 1, "Experimental build for the NanoVNA-F V3");
  text(LCD_W / 2, 466, &dt_font_body, C_TEXT, C_BG, 1, rf_v3_lmx() ? "Synthesizers: LMX type" : "Synthesizers: MAX type");
  if (!(rf & RF_SI5351_FOUND)) text(LCD_W / 2, 492, &dt_font_body, C_BAD, C_BG, 1, "Signal source does not answer");
  delay_ms(3000);
#endif
#ifdef DT_F1                                // never run on a real unit: say so, for reports
  text(LCD_W / 2, 440, &dt_font_body, C_MUTED, C_BG, 1, "Experimental build for the original NanoVNA-F");
  { // signal levels at 10 MHz, for reports: both should be well above the noise with nothing connected
    rf_meas_t m; char b[48], *p = b;
    rf_set_freq(10000000u);
    rf_measure(&m, 480);
    memcpy(p, "Signal check: ref ", 18); p += 18;
    p = fmt_int(p, (int32_t)rf_level_db(&m.ref, 480));
    memcpy(p, " dB, port ", 10); p += 10;
    p = fmt_int(p, (int32_t)rf_level_db(&m.dut, 480));
    memcpy(p, " dB", 4);
    text(LCD_W / 2, 466, &dt_font_body, m.ok ? C_TEXT : C_BAD, C_BG, 1, m.ok ? b : "Signal check: no samples");
  }
  delay_ms(4000);
#endif
#ifdef DT_DEEPVNA
  if ((rf & RF_CODEC_MISSING) || !(rf & RF_SI5351_FOUND) || !(rf & RF_ADC_RUNNING)) {
    splash_finish(splash_start, &splash_visible);
    fill(0, 0, LCD_W, LCD_H, C_BG);
    if (!(rf & RF_SI5351_FOUND)) text(LCD_W / 2, 470, &dt_font_body, C_BAD, C_BG, 1, DV_UI_TEXT("Signal source (Si5351) does not answer"));
    if (rf & RF_CODEC_MISSING) text(LCD_W / 2, 500, &dt_font_body, C_BAD, C_BG, 1, DV_UI_TEXT("Receiver codec does not answer"));
    if (!(rf & RF_ADC_RUNNING)) text(LCD_W / 2, 410, &dt_font_body, C_BAD, C_BG, 1, DV_UI_TEXT("DMA start failed; retrying"));
    delay_ms(4000);
  }
#endif
#ifdef DT_FV2_REVC
  if (!(rf & RF_SI5351_FOUND)) {            // carry on: the screens can still be tried
    text(LCD_W / 2, 440, &dt_font_body, C_BAD, C_BG, 1, "Signal source does not answer");
    delay_ms(3000);
  }
#endif

#ifndef DT_DEEPVNA
  config_load();
#endif
#ifdef DT_DEEPVNA
  if (journal_pending >= 0) {
    splash_finish(splash_start, &splash_visible);
    fill(0, 0, LCD_W, LCD_H, C_BG);
    text(LCD_W / 2, 530, &dt_font_body, C_BAD, C_BG, 1, DV_UI_TEXT("Flash recovery pending"));
    text(LCD_W / 2, 560, &dt_font_small, C_BAD, C_BG, 1, DV_UI_TEXT("Do not update firmware. Restart to retry."));
    delay_ms(3500);
  }
#endif
  #ifdef SP6VWN_CAL_STORAGE
  s11_refresh();
#endif
  if (load_properties(0)) {                 // like NanoVNA-D: start on the first saved calibration, if there is one
    set_sweep_points(101);
    frequency0 = 13825000; frequency1 = 14525000;
  }
#ifdef DT_DEEPVNA
  // Old calibration may have been taken with the panel flipped. Do not trust it.
  if(config._spare!=0x71) config.touch_ok=0;
  if (!config.touch_ok) splash_finish(splash_start, &splash_visible);
#endif
  if (!config.touch_ok) ui_touch_cal_exec();

#if !defined(DT_FV3) && !defined(DT_F1)     // how the V3's and the original F's drive chips are wired has not been checked
  callsign_read(drive_sector, (uint8_t *)spi_buffer);
#endif
  dt_ui_start();
#ifdef DT_DEEPVNA
  splash_finish(splash_start, &splash_visible);
#endif
  redraw_request = REDRAW_ALL;
  for (;;) {
#ifdef DT_DEEPVNA
    input_poll();
    bool live=U.view==V_CHECK || U.view==V_TUNE || U.view==V_CHART;
    bool attempted=live && !operation_requested;
    bool completed = attempted && sweep(true);
#else
    bool completed = sweep(true);
#endif
#ifdef DT_DEEPVNA
    // Resolve the working buffer before dispatch: dt_ui_input() can render
    // and build intermediate models, including a transition into HELP.
    saved_snapshot_input = attempted && !completed && dt_sweep_cut && U.view==V_CHECK && saved_snapshot_valid;
    live_input_previous_frame = attempted && U.view==V_CHART && M.chart_n>=2;
    if (attempted) {
      dt_sweep_fresh = completed;
      // Do not repeatedly repaint an already empty display on RF failures.
      if (completed || U.have || U.tune_have || saved_snapshot_valid || (redraw_request & REDRAW_PLOT))
        dt_ui_update_plot(false); // preserve the last displayed SAVE snapshot during input
      redraw_request &= ~REDRAW_PLOT;
    }
#else
    if (completed) dt_sweep_fresh = true;
#endif
    input_poll();
    dt_ui_input();
    operation_requested = OP_NONE;
#ifdef DT_DEEPVNA
    saved_snapshot_input = false;
    live_input_previous_frame = false;
    if (attempted && !completed) saved_snapshot_valid = false;
    live=U.view==V_CHECK || U.view==V_TUNE || U.view==V_CHART;
    if (!live) redraw_request &= ~REDRAW_PLOT;
    if (!attempted) delay_ms(5);
#else
    if (completed) redraw_request |= REDRAW_PLOT;
#endif
    redraw_request |= REDRAW_BATTERY;
    if (dt_ui_draw(redraw_request)) redraw_request = 0;
  }
}
