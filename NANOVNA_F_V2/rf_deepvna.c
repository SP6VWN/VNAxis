/* VNAxis adaptation by SP6VWN. Modification reference date: 2026-12-27.
 * Notice added 2026-12-31; reference date is not a claim of the last edit.
 * Existing upstream attribution and license terms remain unchanged. */
/*
 * DipStick for the DeepVNA 101 (Deepelec, HW3.2): signal source, receiver and sampling.
 * Written for DipStick. GPL v3 or later, like DipStick.
 *
 * The DeepVNA 101 is the original NanoVNA design by edy555 grown up: one Si5351 makes both the
 * test signal and the receiver's local oscillator, two mixers bring the reference and the
 * reflected signal down to 6 kHz, and a TLV320AIC3204 codec samples both at once (left =
 * reference, right = reflection) and hands the samples to the processor over I2S.
 * The board facts below come from the published NanoVNA-F source (flyoob/NanoVNA-F, GPL) and
 * from what Deepelec's stock firmware 1.0.5 sends to the chips, recorded in an emulator.
 *
 *   I2C (bit-banged, open drain)  SCL PB8, SDA PB9: Si5351 (0x60, 26 MHz crystal) and codec (0x18)
 *   Codec reset                   PB11, low = reset
 *   I2S2 (processor is master)    WS PB12, CK PB13, SD PB15 (in), MCK PC6 -> codec MCLK 12.288 MHz
 *   Si5351 outputs                CLK0 = local oscillator (f + 6 kHz), CLK1 = test signal (f)
 *
 * Frequency plan (the stock firmware's, checked point by point in the emulator):
 *   up to 100 MHz    PLL A fixed at 832 MHz, fractional output dividers (R divider below 4 MHz)
 *   100 - 280 MHz    fixed even output dividers, fractional PLLs (A for the LO, B for the test signal)
 *   280 - 840 MHz    test signal at f/3 (3rd harmonic), LO at (f + 6 kHz)/5 (5th harmonic)
 *   840 - 1400 MHz   5th and 7th harmonics
 *   above 1400 MHz   7th and 9th harmonics
 * The weaker harmonics get more codec gain, in the stock firmware's steps.
 */
#include <stdint.h>
#include <math.h>
#include "hw.h"
#include "rf.h"
#include "s21_scan.h"

#define RCC_AHBENR  REG(0x40021014)
#define RCC_APB1ENR REG(0x4002101C)
#define RCC_APB2ENR REG(0x40021018)
#define SPI2_CR2    REG(0x40003804)
#define SPI2_I2SCFGR REG(0x4000381C)
#define SPI2_I2SPR  REG(0x40003820)
#define SPI2_DR_ADDR 0x4000380Cu
#define DMA1_ISR    REG(0x40020000)
#define DMA1_IFCR   REG(0x40020004)
#define DMA1_CCR4   REG(0x40020044)
#define DMA1_CNDTR4 REG(0x40020048)
#define DMA1_CPAR4  REG(0x4002004C)
#define DMA1_CMAR4  REG(0x40020050)

#define IF_HZ    6000u               /* LO above the test signal by this much, as stock */
#define FS_HZ    48000u              /* 73.728 MHz / 1536: I2S with master clock, divider 3 (12.288 MHz crystal) */
#define IF_PERIOD 8u                 /* 6 kHz at 48 kHz: exactly one cycle every 8 samples */

/* ---------------- I2C, bit-banged on PB8 (SCL) / PB9 (SDA), open drain ---------------- */
#define SCL 8
#define SDA 9
static void i2c_dly(void) { udelay(2); }
static int sda_in(void) { return (G_IDR(GPIOB) >> SDA) & 1; }
static void i2c_start(void) {
  PIN_HI(GPIOB, SDA); PIN_HI(GPIOB, SCL); i2c_dly();
  PIN_LO(GPIOB, SDA); i2c_dly();
  PIN_LO(GPIOB, SCL); i2c_dly();
}
static void i2c_stop(void) {
  PIN_LO(GPIOB, SDA); i2c_dly();
  PIN_HI(GPIOB, SCL); i2c_dly();
  PIN_HI(GPIOB, SDA); i2c_dly();
}
static int i2c_byte(uint8_t b) {                /* returns 1 if the chip answered (ACK) */
  for (int i = 7; i >= 0; i--) {
    PIN_SET(GPIOB, SDA, (b >> i) & 1); i2c_dly();
    PIN_HI(GPIOB, SCL); i2c_dly();
    PIN_LO(GPIOB, SCL);
  }
  PIN_HI(GPIOB, SDA); i2c_dly();
  PIN_HI(GPIOB, SCL); i2c_dly();
  int ack = !sda_in();
  PIN_LO(GPIOB, SCL); i2c_dly();
  return ack;
}
/* write n bytes starting at register reg (both chips step the register on their own) */
static int i2c_write(uint8_t addr, uint8_t reg, const uint8_t *d, int n) {
  i2c_start();
  int ok = i2c_byte((uint8_t)(addr << 1)) && i2c_byte(reg);
  for (int i = 0; ok && i < n; i++) ok = i2c_byte(d[i]);
  i2c_stop();
  return ok;
}
static int i2c_reg(uint8_t addr, uint8_t reg, uint8_t v) { return i2c_write(addr, reg, &v, 1); }
static void i2c_init(void) {
  PIN_HI(GPIOB, SCL); PIN_HI(GPIOB, SDA);
  pin_mode(GPIOB, SCL, PM_OD50); pin_mode(GPIOB, SDA, PM_OD50);
  for (int i = 0; i < 9; i++) { PIN_LO(GPIOB, SCL); i2c_dly(); PIN_HI(GPIOB, SCL); i2c_dly(); }  /* free a stuck bus */
  i2c_stop();
}

