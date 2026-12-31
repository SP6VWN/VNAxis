# User manual

VNAxis by SP6VWN is independent firmware for the DeepVNA 101 analyzer. This manual covers V0.1.0-beta.1 (PUBLIC BETA) for HW 3.2 and bootloader BL1.1.0. It is not a manufacturer manual. The firmware frequency range is 50 kHz–1500 MHz; this is not a guarantee of accuracy throughout that range.

## 01 / Installation and safety

**Before updating:** confirm the hardware and bootloader versions. Do not use an image intended for another model. Back up the entire device drive, including CAL, and retain the correct original manufacturer firmware package. Ensure a stable power supply and a data-capable USB cable. Compare the downloaded BIN's SHA-256 with the published checksum.

1. Switch the analyzer off and connect USB.
2. Hold the rotary knob pressed while switching on to enter the updater.
3. Copy the correct BIN to the updater drive as `update.bin`.
4. Safely eject the drive and restart as required by the updater. Do not interrupt power during programming.
5. Open ABOUT in Settings and check the version. Perform the new S11 calibrations and check S21 calibration against the selected grid.

**Returning to stock firmware:** use the original package for your particular device and follow the manufacturer's instructions. Do not format the drive or attempt to overwrite the bootloader. If the updater does not appear or the update does not proceed normally, stop further experiments and use the manufacturer's recovery procedure. A CAL backup is not a firmware backup.

**Port protection:** connect only a device under test (DUT) without external voltage or RF power. Disconnect transmitters, discharge components and never measure a transmitting antenna. Check the hardware documentation for permissible input levels; this manual does not specify those limits.

## 02 / Controls and settings

Turn the rotary knob to highlight a row or button. Press briefly to activate; hold to go back. Press an adjustable field, turn to edit, then press again. The touchscreen also operates the controls. Tap a title with ? or select help to open contextual guidance.

| Setting | Meaning |
|---|---|
| Theme, brightness | Display appearance and readability |
| Screen, jog direction | Orientation and rotary navigation direction |
| Touch calibration | Use a stylus or fingernail on the crosses |
| Reference 50/75 Ω | SWR and Smith reference; calibrate with a 50 Ω LOAD |
| ITU region | Regional band edges and targets |
| Language | English or Polish |
| Sweep points | 101, 201 or 301; S11 OSL grid remains 201 |
| Trace width | 1 or 2 physical pixels |
| About | Firmware version and project information |

![Settings screen](../assets/settings.png)

## 03 / S11 reflection calibration (OSL)

Calibration corrects part of the systematic reflection measurement error. Establish the reference plane: if a cable or adapter is used, attach the standards at its far end where the DUT will be connected. Do not change that connection after calibration.

| Profile | Range | Step (201 points) |
|---|---|---:|
| LW low band | 50 kHz–1.5 MHz | 7.25 kHz |
| HF | 1.5–30 MHz | 142.5 kHz |
| VHF | 30–300 MHz | 1.35 MHz |
| UHF 300–600 | 300–600 MHz | 1.5 MHz |
| UHF 600–1000 | 600–1000 MHz | 2 MHz |
| 1–1.5 GHz | 1000–1500 MHz | 2.5 MHz |

1. Open CALIBRATE, select a profile and press START.
2. Attach the standard indicated on the display (OPEN, SHORT or 50 Ω LOAD). Press MEASURE after each connection; wait for completion and follow the prompt for the next standard.
3. If a warning appears, check the standard and connection and repeat the step. Do not accept an invalid calibration merely to complete the process.
4. Confirm the save and the range. Repeat for the other profiles. This band only provides an additional calibration for the current band; it may replace the previous individual-band profile.

![S11 calibration profiles](../assets/cal-s11.png)

After calibration, check LOAD (SWR near 1), OPEN and SHORT (large reflection). Results need not be ideal. Changes to cables, adapters or the reference plane require recalibration. Files in `CAL/S11/` use a new naming format; old development-version profiles are ignored. Deletion is unnecessary.

## 04 / S21 transmission calibration

S21 measures transmission from PORT 1 to PORT 2. Its correction is independent of S11 and requires an exact match of range and point count. Select the points in SETTINGS and the RANGE in S21 calibration before starting.

1. Press START. Connect PORT 1 to PORT 2 through the calibration path (THRU), without the DUT. Measurements will be referenced to that connection.
2. Press MEASURE. Keep the cables stationary during the sweep.
3. Optionally perform ISOLIN: disconnect THRU and attach separate 50 Ω loads to both ports at the appropriate reference planes. Measure isolation or select SKIP.
4. Save the calibration. Use VERIFY with the same THRU connection; expect values near 0 dB and 0° within instrument uncertainty.

![S21 calibration menu](../assets/cal-s21.png)

