/* VNAxis adaptation by SP6VWN. Modification reference date: 2026-12-27.
 * Notice added 2026-12-31; reference date is not a claim of the last edit.
 * Existing upstream attribution and license terms remain unchanged. */
/*
 * Dude Tested full-screen interface (portrait, ports on top).
 *
 * Included at the end of ui.c so it can use the button and touch helpers.
 * Screens are drawn by dt_screens.c from a dt_model_t that this file fills
 * from the live firmware state. On the H4 this is the whole interface: the
 * NanoVNA-D Classic screens are not built (see dt_plot.c).
 *
 * GPL v3 or later, same as NanoVNA-D.
 */
#ifdef __DT_UI__
#include "dt_screens.h"

void lcd_set_rotation(uint8_t r);
void lcd_set_flip(bool flip);
#define DT_ROT_PORTRAIT      3     // MADCTL MX: ports on top (H4 turned a quarter turn clockwise)
#define DT_ROT_PORTRAIT_ALT  1     // the other portrait orientation, selectable in Settings

// Settings kept in the config's spare bytes, so the config layout does not change
#define DT_CFG_THEME     config._reserved[0]
#define DT_CFG_FLAGS     config._reserved[1]
#ifdef DT_DEEPVNA
#define DT_CFG_LANG      config._reserved[3]  // 0xa1 = PL, anything else = EN; unchanged config layout
#define DT_LANG_PL       0xa1
#endif
#define DT_CFG_BAND      config._reserved[2]   // bits 0-4: last band used + 1 (0 = none). Bits 5-6: custom VF. Bit 7: ITU
#define DT_FLAG_ROT_ALT  0x01
#define DT_FLAG_JOG_REV  0x02
#define DT_FLAG_ITU0     0x04      // ITU region bit 0 (was Classic Mode; ignored legacy bit reused)
#define DT_FLAG_IMPORTED 0x08      // stock-layout calibrations already looked for
#define DT_FLAG_METRES   0x20      // Cable Check in metres (default feet)
#define DT_FLAG_VF_CUSTOM 0x40     // Cable Check uses a typed velocity factor, not a coax in the list
#define DT_FLAG_VF_B4    0x80      // custom VF hundredths, bit 4
// Custom velocity factor is 0.00-0.99 (two digits). The config has no spare byte, so the
// hundredths are split across bits that the other settings do not use:
//   bits 0-3  theme high nibble (that nibble is the coax index when custom is off)
//   bit 4     DT_FLAG_VF_B4
//   bit 5     DT_CFG_BAND bit 0x20
//   bit 6     DT_CFG_BAND bit 0x40
// ITU region: FLAGS bit 0x04 + BAND bit 0x80, see dt_itu_load()
#define DT_BAND_MASK     0x1F
#define DT_BAND_VF_MASK  0x60
#define DT_BAND_ITU1     0x80
#define DT_BAND_NUM      (DT_CFG_BAND & DT_BAND_MASK)
#define DT_SET_BAND(n)   (DT_CFG_BAND = (uint8_t)((DT_CFG_BAND & ~DT_BAND_MASK) | ((n) & DT_BAND_MASK)))
#define DT_FLAG_CLASSIC  DT_FLAG_ITU0   // old name kept for the sim's legacy-flag test
// Theme byte: low nibble theme, high nibble Cable Check coax type
#ifdef DT_DEEPVNA
// Persisted IDs: 0=DARK, 2=LIGHT, 5=BLUE (new). Unknown/retired IDs fall back to DARK.
#define DT_THEME_IDX ((DT_CFG_THEME & 0x0F) == 2 ? 1 : (DT_CFG_THEME & 0x0F) == 5 ? 2 : 0)
#else
#define DT_THEME_IDX     ((DT_CFG_THEME & 0x0F) % DT_THEME_COUNT)
#endif
#define DT_COAX_IDX      ((DT_CFG_THEME >> 4) % DT_COAX_COUNT)

enum { V_MENU, V_CHECK, V_MULTI, V_GROUPS, V_BANDS, V_CAL_SETUP, V_CAL_STEP, V_CAL_DONE, V_SETTINGS, V_ABOUT, V_SAVED, V_TUNE, V_KEYPAD, V_CHART, V_CABLE, V_HELP, V_CABLE_TBL, V_COAXT, V_ADV
#ifdef DT_DEEPVNA
  , V_FERRITE
#endif
#ifdef SP6VWN_S21_CAL
  , V_S21_CAL
#ifdef SP6VWN_INT3B
  , V_S21
#endif
#endif
};


#ifdef SP6VWN_S21_CAL
static bool s21_cal_t_ready,s21_cal_i_ready,s21_cal_busy;
#ifdef SP6VWN_INT3B
static uint8_t sc_stage;
static uint16_t sc_failed;
static bool sc_error;
static void sc_begin(void);
static void sc_set_stage(uint8_t stage);
#endif
static s21_cal_header s21_saved_header;
static s21_cal_disk s21_saved_state;
static const char *s21_cal_note;
static unsigned s21_cal_count;
static bool s21_verify_done;
static float s21_verify_db,s21_verify_phase;
static void dt_s21_cal_open(void);
static void dt_s21_cal_measure(bool isolation);
static void dt_s21_cal_save(void);
static void dt_s21_cal_verify(void);
#ifdef SP6VWN_INT3B
static uint32_t s21_lo=S21_CAL_LO,s21_hi=S21_CAL_HI;
static uint8_t s21_range,s21_phase,s21_scale,s21_filter_view;
static uint8_t filter_results,filter_type,choke_view,choke_scale,choke_page;
static uint16_t s21_n=S21_CAL_N,s21_weak,s21_count,s21_drawable;
static s21_cal_disk s21_grid_cal;
static bool s21_have,s21_busy,s21_corrected,s21_isolin;
#include "dt_markers.h"
#include "dt_rf_analysis.h"
static uint8_t s21_function,s21_s11_cal;
/* One bit per measured point; not a second RF/calibration buffer. */
static uint8_t s21_s11_mask[(MEASURE_POINTS_MAX+7)/8];
static uint16_t s21_marker[DT_MARKERS];
static uint8_t s21_marker_mask=1,s21_marker_active;
static bool s21_marker_edit;
static int8_t s21_delta=-1;
static unsigned dt_trace_px(void){uint8_t v=config._band_mode;return (v&0xF0)==0xA0&&(v&3u)&&(v&4u)?2:1;}
static const char *s21_note;
static void dt_s21_open(void),dt_s21_measure(void),dt_s21_range_next(void),dt_s21_cal_grid_next(void);
static void dt_s21_grid_update(void);
#endif
static int dt_s21_cal_row(void); // after the optional This band only row
#endif

// Main menu entries
// Cable Check coax types: velocity factor (typical; foam and solid versions differ)
static const struct { const char *name; float vf; } dt_coax[] = {
  {"RG-58", 0.66f}, {"RG-8X", 0.78f}, {"RG-213", 0.66f}, {"LMR-240", 0.84f},
  {"LMR-400", 0.85f}, {"RG-174", 0.66f}, {"RG-316", 0.69f}, {"RG-6", 0.85f}, {"RG-59", 0.66f},
};
#define DT_COAX_COUNT ((int)(sizeof dt_coax / sizeof dt_coax[0]))
#define DT_VF_MIN 30                 // custom velocity factor: 0.30 or more (real coax is about 0.60-0.95)
static int dt_vf_on(void) { return (DT_CFG_FLAGS & DT_FLAG_VF_CUSTOM) != 0; }
static int dt_vf_hh(void) {          // 0-99, only meaningful while dt_vf_on()
  int v = (DT_CFG_THEME >> 4) & 0x0F;
  if (DT_CFG_FLAGS & DT_FLAG_VF_B4) v |= 0x10;
  if (DT_CFG_BAND & 0x20) v |= 0x20;
  if (DT_CFG_BAND & 0x40) v |= 0x40;
  return v > 99 ? 99 : v;
}
static char *dt_cat(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }

// Cable Check loss table: one frequency per band
static const struct { const char *name; freq_t f; } dt_loss_tbl[] = {
  {"160m", 1850000}, {"80m", 3650000}, {"40m", 7150000}, {"20m", 14175000}, {"15m", 21225000},
  {"10m", 28500000}, {"6m", 50300000}, {"2m", 146000000}, {"1.25m", 223500000}, {"70cm", 440000000},
  {"LoRa 868", 868000000}, {"LoRa 915", 915000000},
};
#define DT_LOSS_TBL ((int)(sizeof dt_loss_tbl / sizeof dt_loss_tbl[0]))
#define DT_C_MPS      299792458.0f

// The main menu holds what a first-time user needs. Charts and tests that go deeper sit one
// level down, under Advanced, so new ones never crowd the first screen.
enum { M_CHECK, M_MULTI, M_TUNE, M_SWR, M_CABLE,
#ifdef SP6VWN_INT3B
       M_COAXT,
#endif
       M_SAVED, M_CAL, M_ADV, M_SETTINGS, M_COUNT };
enum { A_SMITH, A_RX,
#ifdef SP6VWN_INT3B
  A_S21, A_FILTER, A_CHOKE,
#else
  A_COAXT,
#endif
#ifdef DT_DEEPVNA
  A_FERRITE,
#endif
  A_COUNT };   // the SWR Chart is on the main menu: an SWR curve is a beginner's view too
#define DT_VERSION "DT-1.17"      // shown on the About screen (H4 and V2 builds)
#define DT_FV2_VERSION "V0.17"    // the NanoVNA-F V2 port's own version (the same number is in NANOVNA_F_V2/Makefile)
#if defined(DT_FV2)
#if defined(DT_DEEPVNA)           // DeepVNA 101: its own version number (the same number is in NANOVNA_F_V2/Makefile)
#undef DT_FV2_VERSION
#include "sp6vwn_version.h"
#define DT_FV2_VERSION SP6VWN_FW_VERSION
#define DT_FV2_NAME "FW "
#elif defined(DT_FV3)             // NanoVNA-F V3: its own version number (the same number is in NANOVNA_F_V2/Makefile)
#undef DT_FV2_VERSION
#define DT_FV2_VERSION "V0.2"
#define DT_FV2_NAME "NanoVNA-F V3 port "
#elif defined(DT_F1)              // original NanoVNA-F: its own version number (the same number is in NANOVNA_F/Makefile)
#undef DT_FV2_VERSION
#define DT_FV2_VERSION "V0.2"
#define DT_FV2_NAME "NanoVNA-F port "
#elif defined(DT_FV2_REVC)
#define DT_FV2_NAME "NanoVNA-F V2 Rev.C "
#else
#define DT_FV2_NAME "NanoVNA-F V2 port "
#endif
// About line with the screen ID added, filled in by the port at start-up (dt_fv2_set_lcd). The ID
// is what tells the F V2's different LCD panels apart, so it is the first thing to ask for in a report.
static char dt_fv2_about[56];
// callsign.txt from the update drive, for the main menu: read once at start-up (NANOVNA_F_V2/callsign.c).
// Longer files are ignored, as the stock firmware does.
#define DT_OWNER_MAX 50
static char dt_owner[DT_OWNER_MAX + 1];   // "" = none
static void dt_fv2_set_lcd(const uint8_t id[3]) {
  static const char base[] = DT_FV2_VERSION " \x80 LCD ", hex[] = "0123456789ABCDEF";
  char *q = dt_fv2_about;
  for (const char *b = DT_FV2_NAME; *b;) *q++ = *b++;
  for (const char *b = base; *b;) *q++ = *b++;
  for (int k = 0; k < 3; k++) { *q++ = hex[id[k] >> 4]; *q++ = hex[id[k] & 15]; }
  *q = 0;
}
#endif
// Settings entries
#if defined(DT_DEEPVNA)
// DeepVNA 101: like the F V2 (no SD card, no H4 generator chip, its own U-disk bootloader), but
// with a dimmable backlight and a screen that can be turned over. Entries past S_COUNT are never listed.
enum { S_THEME, S_BRIGHT, S_SCREEN, S_JOG, S_TOUCH, S_REF, S_ITU, S_LANG,
#ifdef SP6VWN_INT3A
 S_POINTS,
#ifdef SP6VWN_INT3B
 S_TRACE_WIDTH,
#endif
#endif
 S_ABOUT, S_COUNT, S_GEN = S_COUNT, S_BACKUP, S_RESTORE, S_DFU };
#elif defined(DT_FV2)
// NanoVNA-F V2: no SD card, no H4 generator chip, firmware goes in through its own
// U-disk bootloader, and the screen has one way up. Entries past S_COUNT are never
// listed (their code stays as is); they reuse S_COUNT's number on, so every index
// stays inside M.items[].
enum { S_THEME, S_JOG, S_TOUCH, S_REF, S_ITU, S_ABOUT, S_COUNT, S_BRIGHT = S_COUNT, S_SCREEN, S_GEN, S_BACKUP, S_RESTORE, S_DFU };
#elif defined(DT_V2)
// V2_2: no dimmable backlight, no SD card, no H4 generator chip: those entries
// sit past S_COUNT, so they are never listed (their code stays as is). They
// start at S_COUNT's own number so the last one stays inside M.items[].
enum { S_THEME, S_SCREEN, S_JOG, S_TOUCH, S_REF, S_ITU, S_DFU, S_ABOUT, S_COUNT, S_BRIGHT = S_COUNT, S_GEN, S_BACKUP, S_RESTORE };
#else
enum { S_THEME, S_BRIGHT, S_SCREEN, S_JOG, S_TOUCH, S_REF, S_ITU, S_GEN, S_BACKUP, S_RESTORE, S_DFU, S_ABOUT, S_COUNT };
#endif

// ITU region code: FLAGS 0x04 = bit 0, BAND 0x80 = bit 1.
//   0 = Region 2 (virgin), 1 = Region 2 (0x04 alone is the old Classic Mode flag,
//   so units upgraded from DT-0.4/0.5 stay on Region 2), 2 = Region 1, 3 = Region 3
static int dt_itu_load(void) {
  int c = ((DT_CFG_FLAGS & DT_FLAG_ITU0) ? 1 : 0) | ((DT_CFG_BAND & DT_BAND_ITU1) ? 2 : 0);
  return c == 2 ? DT_ITU_R1 : c == 3 ? DT_ITU_R3 : DT_ITU_R2;
}
static void dt_itu_store(int r) {
  DT_CFG_FLAGS &= (uint8_t)~DT_FLAG_ITU0;
  DT_CFG_BAND &= (uint8_t)~DT_BAND_ITU1;
  if (r == DT_ITU_R1) DT_CFG_BAND |= DT_BAND_ITU1;
  else if (r == DT_ITU_R3) { DT_CFG_BAND |= DT_BAND_ITU1; DT_CFG_FLAGS |= DT_FLAG_ITU0; }
}

typedef struct { const char *name, *span; freq_t lo, hi; uint8_t slot; } dt_calrange_t;
static const dt_calrange_t dt_cal_ranges[] = {
#ifdef SP6VWN_CAL_STORAGE
  {"LW", "50 kHz\x83" "1.5 MHz", 50000,1500000,5},
  {"HF", "1.5\x83" "30 MHz",1500000,30000000,0},
  {"VHF", "30\x83" "300 MHz",30000000,300000000,1},
  {"UHF 300-600", "300\x83" "600 MHz",300000000,600000000,2},
  {"UHF 600-1000", "600\x83" "1000 MHz",600000000,1000000000,6},
  {"1-1.5 GHz", "1\x83" "1.5 GHz",1000000000,1500000000,3},
};
#define DT_CAL_PRESETS 6
#define DT_CAL_BAND_SLOT 4
#else
#ifdef DT_DEEPVNA
  {"LW", "50 kHz\x83" "1.5 MHz", 50000, 1500000, 5},
#endif
  {"HF ALL",    "1.5\x83" "31 MHz",    1500000,   31000000, 0},
  {"VHF/UHF",   "45\x83" "475 MHz",   45000000,  475000000, 1},
  {"LoRa/33cm", "800\x83" "1000 MHz", 800000000, 1000000000, 2},
#ifdef DT_V2
#ifdef DT_F1
  {"1-1.3 GHz", "1\x83" "1.3 GHz",     1000000000U, 1300000000U, 3},   // original NanoVNA-F: 23cm and ADS-B 1090
#else
#ifdef DT_DEEPVNA
  {"1-1.5 GHz", "1\x83" "1.5 GHz",     1000000000U, 1500000000U, 3},   // 23cm, ADS-B (the DeepVNA stops at 1.5 GHz)
#else
  {"1-3 GHz",   "1\x83" "3 GHz",       1000000000U, 3000000000U, 3},   // 23cm, ADS-B, 2.4 GHz
#endif
#endif
};
#ifdef DT_DEEPVNA
#define DT_CAL_PRESETS 5
#define DT_CAL_BAND_SLOT 4
#else
#define DT_CAL_PRESETS 4
#define DT_CAL_BAND_SLOT (SAVEAREA_MAX - 1)
#endif   // "This band only" (5 slots on the SAA-2N)
#else
};
#define DT_CAL_PRESETS 3
#endif
#endif /* SP6VWN_CAL_STORAGE */

static const struct { const char *name, *span; uint8_t first, count; } dt_groups[] = {
  {"HF",             "160m\x83" "10m",   DT_BAND_HF_FIRST,   DT_BAND_VU_FIRST - DT_BAND_HF_FIRST},
  {"VHF / UHF",      "6m\x83" "23cm",    DT_BAND_VU_FIRST,   DT_BAND_LORA_FIRST - DT_BAND_VU_FIRST},
  {"LoRa / ISM",     "433 \x80 868 \x80 915", DT_BAND_LORA_FIRST, DT_BAND_SVC_FIRST - DT_BAND_LORA_FIRST},
  {"Other services", "Air \x80 Marine \x80 GMRS \x80 CB", DT_BAND_SVC_FIRST, DT_BAND_COUNT - DT_BAND_SVC_FIRST},
};
#define DT_GROUPS 4

#define DT_MULTI_MAX 10
#ifdef DT_DEEPVNA
#include "dt_ferrite.h"
#endif
static struct {
  bool active, dirty, have;
  uint8_t view, sel, group;
  uint8_t cal_range;               // 0..2 presets, 3 = this band only
  uint8_t cal_step, cal_done, cal_warn, cal_busy, cal_save_bad;
  dt_result_t res;
  // multi-band scan
  uint8_t multi_group, multi_busy, multi_n;
  uint8_t multi_state[DT_MULTI_MAX];   // 0 not scanned, 1 measured, 2 no calibration, 3 scanning
  float   multi_swr[DT_MULTI_MAX];
  freq_t  multi_f[DT_MULTI_MAX];
  // saved results
  uint16_t cmp_seq;                    // saved result drawn in Antenna Check, 0 = none
  uint8_t del_armed;                   // DELETE pressed once, press again to delete
  uint8_t sd_armed;                    // Restore pressed once, press again to restore
  uint8_t cal_armed;                   // This band only would replace a calibration another band uses: START again
  const char *sd_msg;                  // result of the last SD backup / restore
  uint8_t band_save;                   // band changed with the arrows, not saved yet
  uint8_t chart, mk_set;
  uint16_t mk;           // chart type, marker sample, marker placed by the user
  uint8_t chart_adv;                   // the chart was opened from Advanced: back returns there, not to the main menu
  uint8_t help_from, help_sel;         // the screen a help page was opened from
  uint8_t dfu_armed;
  uint8_t about_taps;                  // taps on the About screen (easter egg at 5)                   // Settings > Firmware update pressed once
  // cable check
#ifdef DT_DEEPVNA
  uint8_t cab_status, cab_status_valid, cx_status;
#endif
  uint8_t cab_busy, cab_nocal, cab_pick, cab_pick_sel;   // cab_pick: coax selector box is up
  // coax test: step 0 length, 1 open, 2 short, 3 results
  uint8_t cx_step, cx_lstep, cx_err, cx_busy;
  int16_t cx_len10;                    // real length in tenths of a foot or metre, 0 = not given
  float cx_z0;
  dt_cable_t cx;
  uint8_t vf_edit, vf_n, vf_d0, vf_d1, vf_key, vf_err;  // custom velocity factor: 0.XX
  dt_cable_t cab;
  float cab_loss_hf, cab_loss_vhf, cab_loss_band;
  float cab_tbl[DT_LOSS_TBL];          // loss per dt_loss_tbl entry, < 0 = not measured
  int8_t cab_band;                     // band whose loss is in cab_loss_band, -1 none
  systime_t band_time;                 // when it changed
  // tune mode
  freq_t tune_f;
  uint8_t tune_step, tune_have;
  int8_t tune_cal;                     // calibration slot covering tune_f, -1 none
  float tune_swr, tune_r, tune_x, tune_best;
  // frequency keypad (Tune Mode, and Antenna Check's TARGET)
  char kp[DT_KP_LEN + 1];
  uint8_t kp_target;                   // the keypad was opened from Antenna Check, to type the TARGET (issue #68)
  const char *kp_err;
#ifdef DT_DEEPVNA
  freq_t fe_f;
  uint8_t fe_turns, fe_step, fe_state;
  dt_ferrite_result_t fe;
#endif
} U;
static char dt_cal_warn[64];                       // what dt_cal_start() found ("Replaces what " + band + " and others use. START again.")

static const freq_t dt_tune_steps[] = {100, 1000, 10000, 100000, 1000000};
#define DT_TUNE_STEPS (int)(sizeof dt_tune_steps / sizeof dt_tune_steps[0])

static dt_model_t M;
#ifdef DT_DEEPVNA
static uint8_t nav_pos = 255, nav_edit, nav_body_prev = 255, nav_keys_prev = 255;
static uint8_t help_nav_pos, help_nav_edit, help_nav_body, help_nav_keys;
static uint16_t del_seq;
static bool saved_snapshot_valid;
// Scope: only the input that interrupted the live sweep may save the last
// displayed complete snapshot, never the overwritten working RF buffer.
static bool saved_snapshot_input, saved_snapshot_pending;
static bool live_input_previous_frame;
static void dt_nav_model(void);
static void dt_help_open(void);
#endif
#ifndef SP6VWN_CAL_STORAGE
#define cal_info_t properties_t
#define get_cal_info get_properties
#endif
static char dt_cal_name[24];
static char dt_multi_txt[DT_MULTI_MAX][20];

bool dt_ui_active(void) { return U.active; }

//------------------------------------------------------------------------------
// Helpers
//------------------------------------------------------------------------------
static int8_t dt_battery_pct(int v) {
  if (v <= 0) return -1;
  int p = (v - 3200) * 100 / (4100 - 3200);
  return p < 0 ? 0 : p > 100 ? 100 : p;
}

static bool dt_cal_ok(void) { return (cal_status & CALSTAT_APPLY) != 0; }
// For the status bar: 1 calibrated, 2 a built-in starter (approximate), 0 none
static int dt_cal_state(void) { return !dt_cal_ok() ? 0 : current_props._reserved == DT_CAL_STARTER ? 2 : 1; }
// The same for a saved slot (-1: none)
static int dt_slot_state(int slot) {
  const cal_info_t *p = slot >= 0 ? get_cal_info(slot) : NULL;
  return !p || !(p->_cal_status & CALSTAT_APPLY) ? 0 : p->_reserved == DT_CAL_STARTER ? 2 : 1;
}
// Any calibration made on this unit (not a built-in starter)?
static bool dt_own_cal(void) {
  for (int id = 0; id < SAVEAREA_MAX; id++) {
    const cal_info_t *p = get_cal_info(id);
    if (p && (p->_cal_status & CALSTAT_APPLY) && p->_reserved != DT_CAL_STARTER) return true;
  }
  return false;
}

// Name for a saved slot: preset name if it is one of ours, else "SLOT n". One buffer per slot:
// the band list keeps the pointer for every row, so a shared one showed every row the last slot.
static const char *dt_slot_name(int slot) {
  static char name[SAVEAREA_MAX][8];
  if (slot < 0 || slot >= SAVEAREA_MAX) return NULL;
  char *buf = name[slot];
  { const cal_info_t *p = get_cal_info(slot);
    if (p && p->_reserved == DT_CAL_STARTER) return "STARTER"; }
  for (int i = 0; i < DT_CAL_PRESETS; i++)
    if (dt_cal_ranges[i].slot == slot) {
      const cal_info_t *p = get_cal_info(slot);
      if (p && p->_cal_frequency0 == dt_cal_ranges[i].lo && p->_cal_frequency1 == dt_cal_ranges[i].hi)
        return dt_cal_ranges[i].name;
    }
  const cal_info_t *p = get_cal_info(slot);
  if (p && p->_reserved == DT_CAL_IMPORTED) return "IMPORTED";
  if (p && p->_reserved == DT_CAL_FROM_SD) return "FROM SD";
  memcpy(buf, "SLOT ", 5);
  dt_fmt_uint(buf + 5, slot);
  return buf;
}

static void dt_view_range(int b, freq_t *lo, freq_t *hi) {
  freq_t m = (dt_band_hi(b) - dt_band_lo(b)) / 2;
  *lo = dt_band_lo(b) - m;
  *hi = dt_band_hi(b) + m;
}

static void dt_tune_leave(void);
static int dt_sd_restore(uint8_t mark);
static float dt_cx_len_m(void);
static bool dt_cx_vf_ok(void);
#ifdef DT_DEEPVNA
// Display-only snapshot; checksum verification occurs on entry, not on jog/redraw.
static struct { freq_t lo, hi; uint8_t state; } dt_cal_meta[SAVEAREA_MAX];
static struct { uint16_t n; uint8_t origin; } dt_cal_detail[SAVEAREA_MAX];
#ifdef SP6VWN_INT3B
static s21_cal_header dt_s21_meta[2];
static s21_cal_disk dt_s21_meta_state[2];
static int8_t dt_s21_match,dt_s21_stored;
static bool dt_s21_error;
#endif
static void dt_status_refresh(void) {
  for (int i=0;i<SAVEAREA_MAX;i++) {
    const cal_info_t *p=get_cal_info(i);
    dt_cal_meta[i].state=0;
    if (!p || !(p->_cal_status & CALSTAT_APPLY) || p->_cal_sweep_points<2 ||
        p->_cal_sweep_points>SWEEP_POINTS_MAX || p->_cal_frequency0>=p->_cal_frequency1) continue;
    dt_cal_meta[i].lo=p->_cal_frequency0; dt_cal_meta[i].hi=p->_cal_frequency1;
    dt_cal_meta[i].state=p->_reserved==DT_CAL_STARTER?2:1;
    dt_cal_detail[i].n=p->_cal_sweep_points;dt_cal_detail[i].origin=p->_reserved;
  }
}
static int dt_status_range(freq_t lo, freq_t hi) {
  int result=0;
  if (lo>hi) return 0;
  for (int i=0;i<SAVEAREA_MAX;i++) {
    if (!dt_cal_meta[i].state || dt_cal_meta[i].lo>hi || dt_cal_meta[i].hi<lo ||
        (lo<hi && (dt_cal_meta[i].lo==hi || dt_cal_meta[i].hi==lo))) continue;
    if (dt_cal_meta[i].state==1 && dt_cal_meta[i].lo<=lo && dt_cal_meta[i].hi>=hi) return 1;
    result=2;
  }
  return result;
}
/* Presentation only: one actual record, never imply that disjoint slots are a single calibration. */
static int dt_cal_display_slot(freq_t lo,freq_t hi){
 int best=-1,rank=-1;uint32_t overlap=0;
 for(int i=0;i<SAVEAREA_MAX;i++){
  if(!dt_cal_meta[i].state||dt_cal_meta[i].lo>=hi||dt_cal_meta[i].hi<=lo)continue;
  bool full=dt_cal_meta[i].lo<=lo&&dt_cal_meta[i].hi>=hi;
  int r=dt_cal_meta[i].state==1?(full?3:2):(full?1:0);
  uint32_t a=dt_cal_meta[i].lo>lo?dt_cal_meta[i].lo:lo,b=dt_cal_meta[i].hi<hi?dt_cal_meta[i].hi:hi;
  if(r>rank||(r==rank&&b-a>overlap)){best=i;rank=r;overlap=b-a;}
 }
 return best;
}
static void dt_cal_s11_panel(freq_t lo,freq_t hi){
 M.cal_panel=1;M.cal=dt_status_range(lo,hi);int i=dt_cal_display_slot(lo,hi);
 if(i<0)return;
 M.cal_record=dt_cal_meta[i].state;M.cal_lo=dt_cal_meta[i].lo;M.cal_hi=dt_cal_meta[i].hi;M.cal_points=dt_cal_detail[i].n;
 uint8_t o=dt_cal_detail[i].origin;
 M.cal_source=o==DT_CAL_STARTER?"STARTER":o==DT_CAL_IMPORTED?"IMPORTED":o==DT_CAL_FROM_SD?"FROM SD":o==0?"LOCAL CAL":"UNKNOWN SOURCE";
}
#ifdef SP6VWN_INT3B
static void dt_cal_s21_refresh(void){
 dt_s21_grid_update();
#ifdef SP6VWN_CAL_STORAGE
 s21_cal_summary_grid(dt_s21_meta,dt_s21_meta_state,s21_lo,s21_hi,s21_n);
#else
 s21_cal_summary(dt_s21_meta,dt_s21_meta_state);
#endif
 dt_s21_match=dt_s21_stored=-1;dt_s21_error=dt_s21_meta_state[0]==S21_CAL_DISK_ERROR;
 for(int i=0;i<2;i++){
  if(dt_s21_meta_state[i]==S21_CAL_SAVED){
   if(dt_s21_stored<0)dt_s21_stored=i;
   if(dt_s21_match<0&&s21_cal_covers(&dt_s21_meta[i],s21_lo,s21_hi,s21_n))dt_s21_match=i;
  }
 }
}
static void dt_cal_s21_panel(void){
 /* Prefer the exact-grid record, exactly like the normal load path. If none
  * matches, show a real stored profile, not the requested measurement grid. */
 M.cal_panel=2;M.s21_n=s21_n;M.cal=dt_s21_match>=0?1:dt_s21_meta_state[0]==S21_CAL_DISK_ERROR?0:dt_s21_stored>=0?2:0;
 M.s21_cal_context=1;M.s21_cal_error=dt_s21_error;
 int i=dt_s21_match>=0?dt_s21_match:dt_s21_stored;
 if(i<0){M.cal_record=dt_s21_error?3:0;return;}
 const s21_cal_header*h=&dt_s21_meta[i];M.cal_record=1;
 M.cal_lo=h->lo;M.cal_hi=h->hi;M.cal_points=h->n;M.cal_done_mask=1|((h->flags&S21_CAL_ISOLIN)?2:0);
 /* A valid but mismatched record does not conceal an error in the other bank. */
 if(dt_s21_match<0&&dt_s21_error)M.cal_record=4;
}
#endif
#ifdef SP6VWN_INT3B
/* Prefer one covering profile (preserves existing narrow-band behavior).
 * Otherwise plan each actual sample without extrapolating. The plan holds IDs,
 * not coefficients, so the existing LCD scratch can serve one record at a time. */