/* ---------------- the codec (TLV320AIC3204) ---------------- */
#define AIC 0x18
static const uint8_t aic_init_regs[][2] = {
  /* What the stock firmware sends, in order: page 0 reset, clock dividers for a 12 MHz MCLK from the
     processor (ADC: NADC 1, MADC 2, AOSR 128 = MCLK / 256), I2S slave, analog power, the ADC's
     band-pass filter around 6 kHz (pages 8 and 9: two biquads a channel), MicPGA set-up, and the
     reference input (IN2) on the left channel. 0xFF = wait, value in ms (not sent). */
  {0x00, 0x00}, {0x01, 0x01}, {0xFF, 5},
  {0x0B, 0x81}, {0x0C, 0x82}, {0x0D, 0x00}, {0x0E, 0x80}, {0x3C, 0x08}, {0x1B, 0x00},
  {0x1E, 0x88}, {0x25, 0xEE}, {0x00, 0x01}, {0x01, 0x08}, {0x02, 0x01}, {0x7B, 0x01}, {0x0A, 0x33},
  {0x00, 0x00}, {0x12, 0x81}, {0x13, 0x82}, {0x14, 0x80}, {0x3D, 0x01}, {0x3D, 0x02},
  {0x00, 0x08}, {0x24, 0x13}, {0x25, 0xD8}, {0x26, 0x6B}, {0x28, 0x13}, {0x29, 0xD8}, {0x2A, 0x6B},
  {0x2C, 0x13}, {0x2D, 0xD8}, {0x2E, 0x6B}, {0x30, 0x27}, {0x31, 0xB0}, {0x32, 0xD7}, {0x34, 0xE1},
  {0x35, 0x3C}, {0x36, 0xA3}, {0x38, 0x58}, {0x39, 0x3A}, {0x3A, 0x4A}, {0x3C, 0xA7}, {0x3D, 0xC5},
  {0x3E, 0xB6}, {0x40, 0x58}, {0x41, 0x3A}, {0x42, 0x4A}, {0x44, 0x51}, {0x45, 0xE4}, {0x46, 0xAB},
  {0x48, 0xC2}, {0x49, 0xE0}, {0x4A, 0x2C},
  {0x00, 0x09}, {0x2C, 0x13}, {0x2D, 0xD8}, {0x2E, 0x6B}, {0x30, 0x13}, {0x31, 0xD8}, {0x32, 0x6B},
  {0x34, 0x13}, {0x35, 0xD8}, {0x36, 0x6B}, {0x38, 0x27}, {0x39, 0xB0}, {0x3A, 0xD7}, {0x3C, 0xE1},
  {0x3D, 0x3C}, {0x3E, 0xA3}, {0x40, 0x58}, {0x41, 0x3A}, {0x42, 0x4A}, {0x44, 0xA7}, {0x45, 0xC5},
  {0x46, 0xB6}, {0x48, 0x58}, {0x49, 0x3A}, {0x4A, 0x4A}, {0x4C, 0x51}, {0x4D, 0xE4}, {0x4E, 0xAB},
  {0x50, 0xC2}, {0x51, 0xE0}, {0x52, 0x2C},
  {0x00, 0x01}, {0x3D, 0x00}, {0x47, 0x32}, {0x7B, 0x01}, {0x34, 0x10}, {0x36, 0x10},
  /* the reflection input (IN3) on the right channel: the stock firmware's "reflection" setting */
  {0x37, 0x04}, {0x38, 0x00}, {0x39, 0x04},
  {0xFF, 40},                                      /* let the reference voltage charge */
  {0x00, 0x00}, {0x51, 0xC2}, {0x52, 0x00}, {0x00, 0x01},
};
static int aic_ok;
/* 0 unknown, 1 reflection, 2 transmission; cache reset on codec init. */
static uint8_t s21_port;
static uint8_t aic_gain = 0xFF;                    /* MicPGA gain now set, 0.5 dB steps */
static int aic_set_gain(uint8_t g) {             /* page 1 stays selected after start-up */
  if (g == aic_gain) return 1;
  uint8_t d[2] = {g, g};
  if (!i2c_write(AIC, 0x3B, d, 2)) { aic_gain = 0xFF; return 0; }
  aic_gain = g;
  return 1;
}
static int aic_init(void) {
  s21_port = 0;
  PIN_LO(GPIOB, 11); pin_mode(GPIOB, 11, PM_OUT2);
  delay_ms(5);
  PIN_HI(GPIOB, 11);
  delay_ms(5);
  int ok = 1;
  for (unsigned i = 0; i < sizeof aic_init_regs / sizeof aic_init_regs[0]; i++) {
    if (aic_init_regs[i][0] == 0xFF) { delay_ms(aic_init_regs[i][1]); continue; }
    ok &= i2c_reg(AIC, aic_init_regs[i][0], aic_init_regs[i][1]);
  }
  aic_gain = 0xFF;
  ok &= aic_set_gain(0);
  if (ok) s21_port = 1;
  return ok;
}

