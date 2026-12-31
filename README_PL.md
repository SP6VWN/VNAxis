# VNAxis by SP6VWN

Alternatywne oprogramowanie dla DeepVNA 101 HW 3.2

**Precision · Reliability · Simplicity**

![Version](https://img.shields.io/badge/Version-V0.1.0--beta.1-blue) ![Status](https://img.shields.io/badge/Status-PUBLIC%20BETA-orange) ![License](https://img.shields.io/badge/License-GPL--3.0--or--later-blue)

[English](README.md) | [Website / WWW](https://sp6vwn.pages.dev/projects/sp6vwn-vna/)

**S11 i S21 w pełnym zakresie 50 kHz–1500 MHz, w tym S21 powyżej 900 MHz.**

Pierwsza publiczna beta. Zakres pracy nie jest gwarancją dokładności; niezależna kwalifikacja metrologiczna i kontrolny pomiar S21 tej wersji pozostają niepotwierdzone.

## Pobieranie i dokumentacja

- [GitHub Releases](https://github.com/SP6VWN/SP6VWN-DeepVNA-101/releases)
- [Instrukcja PL (PDF)](docs/pl/user-manual.pdf) · [User manual EN (PDF)](docs/en/user-manual.pdf)
- [Instalacja PL](docs/pl/installation.md) · [Installation EN](docs/en/installation.md)
- [Changelog](CHANGELOG.md) · [Known issues](KNOWN_ISSUES.md) · [Test report](TEST_REPORT.md)
- [Issues](https://github.com/SP6VWN/SP6VWN-DeepVNA-101/issues/new/choose)

## Parametry i funkcje

| Parametr | Wartość |
|---|---|
| Hardware | DeepVNA 101 HW 3.2 |
| Bootloader | 1.1.0 |
| RF | 50 kHz–1500 MHz |
| Sweep | 101 / 201 / 301 |
| S11 / S21 | SWR, Smith, R+jX / LOGMAG, phase |
| UI | EN / PL; DARK / LIGHT / BLUE |

Test anteny, strojenie, pomiary kabla, Filter Check, Choke Check i pomiary rdzeni ferrytowych (L, AL, Q). Kalibracja S11 OSL i niezależna S21 THRU z opcjonalną ISOLIN.

## Interfejs – wizualizacje

Wizualizacje z symulowanymi danymi, nie pomiary fizyczne.

| DARK | LIGHT | BLUE |
|---|---|---|
| ![main-menu dark](screenshots/pl/main-menu-dark.png) | ![main-menu light](screenshots/pl/main-menu-light.png) | ![main-menu blue](screenshots/pl/main-menu-blue.png) |
| ![settings dark](screenshots/pl/settings-dark.png) | ![settings light](screenshots/pl/settings-light.png) | ![settings blue](screenshots/pl/settings-blue.png) |
| ![s21-magnitude dark](screenshots/pl/s21-magnitude-dark.png) | ![s21-magnitude light](screenshots/pl/s21-magnitude-light.png) | ![s21-magnitude blue](screenshots/pl/s21-magnitude-blue.png) |
| ![s21-phase dark](screenshots/pl/s21-phase-dark.png) | ![s21-phase light](screenshots/pl/s21-phase-light.png) | ![s21-phase blue](screenshots/pl/s21-phase-blue.png) |
| ![filter-check dark](screenshots/pl/filter-check-dark.png) | ![filter-check light](screenshots/pl/filter-check-light.png) | ![filter-check blue](screenshots/pl/filter-check-blue.png) |
| ![choke-check dark](screenshots/pl/choke-check-dark.png) | ![choke-check light](screenshots/pl/choke-check-light.png) | ![choke-check blue](screenshots/pl/choke-check-blue.png) |

## Instalacja i bezpieczeństwo

Tylko HW 3.2 / BL1.1.0. Przed aktualizacją zachowaj fabryczny firmware i kopię dysku urządzenia wraz z CAL. Postępuj zgodnie z instrukcją instalacji. Wykonaj nowe kalibracje S11; sprawdź zgodność kalibracji S21 z siatką pomiarową. Nie podłączaj aktywnego nadajnika. Beta nie jest przeznaczona do pomiarów krytycznych.

## Kod źródłowy i licencja

Projekt bazuje na DipStick i NanoVNA-D. SP6VWN zmodyfikował kod w grudniu 2026 r. (obsługa sprzętu, pamięci, kalibracji, S11/S21 i interfejsu). GPL-3.0-or-later, bez gwarancji.

[Build](BUILD.md) · [LICENSE](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [Credits](LICENSES/UPSTREAM-CREDITS.md)

Upstream: https://github.com/HamRadioDude/NanoVNA-DipStick · https://github.com/DiSlord/NanoVNA-D

**73! SP6VWN**