static int dt_s11_usable_slot(freq_t lo,freq_t hi){
 int slot=dt_cal_slot_for(lo,hi);return dt_slot_state(slot)==1?slot:-1;
}
static unsigned dt_s11_grid_plan(freq_t lo,freq_t hi,unsigned n,int8_t *plan){
 if(n<2||n>MEASURE_POINTS_MAX||hi<lo)return 0;
 int whole=dt_s11_usable_slot(lo,hi);unsigned count=0;
 for(unsigned i=0;i<n;i++){
   freq_t f=s21_grid_hz(lo,hi,n,i);
   int slot=whole>=0?whole:dt_s11_usable_slot(f,f);
   if(plan)plan[i]=(int8_t)slot;
   if(slot>=0)count++;
 }
 return count;
}
static uint8_t dt_s11_grid_state(freq_t lo,freq_t hi,unsigned n){
 unsigned count=dt_s11_grid_plan(lo,hi,n,NULL);return !count?0:count==n?1:2;
}
#endif
static int dt_status_active(freq_t lo, freq_t hi) {
  if (!dt_cal_ok() || cal_sweep_points<2 || cal_sweep_points>SWEEP_POINTS_MAX ||
      cal_frequency0>=cal_frequency1 || cal_frequency0>hi || cal_frequency1<lo) return 0;
  return current_props._reserved==DT_CAL_STARTER || cal_frequency0>lo || cal_frequency1<hi ? 2 : 1;
}
static int dt_status_group(int group) {
  int all=1, any=0;
  for (int i=0;i<dt_groups[group].count;i++) {
    int b=dt_groups[group].first+i, state=dt_status_range(dt_band_lo(b),dt_band_hi(b));
    all &= state==1; any |= state!=0;
  }
  return all?1:any?2:0;
}
static int dt_status_cable_available(bool coax) {
  int a=dt_status_range(3000000,28000000), b=dt_status_range(50000000,200000000);
  int c=coax?1:dt_status_range(860000000,930000000);
  return a==1 && b==1 && c==1 ? 1 : (a||b||(!coax&&c)) ? 2 : 0;
}
#endif
static void dt_go(uint8_t view, uint8_t sel) {
  if (view != U.view) DT_LOG("view %d -> %d", U.view, view);
  if (U.view == V_TUNE && view != V_TUNE && view != V_KEYPAD && view != V_HELP) dt_tune_leave();   // keypad and help stay in Tune Mode
#ifdef DT_DEEPVNA
  // Help is an overlay: preserve its parent's modal state, never destructive confirmations.
  if (!(view == V_HELP || (U.view == V_HELP && view == U.help_from))) {
    U.cab_pick = 0; U.vf_edit = 0;
  }
  if (view != U.view) {
    U.del_armed = U.sd_armed = U.dfu_armed = 0;
    if (view != V_HELP && !(U.view == V_HELP && view == U.help_from)) saved_snapshot_valid = saved_snapshot_pending = false;
  }
#else
  U.cab_pick = 0;
  U.vf_edit = 0;
#endif
  U.about_taps = 0;
  U.cal_armed = 0;
  U.view = view;
#ifdef DT_DEEPVNA
  nav_pos = 255; nav_edit = 0; nav_body_prev = nav_keys_prev = 255;
#endif
  U.sel = sel;
#ifdef DT_DEEPVNA
  if (view==V_ADV || view==V_CAL_SETUP || view==V_GROUPS || view==V_BANDS || view==V_MULTI || view==V_CABLE || view==V_COAXT || view==V_CABLE_TBL) dt_status_refresh();
#ifdef SP6VWN_INT3B
  if(view==V_CAL_SETUP||view==V_ADV)dt_cal_s21_refresh();
#endif
#endif
  U.dirty = true;
}

static void dt_save_config(void) {
#if defined(DT_DEEPVNA) && defined(SP6VWN_INT3B)
  /* Retired band-shading flag: do not write it in any new settings record. */
  if ((config._band_mode & 0xF0) == 0xA0) config._band_mode &= (uint8_t)~8u;
#endif
  config_save();
#ifdef DT_DEEPVNA
  U.dirty = true; // show failure or clear the previous warning even on deferred band save
#endif
}

static void dt_set_keys(const char *a, const char *b, const char *c, const char *d) {
  M.keys[0] = a; M.keys[1] = b; M.keys[2] = c; M.keys[3] = d; M.keys[4] = NULL;
}

static void dt_apply_rotation(void) {
  lcd_set_rotation((DT_CFG_FLAGS & DT_FLAG_ROT_ALT) ? DT_ROT_PORTRAIT_ALT : DT_ROT_PORTRAIT);
}

static void dt_restore_landscape(void) {
#ifdef __FLIP_DISPLAY__
  lcd_set_flip(VNA_MODE(VNA_MODE_FLIP_DISPLAY));
#else
  lcd_set_rotation(0);
#endif
}

// ui.c turns the screen with these around the stock screens laid out for
// landscape (touch calibration, touch test, firmware update), so the USB
// commands get the same result as the Settings row. Not for the classic screens.
void dt_ui_landscape(bool on) {
  if (!U.active) return;
  if (on) { dt_restore_landscape(); return; }
  dt_apply_rotation();
  U.dirty = true;
}
// The message box is drawn over the portrait screen: redraw it afterwards
void dt_ui_redraw(void) { U.dirty = true; }

//------------------------------------------------------------------------------
// Saved results: up to DT_SAVED_MAX records in one flash page, oldest first.
// Read straight from flash (no RAM copy); every change rewrites the page,
// built in spi_buffer, which is free outside of drawing.
//------------------------------------------------------------------------------
#define DT_SAVED_MAX   10
#define DT_SAVED_MAGIC 0xD75Au
typedef struct {
  uint16_t magic, seq;
  uint8_t band, curve_n;
  uint16_t swr100;
  freq_t f_dip, f0, f1;
  uint16_t curve[DT_CURVE_MAX];         // SWR x100, 65535 = off scale
  uint16_t check;
  uint16_t pad;
} dt_saved_t;

#ifndef DT_SAVED_AREA                   // the PC simulator brings its own
#define DT_SAVED_AREA     ((const dt_saved_t *)DT_RESULTS_ADDR)
#define DT_SAVED_WRITE(buf) flash_program_half_word_buffer((uint16_t *)DT_RESULTS_ADDR, (uint16_t *)(buf), DT_RESULTS_SIZE)
#endif

_Static_assert(DT_SAVED_MAX * sizeof(dt_saved_t) <= DT_RESULTS_SIZE, "saved results must fit one page");
_Static_assert(DT_RESULTS_SIZE <= sizeof spi_buffer, "spi_buffer holds the page image");

static uint16_t dt_saved_sum(const dt_saved_t *r) {
  const uint16_t *w = (const uint16_t *)r;
  uint16_t sum = 0x5AD7;
  for (unsigned i = 0; i < offsetof(dt_saved_t, check) / 2; i++) sum = (uint16_t)(sum * 31 + w[i]);
  return sum;
}

static bool dt_saved_ok(const dt_saved_t *r) {
  return r->magic == DT_SAVED_MAGIC && r->check == dt_saved_sum(r) && r->band < DT_BAND_COUNT &&
         r->curve_n <= DT_CURVE_MAX;
}

// Records are kept packed from the start of the page
static int dt_saved_count(void) {
  int n = 0;
  while (n < DT_SAVED_MAX && dt_saved_ok(&DT_SAVED_AREA[n])) n++;
  return n;
}

static const dt_saved_t *dt_saved_find(uint16_t seq) {
  int n = dt_saved_count();
  for (int i = 0; i < n; i++) if (DT_SAVED_AREA[i].seq == seq) return &DT_SAVED_AREA[i];
  return NULL;
}

// Build the page image in spi_buffer from the old records except `skip`
// (-1 none). Returns the number copied; the next record slot is free.
static int dt_saved_image(int skip) {
  dt_saved_t *img = (dt_saved_t *)spi_buffer;
  memset(img, 0xFF, DT_RESULTS_SIZE);
  int n = dt_saved_count(), k = 0;
  for (int i = 0; i < n; i++) if (i != skip) img[k++] = DT_SAVED_AREA[i];
  return k;
}

static bool dt_saved_delete(int i) {
  dt_saved_image(i);
#ifdef DT_DEEPVNA
  return DT_SAVED_WRITE(spi_buffer) == 0;
#else
  DT_SAVED_WRITE(spi_buffer);
  return true;
#endif
}

#ifdef DT_DEEPVNA
// Only the fully analysed and displayed sweep may be saved. measured[] is also
// the working acquisition buffer and can already hold a prefix of the next sweep.
static dt_saved_t saved_snapshot;
static void dt_capture_saved(void) {
  saved_snapshot_pending = false;
  saved_snapshot_valid = false;
  if (U.view != V_CHECK || !U.have || !(U.res.flags & DTM_VALID) ||
      (U.res.flags & DTM_OPEN) || dt_band < 0 || sweep_points < 2) return;
  dt_saved_t *r = &saved_snapshot;
  memset(r, 0, sizeof *r);
  r->magic = DT_SAVED_MAGIC; r->band = dt_band;
  r->f_dip = U.res.f_dip; r->f0 = frequency0; r->f1 = frequency1;
  r->swr100 = U.res.swr < 600.0f ? (uint16_t)(U.res.swr * 100.0f + 0.5f) : 65535;
  int pts = sweep_points < DT_CURVE_MAX ? sweep_points : DT_CURVE_MAX;
  for (int i = 0; i < pts; i++) {
    float v = dt_swr_point(i * (sweep_points - 1) / (pts - 1));
    r->curve[i] = v < 600.0f ? (uint16_t)(v * 100.0f + 0.5f) : 65535;
  }
  r->curve_n = pts;
  saved_snapshot_valid = true;
}
static int dt_saved_add(void) {
  if (!saved_snapshot_valid || (!U.have && !saved_snapshot_input) || dt_band < 0 ||
      saved_snapshot.band != dt_band || saved_snapshot.f0 != frequency0 || saved_snapshot.f1 != frequency1) return -1;
  int n = dt_saved_count(); uint16_t seq = 0;
  for (int i = 0; i < n; i++) if (DT_SAVED_AREA[i].seq > seq) seq = DT_SAVED_AREA[i].seq;
  int k = dt_saved_image(n >= DT_SAVED_MAX ? 0 : -1);
  dt_saved_t *r = (dt_saved_t *)spi_buffer + k;
  *r = saved_snapshot;
  r->seq = (uint16_t)(seq + 1) ? (uint16_t)(seq + 1) : 1;
  r->check = dt_saved_sum(r);
  if (DT_SAVED_WRITE(spi_buffer)) { U.dirty = true; return -1; }
  return k;
}
#else
// Save the current Antenna Check result; returns its list position or -1
static int dt_saved_add(void) {
  if (!U.have || !(U.res.flags & DTM_VALID) || (U.res.flags & DTM_OPEN) || dt_band < 0) return -1;
  int n = dt_saved_count();
  uint16_t seq = 0;
  for (int i = 0; i < n; i++) if (DT_SAVED_AREA[i].seq > seq) seq = DT_SAVED_AREA[i].seq;
  int k = dt_saved_image(n >= DT_SAVED_MAX ? 0 : -1);   // full: the oldest goes
  dt_saved_t *r = (dt_saved_t *)spi_buffer + k;          // built in place, no RAM copy
  memset(r, 0, sizeof *r);
  r->magic = DT_SAVED_MAGIC; r->seq = (uint16_t)(seq + 1) ? (uint16_t)(seq + 1) : 1;   // 0 means none
  r->band = dt_band; r->f_dip = U.res.f_dip; r->f0 = frequency0; r->f1 = frequency1;
  r->swr100 = U.res.swr < 600.0f ? (uint16_t)(U.res.swr * 100.0f + 0.5f) : 65535;
  int pts = sweep_points < DT_CURVE_MAX ? sweep_points : DT_CURVE_MAX;
  for (int i = 0; i < pts; i++) {
    float v = dt_swr_point(i * (sweep_points - 1) / (pts - 1));
    r->curve[i] = v < 600.0f ? (uint16_t)(v * 100.0f + 0.5f) : 65535;
  }
  r->curve_n = pts;
  r->check = dt_saved_sum(r);
  DT_SAVED_WRITE(spi_buffer);
  return k;
}

#endif

// "1.20 · 14.050" for a record (MHz, like the multi-band scan)
static void dt_saved_text(char *t, const dt_saved_t *r) {
  if (r->swr100 >= 999) { strcpy(t, "HIGH"); return; }
  char *p = dt_fmt_fixed(t, r->swr100 / 100.0f, 2);
  *p++ = ' '; *p++ = '\x80'; *p++ = ' ';
  dt_fmt_fixed(p, r->f_dip / 1e6f, r->f_dip >= 100000000 ? 2 : 3);
}

//------------------------------------------------------------------------------
// Model building
//------------------------------------------------------------------------------
static const char *const dt_menu_notes[] = {
  "Big SWR at your target, best SWR, 2:1 width and a trim hint for the chosen band.",
  "Best SWR in every band of a group, one sweep each. Good for multiband antennas.",
  "One frequency, live: SWR, impedance and L or C. For adjusting a tuner, a whip or a match.",
#ifdef DT_DEEPVNA
  "SWR across the band. Select the marker to edit, or tap the chart.",
#else
  "SWR across the band with a marker. Jog moves it, tap the chart to jump.",
#endif
  "Length, loss and open or shorted far end of a coax run. Leave the far end open.",
#ifdef SP6VWN_INT3B
  "A cable's impedance (Z0) from open and shorted readings, and its VF if you know the length.",
#endif
  "Results you saved in Antenna Check. Lay one over a live sweep to see what changed.",
#ifdef SP6VWN_INT3B
  "Step-by-step S11 (OSL) and S21 (THRU, ISOLIN) calibration.",
#else
  "Step-by-step open, short and load calibration on PORT 1.",
#endif
#ifdef SP6VWN_INT3B
  "Smith, R + jX and transmission charts; ferrite test.",
#else
  "The Smith and R + jX charts and Coax Test, for when you want more than SWR.",
#endif
#ifdef DT_DEEPVNA
  "Theme, brightness, language, screen orientation, knob direction and touch calibration.",
#else
  "Theme, brightness, screen orientation, jog direction, touch calibration and SD backup.",
#endif
};
_Static_assert(sizeof dt_menu_notes / sizeof dt_menu_notes[0] == M_COUNT, "one note per main menu entry");
static const char *const dt_adv_notes[] = {
  "Impedance on the Smith chart, with the 2:1 circle and a marker.",
  "Resistance and reactance across the band, with a marker.",
#ifdef SP6VWN_INT3B
  "Measurement of S21 transmission magnitude and phase between PORT 1 and PORT 2.",
  "Filter: transmission and input reflection.",
  "Choke: series fixture, 50 ohm. Calibrate with fixture THRU.",
#else
  "A cable's impedance (Z0) from open and shorted readings, and its VF if you know the length.",
#endif
#ifdef DT_DEEPVNA
  "Measure winding inductance and AL at a selected frequency.",
#endif
};
_Static_assert(sizeof dt_adv_notes / sizeof dt_adv_notes[0] == A_COUNT, "one note per Advanced entry");

// Help pages: '#' starts a heading line, '\n' a new paragraph
static const char *dt_help_text(uint8_t view) {
  switch (view) {
  #ifdef DT_DEEPVNA
  case V_FERRITE: return "#FERRITE TEST\nAL = L/N^2. L, AL and Q apply at the measured frequency.\n"
    "#PREPARATION\nWind a known number of turns. Connect to PORT 1 with short leads.\n"
    "#MEASUREMENT\nSet frequency and turns. Use OSL at winding terminals. Press MEASURE.\n"
    "#RECOMMENDATIONS\nMeasure below winding self-resonance. Compare cores at the same frequency.\n"
    "Q = X/R. No Q if R <= 0.01 ohm. Choose turns to obtain measurable impedance.";
  #endif
#ifdef SP6VWN_INT3B
  case V_ADV: return "#ADVANCED\nSmith and R + jX show input impedance (S11). Ferrite Test measures inductance and AL.\n"
    "#LOSS / GAIN\nS21 measures transmission from PORT 1 to PORT 2: LOGMAG in dB and phase in degrees.\n"
    "#FILTER CHECK\nCompare S21 transmission and S11 input reflection. BW -3dB is the width at 3 dB below the S21 peak.\n"
    "#CHOKE CHECK\nMeasure a choke in a series 50 ohm fixture. Open each test's help for calibration and controls.";
  case V_S21:
    if(s21_busy)return NULL;
    if(s21_function==1&&filter_results)return "#FILTER RESULTS\nTYPE checks AUTO, LPF, HPF, BPF or BSF. The threshold is peak minus 3 dB. Ambiguous or incomplete data give no edges.\n"
      "EDGES assigns M5/M6 to nearest measured edge samples. Frequencies in results are interpolated. BACK returns to the graph.\n"
      "M1/M2 define the passband; M3/M4 the stopband. Set both markers in increasing frequency order. IL, ripple and RL refer to those samples.\n"
      "S11 return loss needs its own OSL calibration.";
    if(s21_function==1)return "#FILTER CHECK\nConnect the filter between PORT 1 and PORT 2. Calibrate S21 with THRU and S11 with OSL at the input, on the matching range.\n"
      "VIEW cycles S11/S21, S21 phase, S21 LOGMAG, S11 LOGMAG and RESULTS. SCALE changes only the display.\n"
      "BW -3dB is shown only for a recognized BPF or BSF. Use RESULTS for edges and marker-defined bands.\n"
      "#MARKER\nSelect M1-M6 and move along the curve. MIN/MAX finds an extremum; DELTA selects a reference marker.";
    if(s21_function==2)return "#CHOKE CHECK\nUse a series 50 ohm fixture. Calibrate S21 with the empty fixture shorted through (THRU), then insert the choke.\n"
      "VIEW cycles LOGMAG, PHASE, |Z|, R, X and band results. Impedance estimates need THRU and valid passive series data.\n"
      "Band minima use measured samples only (at least three per full band). Very small S21 or negative R gives no estimate.\n"
      "#MARKER\nSelect M1-M6 and move along the curve. MIN/MAX finds an extremum; DELTA selects a reference marker.";
    return "#LOSS / GAIN\nS21 measures transmission from PORT 1 to PORT 2: LOGMAG in dB and phase in degrees.\n"
      "Negative dB means loss, positive dB means gain. RAW means no matching transmission calibration.\n"
      "#PREPARATION\nChoose RANGE and calibrate S21 with THRU at the DUT connections. Connect the DUT and press MEASURE.\n"
      "#MARKER\nSelect M1-M6 and move along the curve. MIN/MAX finds an extremum; DELTA selects a reference marker.";
#else
  case V_ADV:      return "#ADVANCED\nThe screens here go further than SWR: the Smith chart and R + jX across the band, each with a marker, and Coax Test for a cable's impedance.\n"
                          "Nothing here is needed to check an antenna. Antenna Check does that. Hold the push, or press MENU, to return to the main menu.";
#endif
  case V_MENU:     return
#if defined(DT_FV2) && !defined(DT_DEEPVNA)
                          "#GETTING AROUND\nThe left and right keys move (hold one to keep going), the middle key opens. Hold the middle key to go back. Where a screen says jog, it means those keys.\n"
                          "You can also tap rows and the keys along the bottom. Tap a title with a ? for its help page.\n"
#elif defined(DT_DEEPVNA)
                          "#GETTING AROUND\nTurn to highlight any row or bottom key, press to activate. Hold to go back. Press an adjustable field to edit it; press again to exit. You can also tap. Select ? for help.\n"
#else
                          "#GETTING AROUND\nRoll the jog to move (hold it to keep going), push it to open. Hold the push to go back. You can also tap rows and the keys along the bottom. Tap a title with a ? for its help page.\n"
#endif
#if defined(DT_DEEPVNA) && defined(SP6VWN_INT3B)
                          "#FIRST TIME\nFor S11, calibrate each range with OPEN, SHORT and LOAD at PORT 1. S21 needs its own THRU calibration on the measurement grid.\n"
                          "Without matching calibration, readings are only approximate. For the S21 modules, open Advanced or the individual test help.";
#elif defined(DT_V2)
                          "#FIRST TIME\nCalibrate once per range with the OPEN, SHORT and LOAD from the box. Until then no reading can be trusted.";
#else
                          "#FIRST TIME\nCalibrate once per range with the OPEN, SHORT and LOAD from the box. Until then the built-in STARTER calibrations give rough readings.";
#endif
  // (a paragraph must stay under 200 characters, and a page must fit above the keys: the simulator checks both)
  case V_CHECK:    return "#ANTENNA CHECK\nThe big number is the SWR at your TARGET, rated GOOD / OK / HIGH and with up to five squares. BEST SWR is the lowest point of the sweep and where it is.\n"
                          "#TARGET AND MODE\nMODE is what you'll use the band for (CW, DIGITAL, SSB, AM, FM). TARGET moves to the middle of that part of the band plan for your ITU region (Settings).\n"
#ifdef DT_DEEPVNA
                          "Select MODE to change mode. Select the left TARGET field to adjust it, the right to type a frequency. RESET restores it.\n"
#else
                          "Push the jog or tap MODE for the next mode. Roll the jog to nudge the TARGET, or tap it to type an exact frequency; RESET there puts it back.\n"
#endif
                          "#TRIMMING\nSHORTEN: the dip is below your target, so the antenna is too long. LENGTHEN: it is too short.\n"
#ifdef DT_DEEPVNA
                          "#KEYS\nArrows step bands. BAND opens the list. SAVE stores the last complete displayed result.";
#else
                          "#KEYS\nThe arrows step bands, BAND opens the list, SAVE keeps the result to compare later.";
#endif
  case V_MULTI:    return "#MULTI-BAND SCAN\nSweeps every band of a group, one at a time, and shows the best SWR and its frequency in each. Good for fan dipoles, EFHWs and verticals.\nGROUP picks HF, VHF/UHF, LoRa or other services. Select a band to open it in Antenna Check.";
  case V_COAXT:    return "#COAX TEST\nMeasures a cable's impedance (Z0) and, if you know its real length, its velocity factor (VF). Handy for unmarked coax and home-made lines.\n"
                          "Measure with the far end open, then shorted: Z0 = square root of (Z open x Z short), so it needs no length or VF. Needs the HF calibration (and VHF/UHF for short cables).\n"
                          "USE VF saves the measured VF as Cable Check's custom VF.";
  case V_TUNE:     return "#TUNE MODE\nOne frequency, measured live: for adjusting a tuner, a matching network or a whip while you watch.\n"
#ifdef DT_DEEPVNA
                          "Select the frequency to edit it, or use FREQ to type it. STEP sets the increment. The white line shows the best SWR.";
#else
                          "FREQ (or tap the frequency) to type one in. The jog and " MINUS " / + move it by the STEP. The white line on the meter is the best SWR seen since you arrived.";
#endif
  case V_CABLE:    return "#CABLE CHECK\nConnect the coax to PORT 1 with the far end open (nothing on it). Press COAX, tap a cable or press CUSTOM, then press MEASURE.\n"
                          "Length comes from the coax's velocity factor, so the right type matters.\n"
                          "Loss is one way through the whole run: on the band you last used, and for every band under TABLE. The LoRa rows need a LoRa / 33cm calibration.\n"
                          "If the far end reads as a SHORT, the length shown is the distance to it: look for a short or a crushed spot there.";
#ifdef DT_DEEPVNA
  case V_CHART:    return "#CHARTS\nSWR, Smith and R + jX across the band. Select the chart to edit the marker, or tap it. Readings are at the top.\nSelect CHART for the next chart. The arrows step bands.\n"
#else
  case V_CHART:    return "#CHARTS\nSWR, Smith and R + jX across the band. Roll the jog to move the marker or tap the chart; its readings are at the top.\nPush the jog or press CHART for the next chart. The arrows step bands.\n"
#endif
                          "On the Smith chart the green circle is SWR 2:1: inside it is under 2.";
  case V_SAVED:    return "#SAVED RESULTS\nResults you saved in Antenna Check. Select one to lay its curve under a live sweep and see what your last change did.";
  case V_SETTINGS: return "#SETTINGS\nReference 75 " OHM " is for TV coax and 75 " OHM " antennas: SWR and the Smith chart are worked out against 75 " OHM ". Calibrate with your normal 50 " OHM " LOAD as usual.\n"
                          "#ITU REGION\nPicks the IARU band plan for Antenna Check MODE targets and for band edges that differ by region (40m, 80m, 160m, 2m, 70cm). Region 2 is the Americas default.\n"
                          "#TOUCH CALIBRATION\nUse the stylus or a fingernail, not a fingertip, or taps land a little off.\n"
#if defined(DT_DEEPVNA) && defined(SP6VWN_INT3B)
                          "#TRACE WIDTH\nTrace width in LCD pixels, for all measurement charts.\n"
#endif
#ifndef DT_V2
                          "#SD CARD\nBack up to SD copies every calibration to the card's DIPSTICK folder."
#endif
                          ;
  }
  return NULL;
}