After changing range or point count, check the status again. Saving may replace the previous grid for that range. `CAL/S21/` files are independent of S11. Missing ISOLIN does not mean THRU is missing, but may limit confidence in high-attenuation measurements. A THRU verification is not independent accuracy certification.

## 05 / Antennas, SWR and tuning

**Antenna Check:** connect the antenna to PORT 1. Choose a group, band and operating mode; set the target frequency. The large value is SWR at the target, while BEST SWR is the measured sweep minimum. If the minimum lies below the target, a typical resonant antenna may need shortening; above it, lengthening. Do not apply this rule blindly to multiresonant antennas or matching networks. Save complete measurements for comparison.

**Multi-band Scan:** select a group and start scanning. The table shows the minimum SWR and corresponding frequency for each band. Select a row to open Antenna Check.

**SWR:** the graph shows matching versus frequency. Move the marker by touch or the rotary knob. SWR = (1 + |Γ|)/(1 − |Γ|) for |Γ| < 1. Total reflection gives ∞. Invalid data do not establish good matching. SWR = 1.5 does not establish antenna radiation efficiency.

**Tune Mode:** select one frequency and the step. Watch live SWR while adjusting a matching network. The white mark indicates the best observed SWR. Never apply transmitter power to the VNA.

![SWR plot](../assets/swr.png)

## 06 / Smith, R + jX and cable measurements

**Smith:** the reflection coefficient chart. The center represents matching to the selected reference impedance. The upper half is inductive and the lower half capacitive. The green circle indicates SWR 2:1. The marker reads a measurement sample.

**R + jX:** impedance Z = R + jX. R is the real part and X the imaginary part. X > 0 is inductive; X < 0 is capacitive. X near zero alone does not establish resonance. Select an appropriate band and calibration.

![Smith chart](../assets/smith.png)

**Cable Check:** connect the disconnected cable to PORT 1 and leave its far end open. Select the cable type (COAX) or a custom velocity factor (VF), then measure. Length depends on the correct VF. If the far end behaves like a short, the reading may indicate the distance to the short. The loss table is a one-way attenuation estimate, not a direct S21 measurement.

**Coax Test:** measure the same cable with open and shorted far ends as prompted. Z0 is derived from √(Zopen·Zshort). With a known physical length, VF can be estimated. Use an appropriate S11 profile, particularly for short cables. Do not test a cable connected to active equipment.

## 07 / Loss / Gain

Connect the DUT between PORT 1 and PORT 2 after performing THRU calibration on the same range and grid. Select RANGE, MEASURE and VIEW. LOGMAG is 20·log10|S21| in dB: negative values indicate transmission loss and positive values gain relative to THRU. This is not an output power measurement.

S21 phase is expressed in degrees within ±180°. Dashed vertical lines mark phase wrapping between the boundaries, not a physical discontinuity. For a path with constant delay τ, unwrapped phase is −360°·f·τ.

![S21 phase](../assets/phase.png)

SCALE changes only the display. AUTO fits the range; manual scaling may hide part of a trace. Markers still report the sample values. Select M1–M6, move the marker, use MIN/MAX to find an extremum and DELTA to compare with a reference marker. RAW indicates no matching calibration; do not use it to qualify demanding attenuation measurements.

## 08 / Filter Check

Connect a filter between the ports; perform THRU and independent OSL at the filter input. VIEW cycles S11/S21 LOGMAG, S21 phase, S21 LOGMAG, S11 LOGMAG and RESULTS. The software classifies the measured response as LPF, HPF, BPF or BSF. Select AUTO or a manual type. Ambiguous responses produce no reliable edges in either mode.

| Parameter | Meaning |
|---|---|
| fMAX / S21 MAX | Frequency of the highest transmission sample and its level |
| fL / fH | Edges at the S21 peak minus 3 dB (interpolated) |
| fC / BW | Arithmetic mean of edges / their difference when two exist |
| M1–M2 | User-defined passband: IL, ripple, RL |
| M3–M4 | User-defined stopband: minimum/maximum attenuation |
| EDGES | Assigns M5/M6 to nearest measured edge samples |

Set M1/M2 and M3/M4 in increasing frequency order. IL = −S21[dB]; ripple is the difference between maximum and minimum transmission in the interval. Return Loss RL = −20·log10|Γ|; a larger value indicates less reflection. EDGES is disabled without identified edges. Classification needs adequate sample count and contrast; it does not identify the physical filter design.

![Partial S11 calibration](../assets/filter-partial.png)

In Filter Check, S11 can use multiple profiles. Solid traces denote CAL and dashed traces RAW; an asterisk identifies an uncorrected S11 marker. PART CAL denotes partial sample coverage. RL needs a fully calibrated M1–M2 interval. S11 and S21 have independent statuses: check both. Other S11 modules use a single profile.