/* ---------------- Si5351 ---------------- */
#define SI 0x60
#define XTAL 26000000u
static int si_ok;
static uint32_t gcd32(uint32_t a, uint32_t b) { while (b) { uint32_t t = a % b; a = b; b = t; } return a; }

/* Multisynth or PLL parameter block: value = a + b / c, written as P1, P2, P3 at reg (8 bytes) */
static void si_params(uint8_t reg, uint32_t a, uint32_t b, uint32_t c, uint8_t rdiv, int divby4) {
  uint32_t p1, p2, p3;
  if (divby4) { p1 = 0; p2 = 0; p3 = 1; }
  else {
    uint32_t f = (uint32_t)((uint64_t)128 * b / c);
    p1 = 128 * a + f - 512;
    p2 = 128 * b - c * f;
    p3 = c;
  }
  uint8_t d[8] = {
    (uint8_t)(p3 >> 8), (uint8_t)p3,
    (uint8_t)((rdiv << 4) | (divby4 ? 0x0C : 0) | ((p1 >> 16) & 3)), (uint8_t)(p1 >> 8), (uint8_t)p1,
    (uint8_t)(((p3 >> 12) & 0xF0) | ((p2 >> 16) & 0x0F)), (uint8_t)(p2 >> 8), (uint8_t)p2,
  };
  si_ok &= i2c_write(SI, reg, d, 8);
}
/* a + num/den with den reduced below 2^20 */
static void si_frac(uint8_t reg, uint32_t a, uint32_t num, uint32_t den, uint8_t rdiv) {
  uint32_t g = num ? gcd32(num, den) : den;
  num /= g; den /= g;
  /* Preserve every exactly representable fraction. For larger denominators,
   * choose the nearest bounded rational (continued fractions), not truncation
   * of both terms. Independent truncation can detune harmonic IF by >80 Hz. */
  const uint32_t limit=(1u<<20)-1u;
  if (den>limit) {
    uint32_t n=num,d=den,p0=0,q0=1,p1=1,q1=0;
    while (d) {
      uint32_t k=n/d;
      uint64_t q2=(uint64_t)q0+(uint64_t)k*q1;
      if(q2>limit) break;
      uint32_t p2=p0+k*p1,rem=n%d;
      p0=p1;q0=q1;p1=p2;q1=(uint32_t)q2;n=d;d=rem;
    }
    if (!d) { num=p1;den=q1; }
    else {
      uint32_t k=(limit-q0)/q1;
      uint32_t pb=p0+k*p1,qb=q0+k*q1;
      /* Cross-products of the approximation residuals are bounded by
       * original denominator times limit (adjacent convergents). */
      uint64_t x=(uint64_t)num*qb,y=(uint64_t)den*pb;
      uint64_t eb=x>y?x-y:y-x;
      x=(uint64_t)num*q1;y=(uint64_t)den*p1;
      uint64_t e1=x>y?x-y:y-x;
      if(e1*qb<=eb*q1){num=p1;den=q1;}
      else{num=pb;den=qb;}
    }
    if(num==den){++a;num=0;den=1;}
  }
  si_params(reg, a, num, den, rdiv, 0);
}
#define SI_PLLA 26
#define SI_PLLB 34
#define SI_MS0  42
#define SI_MS1  50
/* PLL at exactly pll Hz (fractional) */
static void si_pll(uint8_t reg, uint32_t pll) {
  uint32_t a = pll / XTAL;
  si_frac(reg, a, pll - a * XTAL, XTAL, 0);
}
/* output divider giving fout from a PLL of pll Hz (fractional, at least 8) */
static void si_ms_frac(uint8_t reg, uint32_t pll, uint32_t fout, uint8_t rdiv) {
  uint32_t a = pll / fout;
  si_frac(reg, a, pll - a * fout, fout, rdiv);
}
static void si_ms_int(uint8_t reg, uint32_t div) {
  if (div == 4) si_params(reg, 0, 0, 1, 0, 1);
  else si_params(reg, div, 0, 1, 0, 0);
}
/* An even integer output divider that keeps the PLL near 600 - 900 MHz, as the stock firmware does */
static uint32_t si_even_div(uint32_t fout) {
  if (fout >= 225000000u) return 4;                 /* the PLL runs above 900 MHz here, as in the stock firmware */
  uint32_t d = (600000000u + fout - 1) / fout;
  if (d & 1) d++;
  if (d < 4) d = 4;
  return d;
}