#ifdef SP6VWN_INT3B
#include "dt_s11_math.h"
static void dt_live_chart_point(int chart,int i,float *a,float *b) {
  if(i<0||i>=sweep_points){*a=*b=NAN;return;}
  if(chart==DT_CHART_RX){dt_s11_z50(measured[0][i],a,b);return;}
  float g[2];dt_rereference(measured[0][i],g);
  if(chart==DT_CHART_SMITH){*a=g[0];*b=g[1];}
  else {*a=dt_s11_swr(g[0],g[1]);*b=0;}
}
#endif
static void dt_build_model(void) {
  memset(&M, 0, sizeof M);
#ifdef DT_DEEPVNA
  dt_ui_language(DT_CFG_LANG == DT_LANG_PL);
#endif
  M.theme = DT_THEME_IDX;
#if defined(DT_DEEPVNA) && defined(SP6VWN_INT3B)
  M.trace_px=dt_trace_px();
#endif
  int battery_mv = adc_vbat_read();
  M.battery = dt_battery_pct(battery_mv);
  M.cal = -1;
  M.sel = U.sel;
  M.z75 = (DT_CFG_FLAGS & DT_FLAG_Z75) != 0;
  M.help = dt_help_text(U.view) != NULL;
#ifdef SP6VWN_INT3B
  if(U.view==V_CHECK||U.view==V_CHART||U.view==V_S21){
    {
      uint32_t lo=U.view==V_S21?s21_lo:frequency0,hi=U.view==V_S21?s21_hi:frequency1;
      for(int b=0;b<DT_BAND_COUNT;b++){
        if(b>=DT_BAND_LORA_FIRST&&b!=dt_band)continue;
        uint32_t a=dt_band_lo(b),z=dt_band_hi(b);
        if(z<=a||z<=lo||a>=hi||M.shade_count>=27)continue;
        M.shade[M.shade_count].lo=a;M.shade[M.shade_count++].hi=z;
      }
    }
  }
#endif
#ifdef SP6VWN_INT3A
  if(U.view==V_CHECK||U.view==V_CHART) M.points=sweep_points;
#endif
  switch (U.view) {
  case V_HELP:
    M.screen = DT_SCR_HELP; M.title = "HELP";
    M.note = dt_help_text(U.help_from);
    M.help = 0;
#if DT_SMALL
    {                                              // 2.8": the text comes in pages, MORE turns them
      static char t[] = "HELP 1/1";
      int n = dt_help_pages(M.note);
      if (n > 1) { t[5] = (char)('1' + U.sel); t[7] = (char)('0' + n); M.title = t; }
      dt_set_keys("BACK", n > 1 ? "MORE" : NULL, NULL, NULL);
    }
#else
    dt_set_keys("BACK", NULL, NULL, NULL);
#endif
    break;
#ifdef SP6VWN_INT3B
  case V_S21:
    M.screen=DT_SCR_S21;M.title=s21_function==1?"FILTER CHECK":s21_function==2?"CHOKE CHECK":"LOSS / GAIN";M.help=!s21_busy;M.z75=0;M.points=s21_n;
    M.s21_function=s21_function;M.s21_filter_view=s21_filter_view;M.filter_results=s21_function==1&&filter_results;M.filter_type=filter_type;M.choke_view=s21_function==2?choke_view:0;M.choke_scale=choke_scale;M.choke_page=choke_page;if(M.choke_view==4){M.title="CHOKE RESULTS";M.shade_count=0;unsigned count=0;for(int b=0;b<DT_BAND_LORA_FIRST;b++){uint32_t a=dt_band_lo(b),z=dt_band_hi(b);if(a<s21_lo||z>s21_hi)continue;if(count/8==choke_page){unsigned i=M.n_items++;M.items[i].label=dt_bands[b].name;M.shade[i].lo=a;M.shade[i].hi=z;}count++;}M.choke_pages=(count+7)/8;if(!M.choke_pages)M.choke_pages=1;}if(M.filter_results)M.title="FILTER RESULTS";M.s21_s11_cal=s21_s11_cal;M.s11_cal_mask=s21_have&&s21_function==1&&s21_s11_cal!=1?s21_s11_mask:NULL;M.s11_data=s21_have&&s21_function==1?measured[0]:NULL;
    M.cal=s21_have?(s21_corrected?1:0):(s21_grid_cal==S21_CAL_SAVED?1:0);M.s21_isolin=s21_isolin;
    M.s21_cal_error=s21_grid_cal==S21_CAL_DISK_ERROR;M.s21_cal_context=1;
    M.s21_trans_cal=M.cal==1;
    if(s21_function==1&&M.s21_trans_cal)M.cal=s21_s11_cal;
    memcpy(M.s21_marker,s21_marker,sizeof s21_marker);M.s21_marker_mask=s21_marker_mask;
    M.s21_marker_active=s21_marker_active;M.s21_marker_edit=s21_marker_edit;M.s21_delta=s21_delta;
    M.s21_data=s21_have?measured[1]:NULL;M.s21_lo=s21_lo;M.s21_hi=s21_hi;M.s21_n=s21_n;
    M.s21_weak=s21_have?s21_weak:0;M.s21_count=s21_count;M.s21_drawable=s21_have?s21_drawable:0;M.s21_phase=s21_phase;M.s21_scale=s21_scale;
    M.note=s21_note?s21_note:"Connect DUT. Press MEASURE.";
    if(s21_busy)dt_set_keys("STOP SWEEP",NULL,NULL,NULL);
    else if(M.choke_view==4)dt_set_keys("BACK",M.choke_pages>1?"MORE":NULL,NULL,NULL);
    else if(M.filter_results){
      dt_set_keys("BACK","TYPE","EDGES",NULL);
      dt_filter_result r=dt_filter_analyze(M.s21_data,M.s21_n,M.s21_lo,M.s21_hi,M.filter_type,M.s21_trans_cal,dt_filter_complete(M.s21_n,M.s21_count,M.s21_drawable,M.s21_weak,M.s21_cal_error));
      if(r.status!=DT_F_OK||(!r.has_l&&!r.has_h))M.key_disabled=1u<<2;
    }
    else if(s21_marker_edit){dt_set_keys("BACK",s21_marker_mask&(1u<<s21_marker_active)?"OFF":"ON","MIN","MAX");M.keys[4]="DELTA";}
    else{dt_set_keys("BACK","RANGE",s21_function==1?(!s21_phase&&s21_filter_view==2?"RESULTS":"VIEW"):s21_function==2?"VIEW":s21_phase?"LOGMAG":"PHASE","SCALE");M.keys[4]="MEASURE";}
    break;
#endif
  case V_MENU: {
    static const char *const labels[M_COUNT] = {"Antenna Check", "Multi-band Scan", "Tune Mode", "SWR Chart", "Cable Check",
#ifdef SP6VWN_INT3B
                                                "Coax Test",
#endif
                                                "Saved Results", "Calibrate", "Advanced", "Settings"
    };
    bool any_cal = dt_own_cal();                   // starters alone still say START HERE
    M.screen = DT_SCR_MENU; M.title = "MAIN MENU"; M.numbered = 1;
    M.cal = dt_cal_state();
    for (int i = 0; i < M_COUNT; i++) M.items[i].label = labels[i];
    M.items[M_CHECK].value = dt_band >= 0 ? dt_bands[dt_band].name : NULL;
    M.items[M_MULTI].value = dt_groups[U.multi_group].name;
    M.items[M_TUNE].value = "one freq";
    M.items[M_CABLE].value = dt_vf_on() ? "Custom" : dt_coax[DT_COAX_IDX].name;
    { static char cnt[10]; int n = dt_saved_count();
      if (n) { char *p = dt_fmt_uint(cnt, n);
#ifdef DT_DEEPVNA
      strcpy(p, dt_ui_translate(" saved"));
#else
      strcpy(p, " saved");
#endif
      M.items[M_SAVED].value = cnt; }
      else M.items[M_SAVED].value = "none"; }
    M.items[M_SWR].value = dt_band >= 0 ? dt_bands[dt_band].name : NULL;
#ifdef SP6VWN_INT3B
    M.items[M_COAXT].value = "Z0, VF";
    M.items[M_ADV].value = "charts, S21";
#else
    M.items[M_ADV].value = "charts, coax";
#endif
    M.items[M_CAL].value = !any_cal ? "START HERE" : dt_cal_state() == 1 ? "OK" : "NEEDED";
    M.items[M_CAL].value_good = any_cal && dt_cal_state() == 1;
    M.items[M_CAL].value_warn = !M.items[M_CAL].value_good;
    M.n_items = M_COUNT;
#ifdef DT_FV2
    if (dt_owner[0]) M.owner = dt_owner;
#endif
    M.note = !any_cal ? (dt_any_cal_slot() >= 0
                          ? "Starter calibrations let you measure now, roughly. Calibrate with your kit for real accuracy: about a minute per range."
                          : "No calibration saved yet. Start with Calibrate: it takes about a minute and you only do it once.")
                      : dt_menu_notes[U.sel < M_COUNT ? U.sel : 0];
    dt_set_keys("BACK", "UP", "DOWN", "OPEN");
    break;
  }
  case V_ADV: {
    static const char *const labels[A_COUNT] = {"Smith Chart", "R + jX Chart",
#ifdef SP6VWN_INT3B
      "Loss / Gain", "Filter Check", "Choke Check"
#else
      "Coax Test"
#endif
#ifdef DT_DEEPVNA
      , "Ferrite Test"
#endif
    };
    M.screen = DT_SCR_MENU; M.title = "ADVANCED"; M.numbered = 1;
    M.cal = dt_cal_state();
    for (int i = 0; i < A_COUNT; i++) M.items[i].label = labels[i];
    M.items[A_SMITH].value = M.items[A_RX].value = dt_band >= 0 ? dt_bands[dt_band].name : NULL;
#ifdef SP6VWN_INT3B
    M.items[A_S21].value = dt_s21_match>=0?"OK":dt_s21_meta_state[0]==S21_CAL_DISK_ERROR?"DISK ERROR":"RAW";
    M.items[A_S21].value_good=dt_s21_match>=0;
    M.items[A_S21].value_warn=dt_s21_match>=0?0:dt_s21_meta_state[0]==S21_CAL_DISK_ERROR?2:1;
    M.items[A_CHOKE].value=M.items[A_S21].value;M.items[A_CHOKE].value_good=M.items[A_S21].value_good;M.items[A_CHOKE].value_warn=M.items[A_S21].value_warn;
    int refl=dt_s11_grid_state(s21_lo,s21_hi,s21_n);
    M.items[A_FILTER].value=dt_s21_match>=0&&refl==1?"OK":dt_s21_meta_state[0]==S21_CAL_DISK_ERROR?"DISK ERROR":dt_s21_match>=0&&refl==2?"PART CAL":"RAW";
    M.items[A_FILTER].value_good=dt_s21_match>=0&&refl==1;M.items[A_FILTER].value_warn=M.items[A_FILTER].value_good?0:dt_s21_meta_state[0]==S21_CAL_DISK_ERROR?2:1;
    if(U.sel==A_S21||U.sel==A_FILTER||U.sel==A_CHOKE){M.cal=dt_s21_match>=0?(U.sel==A_FILTER?refl:1):0;M.s21_cal_context=1;M.s21_cal_error=dt_s21_meta_state[0]==S21_CAL_DISK_ERROR;}
    else if((U.sel==A_SMITH||U.sel==A_RX)&&dt_band>=0){freq_t lo,hi;dt_view_range(dt_band,&lo,&hi);M.cal=dt_status_range(lo,hi);}
#else
    M.items[A_COAXT].value = "Z0, VF";
#endif
#ifdef DT_DEEPVNA
    M.items[A_FERRITE].value = "AL, L, Q";
#endif
    M.n_items = A_COUNT;
    M.note = dt_adv_notes[U.sel < A_COUNT ? U.sel : 0];
    dt_set_keys("MENU", "UP", "DOWN", "OPEN");
    break;
  }
  case V_CHECK: {
    M.screen = DT_SCR_CHECK; M.title = "ANTENNA CHECK";
    M.band = dt_band >= 0 ? dt_bands[dt_band].name : NULL;
    M.cal = dt_cal_state();
#ifdef DT_DEEPVNA
    M.cal=dt_status_active(frequency0,frequency1);
#endif
    M.uncal = !dt_cal_ok();
    const dt_saved_t *ref = U.cmp_seq ? dt_saved_find(U.cmp_seq) : NULL;
    if (!ref || ref->band != dt_band) { ref = NULL; U.cmp_seq = 0; }
    dt_set_keys("MENU", DT_KEY_DOWN, ref ? "CLEAR" : "BAND", DT_KEY_UP);
    M.keys[4] = M.uncal ? "CAL" : "SAVE";
    if (ref) {
#ifdef DT_DEEPVNA
      static char title[18], lbl[26];
      strcpy(title, dt_ui_translate("COMPARE #")); dt_fmt_uint(title + strlen(title), ref->seq);
      M.title = title;
      strcpy(lbl, dt_ui_translate("was ")); dt_saved_text(lbl + strlen(lbl), ref);
#else
      static char title[16], lbl[24];          // "COMPARE #65535"
      strcpy(title, "COMPARE #"); dt_fmt_uint(title + 9, ref->seq);
      M.title = title;
      strcpy(lbl, "was "); dt_saved_text(lbl + 4, ref);
#endif
      M.ref_curve = ref->curve; M.ref_n = ref->curve_n; M.ref_f0 = ref->f0; M.ref_f1 = ref->f1; M.ref_label = lbl;
    }
    M.f0 = frequency0; M.f1 = frequency1;
    M.target = dt_target_freq ? dt_target_freq : get_sweep_frequency(ST_CENTER);
    M.mode = dt_band >= 0 ? dt_mode_name(dt_mode) : NULL;
    if (dt_band >= 0) { M.band_lo = dt_band_lo(dt_band); M.band_hi = dt_band_hi(dt_band); }
    if (U.have) {
      M.flags = U.res.flags; M.swr = U.res.swr; M.r = U.res.r; M.x = U.res.x;
      M.f_dip = U.res.f_dip; M.bw = U.res.bw_hi - U.res.bw_lo;
      dt_at_freq(M.target, &M.t_swr, &M.t_r, &M.t_x);
      // Stars rate the SWR at the target: that's where you'll operate
      if ((U.res.flags & DTM_VALID) && !(U.res.flags & DTM_OPEN) && !M.uncal && M.cal != 2) M.stars = dt_stars(M.t_swr);   // no stars for rough readings (none or a starter)
      if (M.band_hi > M.band_lo) { M.swr_edge_lo = dt_swr_at_freq(M.band_lo); M.swr_edge_hi = dt_swr_at_freq(M.band_hi); }
#ifdef SP6VWN_INT3B
      M.curve_n=sweep_points; M.chart_point=dt_live_chart_point;
#else
      int n = sweep_points < DT_CURVE_MAX ? sweep_points : DT_CURVE_MAX;
      for (int i = 0; i < n; i++) M.curve[i] = dt_swr_point(i * (sweep_points - 1) / (n - 1));
      M.curve_n = n;
#endif
    }
    break;
  }
  case V_MULTI: {
    int first = dt_groups[U.multi_group].first;
    M.screen = DT_SCR_LIST; M.title = "MULTI-BAND SCAN";
#ifdef DT_DEEPVNA
    M.cal=dt_status_group(U.multi_group);
#endif
    for (int i = 0; i < U.multi_n; i++) {
      M.items[i].label = dt_bands[first + i].name;
      char *t = dt_multi_txt[i];
      switch (U.multi_state[i]) {
        case 1: {
          if (!(U.multi_swr[i] < 5.0f)) {                  // no usable dip in this band
            M.items[i].value = "HIGH";
#ifdef DT_DEEPVNA
            M.items[i].value_warn = 2;
#else
            M.items[i].value_warn = 1;
#endif
            break;
          }
          char *p = dt_fmt_fixed(t, U.multi_swr[i], 2);
          *p++ = ' '; *p++ = '\x80'; *p++ = ' ';
          dt_fmt_fixed(p, U.multi_f[i] / 1e6f, U.multi_f[i] >= 100000000 ? 2 : 3);
          M.items[i].value = t;
#ifdef DT_DEEPVNA
          M.items[i].value_good = dt_ui_swr_grade(U.multi_swr[i])==0;
          M.items[i].value_warn = dt_ui_swr_grade(U.multi_swr[i]);
#else
          M.items[i].value_good = U.multi_swr[i] <= 1.5f;
          M.items[i].value_warn = U.multi_swr[i] > 2.0f;
#endif
          M.items[i].stars = dt_stars(U.multi_swr[i]);
          break;
        }
        case 2: M.items[i].value = "NO CAL"; M.items[i].value_warn = 2; break;
        case 3: M.items[i].value = "scanning..."; break;
#ifdef DT_DEEPVNA
        case 4: M.items[i].value = "RF ERROR"; M.items[i].value_warn = 2; break;
#endif
        default: M.items[i].value = "-"; break;
      }
    }
    M.n_items = U.multi_n;
    M.note = U.multi_busy ? "Scanning, one band at a time..." :
             "Best SWR and its frequency in MHz. Select a band to tune it. GROUP picks HF, VHF/UHF, LoRa or other.";
    dt_set_keys("MENU", "GROUP", "SCAN", "OPEN");
    break;
  }
  case V_GROUPS:
    M.screen = DT_SCR_LIST; M.title = "BANDS";
#ifdef DT_DEEPVNA
    if (U.sel<DT_GROUPS) M.cal=dt_status_group(U.sel);
#endif
    for (int i = 0; i < DT_GROUPS; i++) { M.items[i].label = dt_groups[i].name; M.items[i].value = dt_groups[i].span; }
    M.n_items = DT_GROUPS;
    M.note = "Pick a group, then a band. Bands without a calibration go straight to the calibration steps.";
    dt_set_keys(dt_band >= 0 ? "BACK" : "MENU", "UP", "DOWN", "SELECT");
    break;
  case V_BANDS: {
    M.screen = DT_SCR_LIST; M.title = dt_groups[U.group].name;
    int first = dt_groups[U.group].first, n = dt_groups[U.group].count;
    for (int i = 0; i < n && i < DT_LIST_MAX; i++) {
      int slot = dt_band_cal_slot(first + i);
      M.items[i].label = dt_bands[first + i].name;
      M.items[i].value = slot >= 0 ? dt_slot_name(slot) : "NO CAL";
      M.items[i].value_warn = slot < 0;
    }
    M.n_items = n;
#ifdef DT_DEEPVNA
    if (U.sel<n) M.cal=dt_status_range(dt_band_lo(first+U.sel),dt_band_hi(first+U.sel));
#endif
    dt_set_keys("BACK", "UP", "DOWN", "SELECT");
    break;
  }
  case V_CAL_SETUP:
    M.screen = DT_SCR_LIST; M.title = "CALIBRATE"; M.cal = dt_cal_state();
#ifdef SP6VWN_CAL_STORAGE
    M.cal_list=1;
#endif
    for (int i = 0; i < DT_CAL_PRESETS; i++) M.items[i].value = dt_cal_ranges[i].span;
#ifdef SP6VWN_CAL_STORAGE
    M.items[0].label="LW low band";M.items[1].label="HF";M.items[2].label="VHF";
    M.items[3].label="UHF 300\x83" "600";M.items[4].label="UHF 600\x83" "1000";M.items[5].label="1 to 1.5 GHz";
#else
#ifdef DT_DEEPVNA
    M.items[0].label = "LW low band"; M.items[1].label = "HF all bands";
    M.items[2].label = "VHF / UHF"; M.items[3].label = "LoRa / 33cm";
#else
    M.items[0].label = "HF all bands"; M.items[1].label = "VHF / UHF"; M.items[2].label = "LoRa / 33cm";
#endif
#ifdef DT_V2
#ifdef DT_F1
    M.items[3].label = "1 to 1.3 GHz";
#else
#ifdef DT_DEEPVNA
    M.items[4].label = "1 to 1.5 GHz";
#else
    M.items[3].label = "1 to 3 GHz";
#endif
#endif
#endif
 #endif /* SP6VWN_CAL_STORAGE */
    M.n_items = DT_CAL_PRESETS;
    if (dt_band >= 0) { M.items[DT_CAL_PRESETS].label = "This band only"; M.items[DT_CAL_PRESETS].value = dt_bands[dt_band].name; M.n_items = DT_CAL_PRESETS + 1; }
#ifdef DT_DEEPVNA
    if (U.sel<DT_CAL_PRESETS) dt_cal_s11_panel(dt_cal_ranges[U.sel].lo,dt_cal_ranges[U.sel].hi);
    else if (dt_band>=0 && U.sel==DT_CAL_PRESETS) {freq_t lo,hi;dt_view_range(dt_band,&lo,&hi);dt_cal_s11_panel(lo,hi);}
    else M.cal=0;
    for(int i=0;i<DT_CAL_PRESETS;i++){
      int state=dt_status_range(dt_cal_ranges[i].lo,dt_cal_ranges[i].hi);
      M.items[i].value_good=state==1;M.items[i].value_warn=state==2?1:state==0?2:0;
    }
    if(dt_band>=0){freq_t lo,hi;dt_view_range(dt_band,&lo,&hi);int state=dt_status_range(lo,hi);M.items[DT_CAL_PRESETS].value_good=state==1;M.items[DT_CAL_PRESETS].value_warn=state==2?1:state==0?2:0;}
#endif
    M.note = "You need the OPEN, SHORT and LOAD from the kit. Takes about a minute, and every band in the range is then ready to measure.";
    if (U.cal_armed && U.sel == DT_CAL_PRESETS) {    // dt_cal_start(): another band uses the calibration it would replace
      M.items[DT_CAL_PRESETS].value = "press again"; M.items[DT_CAL_PRESETS].value_warn = 1;
      M.note = dt_cal_warn;
#ifdef DT_DEEPVNA
      M.cal_panel=0;M.items[DT_CAL_PRESETS].value_good=0;
#endif
    }
#ifdef SP6VWN_S21_CAL
    M.items[M.n_items].label="S21 calibration";
#ifdef SP6VWN_INT3B
    /* Set row status even when S11 is selected; populate detail only when selected. */
    M.items[M.n_items].value=dt_s21_match>=0?"OK":dt_s21_meta_state[0]==S21_CAL_DISK_ERROR?"DISK ERROR":dt_s21_stored>=0?"RAW":"NO CAL";
    M.items[M.n_items].value_good=dt_s21_match>=0;M.items[M.n_items].value_warn=dt_s21_match>=0?0:dt_s21_meta_state[0]==S21_CAL_DISK_ERROR?2:dt_s21_stored>=0?1:2;
    if(U.sel==M.n_items)dt_cal_s21_panel();
#else
    M.items[M.n_items].value="THRU / ISOLIN";
    if(U.sel==M.n_items){M.cal=-1;M.note="Independent transmission calibration.";}
#endif
    M.n_items++;
#endif
    dt_set_keys("MENU", "UP", "DOWN", "START");
    break;
#ifdef SP6VWN_S21_CAL
  case V_S21_CAL: {
#ifdef SP6VWN_INT3B
    static char range[48],count[24],db[24],phase[24],failed[48];
    M.title="S21 calibration"; M.cal=-1; M.z75=0; M.help=0; M.sel=255;
    M.cal_s21=1; M.cal_name="S21"; M.cal_lo=s21_lo; M.cal_hi=s21_hi; M.cal_points=s21_n; M.points=s21_n;
    M.cal_step=sc_stage==SC_ISO?1:0; M.cal_done_mask=(s21_cal_t_ready?1:0)|(s21_cal_i_ready?2:0);
    M.cal_busy=s21_cal_busy; M.cal_warn=sc_error; M.s21_count=s21_cal_count;
    M.s21_cal_stage=sc_stage; M.s21_isolin=(s21_saved_header.flags&S21_CAL_ISOLIN)!=0;
    M.note=s21_cal_note;
    if(sc_failed<s21_n){dt_cat(dt_fmt_uint(failed,s21_grid_hz(s21_lo,s21_hi,s21_n,sc_failed))," Hz"); M.cal_bands=failed;}
    if(sc_stage==SC_SETUP){
      M.screen=DT_SCR_LIST; M.n_items=3;
      dt_fmt_freq(dt_cat(dt_fmt_freq(range,s21_lo)," - "),s21_hi);
      M.items[0]=(dt_item_t){.label="RANGE",.value=range}; dt_fmt_uint(count,s21_n);
      M.items[1]=(dt_item_t){.label="POINTS",.value=count};
      M.items[2]=(dt_item_t){.label="CAL FOR GRID",.value=s21_saved_state==S21_CAL_SAVED?(M.s21_isolin?"THRU + ISOLIN":"THRU"):s21_saved_state==S21_CAL_NONE?"NO CAL":"DISK ERROR",.value_good=s21_saved_state==S21_CAL_SAVED};
      M.note="Select RANGE, then START. Set points in Settings. Saving replaces the last S21 grid calibration.";
      if(s21_saved_state==S21_CAL_SAVED)dt_set_keys("BACK","RANGE","VERIFY","START");
      else dt_set_keys("BACK","RANGE","START",NULL);
    }else if(sc_stage==SC_DONE||sc_stage==SC_RESULT){
      M.screen=DT_SCR_CAL_DONE;
      M.cal_save_bad=0;
      if(sc_stage==SC_RESULT&&s21_verify_done){dt_cat(dt_fmt_fixed(db,s21_verify_db,3)," dB");dt_cat(dt_fmt_fixed(phase,s21_verify_phase,3)," deg");M.items[0].value=db;M.items[1].value=phase;}
      dt_set_keys("BACK","REDO","VERIFY",NULL);
    }else{
      M.screen=DT_SCR_CAL_STEP;
      M.key_wide_last=1;
      if(s21_cal_busy){if(sc_stage==SC_SAVE)dt_set_keys("SAVING",NULL,NULL,NULL);else dt_set_keys("CANCEL","MEASURING",NULL,NULL);}
      else if(sc_stage==SC_SAVE)dt_set_keys("BACK","SAVE",NULL,NULL);
      else if(sc_stage==SC_ISO)dt_set_keys("BACK","SKIP", "MEASURE",NULL);
      else dt_set_keys("BACK","MEASURE",NULL,NULL);
    }
#else
    static char count[24],generation[24],db[24],phase[24];
    M.screen=DT_SCR_LIST;M.title="S21 calibration";M.cal=-1;M.sel=255;M.n_items=8;M.help=0;
    M.items[0].label="RANGE";M.items[0].value="50 kHz - 1500 MHz";
#ifdef SP6VWN_INT3B
    static char rg[48];dt_fmt_freq(rg,s21_lo);dt_fmt_freq(dt_cat(rg+strlen(rg)," - "),s21_hi);M.items[0].value=rg;M.points=s21_n;
#endif
    M.items[1].label="NEW THRU";M.items[1].value=s21_cal_t_ready?"OK":"--";M.items[1].value_good=s21_cal_t_ready;
    M.items[2].label="NEW ISOLIN";M.items[2].value=s21_cal_i_ready?"OK":"OPTIONAL";M.items[2].value_good=s21_cal_i_ready;
    M.items[3].label="POINTS";dt_fmt_uint(dt_cat(dt_fmt_uint(count,s21_cal_count)," / "),
#ifdef SP6VWN_INT3B
    s21_n
#else
    S21_CAL_N
#endif
    );M.items[3].value=count;
    M.items[4].label="SAVED S21";M.items[4].value=s21_saved_state==S21_CAL_SAVED?(s21_saved_header.flags&S21_CAL_ISOLIN?"THRU + ISOLIN":"THRU"):s21_saved_state==S21_CAL_NONE?"NO CAL":"DISK ERROR";
    M.items[4].value_good=s21_saved_state==S21_CAL_SAVED;M.items[4].value_warn=s21_saved_state==S21_CAL_DISK_ERROR?2:0;
    M.items[5].label="GENERATION";dt_fmt_uint(generation,s21_saved_header.generation);M.items[5].value=s21_saved_state==S21_CAL_SAVED?generation:"--";
    M.items[6].label="MAX ERROR dB";M.items[6].value="--";
    M.items[7].label="MAX ERROR PHASE";M.items[7].value="--";
    if(s21_verify_done){dt_cat(dt_fmt_fixed(db,s21_verify_db,3)," dB");dt_cat(dt_fmt_fixed(phase,s21_verify_phase,3)," deg");M.items[6].value=db;M.items[7].value=phase;}
    M.note=s21_cal_note?s21_cal_note:"Connect PORT 1 to PORT 2. Press THRU.";
    if(s21_cal_busy)dt_set_keys("BACK",NULL,NULL,NULL);
    else {
      dt_set_keys("BACK","THRU","ISOLIN",s21_cal_t_ready?(s21_cal_i_ready?"SAVE":"SAVE THRU"):(s21_saved_state==S21_CAL_SAVED?"VERIFY":"SAVE THRU"));
#ifdef SP6VWN_INT3B
      if(!s21_cal_t_ready){M.keys[4]=M.keys[3];M.keys[3]="RANGE";}
#endif
    }
    #endif
    break;
  }
#endif
  case V_CAL_STEP:
    M.screen = DT_SCR_CAL_STEP; M.cal_name = dt_cal_name;
    M.cal_step = U.cal_step; M.cal_done_mask = U.cal_done; M.cal_warn = U.cal_warn; M.cal_busy = U.cal_busy;
    M.key_wide_last = 1;
    if (U.cal_busy)      dt_set_keys("BACK", "MEASURING", NULL, NULL);
#ifdef DT_DEEPVNA
    else if (U.cal_warn == 6) dt_set_keys("BACK", "MEASURE AGAIN", NULL, NULL);
    else if (U.cal_warn == 7) dt_set_keys("BACK", "REDO OPEN", NULL, NULL);
#endif
    else if (U.cal_warn == 5) dt_set_keys("BACK", "REDO OPEN", NULL, NULL);
    else if (U.cal_warn == 4) dt_set_keys("BACK", "IGNORE", "REDO OPEN", NULL);
    else if (U.cal_warn) dt_set_keys("BACK", "IGNORE", "MEASURE AGAIN", NULL);
    else                 dt_set_keys("BACK", "MEASURE", NULL, NULL);
    break;
  case V_CAL_DONE: {
    M.screen = DT_SCR_CAL_DONE; M.title = "CALIBRATE"; M.cal = 1; M.cal_save_bad = U.cal_save_bad;
#ifdef DT_DEEPVNA
    if (U.cal_save_bad) M.cal = dt_cal_state();
    else if (journal_pending >= 0) M.cal_save_bad = 2; // durable journal, primary not restored
#endif
    M.cal_name = dt_cal_name; M.cal_lo = cal_frequency0; M.cal_hi = cal_frequency1; M.cal_points = cal_sweep_points;
    int first = -1, last = -1;
    for (int b = 0; b < DT_BAND_COUNT && M.cal_band_n < 12; b++)
      if (dt_band_lo(b) >= cal_frequency0 && dt_band_hi(b) <= cal_frequency1) {
        M.cal_band_list[M.cal_band_n++] = dt_bands[b].name;
        if (first < 0) first = b;
        last = b;
      }
    static char span[24];
    if (first >= 0) {
      char *p = span;
      for (const char *s = dt_bands[first].name; *s; ) *p++ = *s++;
      if (last != first) { *p++ = ' '; *p++ = '\x83'; *p++ = ' '; for (const char *s = dt_bands[last].name; *s; ) *p++ = *s++; }
      *p = 0;
      M.cal_bands = span;
    } else M.cal_bands = "-";
    M.key_wide_last = 1;
    dt_set_keys("MENU", "REDO", "ANTENNA CHECK", NULL);
    break;
  }
  case V_SETTINGS: {
    static char bright[8];
    char *p = dt_fmt_uint(bright, config._brightness); p[0] = '%'; p[1] = 0;
    M.screen = DT_SCR_LIST; M.title = "SETTINGS";
#ifdef DT_DEEPVNA
    M.settings_list = 1;
#endif
    M.items[S_THEME].label = "Theme";               M.items[S_THEME].value = dt_themes[M.theme].name;
    M.items[S_BRIGHT].label = "Brightness";         M.items[S_BRIGHT].value = bright;
#if defined(DT_V2) && !defined(DT_DEEPVNA) && DT_SMALL
    // The 2.8" V2_2's panel is not turned: the default rotation is upright
    M.items[S_SCREEN].label = "Screen";             M.items[S_SCREEN].value = (DT_CFG_FLAGS & DT_FLAG_ROT_ALT) ? "Flipped" : "Normal";
#elif defined(DT_V2) && !defined(DT_DEEPVNA)
    // The SAA-2N's panel sits the other way round from the H4's: its upright
    // view is the alternative rotation, which the V2 host sets as its default
    M.items[S_SCREEN].label = "Screen";             M.items[S_SCREEN].value = (DT_CFG_FLAGS & DT_FLAG_ROT_ALT) ? "Normal" : "Flipped";
#else
    M.items[S_SCREEN].label = "Screen";             M.items[S_SCREEN].value = (DT_CFG_FLAGS & DT_FLAG_ROT_ALT) ? "Flipped" : "Ports on top";
#endif
    M.items[S_JOG].label = "Jog direction";         M.items[S_JOG].value = (DT_CFG_FLAGS & DT_FLAG_JOG_REV) ? "Reversed" : "Normal";
#ifdef DT_FV2
    M.items[S_TOUCH].label = "Touch calibration";   M.items[S_TOUCH].value = "3 crosses";
#else
    M.items[S_TOUCH].label = "Touch calibration";   M.items[S_TOUCH].value = "landscape";
#endif
#ifndef SP6VWN_INT3A
    M.items[S_BACKUP].label = "Back up to SD";       M.items[S_BACKUP].value = U.sel == S_BACKUP && U.sd_msg ? U.sd_msg : "calibrations";
    M.items[S_RESTORE].label = "Restore from SD";    M.items[S_RESTORE].value = U.sd_armed ? "press again" :
                                                     U.sel == S_RESTORE && U.sd_msg ? U.sd_msg : "replaces slots";
    M.items[S_RESTORE].value_warn = U.sd_armed;
#endif
    M.items[S_REF].label = "Reference";             M.items[S_REF].value = (DT_CFG_FLAGS & DT_FLAG_Z75) ? "75 " OHM : "50 " OHM;
    M.items[S_ITU].label = "ITU region";            M.items[S_ITU].value = dt_itu_name(dt_itu);
#ifndef SP6VWN_INT3A
    { static const char *const gen[3] = {"Si5351", "MS5351", "SWC5351"};
      M.items[S_GEN].label = "Generator chip";      M.items[S_GEN].value = gen[config._band_mode < 3 ? config._band_mode : 0]; }
#endif
#ifndef DT_DEEPVNA
    M.items[S_DFU].label = "Firmware update";       M.items[S_DFU].value = U.dfu_armed ? "press again" : "DFU mode";
    M.items[S_DFU].value_warn = U.dfu_armed;
#endif
#ifdef DT_DEEPVNA
    M.items[S_LANG].label = "Language";
    M.items[S_LANG].value = DT_CFG_LANG == DT_LANG_PL ? "Polski" : "English";
#endif
    M.items[S_ABOUT].label = "About";
#ifdef SP6VWN_INT3A
    static char pts[5]; dt_fmt_uint(pts,dt_selected_points());
    M.items[S_POINTS].label="Sweep points"; M.items[S_POINTS].value=pts;
#ifdef SP6VWN_INT3B
    M.items[S_TRACE_WIDTH].label="Trace width"; M.items[S_TRACE_WIDTH].value=dt_trace_px()==2?"2 px":"1 px";
#endif
#endif
    M.n_items = S_COUNT;
    M.note = U.sel == S_BACKUP || U.sel == S_RESTORE
           ? "Calibrations go to the card's DIPSTICK folder, one file per slot. Restore puts them back."
           : U.sel == S_GEN ? "Must match the H4's oscillator chip (most new ones are MS5351). Wrong = bad readings above 300 MHz."
           : U.sel == S_DFU ? "Press twice: the screen goes dark, ready for a new firmware over USB. Switch off and on to cancel."
#ifdef SP6VWN_INT3A
           : U.sel == S_POINTS ? "101 / 201 / 301 points. S11 calibration grid unchanged."
#ifdef SP6VWN_INT3B
           : U.sel == S_TRACE_WIDTH ? "Trace width in LCD pixels, for all measurement charts."
#endif
#endif
           : U.sel == S_REF ? "75 " OHM " for TV coax and 75 " OHM " antennas. Calibrate with the usual 50 " OHM " LOAD."
           : U.sel == S_ITU ? "IARU Region 1 Europe/Africa, 2 Americas, 3 Asia-Pacific. Sets Antenna Check MODE targets and band edges."
           : U.sel == S_TOUCH ? "Use the stylus or a fingernail, not a fingertip. A fingertip gives a rough calibration, and taps then land a little off."
#if defined(DT_DEEPVNA)
           : U.sel == S_LANG ? "Language: choose English or Polish."
           : U.sel == S_SCREEN ? "Pick Flipped if the picture is upside down with the ports on top. Touch and the knob follow."
           : U.sel == S_THEME ? "Select the interface color theme."
           : U.sel == S_BRIGHT ? "Adjust the display brightness."
           : U.sel == S_JOG ? "Change the knob rotation direction."
           : U.sel == S_ABOUT ? "View firmware and author information."
           : "CHANGE steps through each setting. Jog direction: if turning the knob moves the wrong way.";
#elif defined(DT_FV2)
           : "CHANGE steps through each setting. Jog direction swaps what the left and right keys do.";
#elif defined(DT_V2)
           : "CHANGE steps through each setting. Screen: change it if the picture is upside down.";
#else
           : "CHANGE steps through each setting. Screen: pick Flipped if the picture is upside down with the ports on top.";
#endif
    dt_set_keys("MENU", "UP", "DOWN", "CHANGE");
    break;
  }
  case V_ABOUT:
    M.screen = DT_SCR_ABOUT; M.title = "ABOUT";
#ifdef DT_DEEPVNA
    M.about_bat_mv = battery_mv;
    M.about_bat_raw = bat_raw_last();
    fmt_hex(M.about_lcd, ((uint32_t)lcd_id[0]<<16)|((uint32_t)lcd_id[1]<<8)|lcd_id[2], 6);
#endif
#ifndef DT_DEEPVNA
    M.stamp = U.about_taps >= 5;                     // easter egg: tap the About screen 5 times
#endif
#if defined(DT_FV2)
    M.version = dt_fv2_about[0] ? dt_fv2_about : DT_VERSION " \x80 " DT_FV2_NAME DT_FV2_VERSION;
#elif defined(DT_V2)
#if DT_SMALL
    M.version = DT_VERSION " \x80 V2_2 2.8\" port";
#else
    M.version = DT_VERSION " \x80 V2_2 / SAA-2N port";
#endif
#else
    M.version = DT_VERSION " \x80 NanoVNA-D 1.2.52";
#endif
    dt_set_keys("BACK", NULL, NULL, NULL);
    break;
#ifdef DT_DEEPVNA
  case V_FERRITE:
    M.screen = DT_SCR_FERRITE; M.title = "FERRITE TEST";
    M.cal = dt_slot_state(dt_cal_slot_for(U.fe_f,U.fe_f)); M.z75=0;
    if (U.fe_state==FE_NOCAL || U.fe_state==FE_RESTORE) M.cal=0;
    M.fe_f=U.fe_f; M.fe_step=dt_tune_steps[U.fe_step]; M.fe_turns=U.fe_turns;
    M.fe_state=U.fe_state; M.r=U.fe.r; M.x=U.fe.x; M.fe_z=U.fe.z;
    M.fe_l=U.fe.l_nh; M.fe_al=U.fe.al_nh; M.fe_q=U.fe.q;
    dt_set_keys("BACK", "STEP", "FREQ", "TURNS"); M.keys[4]="MEASURE";
    break;
#endif
  case V_TUNE:
    M.screen = DT_SCR_TUNE; M.title = "TUNE";
#ifdef DT_DEEPVNA
    M.cal = dt_status_active(U.tune_f,U.tune_f); // actual loaded correction, not merely a saved slot
    M.uncal = M.cal==0;
#else
    M.cal = dt_slot_state(U.tune_cal);             // STARTER when the slot in use is one
    M.uncal = U.tune_cal < 0;
#endif
    for (int b = 0; b < DT_BAND_COUNT; b++)
      if (U.tune_f >= dt_band_lo(b) && U.tune_f <= dt_band_hi(b)) { M.band = dt_bands[b].name; break; }
    M.tune_f = U.tune_f; M.tune_step = dt_tune_steps[U.tune_step];
    if (U.tune_have) {
#ifdef DT_DEEPVNA
      M.flags = DTM_VALID | (!isfinite(U.tune_swr) ? DTM_OPEN : 0);
#else
      M.flags = DTM_VALID | (U.tune_swr > 50.0f || U.tune_swr != U.tune_swr ? DTM_OPEN : 0);
#endif
      M.swr = U.tune_swr; M.r = U.tune_r; M.x = U.tune_x;
      M.tune_best = U.tune_best;
      if (!(M.flags & DTM_OPEN) && !M.uncal && M.cal != 2) M.stars = dt_stars(U.tune_swr);
    }
    dt_set_keys("MENU", "STEP", "\x81", "+");
    M.keys[4] = "FREQ";
    break;
  case V_CHART: {
    static const char *const titles[DT_CHART_COUNT] = {"SWR CHART", "SMITH CHART", "R + jX CHART"};
    M.screen = DT_SCR_CHART; M.title = titles[U.chart];
    M.chart = U.chart;
    M.band = dt_band >= 0 ? dt_bands[dt_band].name : NULL;
    M.cal = dt_cal_state();
#ifdef DT_DEEPVNA
    M.cal=dt_status_active(frequency0,frequency1);
#endif
    M.f0 = frequency0; M.f1 = frequency1;
    if (dt_band >= 0) { M.band_lo = dt_band_lo(dt_band); M.band_hi = dt_band_hi(dt_band); }
    if (U.have && sweep_points >= 2) {
#ifdef SP6VWN_INT3B
      int n=sweep_points, best=0;
      M.chart_point=dt_live_chart_point;
      float bs=INFINITY;
      for(int i=0;i<n;i++){float a,b;dt_live_chart_point(DT_CHART_SWR,i,&a,&b);if(a<bs){bs=a;best=i;}}
#else
      int n = DT_CHART_MAX, best = 0;
      float bs = INFINITY;
      for (int i = 0; i < n; i++) {
        int k = i * (sweep_points - 1) / (n - 1);
        float gr, gi, r, x;
        dt_point(k, &gr, &gi, &r, &x);
        float s = dt_swr_point(k);
        if (s < bs) { bs = s; best = i; }
        if (U.chart == DT_CHART_SWR)        { M.ca[i] = s; M.cb[i] = 0; }
        else if (U.chart == DT_CHART_SMITH) { M.ca[i] = gr; M.cb[i] = gi; }
        else                                { M.ca[i] = r; M.cb[i] = x; }
      }
      #endif
      M.chart_n = n;
      if (!U.mk_set) U.mk = best;                  // until moved, the marker follows the dip
      if (U.mk >= n) U.mk = n - 1;
      M.mk = U.mk;
      int k = U.mk * (sweep_points - 1) / (n - 1);
      float gr, gi;
      dt_point(k, &gr, &gi, &M.r, &M.x);
#ifdef SP6VWN_INT3B
      M.swr=dt_s11_swr(gr,gi);
#else
      M.swr = dt_swr_point(k);
#endif
      M.mk_f = getFrequency(k);
    }
#ifdef DT_DEEPVNA
    M.note = !M.cal ? "NO CAL: readings are rough" : "Select marker to edit. CHART changes chart.";
#else
    M.note = !M.cal ? "NO CAL: readings are rough" : "Jog moves the marker. Push: next chart";
#endif
    dt_set_keys(U.chart_adv ? "BACK" : "MENU", DT_KEY_DOWN, DT_KEY_UP, "CHART");
    break;
  }
  case V_CABLE: {
    // The list previews length from the highlighted cable. Otherwise a saved
    // custom velocity factor wins over the named coax.
    int ci = U.cab_pick ? U.cab_pick_sel : DT_COAX_IDX;
    if (ci < 0 || ci >= DT_COAX_COUNT) ci = 0;
    float vf = dt_coax[ci].vf;
    const char *cname = dt_coax[ci].name;
    if (!U.cab_pick && !U.vf_edit && dt_vf_on()) { vf = dt_vf_hh() / 100.0f; cname = "Custom"; }
    M.screen = DT_SCR_CABLE; M.title = U.vf_edit ? "CUSTOM VF" : "CABLE CHECK";
#ifdef DT_DEEPVNA
    M.cal=U.cab_status_valid?U.cab_status:dt_status_cable_available(false);
#else
    { int cs = dt_cal_slot_for(3000000, 28000000);
      M.cal = dt_slot_state(cs >= 0 ? cs : dt_any_cal_slot()); }
#endif
    M.cab_busy = U.cab_busy; M.cab_nocal = U.cab_nocal;
    M.cab_flags = U.cab.flags;
    M.cab_len = DT_C_MPS * vf * U.cab.delay / 2;
    M.cab_vf = vf; M.cab_coax = cname;
    M.cab_feet = !(DT_CFG_FLAGS & DT_FLAG_METRES);
    M.cab_loss_hf = U.cab_loss_hf; M.cab_loss_vhf = U.cab_loss_vhf;
    if (U.cab_band >= 0 && U.cab_loss_band >= 0) {
      M.cab_band = dt_bands[U.cab_band].name; M.cab_loss_band = U.cab_loss_band;
      M.cab_band_hf = dt_band_hi(U.cab_band) < 45000000;
    }
    M.coax_open = U.cab_pick && !U.vf_edit;
    M.coax_n = DT_COAX_COUNT < DT_COAX_LIST_MAX ? DT_COAX_COUNT : DT_COAX_LIST_MAX;
    M.coax_sel = ci;
    for (int i = 0; i < M.coax_n; i++) { M.coax_name[i] = dt_coax[i].name; M.coax_vf[i] = dt_coax[i].vf; }
    M.vf_edit = U.vf_edit; M.vf_n = U.vf_n; M.vf_d0 = U.vf_d0; M.vf_d1 = U.vf_d1;
    M.vf_key = U.vf_key; M.vf_err = U.vf_err;
    if (U.vf_edit)       dt_set_keys("CANCEL", "OK", NULL, NULL);
    else if (U.cab_pick) dt_set_keys("CANCEL", "CUSTOM", "SELECT", NULL);
    else                 dt_set_keys("MENU", "COAX", M.cab_feet ? "M" : "FT", "TABLE");
    if (!U.cab_pick && !U.vf_edit) M.keys[4] = "MEASURE";
    M.key_wide_last = 1;
    break;
  }
  case V_COAXT: {
    static char len[12], stepv[12];
    bool feet = !(DT_CFG_FLAGS & DT_FLAG_METRES);
    M.screen = DT_SCR_COAXT; M.title = "COAX TEST";
#ifdef DT_DEEPVNA
    M.cal=U.cx_step>=2?U.cx_status:dt_status_cable_available(true);
#endif
    M.cx_step = U.cx_step; M.cx_busy = U.cx_busy;
    M.cx_unit = feet ? "ft" : "m";
    if (U.cx_len10) { dt_fmt_fixed(len, U.cx_len10 / 10.0f, 1); M.cx_len = len; }
    { static const char *const st[3] = {"0.1", "1", "10"}; char *p = dt_cat(stepv, st[U.cx_lstep % 3]); p = dt_cat(p, " "); dt_cat(p, M.cx_unit); M.cx_stepv = stepv; }
    static const char *const msgs[] = {NULL,
      "No reading: calibrate HF all bands first (and VHF/UHF for short cables).",
      "Most of the signal is soaked up at the far end: take the antenna or load off.",
      "Too long for this sweep to measure.",
      "The far end doesn't read as a short. Check the short and press MEASURE again.",
      "The far end reads as a short. Open it (if it is open, the cable has a fault) and press MEASURE again."};
    M.cx_msg = U.cx_err < 6 ? msgs[U.cx_err] : NULL;
    M.cx_z0 = U.cx_z0; M.cx_delay = U.cx.delay / 2;
    float lm = dt_cx_len_m();
    M.cx_vf = lm > 0 && U.cx.delay > 0 ? 2.0f * lm / (DT_C_MPS * U.cx.delay) : 0;
    if (U.cx_step == 0)      { dt_set_keys("BACK", "STEP", "\x81", "+"); M.keys[4] = "NEXT"; }
    else if (U.cx_step < 3)  { dt_set_keys("BACK", "MEASURE", NULL, NULL); M.key_wide_last = 1; }
    else if (dt_cx_vf_ok())  dt_set_keys("BACK", feet ? "M" : "FT", "AGAIN", "USE VF");
    else                     dt_set_keys("BACK", feet ? "M" : "FT", "AGAIN", NULL);
    break;
  }
  case V_CABLE_TBL: {
    static char txt[DT_LOSS_TBL][32];
    float vf_now = dt_vf_on() ? dt_vf_hh() / 100.0f : dt_coax[DT_COAX_IDX].vf;
    float len = DT_C_MPS * vf_now * U.cab.delay / 2;
    bool feet = !(DT_CFG_FLAGS & DT_FLAG_METRES);
    bool ok = (U.cab.flags & DT_CABLE_VALID) && !(U.cab.flags & DT_CABLE_LOADED) && !(U.cab.flags & DT_CABLE_ALIAS) && len > 0.5f;
    M.screen = DT_SCR_LIST; M.title = "CABLE LOSS";
#ifdef DT_DEEPVNA
    M.cal=U.cab_status_valid?U.cab_status:dt_status_cable_available(false);
#endif
    for (int i = 0; i < DT_LOSS_TBL; i++) {
      M.items[i].label = dt_loss_tbl[i].name;
      if (U.cab_tbl[i] < 0 || !U.cab.flags || (U.cab.flags & DT_CABLE_LOADED)) { M.items[i].value = "-"; continue; }
      char *p = dt_fmt_fixed(txt[i], U.cab_tbl[i], 2); p = dt_cat(p, " dB");
      if (ok) {                                    // per 100 ft / 100 m, from the measured length
        float per = U.cab_tbl[i] * 100.0f / (feet ? len * 3.28084f : len);
        p = dt_cat(p, "  " MDOT "  "); p = dt_fmt_fixed(p, per, per < 10 ? 2 : 1); dt_cat(p, feet ? "/100ft" : "/100m");
      }
      M.items[i].value = txt[i];
      M.items[i].value_warn = U.cab_tbl[i] > 3.0f;   // half the power gone
    }
    M.n_items = DT_LOSS_TBL;
    M.sel = 0xFF;                                  // nothing to select
    dt_set_keys("BACK", NULL, NULL, NULL);
    break;
  }
  case V_KEYPAD:
    M.screen = DT_SCR_KEYPAD; M.title = U.kp_target == 1 ? "ENTER TARGET" : "ENTER FREQUENCY";
#ifdef DT_DEEPVNA
    if (U.kp_target == 3) { M.title="ENTER TURNS"; M.kp_integer=1; }
#endif
    M.kp_text = U.kp;
    M.kp_err = U.kp_err;
    if (U.kp_target == 1) dt_set_keys("BACK", "RESET", "kHz", "MHz");      // RESET: the target back to the MODE's frequency
#ifdef DT_DEEPVNA
    else if (U.kp_target == 3) dt_set_keys("BACK", "OK", NULL, NULL);
#endif
    else             dt_set_keys("BACK", "kHz", "MHz", NULL);
    break;
  case V_SAVED: {
    static char lbl[DT_SAVED_MAX][20];      // "#65535  GMRS/FRS": 16 and the end
    int n = dt_saved_count();
    M.screen = DT_SCR_LIST; M.title = "SAVED RESULTS";
    for (int i = 0; i < n; i++) {
      const dt_saved_t *r = &DT_SAVED_AREA[i];
      char *p = lbl[i]; *p++ = '#'; p = dt_fmt_uint(p, r->seq); *p++ = ' '; *p++ = ' ';
      strcpy(p, dt_bands[r->band].name);
      M.items[i].label = lbl[i];
      dt_saved_text(dt_multi_txt[i], r);
      M.items[i].value = dt_multi_txt[i];
      M.items[i].stars = dt_stars(r->swr100 / 100.0f);
      M.items[i].value_good = r->swr100 <= 150;
#ifdef DT_DEEPVNA
      M.items[i].value_warn = r->swr100 >= 200 ? 2 : r->swr100 > 150 ? 1 : 0;
#else
      M.items[i].value_warn = r->swr100 > 200;
#endif
    }
    M.n_items = n;
    M.note = n ? "COMPARE lays the saved curve under a live sweep of the same band. The newest 10 are kept."
               : "Nothing saved yet. In Antenna Check, press SAVE to keep a result to compare against later.";
    M.key_wide_last = 1;
    // Armed: "CONFIRM", not "DELETE?": the key font (dt_font_bodyb) has no '?', which vanished
    if (n) dt_set_keys("MENU", U.del_armed ? "CONFIRM" : "DELETE", "COMPARE", NULL);
    else   dt_set_keys("MENU", NULL, NULL, NULL);
    break;
  }
  }
}

