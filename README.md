# VNAxis by SP6VWN

Alternative firmware for DeepVNA 101 HW 3.2

**Precision · Reliability · Simplicity**

![Version](https://img.shields.io/badge/Version-V0.1.0--beta.1-blue) ![Status](https://img.shields.io/badge/Status-PUBLIC%20BETA-orange) ![License](https://img.shields.io/badge/License-GPL--3.0--or--later-blue)

[Wersja polska](README_PL.md) | [Website / WWW](https://sp6vwn.pages.dev/en/projects/sp6vwn-vna/)

**Full-range S11 and S21 operation from 50 kHz to 1500 MHz, including S21 above 900 MHz.**

First public beta. Operating range is not an accuracy guarantee; independent metrological qualification and the S21 control check of this release remain unconfirmed.

## Downloads and documentation

- [GitHub Releases](https://github.com/SP6VWN/SP6VWN-DeepVNA-101/releases)
- [Instrukcja PL (PDF)](docs/pl/user-manual.pdf) · [User manual EN (PDF)](docs/en/user-manual.pdf)
- [Instalacja PL](docs/pl/installation.md) · [Installation EN](docs/en/installation.md)
- [Changelog](CHANGELOG.md) · [Known issues](KNOWN_ISSUES.md) · [Test report](TEST_REPORT.md)
- [Issues](https://github.com/SP6VWN/SP6VWN-DeepVNA-101/issues/new/choose)

## Specifications and features

| Parameter | Value |
|---|---|
| Hardware | DeepVNA 101 HW 3.2 |
| Bootloader | 1.1.0 |
| RF | 50 kHz–1500 MHz |
| Sweep | 101 / 201 / 301 |
| S11 / S21 | SWR, Smith, R+jX / LOGMAG, phase |
| UI | EN / PL; DARK / LIGHT / BLUE |

Antenna Check, tuning, cable measurements, Filter Check, Choke Check and ferrite measurements (L, AL, Q). S11 OSL and independent S21 THRU with optional ISOLIN calibration.

## Interface – previews

Rendered previews with simulated data, not physical measurements.

| DARK | LIGHT | BLUE |
|---|---|---|
| ![main-menu dark](screenshots/en/main-menu-dark.png) | ![main-menu light](screenshots/en/main-menu-light.png) | ![main-menu blue](screenshots/en/main-menu-blue.png) |
| ![settings dark](screenshots/en/settings-dark.png) | ![settings light](screenshots/en/settings-light.png) | ![settings blue](screenshots/en/settings-blue.png) |
| ![s21-magnitude dark](screenshots/en/s21-magnitude-dark.png) | ![s21-magnitude light](screenshots/en/s21-magnitude-light.png) | ![s21-magnitude blue](screenshots/en/s21-magnitude-blue.png) |
| ![s21-phase dark](screenshots/en/s21-phase-dark.png) | ![s21-phase light](screenshots/en/s21-phase-light.png) | ![s21-phase blue](screenshots/en/s21-phase-blue.png) |
| ![filter-check dark](screenshots/en/filter-check-dark.png) | ![filter-check light](screenshots/en/filter-check-light.png) | ![filter-check blue](screenshots/en/filter-check-blue.png) |
| ![choke-check dark](screenshots/en/choke-check-dark.png) | ![choke-check light](screenshots/en/choke-check-light.png) | ![choke-check blue](screenshots/en/choke-check-blue.png) |

## Installation and safety

HW 3.2 / BL1.1.0 only. Retain the manufacturer firmware and back up the device drive including CAL. Follow the installation guide. Perform new S11 calibrations and check S21 calibration against the selected grid. Never connect a powered transmitter. Beta software is not intended for critical measurements.

## Source and license

Based on DipStick and NanoVNA-D. SP6VWN modified the upstream firmware in December 2026 (hardware, storage, calibration, S11/S21 and UI). GPL-3.0-or-later; no warranty.

[Build](BUILD.md) · [LICENSE](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [Credits](LICENSES/UPSTREAM-CREDITS.md)

Upstream: https://github.com/HamRadioDude/NanoVNA-DipStick · https://github.com/DiSlord/NanoVNA-D

**73! SP6VWN**