enum { BAND_F0, BAND_F1, BAND_H3, BAND_H5, BAND_H7 };
static int si_band = -1;
static uint32_t si_d_lo, si_d_tx;                   /* integer output dividers now set (bands F1 and up) */
static int band_of(uint32_t f) {
  if (f <= 100000000u) return BAND_F0;
  if (f <= 280000000u) return BAND_F1;
  if (f <= 840000000u) return BAND_H3;
  if (f <= 1400000000u) return BAND_H5;
  return BAND_H7;
}
static int si_init(void) {
  /* Check I2C writes. Do not gate harmonic-band readings on synthesizer lock status;
     * compatible synthesizer variants may report different status bits. */
  si_ok = i2c_reg(SI, 3, 0xFF);                             /* outputs off */
  uint8_t pd[3] = {0x80, 0x80, 0x80};
  si_ok &= i2c_write(SI, 16, pd, 3);                         /* CLK0-2 powered down */
  si_ok &= i2c_reg(SI, 183, 0x40);                           /* crystal load, as stock */
  si_ok &= i2c_reg(SI, 3, 0xF8);                             /* CLK0 and CLK1 enabled */
  si_band = -1;
  return si_ok;
}

/* Returns 1 when the band changed (the caller waits longer then) */
static bool s21_defer_gain; /* scoped to first S21 entry only */
static int si_set(uint32_t f) {
  uint32_t lo = f + IF_HZ;
  int band = band_of(f);
  int changed = band != si_band;
  uint8_t ctl0, ctl1;
  uint32_t d_lo = 0, d_tx = 0;
  int h_tx = 1, h_lo = 1;
  if (band == BAND_H3) { h_tx = 3; h_lo = 5; }
  else if (band == BAND_H5) { h_tx = 5; h_lo = 7; }
  else if (band == BAND_H7) { h_tx = 7; h_lo = 9; }
  if (band != BAND_F0) {
    /* the fundamentals the chip makes; their harmonics land on f and f + 6 kHz */
    d_lo = si_even_div(lo / (uint32_t)h_lo);
    d_tx = si_even_div(f / (uint32_t)h_tx);
    if (d_lo != si_d_lo || d_tx != si_d_tx) changed = 1;   /* a new divider: treated as a band change, as stock does */
  }
  si_ok = 1;
  if (changed) si_ok &= i2c_reg(SI, 3, 0x03);                /* CLK0, CLK1 off while the PLLs move */
  if (band == BAND_F0) {
    uint8_t rdiv = 0;
    uint32_t m = 1;
    if (f <= 500000u) { rdiv = 6; m = 64; }         /* R = 64 */
    else if (f <= 4000000u) { rdiv = 3; m = 8; }    /* R = 8 */
    if (changed) { si_pll(SI_PLLA, 832000000u); si_pll(SI_PLLB, 832000000u); }
    si_ms_frac(SI_MS0, 832000000u, lo * m, rdiv);
    si_ms_frac(SI_MS1, 832000000u, f * m, rdiv);
    ctl0 = 0x0F; ctl1 = 0x0F;                       /* PLL A, multisynth, 8 mA */
    si_d_lo = si_d_tx = 0;
  } else {
    /* PLL = divider x fundamental = divider x f / harmonic, kept as an exact fraction of the crystal */
    uint64_t pll_lo = (uint64_t)lo * d_lo, pll_tx = (uint64_t)f * d_tx;  /* x harmonic */
    uint32_t a_lo = (uint32_t)(pll_lo / ((uint64_t)XTAL * h_lo));
    uint64_t r_lo = pll_lo - (uint64_t)a_lo * XTAL * h_lo;     /* remainder over XTAL x h */
    uint32_t a_tx = (uint32_t)(pll_tx / ((uint64_t)XTAL * h_tx));
    uint64_t r_tx = pll_tx - (uint64_t)a_tx * XTAL * h_tx;
    /* XTAL x h fits in 32 bits (26 MHz x 9 = 234 MHz) */
    si_frac(SI_PLLA, a_lo, (uint32_t)r_lo, XTAL * (uint32_t)h_lo, 0);
    si_frac(SI_PLLB, a_tx, (uint32_t)r_tx, XTAL * (uint32_t)h_tx, 0);
    if (changed) { si_ms_int(SI_MS0, d_lo); si_ms_int(SI_MS1, d_tx); si_d_lo = d_lo; si_d_tx = d_tx; }
    ctl0 = band == BAND_H3 ? 0x4E : 0x4F;           /* integer, PLL A, 6 mA (H3) or 8 mA */
    ctl1 = 0x6F;                                    /* integer, PLL B, 8 mA */
  }
  if (changed) {
    uint8_t ctl[2] = {ctl0, ctl1};
    si_ok &= i2c_write(SI, 16, ctl, 2);
    si_ok &= i2c_reg(SI, 177, 0xAC);                         /* reset both PLLs */
    si_ok &= i2c_reg(SI, 3, 0xF8);
    si_band = band;
  }
  if (!s21_defer_gain) switch (band) {               /* stock codec gains; defer only for safe S21 entry */
  case BAND_F0: case BAND_F1: aic_ok &= aic_set_gain(0x00); break;
  case BAND_H3: aic_ok &= aic_set_gain(f <= 600000000u ? 0x28 : 0x32); break;   /* 20 / 25 dB */
  case BAND_H5: aic_ok &= aic_set_gain(0x46); break;          /* 35 dB */
  default:      aic_ok &= aic_set_gain(0x55); break;          /* 42.5 dB */
  }
  if (!si_ok) si_band = -1;
  return changed;
}