//------------------------------------------------------------------------------
// Drawing
//------------------------------------------------------------------------------
#ifdef DT_DEBUG
static uint16_t dt_dbg_renders, dt_dbg_flushes, dt_dbg_sweeps, dt_dbg_trace = 3;   // step-log the first 3 renders
#define DT_STEP(...) do { if (dt_dbg_trace) DT_LOG(__VA_ARGS__); } while (0)
#else
#define DT_STEP(...) do {} while (0)
#endif

static void dt_flush(int y, int h, const uint16_t *buf) {
  (void)buf;                       // buf is spi_buffer, which lcd_bulk sends
#ifdef DT_DEBUG
  if (dt_dbg_trace && y == 0) DT_LOG(" flush y0 h%d", h);
  dt_dbg_flushes++;
#endif
#ifdef SP6VWN_INT3B
  if(U.view==V_S21){lcd_blit_landscape(y,h,buf);return;}
#endif
  lcd_bulk(0, y, DT_DW, h);   // real pixels (the same as DT_W on the H4)
}

#ifdef DT_DEEPVNA
static uint32_t dt_gfx_mem[(8220 + (sizeof(void *) - 4) * 2 * 150) / 4];
void dt_splash_build(void);
static void dt_render_splash(void) {
  dt_gfx_set_memory(dt_gfx_mem, sizeof dt_gfx_mem);
  dt_splash_build();
  dt_gfx_render(0, DT_H, spi_buffer, SPI_BUFFER_SIZE, dt_flush);
}
#endif
static void dt_render(void) {
  // DipStick's own drawing memory. (It used to borrow the classic plot's
  // trace_index, but that shrinks with the point count: about 4 KB at 201.)
  // 8020 bytes on the H4; a 64-bit host (the simulator) has bigger primitives
  // (pointers), so it gets the same room for points and text
#ifndef DT_DEEPVNA
  static uint32_t dt_gfx_mem[(8020 + (sizeof(void *) - 4) * 2 * 150) / 4];
#endif
  DT_STEP("render v%d", U.view);
  dt_gfx_set_memory(dt_gfx_mem, sizeof dt_gfx_mem);
  dt_build_model();
#ifdef DT_DEEPVNA
  dt_nav_model();
#endif
  DT_STEP(" model ok scr%d stars%d", M.screen, M.stars);
  dt_screen_build(&M);
#ifdef DT_DEEPVNA
  // Keep the no-update warning visible after leaving the startup/OSL screen.
  // A committed journal can be the sole valid copy of the new calibration.
  if (journal_pending >= 0 || storage_error) {
    int bar_w=DT_W;
#ifdef SP6VWN_INT3B
    if(U.view==V_S21)bar_w=DT_H;
#endif
    dt_rect(0, 0, bar_w, DT_STATUS_H, DT_RGB(175,0,20));
    dt_text(bar_w / 2, 4, &dt_font_small, DT_RGB(255,255,255), DT_CENTER,
            dt_ui_translate(journal_pending >= 0 ? "Do not update firmware. Restart to retry." :
                            storage_error == 1 ? "Settings not saved" : storage_error == 2 ? "Results not saved" : "Not saved"));
  }
#endif
  DT_STEP(" built %d prims ovf%d", dt_gfx_prim_count(), dt_gfx_overflow());
#ifdef SP6VWN_INT3B
  if(U.view==V_S21)dt_gfx_render_size(DT_H,DT_W,0,DT_W,spi_buffer,SPI_BUFFER_SIZE,dt_flush);
  else
#endif
  dt_gfx_render(0, DT_H, spi_buffer, SPI_BUFFER_SIZE, dt_flush);
  DT_STEP(" rendered");
#ifdef DT_DEEPVNA
  // Only a frame actually presented to the user becomes the SAVE snapshot.
  if (saved_snapshot_pending && U.view==V_CHECK) dt_capture_saved();
#endif
#ifdef DT_DEBUG
  dt_dbg_renders++;
  if (dt_dbg_trace) dt_dbg_trace--;
#endif
  U.dirty = false;
}

// Commit or invalidate the working sweep before any consumer (including the
// navigation model builder) can see it. No drawing or extra RF buffer here.
static void dt_ui_update_plot(bool capture) {
  if (!dt_sweep_fresh) {
    // What is swept changed (update_frequencies() asks for REDRAW_PLOT too) and no sweep of
    // it has completed: measured[] still holds the old one, so show nothing until it has
    U.have = false; U.tune_have = 0;
#ifdef DT_DEEPVNA
    saved_snapshot_pending = false;
    if (!saved_snapshot_input) saved_snapshot_valid = false;
#endif
    U.dirty = true;
  } else {     // a sweep of what is on screen finished
    dt_sweep_fresh = false;
    dt_analyze(&U.res);
    U.have = true;
#ifdef DT_DEEPVNA
    if (capture) dt_capture_saved();
    else saved_snapshot_pending = U.view==V_CHECK;
#endif
    if (U.view == V_CHECK || U.view == V_CHART) U.dirty = true;
    // Save the band picked with the arrows once it has stayed for 5 s, so
    // stepping through several bands is one flash write, not one per press
    if (U.band_save && dt_band >= 0 && chVTGetSystemTimeX() - U.band_time >= MS2ST(5000)) {
      U.band_save = 0;
      if (DT_BAND_NUM != dt_band + 1) { DT_SET_BAND(dt_band + 1); dt_save_config(); }
    }
    if (U.view == V_TUNE) {
      dt_tune_read(&U.tune_swr, &U.tune_r, &U.tune_x);
      if (U.tune_swr < 50.0f && (!U.tune_best || U.tune_swr < U.tune_best)) U.tune_best = U.tune_swr;
      U.tune_have = 1;
      U.dirty = true;
    }
  }
}