## 09 / Choke Check

Use a 50 Ω series fixture. Calibrate THRU with the fixture shorted through at the DUT terminals, then insert the choke into the signal path. Keep connections short. Do not substitute a shunt connection for the series fixture.

`PORT 1 — [ choke in series ] — PORT 2`

From complex S21 the firmware estimates Z = 100·(1/S21 − 1) Ω for a 50 Ω reference. |Z| is magnitude, R the resistive component and X the reactive component. VIEW cycles LOGMAG, phase, |Z|, R, X and band results. Select a scale, marker and frequencies of interest.

![Choke band table](../assets/choke-bands.png)

The table shows sample minima for |Z| and R in fully covered bands (at least three samples). The minima may occur at different frequencies. Very small transmission, negative R or invalid data prevent estimates; the numerical limit is not a claim about instrument dynamic range. Fixture parasitic capacitance and inductance affect the result. This is not a direct measurement of common-mode suppression in an actual antenna installation.

## 10 / Ferrite Test

Wind a known number of turns N on the core. Connect the winding to PORT 1 with short leads and calibrate OSL at its terminals. Set frequency, step and turns, then press MEASURE.

![Ferrite Test: AL and L](../assets/ferrite.png)

| Parameter | Meaning |
|---|---|
| L = X/(2πf) | Series inductance at frequency f |
| AL = L/N² | Inductance factor (e.g. nH/N²) |
| R, X, \|Z\| | Components and magnitude of measured impedance |
| Q = X/R | Series-model quality factor when valid |

Example: 10 turns and L = 12.5 µH give AL = 125 nH/N². Compare against manufacturer data at matching frequency, turns and measurement conditions. Work below the winding's self-resonance; do not derive inductance from incidental residual reactance of a load. More turns can yield measurable impedance but also change self-resonance and parasitics. Missing results do not imply zero inductance. AL and L use a fixed numeral size and automatic units.

## 11 / Saved results, personalization and troubleshooting

SAVE in Antenna Check stores the last complete result. Open Saved Results, select a reference measurement and perform a new sweep. Saved curves have fewer samples than the live sweep. A plain-text `callsign.txt` in the root of the device drive can display a short callsign in the main menu. Always eject the drive safely and retain CAL backups.

| Symptom | Check |
|---|---|
| RAW S11 | Correct profile, new calibration, frequency coverage; outside Filter Check one matching profile is required |
| RAW S21 | Exact range and points, saved THRU, CAL/S21 files |
| PART CAL | Some samples lack correction; perform missing OSL profiles |
| THRU phase differs from 0° | Use the same connection and VERIFY; additional cable changes phase |
| No filter edges | Change range or sample density; check calibration and response |
| No AL or Q | OSL, frequency, turns, inductive behavior and measurable Z |
| Disk/save error | Do not update with unresolved save errors; retain backups and check messages |

**Reporting issues:** include firmware version, HW and BL, module, range, points, both calibration statuses, connected DUT, steps to reproduce, expected and actual behavior. Attach a photograph if useful. Do not submit private CAL files unnecessarily.

Metrological accuracy has not been fully qualified. For measurements requiring traceability, use independently verified instruments and standards. GPL-3.0-or-later firmware, without warranty; project: https://sp6vwn.pages.dev; GitHub: https://github.com/SP6VWN/SP6VWN-DeepVNA-101.

## 12 / ABOUT — identification and diagnostics

Open ABOUT in Settings. It shows VNAxis, the SP6VWN callsign, firmware version, upstream credits, license and diagnostic information. The two QR codes lead to the project website and GitHub repository.

![ABOUT — VNAxis](../assets/about-en.png)

| Field | Meaning |
|---|---|
| HW / BL target | 3.2 / 1.1.0 — declared release compatibility, not automatic hardware detection. |
| LCD | Three display identification bytes read during initialization, in hexadecimal. |
| Battery | Estimated cell voltage and approximate charge percentage. |
| BAT RAW / PC0 | Mean of 16 readings from 12-bit ADC2 (0–4095) and estimated PC0 voltage. |
| VDDA / VREFINT | Unavailable in this release; `-- / --` does not mean 0 V. |

PC0 is calculated using an assumed 3.3 V ADC reference (3300 × RAW / 4095); cell voltage uses an estimated divider factor of 11.1. `~` denotes an estimate, not a calibrated voltage measurement. Percentage is approximate, based on the existing 3.2–4.1 V range, not measured capacity. The display refreshes when the sample changes, with readings approximately two seconds apart. Failed conversions are shown as `--`.

**Reporting a problem:** include the firmware version, LCD ID, independently checked HW/BL and the circumstances. Do not treat battery data as a laboratory voltage measurement.