/* ---------------- I2S + DMA: the codec's samples, left = reference, right = reflection ---------------- */
#define RING_FRAMES 512u            /* 10.9 ms of samples */
static volatile int16_t ring[RING_FRAMES * 2];
static uint32_t rd_total;                  /* frames read so far */
static uint32_t wr_last, wr_total;         /* DMA position at the last look, and frames written in all */
static int i2s_running;

static uint32_t frames_written(void) {
  uint32_t pos = (RING_FRAMES * 2u - DMA1_CNDTR4) / 2u;   /* frames into the ring */
  if (pos >= RING_FRAMES) pos = 0;
  wr_total += (pos - wr_last + RING_FRAMES) % RING_FRAMES;
  wr_last = pos;
  return wr_total;
}
static void i2s_start(void) {
  RCC_AHBENR |= 1u;                         /* DMA1 */
  RCC_APB1ENR |= 1u << 14;                  /* SPI2 / I2S2 */
  pin_mode(GPIOB, 12, PM_AF50);             /* WS */
  pin_mode(GPIOB, 13, PM_AF50);             /* CK */
  pin_mode(GPIOB, 15, PM_IN);               /* SD in */
  pin_mode(GPIOC, 6, PM_AF50);              /* MCK out */
  SPI2_I2SCFGR = 0;
  DMA1_CCR4 = 0;
  DMA1_IFCR = 0xF000u; /* clear channel 4 flags before restart */
  DMA1_CPAR4 = SPI2_DR_ADDR;
  DMA1_CMAR4 = (uint32_t)ring;
  DMA1_CNDTR4 = RING_FRAMES * 2u;
  DMA1_CCR4 = (1u << 10) | (1u << 8) | (1u << 7) | (1u << 5) | 1u;   /* 16-bit, memory steps, circular, on */
  SPI2_I2SPR = (1u << 9) | 3u;              /* master clock out, divider 3: 73.728 MHz / 1536 = 48 kHz */
  SPI2_I2SCFGR = (1u << 11) | (3u << 8);    /* I2S, master receive, Philips, 16 bits */
  SPI2_CR2 = 1u;                            /* RX DMA */
  SPI2_I2SCFGR |= 1u << 10;                 /* go */
  wr_last = 0; wr_total = 0; rd_total = 0;
  uint32_t t0 = now_ms();
  while (frames_written() < 64 && now_ms() - t0 < 50) {}
  i2s_running = frames_written() >= 64;
}