bool dt_ui_draw(uint16_t redraw) {
#ifdef DT_DEBUG
  { static systime_t last; systime_t now = chVTGetSystemTimeX();
    if (redraw & REDRAW_PLOT) dt_dbg_sweeps++;
    if (now - last > MS2ST(30000)) { last = now;
      DT_LOG("alive act%d v%d sweeps%u renders%u flushes%u", U.active, U.view, dt_dbg_sweeps, dt_dbg_renders, dt_dbg_flushes); } }
#endif
  if (!U.active) return false;
  if (redraw & REDRAW_PLOT) dt_ui_update_plot(true);
#ifdef DT_DEEPVNA
  // About diagnostics refresh only when the cached sample changes.
  if (U.view == V_ABOUT && (redraw & REDRAW_BATTERY)) {
    int mv = adc_vbat_read();
    if (mv != M.about_bat_mv || bat_raw_last() != M.about_bat_raw) U.dirty = true;
  }
#endif
  if (U.dirty) dt_render();
  return true;
}

//------------------------------------------------------------------------------
// Enter / leave
//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
// Built-in starter calibrations: a range with no calibration at all gets one in
// its preset slot (only if that slot is free). Calibrating the range replaces it.
//------------------------------------------------------------------------------
#ifndef DT_V2
#include "dt_starter.c"

static void dt_install_starters(void) {
  bool any = false;
  for (int k = 0; k < DT_STARTER_COUNT; k++) {
    const dt_starter_t *s = &dt_starters[k];
    const properties_t *p = get_properties(s->slot);
    // A starter from DT-1.02 or earlier had OPEN and SHORT swapped: replace it
    bool stale = p && p->_reserved == DT_CAL_STARTER && p->_cal_data[CAL_SHORT][0][0] != s->e[2][0][0];
    if (!stale && (dt_cal_slot_for(s->f0, s->f1) >= 0 || p != NULL)) continue;
    cal_frequency0 = s->f0;
    cal_frequency1 = s->f1;
    cal_sweep_points = DT_STARTER_POINTS;
    cal_status = CALSTAT_ED | CALSTAT_ES | CALSTAT_ER | CALSTAT_APPLY;
    for (int i = 0; i < DT_STARTER_POINTS; i++) {
      for (int t = 0; t < 3; t++) { cal_data[t][i][0] = s->e[t][i][0]; cal_data[t][i][1] = s->e[t][i][1]; }
      cal_data[CAL_THRU][i][0] = 1; cal_data[CAL_THRU][i][1] = 0;     // ET
      cal_data[CAL_ISOLN][i][0] = 0; cal_data[CAL_ISOLN][i][1] = 0;   // EX
    }
    current_props._reserved = DT_CAL_STARTER;
    caldata_save(s->slot);
    DT_LOG("starter cal -> slot %d", s->slot);
    any = true;
  }
  if (any) { int sl = dt_any_cal_slot(); if (sl >= 0) load_properties(sl); }
}
#endif // !DT_V2

void dt_ui_enter(void) {
  U.active = true;
  dt_apply_rotation();
  dt_go(V_MENU, dt_own_cal() ? M_CHECK : M_CAL);   // first run: point at Calibrate
}

void dt_ui_start(void) {
  DT_LOG("dt start flags %x band %d", DT_CFG_FLAGS, DT_CFG_BAND);
  dt_itu_apply(dt_itu_load());                     // band edges + MODE table for the saved region
  // Once: bring over calibrations from the stock layout (factory or DipStick 0.6)
  if (!(DT_CFG_FLAGS & DT_FLAG_IMPORTED)) {
    DT_CFG_FLAGS |= DT_FLAG_IMPORTED;              // marked first: never retried, even if it fails
    dt_save_config();
    dt_import_old_cal();
  }
  // Nothing calibrated at all: starter calibrations from the card, if there are any
  if (dt_any_cal_slot() < 0) { int n = dt_sd_restore(DT_CAL_FROM_SD); DT_LOG("sd starter %d", n); (void)n; }
#ifndef DT_V2
  // Ranges still with nothing: the built-in starter calibrations
  dt_install_starters();
#endif
  dt_ui_enter();
  // Power up on the last band used, if its calibration is still there
  int b = (int)DT_BAND_NUM - 1;
  if (b >= 0 && b < DT_BAND_COUNT && dt_band_cal_slot(b) >= 0) {
    dt_select_band(b);
#ifndef DT_DEEPVNA
    dt_go(V_CHECK, 0);
#endif
  }
#if defined(DT_V2) && DT_SMALL
  // 2.8": first start, or the touch was never calibrated: the crosses come up
  // before anything else (the default can send taps onto the title -> HELP).
  // Cancelled with the jog, they come back at the next power-on.
  if (dt_touch_needs_cal()) { ui_touch_cal_exec(); U.dirty = true; }
#endif
}

//------------------------------------------------------------------------------
// Calibration wizard
//------------------------------------------------------------------------------
static const uint8_t dt_cal_type[3] = {CAL_OPEN, CAL_SHORT, CAL_LOAD};

static void dt_cal_begin(uint8_t range) {
  freq_t lo, hi;
#ifdef DT_DEEPVNA
  dt_osl_begin();
  U.have = false; U.tune_have = 0; U.cal_save_bad = 0;
#endif
  U.cal_range = range;
  if (range < DT_CAL_PRESETS) {
    lo = dt_cal_ranges[range].lo; hi = dt_cal_ranges[range].hi;
    strcpy(dt_cal_name, dt_cal_ranges[range].name);
  } else {
    dt_view_range(dt_band, &lo, &hi);
    strcpy(dt_cal_name, dt_bands[dt_band].name);
  }
  set_sweep_points(SWEEP_POINTS_MAX);
  set_sweep_frequency(ST_START, lo);
  set_sweep_frequency(ST_STOP, hi);
  cal_status = 0;
  U.cal_step = U.cal_done = U.cal_warn = U.cal_busy = 0;
  dt_go(V_CAL_STEP, 0);
}


// What the part just measured on PORT 1 looks like, 0 if it looks right;
// 4 = the SHORT step shows the earlier OPEN was really a LOAD.
// Open and short read 180 degrees apart at every frequency (internal wiring
// shifts both equally), and a load reads far smaller than either.
// How strong the raw signal reads differs from unit to unit and falls off above
// 300 MHz (the generator runs on harmonics), so an OPEN on one unit can read as
// small as a LOAD does on another. With nothing to compare against yet, the
// OPEN step is never judged alone: the SHORT step compares the two (issue #45).
// Did the right part go on? Judged from the raw readings, by shape and not by size, so it holds on
// every band and on units with a weak signal (issue #45 showed that size alone does not):
//  - a real OPEN and SHORT are close to equal and opposite, so |o + s| is small next to |o - s|
//    (0.05 to 0.2 measured on an H4 from 1.5 MHz to 1 GHz; 0.8 or more with a LOAD in either place);
//  - a real LOAD sits well away from both (0.4 to 0.5 of the distance between them, measured).
// The OPEN step cannot be judged alone; a wrong part there shows up at the SHORT step.
// Between a clear pair (0.4 or less) and a clear wrong part (over 0.9) the SHORT step says nothing:
// a weak 2.8" H near 1 GHz read a correct pair as high as 0.58 (issue #72, measured on Lite, same
// rule), while another unit reads a LOAD at the OPEN step as low as 0.59. The LOAD step settles it:
// a LOAD that reads the same as the OPEN step did means one of the two was the wrong part.
static uint8_t dt_cal_check(uint8_t step) {
  int n = sweep_points, votes_load = 0, votes_open = 0, votes_short = 0, votes_open_load = 0, judged = 0, es_bad = 0;
  if (step == 0) return 0;
  for (int i = 0; i < n; i++) {
    const float *o = cal_data[CAL_OPEN][i], *s = cal_data[CAL_SHORT][i], *l = cal_data[CAL_LOAD][i];
    judged++;
    if (step == 1) {
      float sum2 = (o[0] + s[0]) * (o[0] + s[0]) + (o[1] + s[1]) * (o[1] + s[1]);
      float dif2 = (o[0] - s[0]) * (o[0] - s[0]) + (o[1] - s[1]) * (o[1] - s[1]);
      if (sum2 <= 0.81f * dif2) continue;                              // |o + s| <= 0.9 |o - s|: not clearly wrong
      float mo2 = o[0] * o[0] + o[1] * o[1], ms2 = s[0] * s[0] + s[1] * s[1];
      if (s[0] * o[0] + s[1] * o[1] > 0 && mo2 < 4 * ms2 && ms2 < 4 * mo2) votes_open++;   // the same part twice
      else if (ms2 < mo2) votes_load++;                                // this step read far smaller: a load
      else votes_open_load++;                                          // the OPEN step read far smaller
    } else {
      float span2 = (o[0] - s[0]) * (o[0] - s[0]) + (o[1] - s[1]) * (o[1] - s[1]);
      float dopen = (l[0] - o[0]) * (l[0] - o[0]) + (l[1] - o[1]) * (l[1] - o[1]);
      float dshort = (l[0] - s[0]) * (l[0] - s[0]) + (l[1] - s[1]) * (l[1] - s[1]);
      if (dopen < dshort) {                                            // within a quarter of the way: that part again
        if (dopen < 0.0625f * span2) {
          float sum2 = (o[0] + s[0]) * (o[0] + s[0]) + (o[1] + s[1]) * (o[1] + s[1]);
          if (sum2 <= 0.16f * span2) votes_open++;                     // OPEN and SHORT were a clear pair: this is the OPEN again
          else votes_open_load++;                                      // not clear which of the two was wrong
        }
      }
      else if (dshort < 0.0625f * span2) votes_short++;
      // Source match ES = (o' + s') / (o' - s'), with the LOAD taken off both. Any real bridge
      // keeps |ES| well under 1 (0.14 to 0.16 on an H4, at most 0.14 on the weak H of #72); the
      // same part at the OPEN and SHORT steps makes o' - s' about zero and |ES| huge, and the
      // calibration computed from it would read every load as SWR 1.00.
      float op0 = o[0] - l[0], op1 = o[1] - l[1], sp0 = s[0] - l[0], sp1 = s[1] - l[1];
      if ((op0 + sp0) * (op0 + sp0) + (op1 + sp1) * (op1 + sp1) >
          (op0 - sp0) * (op0 - sp0) + (op1 - sp1) * (op1 - sp1)) es_bad++;
    }
  }
  int half = judged / 2;
  if (!judged) return 0;
  if (step == 2 && votes_open + votes_open_load > half) return votes_open_load > votes_open ? 4 : 1;
  if (votes_open_load > half) return 4;
  if (votes_load > half) return 3;
  if (votes_open > half) return 1;
  if (votes_short > half) return 2;
  if (step == 2 && es_bad > half) return 5;          // OPEN and SHORT read alike: no IGNORE for this one
  return 0;
}

#ifndef DT_V2
// Where "This band only" saves; the preset ranges keep slots 0 to DT_CAL_PRESETS - 1. It used to
// be DT_CAL_PRESETS + (band & 3), so 40m, 2m, 23cm and Airband shared one slot, and the first
// band calibration usually replaced the stock calibration the import had just put there.
// Then one brought in was replaced only as a last resort, but a stock unit with four or more
// calibrations has every band slot imported, so each band calibration replaced the one before.
// Now: the same range calibrated again goes back into its own slot; otherwise a free slot, then
// a starter, then one brought in (imported or from the card), the narrowest first so a wide
// factory calibration goes last, then a band calibration made here, the old fixed slot first.
_Static_assert(SAVEAREA_MAX > DT_CAL_PRESETS, "a slot for This band only");
static bool dt_cal_brought(const properties_t *p) { return p->_reserved == DT_CAL_IMPORTED || p->_reserved == DT_CAL_FROM_SD; }
static int dt_band_only_slot(freq_t lo, freq_t hi) {
  int free_id = -1, starter = -1, brought = -1, own = -1;
  freq_t span = 0;
  for (int id = DT_CAL_PRESETS; id < SAVEAREA_MAX; id++) {
    const properties_t *p = get_properties(id);
    if (!p || !(p->_cal_status & CALSTAT_APPLY)) { if (free_id < 0) free_id = id; continue; }
    if (p->_cal_frequency0 == lo && p->_cal_frequency1 == hi) return id;
    freq_t w = p->_cal_frequency1 - p->_cal_frequency0;
    if (p->_reserved == DT_CAL_STARTER) { if (starter < 0) starter = id; }
    else if (dt_cal_brought(p)) { if (brought < 0 || w < span) { brought = id; span = w; } }
    else if (own < 0 || id == DT_CAL_PRESETS + (dt_band & 3)) own = id;
  }
  return free_id >= 0 ? free_id : starter >= 0 ? starter : brought >= 0 ? brought : own;
}
#endif

static void dt_cal_advance(void) {
  U.cal_warn = 0;
  U.cal_done |= 1 << U.cal_step;
  if (U.cal_step < 2) { U.cal_step++; U.dirty = true; return; }
  // All three done: compute and save
#ifdef DT_DEEPVNA
  if (U.cal_done != 7 || !cal_done()) { U.cal_done &= ~(1u << U.cal_step); U.cal_warn = 7; U.dirty = true; return; }
#else
  cal_done();
#endif
  dt_cal_repair();                           // spikes where the generator changes mode
#ifdef DT_V2
  int slot = U.cal_range < DT_CAL_PRESETS ? dt_cal_ranges[U.cal_range].slot : DT_CAL_BAND_SLOT;
#else
  int slot = U.cal_range < DT_CAL_PRESETS ? dt_cal_ranges[U.cal_range].slot : dt_band_only_slot(cal_frequency0, cal_frequency1);
#endif
  current_props._reserved = 0;               // a new calibration is never "imported"
#ifdef DT_DEEPVNA
  U.cal_save_bad = caldata_save(slot) != 0 || !dt_osl_saved_matches(slot);
  if (U.cal_save_bad) dt_osl_abort();
  else dt_osl_commit();
  U.have = false; U.tune_have = 0; dt_sweep_fresh = false;
#else
  U.cal_save_bad = caldata_save(slot) != 0 || !caldata_verify(slot);
#endif
  if (U.cal_save_bad) DT_LOG("cal save %d did not verify", slot);
  dt_go(V_CAL_DONE, 0);
}

// START on "This band only": if the slot it will save to holds a calibration another band is
// using, name that band and wait for START again (a tap on the row counts as START). Recalibrating
// the same band, a free slot, or a calibration no other band uses start at once.
static void dt_cal_start(uint8_t range) {
  if (range == DT_CAL_PRESETS && !U.cal_armed) {   // the row is there only with a band chosen
    freq_t lo, hi;
    dt_view_range(dt_band, &lo, &hi);
#ifdef DT_V2
    int s = DT_CAL_BAND_SLOT;
#else
    int s = dt_band_only_slot(lo, hi);
#endif
    const cal_info_t *p = get_cal_info(s);   // a slot without CALSTAT_APPLY is no band's: n stays 0
    if (p && (p->_cal_frequency0 != lo || p->_cal_frequency1 != hi)) {
      int n = 0, first = 0;
      for (int b = 0; b < DT_BAND_COUNT; b++)
        if (b != dt_band && dt_band_cal_slot(b) == s && !n++) first = b;
      if (n) {
#ifdef DT_DEEPVNA
        strcpy(dt_cal_warn, dt_ui_translate("Replaces what ")); strcat(dt_cal_warn, dt_bands[first].name);
        strcat(dt_cal_warn, dt_ui_translate(n > 1 ? " and others use" : " uses"));
        strcat(dt_cal_warn, dt_ui_translate(". START again."));
#else
        strcpy(dt_cal_warn, "Replaces what "); strcat(dt_cal_warn, dt_bands[first].name);
        strcat(dt_cal_warn, n > 1 ? " and others use" : " uses");
        strcat(dt_cal_warn, ". START again.");
#endif
        U.cal_armed = 1; U.dirty = true; return;
      }
    }
  }
  U.cal_armed = 0;
  dt_cal_begin(range);
}

// The SHORT step showed the OPEN was really a LOAD: back to step 1
static void dt_cal_redo_open(void) {
  U.cal_step = 0; U.cal_done = 0; U.cal_warn = 0;
#ifdef DT_DEEPVNA
  cal_status = 0;
#endif
  U.dirty = true;
}

static void dt_cal_measure(void) {
  U.cal_busy = 1; U.cal_warn = 0;
  dt_render();                                     // show "measuring" first
  last_button = 0;
#ifdef DT_DEEPVNA
  bool ok = cal_collect(dt_cal_type[U.cal_step]);
  U.cal_busy = 0;
  if (!ok) { U.cal_warn = 6; U.dirty = true; return; }
#else
  cal_collect(dt_cal_type[U.cal_step]);
  U.cal_busy = 0;
#endif
  U.cal_warn = dt_cal_check(U.cal_step);
  if (!U.cal_warn) dt_cal_advance();
  U.dirty = true;
}

//------------------------------------------------------------------------------
// Multi-band scan: each band of the group, with its own saved calibration
//------------------------------------------------------------------------------
static void dt_multi_reset(void) {
  int n = dt_groups[U.multi_group].count;
  U.multi_n = n > DT_MULTI_MAX ? DT_MULTI_MAX : n;
  for (int i = 0; i < U.multi_n; i++) U.multi_state[i] = 0;
}

//------------------------------------------------------------------------------
// Cable Check: sweep with the HF calibration (long cables, loss at 28 MHz), with
// the VHF/UHF one for short cables (finer) and loss at 146 MHz, and with the
// LoRa one, when there is one, for loss at 868 and 915 MHz
//------------------------------------------------------------------------------
// Loss at every table band, and the band in use, that this sweep covers
static void dt_cable_losses(void) {
  for (int i = 0; i < DT_LOSS_TBL; i++)
    if (dt_loss_tbl[i].f >= frequency0 && dt_loss_tbl[i].f <= frequency1) U.cab_tbl[i] = dt_cable_loss_at(dt_loss_tbl[i].f);
  if (dt_band >= 0) {
    freq_t f = dt_band_center(dt_band);
    if (f >= frequency0 && f <= frequency1) { U.cab_loss_band = dt_cable_loss_at(f); U.cab_band = dt_band; }
  }
}

static void dt_cable_measure(void) {
  int sa = dt_cal_slot_for(3000000, 28000000), sb = dt_cal_slot_for(50000000, 200000000);
  int sc = dt_cal_slot_for(860000000, 930000000);
  if (sc == sa || sc == sb) sc = -1;              // already swept
  U.cab.flags = 0; U.cab_loss_hf = U.cab_loss_vhf = U.cab_loss_band = -1; U.cab_band = -1;
  for (int i = 0; i < DT_LOSS_TBL; i++) U.cab_tbl[i] = -1;
  U.cab_nocal = sa < 0 && sb < 0 && sc < 0;
#ifdef DT_DEEPVNA
  U.cab_status_valid=1;
  int states[3]={dt_slot_state(sa),dt_slot_state(sb),dt_slot_state(sc)};
  int any=0,all=1;
  for (int i=0;i<3;i++) {any|=states[i]!=0;all&=states[i]==1;}
  U.cab_status=all?1:any?2:0;
#endif
  if (U.cab_nocal) { U.dirty = true; return; }
  U.cab_busy = 1;
  dt_render();
  dt_cable_t a = {0}, b = {0}, c = {0};
  if (sa >= 0) {
#ifdef DT_DEEPVNA
    if (load_properties(sa) != 0) goto cable_failed;
#else
    load_properties(sa);
#endif
    dt_sweep_now(cal_frequency0, cal_frequency1, SWEEP_POINTS_MAX);
#ifdef DT_DEEPVNA
    if (!dt_sweep_fresh) goto cable_failed;
#endif
    dt_cable_analyze(&a, 3600000, 28000000);
    if (!(a.flags & DT_CABLE_LOADED)) { U.cab_loss_hf = a.loss_hi; dt_cable_losses(); }
  }
  float len_a = DT_C_MPS * 0.66f * a.delay / 2;
  if (sb >= 0) {
#ifdef DT_DEEPVNA
    if (load_properties(sb) != 0) goto cable_failed;
#else
    load_properties(sb);
#endif
    dt_sweep_now(cal_frequency0, cal_frequency1, SWEEP_POINTS_MAX);
#ifdef DT_DEEPVNA
    if (!dt_sweep_fresh) goto cable_failed;
#endif
    dt_cable_analyze(&b, 50000000, 146000000);
    if (!(b.flags & DT_CABLE_LOADED)) { U.cab_loss_vhf = b.loss_hi; dt_cable_losses(); }
  }
  if (sc >= 0) {                                  // LoRa: loss only (too fine to follow long cables)
#ifdef DT_DEEPVNA
    if (load_properties(sc) != 0) goto cable_failed;
#else
    load_properties(sc);
#endif
    dt_sweep_now(cal_frequency0, cal_frequency1, SWEEP_POINTS_MAX);
#ifdef DT_DEEPVNA
    if (!dt_sweep_fresh) goto cable_failed;
#endif
    dt_cable_analyze(&c, 868000000, 915000000);
    if (!(c.flags & DT_CABLE_LOADED)) dt_cable_losses();
  }
  // Short cables: the VHF sweep turns the phase further, so it is finer.
  // Long ones: only the HF sweep can follow the phase without skipping turns.
  bool a_ok = (a.flags & DT_CABLE_VALID) && !(a.flags & DT_CABLE_ALIAS);
  bool b_ok = (b.flags & DT_CABLE_VALID) && !(b.flags & DT_CABLE_ALIAS);
  U.cab = b_ok && (!a_ok || len_a < 15.0f) ? b : a_ok ? a : (a.flags ? a : b.flags ? b : c);
#ifdef DT_DEEPVNA
  goto cable_finish;
cable_failed:
  memset(&U.cab, 0, sizeof U.cab);
  U.cab_nocal = 2;
  U.cab_loss_hf = U.cab_loss_vhf = U.cab_loss_band = -1; U.cab_band = -1;
  for (int i = 0; i < DT_LOSS_TBL; i++) U.cab_tbl[i] = -1;
cable_finish:
#endif
  U.cab_busy = 0;
  last_button = 0;
  if (dt_band >= 0) dt_select_band(dt_band);
  else { int sl = dt_any_cal_slot(); if (sl >= 0) load_properties(sl); }
  U.dirty = true;
  DT_LOG("cable flags %x delay %d ps", U.cab.flags, (int)(U.cab.delay * 1e12f));
}

static void dt_vf_clear(void) {
  DT_CFG_FLAGS &= (uint8_t)~(DT_FLAG_VF_CUSTOM | DT_FLAG_VF_B4);
  DT_CFG_BAND &= (uint8_t)~DT_BAND_VF_MASK;
}

static void dt_vf_save(int hh) {
  if (hh < 0) hh = 0;
  if (hh > 99) hh = 99;
  DT_CFG_THEME = (uint8_t)((DT_CFG_THEME & 0x0F) | ((hh & 0x0F) << 4));
  if (hh & 0x10) DT_CFG_FLAGS |= DT_FLAG_VF_B4; else DT_CFG_FLAGS &= (uint8_t)~DT_FLAG_VF_B4;
  DT_CFG_FLAGS |= DT_FLAG_VF_CUSTOM;
  uint8_t band = (uint8_t)(DT_CFG_BAND & (uint8_t)~DT_BAND_VF_MASK);
  if (hh & 0x20) band |= 0x20;
  if (hh & 0x40) band |= 0x40;
  DT_CFG_BAND = band;
  dt_save_config();
}

static void dt_coax_set(int c) {
  if (c < 0 || c >= DT_COAX_COUNT) return;
  if (!dt_vf_on() && c == DT_COAX_IDX) return;
  dt_vf_clear();
  DT_CFG_THEME = (uint8_t)((DT_CFG_THEME & 0x0F) | (c << 4));
  dt_save_config();
}

static void dt_coax_open(void) {
  if (U.cab_busy) return;
  U.cab_pick = 1;
  U.vf_edit = 0;
  U.cab_pick_sel = dt_vf_on() ? 0 : DT_COAX_IDX;   // the saved nibble is not a cable while custom is on
  U.dirty = true;
}

static void dt_coax_close(void) {
  U.cab_pick = 0;
  U.dirty = true;
}

static void dt_coax_choose(int c) {
  U.cab_pick = 0;
  U.vf_edit = 0;
  dt_coax_set(c);
  U.dirty = true;
}

// Custom velocity factor: the box shows a fixed "0." and two blank digits.
static void dt_vf_open(void) {
  U.vf_edit = 1;
  U.vf_n = 0;
  U.vf_d0 = 0;
  U.vf_d1 = 0;
  U.vf_key = 0;
  U.vf_err = 0;
  U.dirty = true;
}

static void dt_vf_digit(int d) {
  U.vf_err = 0;
  if (U.vf_n >= 2) return;                 // both digits are in: backspace first
  if (U.vf_n == 0) U.vf_d0 = (uint8_t)d;
  else U.vf_d1 = (uint8_t)d;
  U.vf_n++;
  U.dirty = true;
}

static void dt_vf_bs(void) {
  U.vf_err = 0;
  if (U.vf_n > 0) U.vf_n--;
  U.dirty = true;
}

static void dt_vf_commit(void) {
  if (U.vf_n == 0) {                       // nothing typed: keep the cable already chosen
    U.vf_edit = 0;
    U.cab_pick = 0;
    U.vf_err = 0;
    U.dirty = true;
    return;
  }
  if (U.vf_n < 2) { U.vf_err = 1; U.dirty = true; return; }
  if (U.vf_d0 * 10 + U.vf_d1 < DT_VF_MIN) { U.vf_err = 2; U.dirty = true; return; }   // no real coax is that slow
  dt_vf_save(U.vf_d0 * 10 + U.vf_d1);
  U.vf_edit = 0;
  U.cab_pick = 0;
  U.vf_err = 0;
  U.dirty = true;
}

// Keypad order: 1 2 3 / 4 5 6 / 7 8 9 / backspace 0 OK
static void dt_vf_fire(int key) {
  static const int8_t act[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, -1, 0, -2};
  if (key < 0 || key > 11) return;
  U.vf_key = (uint8_t)key;
  int v = act[key];
  if (v >= 0) dt_vf_digit(v);
  else if (v == -1) dt_vf_bs();
  else dt_vf_commit();
}

static void dt_vf_nudge(int dir) {
  int hh = dt_vf_hh() + (dir > 0 ? 1 : -1);
  if (hh < DT_VF_MIN || hh > 99 || hh == dt_vf_hh()) { U.dirty = true; return; }
  dt_vf_save(hh);
  U.dirty = true;
}

static void dt_multi_scan(void) {
  int first = dt_groups[U.multi_group].first;
  int loaded = -1;
  dt_multi_reset();
  U.multi_busy = 1;
  for (int i = 0; i < U.multi_n; i++) {
    int b = first + i, slot = dt_band_cal_slot(b);
    if (slot < 0) { U.multi_state[i] = 2; continue; }
    U.multi_state[i] = 3;
    dt_render();
#ifdef DT_DEEPVNA
    if (slot != loaded && load_properties(slot) != 0) { loaded = -1; U.multi_state[i] = 4; continue; }
    loaded = slot;
#else
    if (slot != loaded) { load_properties(slot); loaded = slot; }
#endif
    dt_sweep_now(dt_band_lo(b), dt_band_hi(b), 51);
#ifdef DT_DEEPVNA
    if (!dt_sweep_fresh) {
      U.multi_state[i] = 4;
#ifdef DV_UI_ABORT
      if(dv_abort) break;
#endif
      continue;
    }
#endif
    int imin = 0;
    float smin = INFINITY;
#ifdef DT_DEEPVNA
    bool invalid=false;
#endif
    for (int k = 0; k < sweep_points; k++) {
      float s = dt_swr_point(k);
#ifdef DT_DEEPVNA
      if(isnan(s)){invalid=true;continue;}
#endif
      if (s < smin) { smin = s; imin = k; }
    }
#ifdef DT_DEEPVNA
    if(invalid){U.multi_state[i]=4;continue;}
#endif
    U.multi_swr[i] = smin;
    U.multi_f[i] = getFrequency(imin);
    U.multi_state[i] = 1;
  }
  U.multi_busy = 0;
  last_button = 0;
  // Back to the band in use, if any, so Antenna Check carries on where it was
  if (dt_band >= 0) dt_select_band(dt_band);
  U.dirty = true;
}

//------------------------------------------------------------------------------
// Actions
//------------------------------------------------------------------------------
static int dt_list_len(void) {
  switch (U.view) {
    case V_MENU:      return M_COUNT;
    case V_ADV:       return A_COUNT;
    case V_MULTI:     return U.multi_n;
    case V_GROUPS:    return DT_GROUPS;
    case V_BANDS:     return dt_groups[U.group].count;
    case V_CAL_SETUP:
#ifdef SP6VWN_S21_CAL
      return dt_s21_cal_row()+1;
#else
      return dt_band >= 0 ? DT_CAL_PRESETS + 1 : DT_CAL_PRESETS;
#endif
    case V_SETTINGS:  return S_COUNT;
    case V_SAVED:     return dt_saved_count();
  }
  return 0;
}

//------------------------------------------------------------------------------
// Coax Test (measurement shared with DipStick Lite, in dt_analyzer.c)
//------------------------------------------------------------------------------
#define DT_CX_NOCAL   1
#define DT_CX_LOADED  2
#define DT_CX_LONG    3
#define DT_CX_NOSHORT 4
#define DT_CX_SHORTED 5
static const int16_t dt_cx_steps[3] = {1, 10, 100};   // 0.1, 1, 10 ft or m

static float dt_cx_len_m(void) {
  float v = U.cx_len10 / 10.0f;
  return (DT_CFG_FLAGS & DT_FLAG_METRES) ? v : v / 3.28084f;
}
static void dt_cx_restore(void) {
  U.cx_busy = 0;
  last_button = 0;
  if (dt_band >= 0) dt_select_band(dt_band);
  else { int sl = dt_any_cal_slot(); if (sl >= 0) load_properties(sl); }
  U.dirty = true;
}
static void dt_cx_open(void) {
  U.cx_busy = 1; U.cx_err = 0;
  dt_render();
  if (dt_coaxtest_open(&U.cx) < 0 || !(U.cx.flags & DT_CABLE_VALID)) U.cx_err = DT_CX_NOCAL;
  else if (U.cx.flags & DT_CABLE_LOADED) U.cx_err = DT_CX_LOADED;
  else if (U.cx.flags & DT_CABLE_ALIAS) U.cx_err = DT_CX_LONG;
  else if (U.cx.flags & DT_CABLE_SHORT) U.cx_err = DT_CX_SHORTED;
  else {
#ifdef DT_DEEPVNA
    U.cx_status=dt_status_active(frequency0,frequency1);
#endif
    U.cx_step = 2;
  }
  dt_cx_restore();
}
static void dt_cx_short(void) {
  U.cx_busy = 1; U.cx_err = 0;
  dt_render();
  dt_cable_t c;
  float z = dt_coaxtest_z0(&c);
#ifdef DT_DEEPVNA
  if (!(z > 0) || !isfinite(z)) U.cx_err = DT_CX_NOSHORT;
#else
  if (z < 0) U.cx_err = DT_CX_NOSHORT;
#endif
  else { U.cx_z0 = z; U.cx_step = 3;
#ifdef DT_DEEPVNA
    int cs=dt_status_active(frequency0,frequency1);
    U.cx_status=!cs||!U.cx_status?0:cs==1&&U.cx_status==1?1:2;
#endif
  }
  dt_cx_restore();
}
// A measured VF that Cable Check can keep (0.30 to 0.99)
static bool dt_cx_vf_ok(void) {
  float lm = dt_cx_len_m();
  if (lm <= 0 || U.cx.delay <= 0 || U.cx_step != 3) return false;
  int hh = (int)(200.0f * lm / (DT_C_MPS * U.cx.delay) + 0.5f);
  return hh >= DT_VF_MIN && hh <= 99;
}
static void dt_cx_use_vf(void) {
  float lm = dt_cx_len_m();
  if (lm <= 0 || U.cx.delay <= 0) return;
  int hh = (int)(200.0f * lm / (DT_C_MPS * U.cx.delay) + 0.5f);
  if (hh < DT_VF_MIN || hh > 99) return;
  dt_vf_save(hh);
  dt_go(V_CABLE, 0);
}

#ifdef DT_DEEPVNA
static void dt_cal_cancel(void) {
  dt_osl_abort();
  U.have = false; U.tune_have = 0; U.cal_busy = 0;
  dt_go(V_CAL_SETUP, U.cal_range);
}
#endif
static void dt_open_check(void);
static void dt_back(void) {
  switch (U.view) {
    // Through dt_open_check(): Calibrate (or a band sent there for want of one) leaves another
    // range swept, and Antenna Check must not show it under this band's name
#ifdef SP6VWN_INT3B
    case V_S21: if(!s21_busy){if(s21_function==2&&choke_view==4){choke_view=0;choke_page=0;s21_phase=0;nav_pos=255;nav_edit=0;U.dirty=true;}else if(s21_function==1&&filter_results){filter_results=0;s21_filter_view=0;s21_phase=0;nav_pos=255;nav_edit=0;U.dirty=true;}else if(s21_marker_edit){s21_marker_edit=false;nav_edit=0;U.dirty=true;}else{s21_have=false;dt_go(V_ADV,s21_function==1?A_FILTER:s21_function==2?A_CHOKE:A_S21);}} break;
#endif
    case V_MENU:      if (dt_band >= 0) dt_open_check(); break;
    case V_CHECK:     dt_go(V_MENU, M_CHECK); break;
    case V_MULTI:     dt_go(V_MENU, M_MULTI); break;
    case V_GROUPS:    dt_go(dt_band >= 0 ? V_CHECK : V_MENU, 0); break;
    case V_BANDS:     dt_go(V_GROUPS, U.group); break;
    case V_CAL_SETUP: dt_go(V_MENU, M_CAL); break;
#ifdef SP6VWN_S21_CAL
    case V_S21_CAL:
      if(!s21_cal_busy){
#ifdef SP6VWN_INT3B
        if(sc_stage!=SC_SETUP){dt_s21_cal_open();break;}
#endif
        s21_cal_t_ready=s21_cal_i_ready=false;dt_go(V_CAL_SETUP,dt_s21_cal_row());}
      break;
#endif
    // An abandoned calibration: dt_cal_begin() cleared the one in use, so load the saved one
    // again (as Lite does). Without this the menu said NEEDED and readings were uncalibrated
    // until a band was opened, though the saved calibration was untouched.
    case V_CAL_STEP:
#ifdef DT_DEEPVNA
      dt_cal_cancel();
#else
      if (dt_band >= 0) dt_select_band(dt_band);
      else { int sl = dt_any_cal_slot(); if (sl >= 0) load_properties(sl); }
      dt_go(V_CAL_SETUP, U.cal_range);
#endif
      break;
    case V_CAL_DONE:  dt_go(V_MENU, M_CHECK); break;
    case V_SETTINGS:  dt_go(V_MENU, M_SETTINGS); break;
    case V_ABOUT:     dt_go(V_SETTINGS, S_ABOUT); break;
    case V_SAVED:     dt_go(V_MENU, M_SAVED); break;
    case V_TUNE:      dt_go(V_MENU, M_TUNE); break;
#ifdef DT_DEEPVNA
    case V_FERRITE: dt_go(V_ADV,A_FERRITE); break;
#endif
    case V_KEYPAD:
#ifdef DT_DEEPVNA
      if (U.kp_target>=2) { dt_go(V_FERRITE,0); break; }
#endif
      dt_go(U.kp_target ? V_CHECK : V_TUNE, 0); break;
    case V_CHART:                                  // back to the menu it was opened from
      if (U.chart_adv) dt_go(V_ADV, U.chart == DT_CHART_RX ? A_RX : A_SMITH);
      else             dt_go(V_MENU, M_SWR);
      break;
    case V_ADV:       dt_go(V_MENU, M_ADV); break;
    case V_CABLE:
      if (U.vf_edit) { U.vf_edit = 0; U.vf_err = 0; U.dirty = true; break; }
      if (U.cab_pick) { dt_coax_close(); break; }
      dt_go(V_MENU, M_CABLE); break;
    case V_CABLE_TBL: dt_go(V_CABLE, 0); break;
    case V_HELP:
      dt_go(U.help_from, U.help_sel);
#ifdef DT_DEEPVNA
      nav_pos=help_nav_pos; nav_edit=help_nav_edit;
      nav_body_prev=help_nav_body; nav_keys_prev=help_nav_keys;
#endif
      break;
    case V_COAXT:
      if (U.cx_step == 1 || U.cx_step == 2) { U.cx_step--; U.cx_err = 0; U.dirty = true; break; }
#ifdef SP6VWN_INT3B
      dt_go(V_MENU,M_COAXT);break;
#else
      dt_go(V_ADV, A_COAXT); break;
#endif
  }
}

// SWR, Smith or R/X chart of the band in use (pick one first if there is none)
static void dt_chart_open(int chart) {
  U.chart = chart; U.mk_set = 0;
  if (dt_band < 0) { dt_go(V_GROUPS, 0); return; }
  dt_select_band(dt_band);
  U.have = false;
  dt_go(V_CHART, 0);
}

static void dt_open_check(void) {
#ifdef DT_DEEPVNA
  U.have = false; U.tune_have = 0; saved_snapshot_valid = saved_snapshot_pending = false;
#endif
  if (dt_band >= 0) dt_select_band(dt_band);       // reloads the best calibration for the band
  else {
#ifdef SP6VWN_INT3A
    set_sweep_points(dt_selected_points());
#endif
    dt_enter();
  }
  dt_go(V_CHECK, 0);
}

static void dt_open_band(int b) {
#ifdef DT_DEEPVNA
  U.have = false; U.tune_have = 0; saved_snapshot_valid = saved_snapshot_pending = false;
#endif
  U.cmp_seq = 0;
  if (dt_band_cal_slot(b) < 0) {                   // no calibration covers it: calibrate first
    dt_band = b;
    int sel = 3;
    for (int i = 0; i < DT_CAL_PRESETS; i++)
      if (dt_band_lo(b) >= dt_cal_ranges[i].lo && dt_band_hi(b) <= dt_cal_ranges[i].hi) { sel = i; break; }
    dt_go(V_CAL_SETUP, sel);
  } else {
    dt_select_band(b);
    dt_go(V_CHECK, 0);
  }
  if (DT_BAND_NUM != b + 1) { DT_SET_BAND(b + 1); dt_save_config(); }   // power up on this band next time
}

// BAND up / down on Antenna Check: the next band above or below this one, by
// frequency. A band with no calibration still opens, showing NO CAL and a CAL key. The amateur bands (HF and VHF/UHF) are one chain, so 10m
// steps up to 6m; LoRa and the other services each step among themselves.
static int dt_band_step_target(int dir) {
  if (dt_band < 0) return -1;
  int first, end;
  if (dt_band < DT_BAND_LORA_FIRST)     { first = DT_BAND_HF_FIRST;   end = DT_BAND_LORA_FIRST; }
  else if (dt_band < DT_BAND_SVC_FIRST) { first = DT_BAND_LORA_FIRST; end = DT_BAND_SVC_FIRST; }
  else                                  { first = DT_BAND_SVC_FIRST;  end = DT_BAND_COUNT; }
  freq_t cur = dt_band_lo(dt_band);
  int best = -1;
  for (int b = first; b < end; b++) {
    freq_t f = dt_band_lo(b);
    if (dir > 0 ? f <= cur : f >= cur) continue;
    if (best >= 0 && (dir > 0 ? f >= dt_band_lo(best) : f <= dt_band_lo(best))) continue;
    best = b;
  }
  return best;
}

static void dt_band_step(int dir) {
  int b = dt_band_step_target(dir);
  if (b < 0) return;                               // already at the end
  U.cmp_seq = 0;
  U.have = false;                                  // old band's sweep is not this band's
  dt_select_band(b);
  U.band_save = 1;                                 // remembered for power-up once it has settled
  U.band_time = chVTGetSystemTimeX();
  U.dirty = true;
}

// Antenna Check on a saved result's band, with the saved curve under the live one
static void dt_saved_compare(int i) {
  if (i >= dt_saved_count()) return;
  const dt_saved_t *r = &DT_SAVED_AREA[i];
  dt_open_band(r->band);
  if (U.view == V_CHECK) U.cmp_seq = r->seq;      // not when the band still needs calibrating
}

//------------------------------------------------------------------------------
// SD card: every calibration slot as DIPSTICK/SLOTn.CAL (the same format as the
// NanoVNA-D's SAVE CAL, so stock firmware can load them too). The card's file
// buffers live in spi_buffer, so nothing is drawn while a file is open.
//------------------------------------------------------------------------------
#ifdef __USE_SD_CARD__
static void dt_sd_name(char *n, int id) { strcpy(n, "DIPSTICK/SLOT0.CAL"); n[13] = '0' + id; }

// Returns the number of slots written, or -1 with no card
static int dt_sd_backup(void) {
  char name[20];
  if (f_mount(fs_volume, "", 1) != FR_OK) return -1;
  f_mkdir("DIPSTICK");                             // fine if it is already there
  int n = 0;
  for (int id = 0; id < SAVEAREA_MAX; id++) {
    const properties_t *p = get_properties(id);
    dt_sd_name(name, id);
    if (!p) { f_unlink(name); continue; }          // empty slot: no stale file
    UINT w = 0;
    if (f_open(fs_file, name, FA_CREATE_ALWAYS | FA_WRITE) != FR_OK) continue;
    f_write(fs_file, p, sizeof(properties_t), &w);
    if (f_close(fs_file) == FR_OK && w == sizeof(properties_t)) n++;
  }
  DT_LOG("sd backup %d", n);
  return n;
}

// Each valid DIPSTICK/SLOTn.CAL goes back into slot n; mark != 0 labels them.
// Returns the number restored, or -1 with no card
static int dt_sd_restore(uint8_t mark) {
  char name[20];
  if (f_mount(fs_volume, "", 1) != FR_OK) return -1;
  int n = 0;
  for (int id = 0; id < SAVEAREA_MAX; id++) {
    UINT r = 0;
    dt_sd_name(name, id);
    if (f_open(fs_file, name, FA_READ) != FR_OK) continue;
    bool ok = f_size(fs_file) == sizeof(properties_t) &&
              f_read(fs_file, &current_props, sizeof(properties_t), &r) == FR_OK && r == sizeof(properties_t);
    f_close(fs_file);
    ok = ok && current_props.magic == PROPERTIES_MAGIC &&
         dt_old_checksum((const uint32_t *)&current_props, sizeof(properties_t) - 4) == current_props.checksum &&
         (current_props._cal_status & CALSTAT_APPLY) && current_props._cal_sweep_points >= 2 &&
         current_props._cal_sweep_points <= SWEEP_POINTS_MAX;
    DT_LOG("sd restore %d: %s", id, ok ? "ok" : "skip");
    if (!ok) continue;
    if (mark) current_props._reserved = mark;
    caldata_save(id);
    n++;
  }
  // Back to a calibration that matches what is on screen
  if (dt_band >= 0) dt_select_band(dt_band);
  else { int sl = dt_any_cal_slot(); if (sl >= 0) load_properties(sl); }
  return n;
}
#else
static int dt_sd_backup(void) { return -1; }
static int dt_sd_restore(uint8_t mark) { (void)mark; return -1; }
#endif

static void dt_sd_result(int n, const char *what) {
  static char msg[16];
  if (n < 0) { U.sd_msg = "no card"; return; }
  char *p = dt_fmt_uint(msg, n); strcpy(p, what);
  U.sd_msg = msg;
}

//------------------------------------------------------------------------------
// Tune mode
//------------------------------------------------------------------------------
static void dt_tune_apply(void) {
#ifdef DT_DEEPVNA
  U.have = false; U.tune_have = 0; saved_snapshot_valid = saved_snapshot_pending = false;
#endif
  U.tune_cal = dt_tune_set(U.tune_f);
#ifdef DT_DEEPVNA
  U.tune_f = frequency0; // display the actual configured CW frequency
#endif
  U.tune_have = 0; U.tune_best = 0;               // a new frequency starts a new best
  U.dirty = true;
}

static void dt_tune_open(void) {
  freq_t f = 14200000;
  if (dt_band >= 0) {
    f = dt_target_freq ? dt_target_freq : dt_band_center(dt_band);
    if (U.have && (U.res.flags & DTM_VALID) && !(U.res.flags & DTM_OPEN) &&
        U.res.f_dip >= frequency0 && U.res.f_dip <= frequency1) f = U.res.f_dip;   // start at the dip
  }
  U.tune_step = f >= 100000000 ? 3 : 2;            // 100 kHz on VHF and up, else 10 kHz
  freq_t st = dt_tune_steps[U.tune_step];
  U.tune_f = (f + st / 2) / st * st;
  dt_enter();
  dt_tune_reset();
  dt_tune_apply();
  dt_go(V_TUNE, 0);
}

static void dt_tune_move(int dir) {
  freq_t st = dt_tune_steps[U.tune_step], f = U.tune_f;
  if (dir > 0 && f + st <= FREQUENCY_MAX) f += st;
  if (dir < 0 && f >= FREQUENCY_MIN + st) f -= st;
  if (f != U.tune_f) { U.tune_f = f; dt_tune_apply(); }
}

// Back to a full sweep: the band in use, or the first calibration
static void dt_tune_leave(void) {
#ifdef DT_DEEPVNA
  U.have = false; U.tune_have = 0; saved_snapshot_valid = saved_snapshot_pending = false;
#endif
  set_sweep_points(SWEEP_POINTS_MAX);
  if (dt_band >= 0) dt_select_band(dt_band);
  else { int s = dt_any_cal_slot(); if (s >= 0) load_properties(s); }
}

#ifdef DT_DEEPVNA
// Ferrite measurement is on demand. No changes to RF, OSL, interpolation or the
// existing live TUNE loop. Use an existing valid saved calibration, and restore
// the previous sweep and calibration after the 21-point CW acquisition.
static void dt_fe_clear(void) { U.fe_state=FE_IDLE; U.fe=(dt_ferrite_result_t){0}; U.dirty=true; }
static void dt_fe_open(void) {
  if (!U.fe_turns) { U.fe_turns=10; U.fe_f=1500000; U.fe_step=2; }
  dt_fe_clear(); dt_go(V_FERRITE,0);
}
static void dt_fe_keypad(uint8_t kind) {
  U.kp[0]=0; U.kp_err=NULL; U.kp_target=kind; dt_go(V_KEYPAD,0);
}
static bool dt_fe_same_cal(const properties_t *p) {
  return p && (cal_status & CALSTAT_APPLY) && p->_cal_status==cal_status &&
    p->_cal_frequency0==cal_frequency0 && p->_cal_frequency1==cal_frequency1 &&
    p->_cal_sweep_points==cal_sweep_points && p->_reserved==current_props._reserved &&
    !memcmp(p->_cal_data,cal_data,sizeof cal_data);
}
static void dt_fe_measure(void) {
  dt_fe_clear();
  if (journal_pending>=0 || storage_error) { U.fe_state=FE_STORAGE; return; }
  int slot=dt_cal_slot_for(U.fe_f,U.fe_f);
  int state=dt_slot_state(slot);
  if (state!=1) { U.fe_state=state==2?FE_STARTER:FE_NOCAL; return; }
  const properties_t *p=get_properties(slot);
  bool same=dt_fe_same_cal(p), had=(cal_status & CALSTAT_APPLY)!=0;
  int previous=-1;
  if (!same && had) {
    for (int i=0;i<SAVEAREA_MAX;i++) if (dt_fe_same_cal(get_properties(i))) { previous=i; break; }
    if (previous<0) { U.fe_state=FE_RESTORE; return; }
  }
  freq_t lo=frequency0,hi=frequency1,clo=cal_frequency0,chi=cal_frequency1;
  uint16_t points=sweep_points,cs=cal_status,cp=cal_sweep_points;
  uint8_t reserved=current_props._reserved;
  U.fe_state=FE_BUSY; dt_render();
  if (!same && load_properties(slot)!=0) U.fe_state=FE_NOCAL;
  else if(dt_status_active(U.fe_f,U.fe_f)!=1) U.fe_state=FE_NOCAL;
  else {
    dt_sweep_now(U.fe_f,U.fe_f,SWEEP_POINTS_MIN);
    if (!dt_sweep_fresh || frequency0!=U.fe_f || frequency1!=U.fe_f || sweep_points!=SWEEP_POINTS_MIN) U.fe_state=FE_RF;
    else if(dt_status_active(U.fe_f,U.fe_f)!=1) U.fe_state=FE_NOCAL;
    else { float s,r,x; dt_tune_read(&s,&r,&x); U.fe_state=dt_ferrite_calc(U.fe_f,U.fe_turns,r,x,&U.fe); }
  }
  if (!same) {
    if (previous>=0) {
      if (load_properties(previous)!=0) { cal_status=0; U.fe=(dt_ferrite_result_t){0}; U.fe_state=FE_RESTORE; }
    } else { // Previous calibration was inactive. Never leave unrelated correction enabled.
      cal_status=cs; cal_frequency0=clo; cal_frequency1=chi; cal_sweep_points=cp; current_props._reserved=reserved;
    }
  }
  set_sweep_points(points); set_sweep_frequency(ST_START,lo); set_sweep_frequency(ST_STOP,hi);
  dt_sweep_fresh=false; U.have=false; U.tune_have=0; saved_snapshot_valid=false;
  last_button=0; U.dirty=true;
}
static void dt_fe_move(int dir) {
  if (nav_pos==1) {
    int n=(int)U.fe_turns+(dir>0?1:-1);
    if (n>=1 && n<=99) { U.fe_turns=n; dt_fe_clear(); }
  } else {
    freq_t st=dt_tune_steps[U.fe_step], f=U.fe_f;
    if (dir>0 && f<=FREQUENCY_MAX-st) f+=st;
    if (dir<0 && f>=FREQUENCY_MIN+st) f-=st;
    if (f!=U.fe_f) { U.fe_f=f; dt_fe_clear(); }
  }
}
#endif


// Frequency keypad: digits and one decimal point, then kHz or MHz
static void dt_kp_open(void) {
  U.kp[0] = 0; U.kp_err = NULL; U.kp_target = 0;
  dt_go(V_KEYPAD, 0);
}
// The same keypad from Antenna Check: the typed frequency becomes the TARGET (issue #68)
static void dt_kp_open_target(void) {
  U.kp[0] = 0; U.kp_err = NULL; U.kp_target = 1;
  dt_go(V_KEYPAD, 0);
}

static void dt_kp_press(char c) {
  int n = strlen(U.kp);
  U.kp_err = NULL;
  if (c == '<') { if (n) U.kp[n - 1] = 0; }
#ifdef DT_DEEPVNA
  else if (U.kp_target==3) { if (c>='0' && c<='9' && n<DT_KP_LEN) { U.kp[n]=c; U.kp[n+1]=0; } }
#endif
  else if (c == '.' ? !strchr(U.kp, '.') && n < DT_KP_LEN : n < DT_KP_LEN) { U.kp[n] = c; U.kp[n + 1] = 0; }
  U.dirty = true;
}

// Typed text times unit (1000 or 1000000) in Hz, 0 if empty or too big
static freq_t dt_kp_value(uint32_t unit) {
  uint64_t whole = 0, frac = 0, div = 1;
  bool point = false, digits = false;
  for (const char *s = U.kp; *s; s++) {
    if (*s == '.') { point = true; continue; }
    digits = true;
    if (!point) whole = whole * 10 + (*s - '0');
    else if (div < 1000000) { frac = frac * 10 + (*s - '0'); div *= 10; }
    if (whole > 100000000ULL) return 0;
  }
  if (!digits) return 0;
  uint64_t hz = whole * unit + frac * unit / div;
  return hz > 0xFFFFFFFFULL ? 0 : (freq_t)hz;
}

static void dt_kp_enter(uint32_t unit) {
  freq_t f = dt_kp_value(unit);
#ifdef DT_DEEPVNA
  if (U.kp_target==2 || U.kp_target==3) {
    if (!U.kp[0]) { dt_go(V_FERRITE,0); return; }
    if (U.kp_target==3) {
      f=dt_kp_value(1);
      if (f<1 || f>99 || strchr(U.kp,'.')) { U.kp_err="Enter 1 to 99 turns."; U.dirty=true; return; }
      if (U.fe_turns!=f) { U.fe_turns=f; dt_fe_clear(); }
    } else {
      if (f<DT_KP_MIN || f>FREQUENCY_MAX) { U.kp_err=f<DT_KP_MIN?"Too low: 50 kHz or more":"Too high for this unit"; U.dirty=true; return; }
      if (U.fe_f!=f) { U.fe_f=f; dt_fe_clear(); }
    }
    dt_go(V_FERRITE,0); return;
  }
#endif
  if (U.kp_target) {                               // Antenna Check's TARGET: anywhere in the sweep on screen
    if (!U.kp[0]) { dt_go(V_CHECK, 0); return; }   // nothing typed: back unchanged
    if (f < frequency0 || f > frequency1) { U.kp_err = "Outside this band's sweep"; U.dirty = true; return; }
    dt_target_freq = f;
    dt_go(V_CHECK, 0);
    return;
  }
  if (!U.kp[0]) { dt_go(V_TUNE, 0); return; }      // nothing typed: back unchanged
  if (f < DT_KP_MIN || f > FREQUENCY_MAX) {
#ifdef DT_DEEPVNA
    U.kp_err = f < DT_KP_MIN ? "Too low: 50 kHz or more" : "Too high for this unit";
#elif defined(DT_V2)
    U.kp_err = f && f < DT_KP_MIN ? "Too low: 10 kHz or more" : "Too high for this unit";
#else
    U.kp_err = f && f < DT_KP_MIN ? "Too low: 10 kHz or more" : "Too high for the H4";
#endif
    U.dirty = true;
    return;
  }
  U.tune_f = f;
  while (U.tune_step > 0 && dt_tune_steps[U.tune_step] > f / 10) U.tune_step--;   // a step that fits
  dt_go(V_TUNE, 0);
  dt_tune_apply();
}

// Wait until nothing touches the screen
static void dt_touch_wait_up(void) {
  while (touch_check() != EVT_TOUCH_NONE) chThdSleepMilliseconds(10);
}
// After a tap has been handled. A console command waiting for this thread ends the wait: with a
// touch sent over USB, the `release` that lifts it may be queued behind that command (issue #93).
// Nothing acts on a touch that is still down, only on a new press, so leaving early is safe.
// For the same reason the wait gives up after 2 seconds: a panel that reads pressed for good
// (stuck, or squeezed by its case) no longer freezes the screen, and the jog keeps working
// (suggested by Specter242, pull request #37).
#define DT_TOUCH_WAIT_TICKS 200   // x 10 ms
static void dt_touch_wait_up_or_cmd(void) {
  for (int t = 0; t < DT_TOUCH_WAIT_TICKS && touch_check() != EVT_TOUCH_NONE && !dt_console_waiting(); t++)
    chThdSleepMilliseconds(10);
}

static void dt_touch_calibrate(void) {
  // Started by a tap, the finger is still on the row: let it lift first, or the
  // routine takes that same tap as its first point and shows only the second
  // (issue #19)
#ifndef DT_DEEPVNA
  dt_touch_wait_up();
#endif
  ui_touch_cal_exec();    // turns the screen to landscape and back (ui.c)
}

#ifdef SP6VWN_S21_CAL
static int dt_s21_cal_row(void){return DT_CAL_PRESETS+(dt_band>=0);}
#ifdef SP6VWN_INT3B
/* One selected range shared by normal measurement and calibration. Presets plus
 * current S11 band with the same 50% margins as R+jX, no implicit change of S11 band or config. */