/* reference tables: one 6 kHz cycle over 8 samples, Q14 */
static int16_t tab_c[IF_PERIOD], tab_s[IF_PERIOD];
static void tables(void) {
  for (uint32_t n = 0; n < IF_PERIOD; n++) {
    float a = 2.0f * 3.14159265358979f * (float)IF_HZ * (float)n / (float)FS_HZ;
    tab_c[n] = (int16_t)lrintf(16384.0f * cosf(a));
    tab_s[n] = (int16_t)lrintf(16384.0f * sinf(a));
  }
}

static uint32_t settle_frames;
void rf_set_freq(uint32_t hz) {
  if (hz < 10000u) hz = 10000u;
  if (!i2s_running) i2s_start();
  if (!aic_ok || !si_ok) i2c_init();
  if (!aic_ok) aic_ok = aic_init();
  if (!si_ok && !si_init()) return;
  int changed = si_set(hz);
  /* the codec's filters and the mixers need a moment; more after the PLLs were reset */
  settle_frames = changed ? FS_HZ / 50u : FS_HZ * 3u / 1000u;   /* 20 ms or 3 ms */
}

void rf_measure(rf_meas_t *m, uint32_t nsamp) {
  m->ok = 0; m->lo = 32767; m->hi = -32768;
  m->ref.re = m->ref.im = m->dut.re = m->dut.im = m->aux.re = m->aux.im = 0;
  if (!i2s_running || !si_ok || !aic_ok) return;
  if (nsamp < IF_PERIOD) nsamp = IF_PERIOD;
  nsamp -= nsamp % IF_PERIOD;                       /* whole IF cycles */
  uint32_t start = frames_written() + settle_frames;
  settle_frames = 0;
  int64_t rc = 0, rs = 0, sc = 0, ss = 0;
  uint32_t k = 0, t0 = now_ms();
  int lo = 32767, hi = -32768;
  while (k < nsamp) {
    if (now_ms() - t0 > 200 + nsamp / 40u) { i2s_running = 0; return; }
    uint32_t w = frames_written();
    int32_t ahead = (int32_t)(w - (start + k));      /* frames written but not yet read */
    if (ahead <= 0) {
      continue;
    }
    if (ahead > (int32_t)RING_FRAMES - 32) {          /* fell behind and the ring wrapped: start again */
      rc = rs = sc = ss = 0; lo = 32767; hi = -32768;
      start = w - 64; k = 0;
      continue;
    }
    uint32_t avail = (uint32_t)ahead;
    while (avail-- && k < nsamp) {
      uint32_t idx = (start + k) % RING_FRAMES;
      int32_t r = ring[idx * 2], s = ring[idx * 2 + 1];
      uint32_t t = k % IF_PERIOD;
      rc += r * tab_c[t]; rs += r * tab_s[t];
      sc += s * tab_c[t]; ss += s * tab_s[t];
      if (r < lo) lo = r;
      if (r > hi) hi = r;
      k++;
    }
  }
  float sc_ = 1.0f / (16384.0f * (float)nsamp);
  m->ref.re = (float)rc * sc_; m->ref.im = (float)rs * sc_;
  m->dut.re = (float)sc * sc_; m->dut.im = (float)ss * sc_;
  m->lo = lo; m->hi = hi;
  m->ok = 1;
}

/* edy555's gamma: reflection phasor over reference phasor, phasor = cos sum + j sin sum */
int rf_measure_s11(cf_t *g, uint32_t nsamp) {
  rf_meas_t m;
  rf_measure(&m, nsamp);
  float rr = m.ref.re * m.ref.re + m.ref.im * m.ref.im;
  if (!m.ok || !(rr > 0) || !isfinite(rr)) { g->re = g->im = 0; return 0; }
  g->re = (m.dut.re * m.ref.re + m.dut.im * m.ref.im) / rr;
  g->im = (m.dut.im * m.ref.re - m.dut.re * m.ref.im) / rr;
  return isfinite(g->re) && isfinite(g->im);
}

float rf_level_db(const cf_t *z, uint32_t nsamp) {
  (void)nsamp;
  float a = sqrtf(z->re * z->re + z->im * z->im) * 2.0f / 32768.0f;   /* amplitude over full scale */
  return a > 0 ? -20.0f * log10f(a) : 120.0f;
}

int rf_init(void) {
  tables();
  i2c_init();
  aic_ok = aic_init();
  si_init();
  i2s_start();
  rf_set_freq(14000000u);
  // Report state after the retry in rf_set_freq, not stale initial status.
  int flags = 0;
  if (si_ok) flags |= RF_SI5351_FOUND;
  if (i2s_running) flags |= RF_ADC_RUNNING;
  if (!aic_ok) flags |= RF_CODEC_MISSING;
  return flags;
}