static void dt_s21_grid_update(void){
 s21_n=dt_selected_points();
 switch(s21_range){
 case 1:s21_lo=50000;s21_hi=1500000;break;
 case 2:s21_lo=1500000;s21_hi=31000000;break;
 case 3:s21_lo=45000000;s21_hi=475000000;break;
 case 4:s21_lo=840000000;s21_hi=1500000000;break;
 case 5:if(dt_band>=0){dt_view_range(dt_band,&s21_lo,&s21_hi);break;}s21_range=0;/* fall through */
 default:s21_lo=S21_CAL_LO;s21_hi=S21_CAL_HI;break;
 }
}
static void dt_s21_next_grid(void){s21_range=(s21_range+1)%(dt_band>=0?6:5);dt_s21_grid_update();}
static void dt_s21_check_grid(void){
 s21_cal_header h;s21_grid_cal=s21_cal_load_grid(&h,NULL,NULL,s21_lo,s21_hi,s21_n);
 /* Status of selected profile is known before acquisition; applied flag is separate. */
 s21_s11_cal=s21_function==1?dt_s11_grid_state(s21_lo,s21_hi,s21_n):0;
 memset(s21_s11_mask,0,sizeof s21_s11_mask);
 s21_corrected=false;s21_isolin=s21_grid_cal==S21_CAL_SAVED&&(h.flags&S21_CAL_ISOLIN);s21_count=s21_drawable=s21_weak=0;
 for(unsigned i=0;i<DT_MARKERS;i++)s21_marker[i]=(uint16_t)((s21_n-1)*i/(DT_MARKERS-1));
 s21_marker_active=0;s21_marker_mask=1;s21_marker_edit=false;s21_delta=-1;
 s21_note=s21_function==2?"Series fixture, 50 ohm. Connect DUT.":s21_grid_cal==S21_CAL_SAVED?"CAL available. Press MEASURE.":s21_grid_cal==S21_CAL_DISK_ERROR?"CAL read error. RAW only.":"No matching CAL. RAW only.";
}
static void dt_s21_open(void){
 s21_function=U.view==V_ADV&&U.sel==A_FILTER?1:U.view==V_ADV&&U.sel==A_CHOKE?2:0;
 if(s21_function)s21_phase=0;
 s21_filter_view=0;filter_results=filter_type=choke_view=choke_scale=choke_page=0;
 dt_s21_grid_update();s21_have=s21_busy=false;dt_s21_check_grid();dt_go(V_S21,0);
}
static void dt_s21_range_next(void){s21_have=false;dt_s21_next_grid();dt_s21_check_grid();U.dirty=true;}
struct s21_screen_ctx{ s21_cal_header h;bool correct,ok;uint16_t drawable;};
static void dt_s21_screen_observe(void*ctx,uint16_t i,uint32_t hz,s21_point_result p,cf_t a,cf_t b,uint32_t ms){
 struct s21_screen_ctx*c=ctx;(void)ms;
 if(p.status!=S21_OK||hz!=s21_grid_hz(s21_lo,s21_hi,s21_n,i)){c->ok=false;return;}
 s21_complex z={b.re,b.im};
 if(c->correct&&s21_cal_correct_grid_point(&c->h,s21_lo,s21_hi,s21_n,i,measured[0],measured[1],z,&z)!=S21_OK){c->ok=false;return;}
 /* Output index <= calibration source index: read before overwriting.
  * Weak RX has no qualified phase/magnitude; a gap rather than a false floor. */
 bool drawable=!p.weak_rx&&isfinite(z.re)&&isfinite(z.im)&&(z.re!=0.f||z.im!=0.f);
 measured[1][i][0]=drawable?z.re:NAN;measured[1][i][1]=drawable?z.im:NAN;
 if(drawable)c->drawable++;
 if(s21_function==1){measured[0][i][0]=a.re;measured[0][i][1]=a.im;if(!isfinite(a.re)||!isfinite(a.im))c->ok=false;}
}
/* The two S21 calibration arrays are consumed in ascending order in the observer.
 * Only after the complete sweep, borrow the S11 record from LCD scratch, without
 * modifying current_props or any persistent calibration. No render/IO during use. */
static bool dt_filter_apply_s11(void){
 int8_t plan[MEASURE_POINTS_MAX];unsigned corrected=0;
 s21_s11_cal=0;memset(s21_s11_mask,0,sizeof s21_s11_mask);
 if(s21_n<2||s21_n>MEASURE_POINTS_MAX||s21_hi<s21_lo)return false;
 if(!dt_s11_grid_plan(s21_lo,s21_hi,s21_n,plan))return true;
 for(int slot=0;slot<SAVEAREA_MAX;slot++){
   bool needed=false;for(unsigned i=0;i<s21_n;i++)if(plan[i]==slot){needed=true;break;}
   if(!needed)continue;
   const properties_t*p=get_properties(slot);
   if(!p||!(p->_cal_status&CALSTAT_APPLY)||p->_reserved==DT_CAL_STARTER||p->_cal_sweep_points<2||p->_cal_sweep_points>SWEEP_POINTS_MAX)continue;
   for(unsigned i=0;i<s21_n;i++)if(plan[i]==slot){
     freq_t f=s21_grid_hz(s21_lo,s21_hi,s21_n,i);
     if(f<p->_cal_frequency0||f>p->_cal_frequency1)continue;
     if(!dt_filter_correct(measured[0][i],p->_cal_data[0],p->_cal_data[1],p->_cal_data[2],p->_cal_frequency0,p->_cal_frequency1,p->_cal_sweep_points,f))return false;
     s21_s11_mask[i/8]|=(uint8_t)(1u<<(i%8));corrected++;
   }
 }
 s21_s11_cal=!corrected?0:corrected==s21_n?1:2;return true;
}
static void dt_s21_measure(void){
 if(s21_busy||U.view!=V_S21)return;
 s21_have=s21_corrected=false;s21_marker_edit=false;s21_weak=s21_count=s21_drawable=0;s21_busy=true;s21_note="Measuring...";
 dt_sweep_fresh=false;U.have=false;U.tune_have=0;saved_snapshot_valid=saved_snapshot_pending=saved_snapshot_input=false;
 dv_abort=false;dv_push_down=false;dt_render();
 struct s21_screen_ctx c={.ok=true};s21_cal_disk d=s21_cal_load_grid(&c.h,measured[0],measured[1],s21_lo,s21_hi,s21_n);
 s21_grid_cal=d;c.correct=d==S21_CAL_SAVED;
 s21_scan_result r=s21_scan_observed(s21_lo,s21_hi,s21_n,s21_function==1,NULL,NULL,dv_abort_poll,dt_s21_screen_observe,&c,NULL);
 if(s21_function==1&&r.valid&&c.ok)c.ok=dt_filter_apply_s11();
 /* S21 STOP is consumed here, not by the generic dt_ui_input() BACK path.
  * The scan has already restored RF; never publish an incomplete working buffer. */
 s21_busy=false;
 if(r.cancelled||dv_abort){
   dv_abort=false;dv_push_down=false;
   encoder_take(1);nav_pos=255;nav_edit=0;
 }
 last_button=get_buttons();last_button_down_ticks=now_ms();
 s21_have=r.valid&&c.ok;s21_corrected=s21_have&&c.correct;s21_isolin=d==S21_CAL_SAVED&&(c.h.flags&S21_CAL_ISOLIN);s21_weak=r.weak_rx;s21_count=r.count;s21_drawable=s21_have?c.drawable:0;
 s21_note=!r.restore_ok?"RF restore failed. Retry or restart.":r.cancelled?"Sweep stopped.":!s21_have?"RF error. No complete result.":!s21_drawable?(s21_weak==s21_n?"No valid RX. No trace.":"No drawable points."):d==S21_CAL_DISK_ERROR?"CAL read error. RAW only.":s21_corrected?"Measurement complete.":"RAW measurement complete.";
 U.dirty=true;
}
static void dt_s21_cal_grid_next(void){
 if(s21_cal_t_ready||s21_cal_busy)return;
 dt_s21_next_grid();s21_cal_count=0;s21_verify_done=false;s21_saved_state=s21_cal_load_grid(&s21_saved_header,NULL,NULL,s21_lo,s21_hi,s21_n);s21_cal_note=NULL;U.dirty=true;
}
#define SCLO s21_lo
#define SCHI s21_hi
#define SCN s21_n
#define SCLOAD(h,t,x) s21_cal_load_grid(h,t,x,SCLO,SCHI,SCN)
#define SCSAVE(h,t,x,i,b) s21_cal_save_grid(h,t,x,i,b,SCLO,SCHI,SCN)
#define SCTHRU(t) s21_cal_thru_grid_ok(t,SCN)
#define SCPAIR(t,x,i) s21_cal_pair_grid_ok(t,x,i,SCN)
#define SCCORRECT s21_cal_correct_grid_point
#else
#define SCLO S21_CAL_LO
#define SCHI S21_CAL_HI
#define SCN S21_CAL_N
#define SCLOAD s21_cal_load
#define SCSAVE s21_cal_save
#define SCTHRU s21_cal_thru_ok
#define SCPAIR s21_cal_pair_ok
#define SCCORRECT s21_cal_correct_point
#endif
static void dt_s21_cal_open(void){
#ifdef SP6VWN_INT3B
  dt_s21_grid_update();
#endif
  s21_cal_t_ready=s21_cal_i_ready=s21_cal_busy=false;s21_cal_count=0;s21_cal_note=NULL;s21_verify_done=false;
  s21_saved_state=SCLOAD(&s21_saved_header,NULL,NULL);
  if(s21_saved_state==S21_CAL_SAVED)s21_cal_note="Connect THRU. Choose THRU or VERIFY.";
#ifdef SP6VWN_INT3B
  sc_set_stage(SC_SETUP);
#endif
  dt_go(V_S21_CAL,0);
}
#ifdef SP6VWN_INT3B
static void sc_set_stage(uint8_t stage){
 sc_stage=stage;sc_error=false;sc_failed=UINT16_MAX;s21_cal_count=0;s21_cal_note=NULL;U.dirty=true;
 nav_pos=255;nav_keys_prev=255;nav_edit=0;
}
static void sc_begin(void){s21_have=false;s21_cal_t_ready=s21_cal_i_ready=false;s21_verify_done=false;sc_set_stage(SC_THRU);}
/* Update progress between complete points only; no extra RF acquisition. */
static void sc_progress(void*ctx,uint16_t i,uint32_t hz,s21_point_result p,cf_t a,cf_t b,uint32_t ms){
 (void)ctx;(void)hz;(void)a;(void)b;(void)ms;
 if(p.status==S21_OK){s21_cal_count=i+1;if((i+1)%32==0)dt_render();}
}
#endif
static const char *dt_s21_error_note(s21_result e){
  switch(e){
  case S21_WEAK_REF:return "Weak REF. No result.";
  case S21_OVERLOAD:return "ADC overload. No result.";
  case S21_INVALID:return "Invalid RF data. No result.";
  default:return "RF error. No complete result.";
  }
}
static void dt_s21_cal_measure(bool isolation){
  if(U.view!=V_S21_CAL||s21_cal_busy)return;
  if(isolation&&!s21_cal_t_ready){s21_cal_note="Measure THRU first.";U.dirty=true;return;}
  s21_verify_done=false;
  if(!isolation)s21_cal_t_ready=false;
  s21_cal_i_ready=false;memset(measured[1],0,sizeof measured[1]);
  s21_cal_busy=true;s21_cal_count=0;s21_cal_note="Measuring...";
  dt_sweep_fresh=false;U.have=false;U.tune_have=0;
  saved_snapshot_valid=saved_snapshot_pending=saved_snapshot_input=false;
#ifdef SP6VWN_INT3B
  sc_error=false;sc_failed=UINT16_MAX;
#endif
  dv_abort=false;dv_push_down=false;dt_render();
#ifdef SP6VWN_INT3B
  s21_scan_result r=s21_scan_observed(SCLO,SCHI,SCN,false,NULL,measured[isolation?1:0],dv_abort_poll,sc_progress,NULL,NULL);
#else
  s21_scan_result r=s21_raw_scan(SCLO,SCHI,SCN,false,NULL,measured[isolation?1:0],dv_abort_poll);
#endif
  s21_cal_count=r.count;s21_cal_busy=false;last_button=0;
  if(!r.restore_ok){s21_cal_t_ready=s21_cal_i_ready=false;s21_cal_note="RF restore failed. Retry or restart.";}
  else if(r.cancelled)s21_cal_note="Cancelled. No complete result.";
  else if(!r.valid)s21_cal_note=dt_s21_error_note(r.error);
  else if(!isolation){
    s21_cal_t_ready=!r.weak_rx&&SCTHRU(measured[0]);
    s21_cal_note=s21_cal_t_ready?"THRU OK. Attach two 50 ohm loads for ISOLIN, or SAVE THRU.":"THRU rejected. Check cable.";
  }else{
    s21_cal_i_ready=SCPAIR(measured[0],measured[1],true);
    s21_cal_note=s21_cal_i_ready?"ISOLIN OK. Press SAVE.":"ISOLIN rejected. Check both loads.";
  }
  if(!s21_cal_i_ready)memset(measured[1],0,sizeof measured[1]);
#ifdef SP6VWN_INT3B
  if(!r.restore_ok){sc_set_stage(SC_THRU);s21_cal_count=r.count;s21_cal_note="RF restore failed. Retry or restart.";sc_error=true;}
  else if(!isolation&&s21_cal_t_ready){sc_set_stage(SC_ISO);}
  else if(isolation&&s21_cal_i_ready){sc_set_stage(SC_SAVE);s21_cal_count=SCN;dt_s21_cal_save();}
  else {sc_failed=r.failed_index;sc_error=true;}
#endif
  U.dirty=true;
}
static void dt_s21_cal_save(void){
  if(U.view!=V_S21_CAL||s21_cal_busy)return;
  if(!s21_cal_t_ready){s21_cal_note="Measure THRU first.";U.dirty=true;return;}
#ifdef SP6VWN_INT3B
  sc_error=false;sc_failed=UINT16_MAX;
#endif
  s21_cal_busy=true;s21_cal_note="Saving...";dt_render();
  s21_cal_header h;
  bool ok=SCSAVE(&h,measured[0],measured[1],s21_cal_i_ready,spi_buffer);
  s21_cal_busy=false;
  if(ok){s21_saved_header=h;s21_saved_state=S21_CAL_SAVED;s21_cal_note="S21 saved. Reconnect THRU to VERIFY.";s21_cal_t_ready=s21_cal_i_ready=false;}
  else {s21_saved_state=SCLOAD(&s21_saved_header,NULL,NULL);s21_cal_note="S21 save failed. Check disk.";}
#ifdef SP6VWN_INT3B
  if(ok){sc_set_stage(SC_DONE);s21_cal_count=SCN;}
  else {sc_stage=SC_SAVE;sc_error=true;}
#endif
  U.dirty=true;
}
/* Independent corrected THRU verification on the same grid, not a replay of calibration.
 * measured arrays contain loaded standards; observer consumes each new RF point immediately. */
static void dt_s21_verify_observe(void*ctx,uint16_t i,uint32_t hz,s21_point_result p,cf_t a,cf_t b,uint32_t ms){
  bool *good=ctx;(void)a;(void)ms;
#ifdef SP6VWN_INT3B
  sc_progress(NULL,i,hz,p,a,b,ms);
#endif
  if(p.status!=S21_OK||p.weak_rx||hz!=SCLO+(uint32_t)((uint64_t)(SCHI-SCLO)*i/(SCN-1))){*good=false;return;}
  s21_complex v;
  if(SCCORRECT(&s21_saved_header,SCLO,SCHI,SCN,i,measured[0],measured[1],(s21_complex){b.re,b.im},&v)!=S21_OK){*good=false;return;}
  float mag=hypotf(v.re,v.im),db=fabsf(20.f*log10f(mag)),ph=fabsf(atan2f(v.im,v.re)*57.295779513f);
  if(!isfinite(db)||!isfinite(ph)){*good=false;return;}
  if(db>s21_verify_db)s21_verify_db=db;
  if(ph>s21_verify_phase)s21_verify_phase=ph;
}
static void dt_s21_cal_verify(void){
  if(U.view!=V_S21_CAL||s21_cal_busy||s21_cal_t_ready)return;
  s21_verify_done=false;s21_cal_count=0;s21_cal_busy=true;s21_cal_note="Measuring...";
  dt_sweep_fresh=false;U.have=false;U.tune_have=0;saved_snapshot_valid=saved_snapshot_pending=saved_snapshot_input=false;
  dv_abort=false;dv_push_down=false;dt_render();
  s21_saved_state=SCLOAD(&s21_saved_header,measured[0],measured[1]);
  if(s21_saved_state!=S21_CAL_SAVED)s21_cal_note="Calibration read failed. Check disk.";
  else{
    bool good=true;s21_verify_db=s21_verify_phase=0;
    s21_scan_result r=s21_scan_observed(SCLO,SCHI,SCN,false,NULL,NULL,dv_abort_poll,dt_s21_verify_observe,&good,NULL);
    s21_cal_count=r.count;
#ifdef SP6VWN_INT3B
    sc_failed=r.failed_index;
#endif
    s21_verify_done=r.valid&&good&&!r.weak_rx;
    if(!r.restore_ok)s21_cal_note="RF restore failed. Retry or restart.";
    else if(r.cancelled)s21_cal_note="Cancelled. No complete result.";
    else if(!s21_verify_done)s21_cal_note=r.error!=S21_OK?dt_s21_error_note(r.error):"THRU verification failed.";
    else s21_cal_note=s21_verify_db<=0.2f&&s21_verify_phase<=1.f?"THRU verification PASS.":"THRU verification FAIL.";
  }
  s21_cal_busy=false;last_button=0;
#ifdef SP6VWN_INT3B
  sc_stage=SC_RESULT;sc_error=!s21_verify_done||s21_verify_db>0.2f||s21_verify_phase>1.f;
  nav_pos=255;nav_keys_prev=255;
#endif
  U.dirty=true;
}
#endif

static void dt_select(void) {
  switch (U.view) {
  case V_HELP: dt_back(); break;
  case V_CABLE_TBL: dt_back(); break;
  case V_MENU:
    switch (U.sel) {
#ifdef SP6VWN_INT3B
      case M_COAXT: U.cx_step=0;U.cx_err=0;if(!U.cx_lstep)U.cx_lstep=1;dt_go(V_COAXT,0);break;
#endif
      case M_CHECK:    if (dt_band >= 0) dt_open_check(); else dt_go(V_GROUPS, 0); break;
      case M_MULTI:    dt_multi_reset(); dt_go(V_MULTI, 0); dt_multi_scan(); break;
      case M_TUNE:     dt_tune_open(); break;
      case M_CABLE:    dt_go(V_CABLE, 0); break;
      case M_SAVED:    U.del_armed = 0; { int n = dt_saved_count(); dt_go(V_SAVED, n ? n - 1 : 0); } break;
      case M_CAL:      dt_go(V_CAL_SETUP, 0); break;
      case M_SETTINGS: dt_go(V_SETTINGS, 0); break;
      case M_SWR:      U.chart_adv = 0; dt_chart_open(DT_CHART_SWR); break;
      case M_ADV:      dt_go(V_ADV, 0); break;
    }
    break;
  case V_ADV:
#ifdef SP6VWN_INT3B
    if(U.sel==A_S21||U.sel==A_FILTER||U.sel==A_CHOKE)dt_s21_open();
#else
    if (U.sel == A_COAXT) {
      U.cx_step = 0; U.cx_err = 0; if (!U.cx_lstep) U.cx_lstep = 1; dt_go(V_COAXT, 0);
    }
#endif
#ifdef DT_DEEPVNA
    else if (U.sel==A_FERRITE) dt_fe_open();
#endif
    else if (U.sel == A_SMITH || U.sel == A_RX) { U.chart_adv = 1; dt_chart_open(DT_CHART_SMITH + U.sel - A_SMITH); }
    break;
  case V_MULTI:
    if (U.sel < U.multi_n) dt_open_band(dt_groups[U.multi_group].first + U.sel);
    break;
  case V_GROUPS: {
    U.group = U.sel;
    int sel = 0;
    if (dt_band >= dt_groups[U.group].first && dt_band < dt_groups[U.group].first + dt_groups[U.group].count)
      sel = dt_band - dt_groups[U.group].first;
    dt_go(V_BANDS, sel);
    break;
  }
  case V_BANDS:     dt_open_band(dt_groups[U.group].first + U.sel); break;
  case V_CAL_SETUP:
#ifdef SP6VWN_S21_CAL
    if(U.sel==dt_s21_cal_row()){dt_s21_cal_open();break;}
#endif
    dt_cal_start(U.sel);break;
  case V_CAL_STEP:  if (!U.cal_busy) dt_cal_measure(); break;
  case V_CAL_DONE:  dt_open_check(); break;
  case V_SETTINGS:
    switch (U.sel) {
      case S_THEME:
#ifdef DT_DEEPVNA
                     DT_CFG_THEME = (DT_CFG_THEME & 0xF0) | (DT_THEME_IDX == 0 ? 2 : DT_THEME_IDX == 1 ? 5 : 0);
#else
                     DT_CFG_THEME = (DT_CFG_THEME & 0xF0) | ((DT_THEME_IDX + 1) % DT_THEME_COUNT);
#endif
                     break;
      case S_BRIGHT: config._brightness = config._brightness >= 100 ? 25 : config._brightness + 25 - config._brightness % 25;
#if defined(__LCD_BRIGHTNESS__) || defined(DT_DEEPVNA)
                     lcd_setBrightness(config._brightness);
#endif
                     break;
      case S_SCREEN: DT_CFG_FLAGS ^= DT_FLAG_ROT_ALT; dt_apply_rotation(); break;
      case S_JOG:    DT_CFG_FLAGS ^= DT_FLAG_JOG_REV; break;
      case S_TOUCH:  dt_touch_calibrate(); break;
      case S_REF:    DT_CFG_FLAGS ^= DT_FLAG_Z75; break;
      case S_ITU: {
        int r = dt_itu >= DT_ITU_R3 ? DT_ITU_R1 : dt_itu + 1;
        dt_itu_store(r);
        dt_itu_apply(r);
        if (dt_band >= 0) dt_select_band(dt_band);   // refresh sweep to the region's band edges
        break;
      }
      case S_GEN:    if (++config._band_mode >= 3) config._band_mode = 0;
                     si5351_set_band_mode(config._band_mode); break;
      case S_DFU:
        if (!U.dfu_armed) { U.dfu_armed = 1; U.dirty = true; return; }   // first press asks
#ifdef __DFU_SOFTWARE_MODE__
        ui_enter_dfu();
#endif
        return;
      case S_BACKUP:  U.sd_armed = 0; dt_sd_result(dt_sd_backup(), " saved"); U.dirty = true; return;
      case S_RESTORE:
        if (!U.sd_armed) { U.sd_armed = 1; U.sd_msg = NULL; U.dirty = true; return; }   // first press asks
        U.sd_armed = 0; dt_sd_result(dt_sd_restore(0), " restored"); U.dirty = true; return;
#ifdef DT_DEEPVNA
      case S_LANG: DT_CFG_LANG = DT_CFG_LANG == DT_LANG_PL ? 0 : DT_LANG_PL; break;
#ifdef SP6VWN_INT3A
      #ifdef SP6VWN_INT3B
      case S_TRACE_WIDTH: {unsigned n=dt_selected_points();config._band_mode=(n==101?0xA1:n==301?0xA3:0xA2)|(dt_trace_px()==2?0:4);break;}
      #endif
      case S_POINTS:
        dt_next_points(); set_sweep_points(dt_selected_points());
        U.have=false; U.tune_have=0; U.mk_set=0;
        saved_snapshot_valid=saved_snapshot_pending=false;
        break;
#endif
#endif
      case S_ABOUT:  dt_go(V_ABOUT, 0); return;
    }
    dt_save_config();
    U.dirty = true;
    break;
  case V_ABOUT: dt_back(); break;
  case V_SAVED: dt_saved_compare(U.sel); break;
  case V_TUNE:  U.tune_step = (U.tune_step + 1) % DT_TUNE_STEPS; U.dirty = true; break;   // jog push: next step
  case V_CHART: U.chart = (U.chart + 1) % DT_CHART_COUNT; U.dirty = true; break;          // jog push: next chart
  case V_CABLE:
    if (U.vf_edit) dt_vf_fire(U.vf_key);
    else if (U.cab_pick) dt_coax_choose(U.cab_pick_sel);
    else dt_cable_measure();
    break;
  case V_KEYPAD: dt_kp_enter(1000000); break;      // jog push: MHz
  case V_COAXT:                                    // jog push: the main key
    if (U.cx_busy) break;
    if (U.cx_step == 0) { U.cx_step = 1; U.dirty = true; }
    else if (U.cx_step == 1) dt_cx_open();
    else if (U.cx_step == 2) dt_cx_short();
    else dt_back();
    break;
  }
}

#ifdef SP6VWN_INT3B
static void dt_s21_marker_select(unsigned i){
 if(!s21_have||s21_busy||i>=DT_MARKERS)return;
 s21_marker_active=i;s21_marker_edit=true;s21_marker_mask|=1u<<i;
 nav_pos=i;nav_edit=1;U.dirty=true;
}
static void dt_s21_marker_nudge(int dir){
 if(!s21_have||!s21_marker_edit||!(s21_marker_mask&(1u<<s21_marker_active)))return;
 int i=(int)s21_marker[s21_marker_active]+(dir>0?1:-1);
 if(i>=0&&i<s21_n)s21_marker[s21_marker_active]=i;
 U.dirty=true;
}
static void dt_s21_marker_key(int k){
 unsigned i=s21_marker_active,bit=1u<<i;
 if(k==0){s21_marker_edit=false;nav_edit=0;nav_pos=i;}
 else if(k==1){s21_marker_mask^=bit;if(!(s21_marker_mask&bit)&&s21_delta==(int)i)s21_delta=-1;}
 else if(k==2||k==3){int j=s21_function==2&&choke_view?(s21_corrected&&dt_filter_complete(s21_n,s21_count,s21_drawable,s21_weak,s21_grid_cal==S21_CAL_DISK_ERROR)?dt_choke_extreme(measured[1],s21_n,choke_view,k==3):-1):dt_marker_extreme(measured[s21_function==1&&!s21_phase&&s21_filter_view==2?0:1],s21_n,s21_phase,k==3);if(j>=0){s21_marker[i]=j;s21_marker_mask|=bit;}}
 else if(k==4){s21_marker_mask|=bit;s21_delta=s21_delta==(int)i?-1:(int)i;}
 U.dirty=true;
}
#endif
static void dt_move(int dir) {
#ifdef SP6VWN_INT3B
  if(U.view==V_S21){dt_s21_marker_nudge(dir);return;}
#endif
#ifdef DT_DEEPVNA
  if (U.view==V_FERRITE) { dt_fe_move(dir); return; }
#endif
  if (U.view == V_TUNE) { dt_tune_move(dir); return; }
  if (U.view == V_COAXT) {                         // jog sets the real length
    if (U.cx_step != 0) return;
    int v = U.cx_len10 + (dir > 0 ? 1 : -1) * dt_cx_steps[U.cx_lstep % 3];
    if (v < 0) v = 0;
    if (v > 9999) v = 9999;
    U.cx_len10 = (int16_t)v; U.dirty = true;
    return;
  }
  if (U.view == V_CABLE && U.vf_edit) {            // jog walks the keypad; push activates the key
    U.vf_key = (uint8_t)((U.vf_key + 12 + (dir > 0 ? 1 : -1)) % 12);
    U.dirty = true;
    return;
  }
  if (U.view == V_CABLE && U.cab_pick) {           // jog moves the highlight; SELECT saves it
    U.cab_pick_sel = (U.cab_pick_sel + DT_COAX_COUNT + (dir > 0 ? 1 : -1)) % DT_COAX_COUNT;
    U.dirty = true;
    return;
  }
  if (U.view == V_CABLE && dt_vf_on()) { dt_vf_nudge(dir); return; }   // don't wipe a typed VF by stepping cables
  if (U.view == V_CABLE) {                         // list closed: jog still steps the coax type
    int c = (DT_COAX_IDX + (dir > 0 ? 1 : DT_COAX_COUNT - 1)) % DT_COAX_COUNT;
    dt_coax_set(c);
    U.dirty = true;
    return;
  }
#if DT_SMALL
  if (U.view == V_HELP) {                          // 2.8": jog turns the help pages
    int p = U.sel + dir, n = dt_help_pages(dt_help_text(U.help_from));
    if (p >= 0 && p < n) { U.sel = (uint8_t)p; U.dirty = true; }
    return;
  }
#endif
  if (U.view == V_CHART) {                         // jog moves the marker
    int mk = U.mk + dir;
    if (mk >= 0 && mk < M.chart_n) U.mk = mk;
    U.mk_set = 1; U.dirty = true;
    return;
  }
  if (U.view == V_CHECK) {                         // jog nudges the target frequency
    freq_t span = dt_band >= 0 ? dt_band_hi(dt_band) - dt_band_lo(dt_band) : frequency1 - frequency0;
    freq_t step = span / 50 ? span / 50 : 1;
    freq_t t = dt_target_freq ? dt_target_freq : get_sweep_frequency(ST_CENTER);
    if (dir > 0 && t + step <= frequency1) t += step;
    if (dir < 0 && t >= frequency0 + step) t -= step;
    dt_target_freq = t;
    U.dirty = true;
    return;
  }
  int n = dt_list_len();
  if (!n) return;
  U.del_armed = 0; U.sd_armed = 0; U.sd_msg = NULL; U.dfu_armed = 0; U.cal_armed = 0;
  U.sel = (U.sel + n + (dir > 0 ? 1 : -1)) % n;
  U.dirty = true;
}