/* Stage B: private strict acquisition. Legacy S11 rf_measure remains unchanged.
 * The route constants match the verified hardware sequence (GPL-3.0-or-later).
 * Thresholds below are provisional diagnostic criteria, NOT metrological limits. */
static int s21_select(unsigned port) {
  static const uint8_t in3[3]={4,0,4}, in1[3]={0x40,0,0x10};
  if (!aic_ok) { s21_port=0; return 0; }
  if (s21_port==port) return 1;
  if (!i2c_write(AIC,0x37,port==2?in1:in3,3)) {
    aic_ok=0; aic_gain=0xFF; s21_port=0; return 0;
  }
  s21_port=(uint8_t)port;
  if (settle_frames<FS_HZ/200u) settle_frames=FS_HZ/200u;
  return 1;
}

/* The DMA cursor is modulo 512 frames. Anchor at acquisition start, then reject
 * polling gaps before a full ring can elapse (10.67 ms). Do not restart from a
 * partial or overwritten ring. No LCD/Flash/UI operation inside this loop. */
static s21_first_trace *s21_trace;
static bool s21_touched;
bool rf_s21_untouched(void) { return !s21_touched; }
static s21_point_result s21_capture(cf_t *out, uint32_t nsamp) {
  s21_point_result result={S21_RF_FAILURE,false};
  if (!i2s_running || !si_ok || !aic_ok || (nsamp!=128 && nsamp!=512)) return result;
  uint32_t count=DMA1_CNDTR4;
  if(count>RING_FRAMES*2u) { i2s_running=0; return result; }
  uint32_t pos=(RING_FRAMES*2u-count)/2u;
  if (pos>=RING_FRAMES) pos=0;
  wr_last=pos; wr_total=pos; rd_total=0;
  uint32_t start=pos+settle_frames; settle_frames=0;
  uint32_t k=0,t0=now_ms(),last=t0;
  int64_t rc=0,rs=0,sc=0,ss=0,rp=0,xp=0;
  bool clip=false;
  while (k<nsamp) {
    uint32_t t=now_ms();
    if (t-last>=8u || t-t0>200u+nsamp/40u || (DMA1_ISR & (1u<<15))) goto dma_fail;
    last=t;
    uint32_t w=frames_written();
    int32_t ahead=(int32_t)(w-(start+k));
    if (ahead<=0) continue;
    if (ahead>(int32_t)RING_FRAMES-32) goto dma_fail;
    uint32_t avail=(uint32_t)ahead;
    while (avail-- && k<nsamp) {
      uint32_t idx=(start+k)%RING_FRAMES;
      int32_t r=ring[2*idx],x=ring[2*idx+1];
      uint32_t phase=k%IF_PERIOD;
      rc+=r*tab_c[phase]; rs+=r*tab_s[phase]; sc+=x*tab_c[phase]; ss+=x*tab_s[phase];
      rp+=(int64_t)r*r; xp+=(int64_t)x*x;
      clip |= r<=-32760 || r>=32760 || x<=-32760 || x>=32760;
      if(s21_trace && k<128u) { s21_trace->samples[2*k]=(int16_t)r; s21_trace->samples[2*k+1]=(int16_t)x; s21_trace->frames=(uint16_t)(k+1); }
      ++k;
    }
    /* Reject if the DMA could overwrite data during this batch. */
    t=now_ms();
    if (t-last>=8u || (DMA1_ISR&(1u<<15))) goto dma_fail;
    uint32_t end=frames_written();
    if ((int32_t)(end-(start+k))>(int32_t)RING_FRAMES-32 || end-w>32u) goto dma_fail;
    last=t;
  }
  {
    float scale=1.0f/(16384.0f*(float)nsamp);
    s21_complex ref={(float)rc*scale,(float)rs*scale}, rx={(float)sc*scale,(float)ss*scale}, ratio;
    float ar=hypotf(ref.re,ref.im)*1.41421356f, ax=hypotf(rx.re,rx.im)*1.41421356f;
    float nr=sqrtf(fmaxf(0,(float)rp/nsamp-ar*ar)), nx=sqrtf(fmaxf(0,(float)xp/nsamp-ax*ax));
    result.weak_rx=!(ax>=4 && ax>=3.16227766f*nx);
    /* REF >= 4 RMS counts and >= sqrt(10) times residual RMS, as in research. */
    float min_ref=fmaxf(4.0f,3.16227766f*nr)/1.41421356f;
    result.status=s21_ratio(rx,ref,true,clip,min_ref,&ratio);
    if (result.status==S21_OK) *out=(cf_t){ratio.re,ratio.im};
    if(s21_trace) { s21_trace->ref=(cf_t){ref.re,ref.im}; s21_trace->rx=(cf_t){rx.re,rx.im}; s21_trace->ref_rms=ar; s21_trace->rx_rms=ax; s21_trace->ref_res=nr; s21_trace->rx_res=nx; s21_trace->clipped=clip; s21_trace->captured=true; }
    return result;
  }
 dma_fail:
  i2s_running=0; return result;
}