// Soft key k pressed on the current view
static void dt_key(int k) {
  switch (U.view) {
#ifdef SP6VWN_INT3B
  case V_S21:
    if(s21_busy)break;
    if(s21_function==2&&choke_view==4){if(k==0)dt_back();else if(k==1&&M.choke_pages>1){choke_page=(choke_page+1)%M.choke_pages;U.dirty=true;}break;}
    if(s21_function==1&&filter_results){
      if(k==0)dt_back();
      else if(k==1){filter_type=(filter_type+1)%5;U.dirty=true;}
      else if(k==2){
        dt_filter_result r=dt_filter_analyze(s21_have?measured[1]:NULL,s21_n,s21_lo,s21_hi,filter_type,s21_corrected,dt_filter_complete(s21_n,s21_count,s21_drawable,s21_weak,s21_grid_cal==S21_CAL_DISK_ERROR));
        if(r.status==DT_F_OK&&(r.has_l||r.has_h)){s21_marker_mask&=~48u;if(r.has_l){s21_marker[4]=r.edge_l;s21_marker_mask|=16;}if(r.has_h){s21_marker[5]=r.edge_h;s21_marker_mask|=32;}if(s21_delta>=4)s21_delta=-1;s21_marker_active=r.has_l?4:5;dt_back();}
      }break;
    }
    if(s21_marker_edit){dt_s21_marker_key(k);break;}
    if(k==0)dt_back();
    else if(k==1)dt_s21_range_next();
    else if(k==2){
      if(s21_function==1){if(s21_phase){s21_phase=0;s21_filter_view=1;}else if(s21_filter_view==1)s21_filter_view=2;else if(s21_filter_view==2){filter_results=1;nav_pos=255;nav_edit=0;}else s21_phase=1;}
      else if(s21_function==2){if(choke_view){choke_view++;if(choke_view==4){choke_page=0;nav_pos=255;nav_edit=0;}}else if(s21_phase){s21_phase=0;choke_view=1;}else s21_phase=1;}
      else s21_phase=!s21_phase;
      if(s21_phase&&s21_scale>2)s21_scale=0;
      U.dirty=true;}
    else if(k==3){if(s21_function==2&&choke_view)choke_scale=(choke_scale+1)%4;else s21_scale=(s21_scale+1)%(s21_phase?3:4);U.dirty=true;}
    else if(k==4)dt_s21_measure();
    break;
#endif
  case V_CHECK:                                    // MENU, down, BAND or CLEAR, up, SAVE or CAL
    if (k == 0) dt_go(V_MENU, M_CHECK);
    if (k == 1) dt_band_step(-1);
    if (k == 2) {
      if (U.cmp_seq) { U.cmp_seq = 0; U.dirty = true; }   // CLEAR the saved curve
      else dt_go(V_GROUPS, 0);
    }
    if (k == 3) dt_band_step(1);
    if (k == 4) {
      if (!dt_cal_ok()) {                           // CAL: calibrate this band's range
        int sel = dt_band >= 0 ? 3 : 0;
        for (int i = 0; dt_band >= 0 && i < DT_CAL_PRESETS; i++)
          if (dt_band_lo(dt_band) >= dt_cal_ranges[i].lo && dt_band_hi(dt_band) <= dt_cal_ranges[i].hi) { sel = i; break; }
        dt_go(V_CAL_SETUP, sel);
      } else {                                      // SAVE, then show it in the list
        int i = dt_saved_add();
        if (i >= 0) { U.del_armed = 0; dt_go(V_SAVED, i); }
      }
    }
    break;
  case V_MULTI:
    if (U.multi_busy) break;
    if (k == 0) dt_back();
    if (k == 1) { U.multi_group = (U.multi_group + 1) % DT_GROUPS; dt_multi_reset(); U.sel = 0; U.dirty = true; dt_multi_scan(); }
    if (k == 2) dt_multi_scan();
    if (k == 3) dt_select();
    break;
#ifdef SP6VWN_S21_CAL
  case V_S21_CAL:
    if(s21_cal_busy)break;
#ifdef SP6VWN_INT3B
    if(k==0){dt_back();break;}
    switch(sc_stage){
      case SC_SETUP:
        if(k==1)dt_s21_cal_grid_next();
        else if(k==2&&s21_saved_state==S21_CAL_SAVED)sc_set_stage(SC_VERIFY);
        else if(k==2||k==3)sc_begin();
        break;
      case SC_THRU: if(k==1)dt_s21_cal_measure(false);break;
      case SC_ISO:
        if(k==1&&s21_cal_t_ready){s21_cal_i_ready=false;memset(measured[1],0,sizeof measured[1]);sc_set_stage(SC_SAVE);s21_cal_count=SCN;dt_s21_cal_save();}
        else if(k==2)dt_s21_cal_measure(true);
        break;
      case SC_SAVE: if(k==1)dt_s21_cal_save();break;
      case SC_DONE: case SC_RESULT:
        if(k==1)sc_begin();else if(k==2)sc_set_stage(SC_VERIFY);break;
      case SC_VERIFY:if(k==1)dt_s21_cal_verify();break;
    }
#else
    if(k==0)dt_back();
    else if(k==1)dt_s21_cal_measure(false);
    else if(k==2)dt_s21_cal_measure(true);
#ifdef SP6VWN_INT3B
    else if(k==3&&!s21_cal_t_ready)dt_s21_cal_grid_next();
    else if(k==4||(k==3&&s21_cal_t_ready)){if(!s21_cal_t_ready&&s21_saved_state==S21_CAL_SAVED)dt_s21_cal_verify();else dt_s21_cal_save();}
#else
    else if(k==3){if(!s21_cal_t_ready&&s21_saved_state==S21_CAL_SAVED)dt_s21_cal_verify();else dt_s21_cal_save();}
#endif
#endif
    break;
#endif
  case V_CAL_STEP:
    if (U.cal_busy) break;
    if (k == 0) dt_back();
#ifdef DT_DEEPVNA
    else if (U.cal_warn == 6) dt_cal_measure();
    else if (U.cal_warn == 7) dt_cal_redo_open();
#endif
    else if (U.cal_warn == 5) dt_cal_redo_open();
    else if (U.cal_warn && k == 1) dt_cal_advance();
    else if (U.cal_warn == 4) dt_cal_redo_open();
    else dt_cal_measure();
    break;
  case V_CAL_DONE:
    if (k == 0) dt_go(V_MENU, M_CHECK);
    if (k == 1) dt_cal_begin(U.cal_range);
    if (k == 2) dt_open_check();
    break;
  case V_ABOUT:
    dt_back();
    break;
  case V_SAVED:
    if (!dt_saved_count() || k == 0) { dt_back(); break; }
    if (k == 1) {
#ifdef DT_DEEPVNA
      if (U.sel >= dt_saved_count()) { U.del_armed=0; break; }
      if (!U.del_armed || del_seq != DT_SAVED_AREA[U.sel].seq) {
        del_seq=DT_SAVED_AREA[U.sel].seq; U.del_armed=1;
      }
#else
      if (!U.del_armed) U.del_armed = 1;            // first press asks, second deletes
#endif
      else {
        U.del_armed = 0;
        if (dt_saved_delete(U.sel)) {
          int n = dt_saved_count();
          if (U.sel >= n) U.sel = n ? n - 1 : 0;
        }
      }
      U.dirty = true;
    }
    if (k == 2) dt_saved_compare(U.sel);
    break;
#ifdef DT_DEEPVNA
  case V_FERRITE:
    if (k==0) dt_back();
    else if (k==1) { U.fe_step=(U.fe_step+1)%DT_TUNE_STEPS; U.dirty=true; }
    else if (k==2) dt_fe_keypad(2);
    else if (k==3) dt_fe_keypad(3);
    else if (k==4) dt_fe_measure();
    break;
#endif
  case V_TUNE:
    if (k == 0) dt_go(V_MENU, M_TUNE);
    if (k == 1) { U.tune_step = (U.tune_step + 1) % DT_TUNE_STEPS; U.dirty = true; }
    if (k == 2) dt_tune_move(-1);
    if (k == 3) dt_tune_move(1);
    if (k == 4) dt_kp_open();
    break;
  case V_CHART:
    if (k == 0) dt_back();
    if (k == 1) { dt_band_step(-1); U.mk_set = 0; }
    if (k == 2) { dt_band_step(1); U.mk_set = 0; }
    if (k == 3) { U.chart = (U.chart + 1) % DT_CHART_COUNT; U.dirty = true; }
    break;
  case V_CABLE:
    if (U.cab_busy) break;
    if (U.vf_edit) {
      if (k == 0) { U.vf_edit = 0; U.vf_err = 0; U.dirty = true; }
      if (k == 1) dt_vf_commit();
      break;
    }
    if (U.cab_pick) {
      if (k == 0) dt_coax_close();
      if (k == 1) dt_vf_open();
      if (k == 2) dt_coax_choose(U.cab_pick_sel);
      break;
    }
    if (k == 0) dt_go(V_MENU, M_CABLE);
    if (k == 1) dt_coax_open();
    if (k == 2) { DT_CFG_FLAGS ^= DT_FLAG_METRES; dt_save_config(); U.dirty = true; }
    if (k == 3) dt_go(V_CABLE_TBL, 0);
    if (k == 4) dt_cable_measure();
    break;
  case V_CABLE_TBL:
    if (k == 0) dt_back();
    break;
  case V_KEYPAD:
    if (k == 0) dt_back();
#ifdef DT_DEEPVNA
    else if (U.kp_target==3) { if (k==1) dt_kp_enter(1); }
#endif
    else if (U.kp_target==1) {                        // BACK, RESET, kHz, MHz
      if (k == 1) { dt_mode_apply(); dt_go(V_CHECK, 0); }
      if (k == 2) dt_kp_enter(1000);
      if (k == 3) dt_kp_enter(1000000);
    } else {                                       // BACK, kHz, MHz
      if (k == 1) dt_kp_enter(1000);
      if (k == 2) dt_kp_enter(1000000);
    }
    break;
  case V_HELP:
    if (k == 0) dt_back();
#if DT_SMALL
    if (k == 1) { U.sel = (uint8_t)((U.sel + 1) % dt_help_pages(dt_help_text(U.help_from))); U.dirty = true; }   // MORE, round to the first
#endif
    break;
  case V_COAXT:
    if (U.cx_busy) break;
    if (U.cx_step == 0) {                          // BACK, STEP, -, +, NEXT
      if (k == 0) dt_back();
      if (k == 1) { U.cx_lstep = (U.cx_lstep + 1) % 3; U.dirty = true; }
      if (k == 2) dt_move(-1);
      if (k == 3) dt_move(1);
      if (k == 4) dt_select();
    } else if (U.cx_step < 3) {
      if (k == 0) dt_back();
      if (k == 1) dt_select();
    } else {
      bool use = dt_cx_vf_ok();                    // BACK, M or FT, AGAIN, USE VF
      if (k == 0) dt_back();
      if (k == 2) { U.cx_step = 0; U.dirty = true; }
      if (k == 1) {                                // units: keep the length the same
        float lm = dt_cx_len_m();
        DT_CFG_FLAGS ^= DT_FLAG_METRES; dt_save_config();
        float v = (DT_CFG_FLAGS & DT_FLAG_METRES) ? lm : lm * 3.28084f;
        U.cx_len10 = (int16_t)(v * 10.0f + 0.5f);
        U.dirty = true;
      }
      if (k == 3 && use) dt_cx_use_vf();
    }
    break;
  default:                                         // lists: BACK or MENU, UP, DOWN, SELECT
    if (k == 0) dt_back();
    if (k == 1) dt_move(-1);
    if (k == 2) dt_move(1);
    if (k == 3) dt_select();
    break;
  }
}

#ifdef DT_DEEPVNA
static int dt_nav_body_count(void) {
  int n = dt_list_len();
  if (n) return n;
  switch (U.view) {
#ifdef SP6VWN_INT3B
    case V_S21: return s21_have&&!s21_busy&&!(s21_function==1&&filter_results)&&!(s21_function==2&&choke_view==4)?DT_MARKERS:0;
#endif
    case V_CHECK: return 3;  // target adjustment, MODE, typed target
    case V_TUNE: case V_CHART: return 1;
    case V_FERRITE: return 2;
    case V_KEYPAD: return U.kp_target==3 ? 11 : 12;
    case V_CABLE: return U.vf_edit ? 12 : U.cab_pick ? DT_COAX_COUNT : 1;
    case V_COAXT: return U.cx_step == 0 ? 1 : 0;
    default: return 0;
  }
}
static int dt_nav_keys(void) { int n=0; while(n<5 && M.keys[n]) ++n; return n; }
static int dt_nav_adjustable(void) {
#ifdef SP6VWN_INT3B
  if(U.view==V_S21)return s21_marker_edit&&nav_pos==s21_marker_active&&s21_have;
#endif
  if (U.view==V_FERRITE) return nav_pos<2;
  return nav_pos == 0 && (U.view == V_CHECK || U.view == V_TUNE || U.view == V_CHART ||
    (U.view == V_CABLE && !U.vf_edit && !U.cab_pick) || (U.view == V_COAXT && U.cx_step == 0));
}
static void dt_nav_model(void) {
  int b=dt_nav_body_count(), k=dt_nav_keys(), total=b+k+M.help;
  if (!total) return;
  if (nav_pos >= total || b != nav_body_prev || k != nav_keys_prev) {
    nav_edit=0; nav_body_prev=b; nav_keys_prev=k;
    if (dt_list_len()) nav_pos=U.sel < b ? U.sel : 0;
    else if (U.view==V_CABLE && U.vf_edit) nav_pos=U.vf_key;
    else if (U.view==V_CABLE && U.cab_pick) nav_pos=U.cab_pick_sel;
    else if (b) nav_pos=0;
    else nav_pos=k>1 ? k-2 : 0; // primary action, not BACK
  }
  if(k&&nav_pos>=b&&nav_pos<b+k&&(M.key_disabled&(1u<<((nav_pos-b+1)%k))))nav_pos=(nav_pos+1)%total;
  if (nav_pos < b) { M.nav_body=nav_pos+1+(U.view==V_KEYPAD && U.kp_target==3 && nav_pos>=9); M.nav_edit=nav_edit; }
  else if (nav_pos<b+k) M.nav_key=(nav_pos-b+1)%k+1;
  else M.nav_key=6;
}
// This variant uses the last rendered model; safe during acquisition only
// for presentation-only navigation in V_CHECK / V_CHART (no RF data reads).
static void dt_nav_move_cached(int dir) {
  dt_nav_model();
  if (nav_edit && dt_nav_adjustable()) { dt_move(dir); return; }
  int b=dt_nav_body_count(), n=b+dt_nav_keys()+M.help;
  if (!n) return;
  U.del_armed=0; // leaving CONFIRM disarms, even if the selected record is unchanged
  do { nav_pos=(nav_pos+n+(dir>0?1:-1))%n; } while(nav_pos>=b&&nav_pos<b+dt_nav_keys()&&(M.key_disabled&(1u<<((nav_pos-b+1)%dt_nav_keys()))));
  if (nav_pos<b) {
    if (dt_list_len()) {
      if(U.sel!=nav_pos) { U.del_armed=U.sd_armed=U.dfu_armed=U.cal_armed=0; U.sd_msg=NULL; }
      U.sel=nav_pos;
    } else if (U.view==V_CABLE && U.vf_edit) U.vf_key=nav_pos;
    else if (U.view==V_CABLE && U.cab_pick) U.cab_pick_sel=nav_pos;
  }
  U.dirty=true;
}
static void dt_nav_move(int dir) {
  dt_build_model(); dt_nav_move_cached(dir);
}
static void dt_nav_detent(int d) {
  if (DT_CFG_FLAGS & DT_FLAG_ROT_ALT) d=-d;
  if (DT_CFG_FLAGS & DT_FLAG_JOG_REV) d=-d;
  dt_nav_move(d);
}
static void dt_nav_click(void) {
  dt_build_model(); dt_nav_model();
  int b=dt_nav_body_count(), k=dt_nav_keys();
  if (nav_pos>=b) {
    if (nav_pos==b+k && M.help) dt_help_open();
    else if(k && nav_pos<b+k) {
      int key=(nav_pos-b+1)%k;
      int old=U.view;
      dt_key(key);
      if (U.view==old && dt_list_len() && old!=V_SAVED && old!=V_MULTI && (key==1 || key==2)) nav_pos=U.sel;
    }
  } else if (dt_list_len()) { U.sel=nav_pos; dt_select(); }
  else if (U.view==V_KEYPAD) { int i=nav_pos+(U.kp_target==3 && nav_pos>=9); dt_kp_press(dt_kp_key_at((i%3)*DT_W/3+10, DT_KP_Y+(i/3)*DT_KP_ROW_H+10)); }
  else if (U.view==V_CABLE && U.vf_edit) dt_vf_fire(nav_pos);
  else if (U.view==V_CABLE && U.cab_pick) dt_coax_choose(nav_pos);
  else if (U.view==V_CHECK && nav_pos==1) dt_mode_cycle(1);
  else if (U.view==V_CHECK && nav_pos==2) dt_kp_open_target();
#ifdef SP6VWN_INT3B
  else if(U.view==V_S21&&nav_pos<DT_MARKERS){if(s21_marker_edit&&nav_pos==s21_marker_active)nav_edit=!nav_edit;else dt_s21_marker_select(nav_pos);}
#endif
  else if (dt_nav_adjustable()) nav_edit=!nav_edit;
  U.dirty=true;
}
#endif

//------------------------------------------------------------------------------
// Input
//------------------------------------------------------------------------------
// Landscape touch coordinates (from the touch calibration) to portrait screen coordinates
static void dt_touch_to_portrait(int lx, int ly, int *x, int *y) {
#ifdef DT_DEEPVNA
  if (DT_CFG_FLAGS & DT_FLAG_ROT_ALT) { *x = ly; *y = DT_H - 1 - lx; }
#else
  if (DT_CFG_FLAGS & DT_FLAG_ROT_ALT) { *x = ly; *y = LCD_WIDTH - 1 - lx; }
#endif
  else                                { *x = LCD_HEIGHT - 1 - ly; *y = lx; }
}

static void dt_help_open(void) {
  if (!dt_help_text(U.view)) return;
  U.help_from = U.view; U.help_sel = U.sel;
#ifdef DT_DEEPVNA
  help_nav_pos=nav_pos; help_nav_edit=nav_edit;
  help_nav_body=nav_body_prev; help_nav_keys=nav_keys_prev;
#endif
  dt_go(V_HELP, 0);
}

static void dt_touch(int lx, int ly) {
  int x, y;
  dt_touch_to_portrait(lx, ly, &x, &y);
#ifdef SP6VWN_INT3B
  if(U.view==V_S21){int xx=y,yy=DT_W-1-x;
    if(xx<0||xx>=DT_H||yy<0||yy>=DT_W)return;
    if(yy<DT_STATUS_H&&xx<DT_H/2&&!s21_busy){dt_help_open();return;}
    if(!s21_marker_edit){nav_pos=255;nav_edit=0;}
    if(yy>=DT_S21_KEYS_Y){dt_build_model();int k=dt_key_at(&M,xx);if(k>=0)dt_key(k);}
    else if((s21_function==1&&filter_results)||(s21_function==2&&choke_view==4))return;
    else if(s21_have&&!s21_busy&&yy>=DT_S21_MARK_Y&&yy<DT_S21_MARK_Y+3*DT_S21_MARK_H){dt_s21_marker_select((yy-DT_S21_MARK_Y)/DT_S21_MARK_H+3*(xx>=DT_S21_MARK_COL));}
    else if(s21_have&&!s21_busy&&xx>=DT_S21_GRAPH_L&&xx<=DT_S21_GRAPH_R&&yy>=DT_S21_GRAPH_T&&yy<=DT_S21_GRAPH_B){
      dt_s21_marker_select(s21_marker_active);s21_marker[s21_marker_active]=(uint16_t)(((xx-DT_S21_GRAPH_L)*(s21_n-1)+(DT_S21_GRAPH_R-DT_S21_GRAPH_L)/2)/(DT_S21_GRAPH_R-DT_S21_GRAPH_L));
    }
    return;
  }
#endif
#ifdef DT_DEEPVNA
  if (x<0 || x>=DT_W || y<0 || y>=DT_H) return;
#endif
  if (y < DT_STATUS_H && x < DT_W / 2) { dt_help_open(); return; }
#ifdef DT_DEEPVNA
  nav_pos=255; nav_edit=0;
#endif   // tap the title: help
  if (y >= DT_KEYS_Y) {
    dt_build_model();                              // key layout for this view
    int k = dt_key_at(&M, x);
    if (k >= 0) dt_key(k);
    return;
  }
  int row_h = U.view == V_MENU || U.view == V_ADV ? DT_MENU_ROW_H : DT_LIST_ROW_H;
#ifdef DT_DEEPVNA
  if (U.view == V_SETTINGS) row_h = DT_SETTINGS_ROW_H;
#ifdef SP6VWN_CAL_STORAGE
  if (U.view == V_CAL_SETUP) row_h = 36;
#endif
#endif
  if (dt_list_len() && y >= DT_STATUS_H) {
    // A long list is drawn with tighter rows (build_list): use the same height
    // here, or taps further down the list land on the row above
    if (dt_list_len() * row_h > DT_KEYS_Y - DT_STATUS_H) row_h = (DT_KEYS_Y - DT_STATUS_H) / dt_list_len();
    int i = (y - DT_STATUS_H) / row_h;
    if (i < dt_list_len()) {
#ifdef DT_DEEPVNA
      if (i != U.sel) { U.del_armed=U.sd_armed=U.dfu_armed=U.cal_armed=0; U.sd_msg=NULL; }
#endif
      U.sel = i; dt_select();
    }
    return;
  }
  if (U.view == V_ABOUT) {                       // easter egg: 5 taps on the screen
#ifndef DT_DEEPVNA
    if (U.about_taps < 5 && ++U.about_taps == 5) U.dirty = true;
#endif
    return;
  }
  if (U.view == V_CHECK && y < DT_STATUS_H + 100) {
    dt_go(V_MENU, M_CHECK);
#ifdef DT_DEEPVNA
    return;
#endif
  }   // tap the SWR to open the menu
  if (U.view == V_CHECK && y >= DT_CHECK_TARGET_Y && y < DT_CHECK_TARGET_Y + DT_CHECK_ROW_H) {   // tap TARGET: type it
    dt_kp_open_target();
    return;                                        // this tap is not also a key on the keypad
  }
  if (U.view == V_CHECK && y >= DT_CHECK_MODE_Y && y < DT_CHECK_MODE_Y + DT_CHECK_MODE_H) {   // tap MODE: next band-plan segment
    dt_mode_cycle(1);
    U.dirty = true;
  }
#ifdef DT_DEEPVNA
  if (U.view==V_FERRITE) {
    if (y>=DT_FE_FREQ_Y && y<DT_FE_FREQ_Y+DT_CHECK_ROW_H) dt_fe_keypad(2);
    else if (y>=DT_FE_TURNS_Y && y<DT_FE_TURNS_Y+DT_CHECK_ROW_H) dt_fe_keypad(3);
    return;
  }
#endif
  if (U.view == V_TUNE && y < DT_STATUS_H + 100) {
    dt_go(V_MENU, M_TUNE);
#ifdef DT_DEEPVNA
    return;
#endif
  }
  if (U.view == V_TUNE && y >= DT_STATUS_H + 100 && y < DT_STATUS_H + 100 + DT_CHECK_ROW_H) dt_kp_open();   // tap FREQUENCY
  if (U.view == V_CABLE && !U.cab_busy) {
    if (U.vf_edit) {
      int vk = dt_vf_key_at(x, y);
      if (vk >= 0) dt_vf_fire(vk);
      return;
    }
    if (U.cab_pick) {
      dt_build_model();
      int hit = dt_coax_hit(&M, x, y);
      if (hit >= 0) dt_coax_choose(hit);             // tap a cable
      else if (hit < -1) dt_coax_close();            // tap the length card, or beside the box
      return;
    }
    if (y >= DT_CABLE_COAX_Y && y < DT_CABLE_COAX_Y + DT_CHECK_ROW_H) { dt_coax_open(); return; }
  }
  if (U.view == V_KEYPAD) { char c = dt_kp_key_at(x, y); if (c) dt_kp_press(c); }
  if (U.view == V_CHART) {                         // tap the chart: marker there
#ifdef DT_DEEPVNA
    if (!live_input_previous_frame) dt_build_model();
#else
    dt_build_model();
#endif
#ifdef SP6VWN_INT3B
    int i=live_input_previous_frame&&M.chart==DT_CHART_SMITH?dt_smith_hit_last(&M,x,y):dt_chart_hit(&M,x,y);
#else
    int i = dt_chart_hit(&M, x, y);
#endif
    if (i >= 0) { U.mk = i; U.mk_set = 1; U.dirty = true; }
  }
}

// Jog held up or down: keep moving until it is let go. Starts after 0.4 s,
// then about 8 steps a second, speeding up the longer it is held. The screen
// updates every step; sweeps wait until the jog is released.
#define DT_HOLD_DELAY   MS2ST(400)
static void dt_jog_hold(int d) {
  if (U.view == V_CABLE && !U.cab_pick) return;    // each saved coax or custom VF step: no repeat. The list and keypad may scroll.
  systime_t t0 = chVTGetSystemTimeX(), last = t0;
  int n = 0;
  if (U.dirty) dt_render();
  while (get_buttons() & (BUTTON_UP | BUTTON_DOWN)) {
    chThdSleepMilliseconds(10);
    systime_t now = chVTGetSystemTimeX();
    if (now - t0 < DT_HOLD_DELAY) continue;
    if (now - last < (n < 8 ? MS2ST(120) : MS2ST(60))) continue;
    last = now;
    int steps = n < 24 ? 1 : n < 48 ? 3 : 8;      // faster after 2 s, faster still after 4 s
    for (int i = 0; i < steps; i++) {
#ifdef DT_DEEPVNA
      dt_nav_move(d);
#else
      dt_move(d);
#endif
    }
    n++;
    if (U.dirty) dt_render();
  }
  last_button = get_buttons();                     // the release is not a new press
  last_button_down_ticks = chVTGetSystemTimeX();
}

static void dt_ui_input(void) {
#ifdef DV_UI_ABORT
  dv_abort=false; dv_push_down=false;
#endif
#ifdef DT_DEEPVNA
  // A captured touch belongs to the currently displayed screen. Do not send it
  // to a new screen opened by a simultaneous knob action.
  int tx,ty;
  if ((operation_requested & OP_TOUCH) && touch_event_take(&tx,&ty)) {
    encoder_take(1);
    last_button=get_buttons(); last_button_down_ticks=now_ms();
    dt_touch(tx,ty);
  } else
#endif
  if (operation_requested & OP_LEVER) {
    uint16_t status = btn_check();
    if (status & EVT_BUTTON_SINGLE_CLICK) {
#ifdef DT_DEEPVNA
      // Preserve the order "turn, then press" even if drawing delayed input.
      // A long press cancels instead; rotations during a press are ignored.
      int8_t pending[32]; int n=0, step;
      while(n<32 && (step=encoder_take(0))) pending[n++]=step;
      int held=btn_wait_release()==EVT_BUTTON_DOWN_LONG;
      encoder_take(1);
      if(held) dt_back();
      else {
        for(int i=0;i<n;i++) dt_nav_detent(pending[i]);
        dt_nav_click();
      }
#else
      if (btn_wait_release() == EVT_BUTTON_DOWN_LONG) dt_back();
      else if (U.view == V_CHECK) { dt_mode_cycle(1); U.dirty = true; }
      else if (U.view == V_CAL_STEP && (U.cal_warn == 4 || U.cal_warn == 5)) dt_cal_redo_open();
      else if (U.view == V_CAL_STEP && U.cal_warn) dt_cal_measure();
      else dt_select();
#endif
    }
    // The jog's UP/DOWN are for the landscape screen. Turned on its side with the
    // ports on top, rolling the wheel up sends DOWN, so swap them; the flipped
    // screen turns the H4 over and swaps them back. Settings > Jog reverses both.
    int d = (status & EVT_UP) ? 1 : (status & EVT_DOWN) ? -1 : 0;
#ifdef DT_DEEPVNA
    if (status & EVT_BUTTON_SINGLE_CLICK || get_buttons() & BUTTON_PUSH) d=0;
    else { int step=encoder_take(0); if(step) d=step; }
#endif
    if (DT_CFG_FLAGS & DT_FLAG_ROT_ALT) d = -d;
    if (DT_CFG_FLAGS & DT_FLAG_JOG_REV) d = -d;
#ifdef DT_DEEPVNA
    if (d) {
      dt_nav_move(d);
      // At most four queued detents per frame; preserve direction and order.
      for (int n=1;n<4 && !(get_buttons() & BUTTON_PUSH);n++) {
        int step=encoder_take(0); if(!step) break;
        dt_nav_detent(step);
      }
    }
#else
    if (d) { dt_move(d); dt_jog_hold(d); }
#endif
  }
#ifndef DT_DEEPVNA
  if (operation_requested & OP_TOUCH) {
    int status = touch_check();
    if (status == EVT_TOUCH_PRESSED) {
      int lx, ly;
      touch_position(&lx, &ly);
      dt_touch(lx, ly);
#ifndef DT_DEEPVNA
      dt_touch_wait_up_or_cmd();
#endif   // (not "until RELEASED": a routine run by the tap may have seen the release already)
    }
  }
#endif
#ifdef DV_UI_ABORT
  if (dv_abort) {
    dv_abort=false; dv_push_down=false;
    dt_back(); // OSL cancellation rolls back the RAM snapshot; no partial calibration is saved.
    last_button=get_buttons(); last_button_down_ticks=now_ms();
  }
#endif
  if (U.dirty && U.active) dt_render();
}
#endif // __DT_UI__