s21_point_result rf_s21_point(uint32_t hz,bool both,uint32_t samples,cf_t *s11,cf_t *s21) {
  s21_point_result r={S21_INVALID,false};
  if (!s21 || (both && (!s11 || s11==s21)) || hz<50000u || hz>1500000000u || (samples!=128 && samples!=512)) return r;
  s21_touched=true;
  rf_set_freq(hz); r.status=S21_RF_FAILURE;
  if (!si_ok || !aic_ok || !i2s_running) return r;
  if (both) {
    if (!s21_select(1)) return r;
    r=s21_capture(s11,samples);
    if (r.status!=S21_OK) return r;
  }
  if (!s21_select(2)) return (s21_point_result){S21_RF_FAILURE,false};
  return s21_capture(s21,samples);
}

/* Tested R6a PGA DIRECT sequence for S21-only. For cold combined entry
 * capture S11 first at the target, then run that same safe S21 sequence.
 * This combined first entry is new and requires hardware validation. */
static bool s21_healthy(void){return aic_ok&&si_ok&&i2s_running;}
static bool s21_wait(uint32_t n,bool(*poll)(void)){
 uint32_t start=now_ms(),elapsed;while((elapsed=now_ms()-start)<n){if(poll&&poll())return false;uint32_t left=n-elapsed;delay_ms(left>20u?20u:left);}return !(poll&&poll());
}
static uint8_t s21_target_gain(uint32_t f){
 switch(band_of(f)){case BAND_F0:case BAND_F1:return 0;case BAND_H3:return f<=600000000u?0x28:0x32;case BAND_H5:return 0x46;default:return 0x55;}
}
s21_point_result rf_s21_first(uint32_t hz,bool both,cf_t*s11,cf_t*s21,s21_first_trace*t,bool(*poll)(void)){
 s21_point_result p={S21_RF_FAILURE,false};uint32_t start=now_ms(),stamp=start;
 if(t){*t=(s21_first_trace){.mark_tune=UINT32_MAX,.mark_port=UINT32_MAX,.mark_gain=UINT32_MAX,.mark_capture=UINT32_MAX};t->before_gain=aic_gain;t->before_port=s21_port;}
 if(!s21||hz<50000u||hz>1500000000u||(both&&(!s11||s11==s21))){p.status=S21_INVALID;goto done;}
 if(poll&&poll())goto done;
 s21_touched=true;
 if(!s21_healthy())goto done;
 if(both){
  rf_set_freq(hz);if(!s21_healthy()||!s21_select(1))goto done;
  p=s21_capture(s11,128);if(p.status!=S21_OK)goto done;
  p=(s21_point_result){S21_RF_FAILURE,false};
 }
 start=now_ms();
 if(!aic_set_gain(0)){aic_ok=0;goto done;}
 {uint32_t used=now_ms()-start;if(used>80u||!s21_wait(80u-used,poll))goto done;}
 settle_frames=0;stamp=now_ms();if(t)t->prep_ms=stamp-start;
 s21_defer_gain=true;rf_set_freq(hz);s21_defer_gain=false;
 if(t)t->mark_tune=now_ms()-stamp;
 if(!s21_healthy()||!s21_select(2))goto done;
 if(t)t->mark_port=now_ms()-stamp;
 delay_ms(6);if(!aic_set_gain(s21_target_gain(hz))){aic_ok=0;goto done;}
 if(t)t->mark_gain=now_ms()-stamp;
 {uint32_t used=now_ms()-stamp,wait=used<30u?50u-used:20u;if(!s21_wait(wait,poll))goto done;}
 settle_frames=0;if(t)t->mark_capture=now_ms()-stamp;
 s21_trace=t;p=s21_capture(s21,128);
 done:s21_defer_gain=false;s21_trace=0;
 if(t){t->target_ms=now_ms()-stamp;t->after_gain=aic_gain;t->after_port=s21_port;}
 return p;
}
bool rf_s21_restore(void) {
 /* Avoid resetting AIC while I2S runs. On route failure invalidate cache;
  * legacy recovery remains unchanged, and the sweep is rejected. */
 if(!s21_select(1)){aic_ok=0;s21_port=0;return false;}
 delay_ms(6);return s21_healthy();
}
