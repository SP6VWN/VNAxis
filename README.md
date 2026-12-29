
# SP6VWN VNA

### Alternative firmware for DeepVNA 101 HW 3.2

**Developed by SP6VWN · Poland**

![Hardware](https://img.shields.io/badge/Hardware-DeepVNA%20101%20HW%203.2-blue)
![Frequency](https://img.shields.io/badge/Frequency-50%20kHz–1500%20MHz-blue)
![License](https://img.shields.io/badge/License-GPL%20v3-blue)
![Status](https://img.shields.io/badge/Status-BETA%20in%20preparation-orange)

[Wersja polska](README_PL.md) | [Official website](https://sp6vwn.pages.dev/)

---

## About the project

SP6VWN VNA is an independent alternative firmware project for the DeepVNA 101 HW 3.2 vector network analyzer.

The project focuses on extending the measurement capabilities of the instrument while improving usability, measurement reliability and everyday operation in amateur radio and RF electronics workshops.

Based on the open-source NanoVNA-DipStick project, SP6VWN VNA combines conventional vector network analysis with dedicated measurement tools, an enhanced user interface and improved calibration management.

## Technical specifications


## User interface – development preview

Screens rendered by the firmware UI test harness using simulated measurement data, not physical measurements.

| DARK | LIGHT | BLUE |
|---|---|---|
| ![Main menu – DARK](screenshots/en/main-menu-dark.png) | ![Main menu – LIGHT](screenshots/en/main-menu-light.png) | ![Main menu – BLUE](screenshots/en/main-menu-blue.png) |
| Main menu | Main menu | Main menu |
| ![Settings – DARK](screenshots/en/settings-dark.png) | ![Settings – LIGHT](screenshots/en/settings-light.png) | ![Settings – BLUE](screenshots/en/settings-blue.png) |
| Settings | Settings | Settings |
| ![S21 magnitude – DARK](screenshots/en/s21-magnitude-dark.png) | ![S21 magnitude – LIGHT](screenshots/en/s21-magnitude-light.png) | ![S21 magnitude – BLUE](screenshots/en/s21-magnitude-blue.png) |
| S21 magnitude | S21 magnitude | S21 magnitude |
| ![S21 phase – DARK](screenshots/en/s21-phase-dark.png) | ![S21 phase – LIGHT](screenshots/en/s21-phase-light.png) | ![S21 phase – BLUE](screenshots/en/s21-phase-blue.png) |
| S21 phase | S21 phase | S21 phase |
| ![Filter Check – DARK](screenshots/en/filter-check-dark.png) | ![Filter Check – LIGHT](screenshots/en/filter-check-light.png) | ![Filter Check – BLUE](screenshots/en/filter-check-blue.png) |
| Filter Check (S11 + S21) | Filter Check (S11 + S21) | Filter Check (S11 + S21) |
| ![Choke Check – DARK](screenshots/en/choke-check-dark.png) | ![Choke Check – LIGHT](screenshots/en/choke-check-light.png) | ![Choke Check – BLUE](screenshots/en/choke-check-blue.png) |
| Choke Check | Choke Check | Choke Check |


| Parameter | Upcoming BETA |
|---|---|
| Supported hardware | DeepVNA 101 HW 3.2 |
| Bootloader | 1.1.0 |
| Frequency range | 50 kHz – 1500 MHz |
| Measurement points | Up to 301 |
| Reflection measurements | S11 |
| Transmission measurements | S21 |
| Combined measurement mode | S11 + S21 |
| Display | 4.3-inch touchscreen |
| Controls | Touchscreen and rotary encoder |
| Languages | English and Polish |
| Color themes | DARK, LIGHT and BLUE |

## Measurement capabilities

### Reflection measurements — S11

- Antenna analysis and tuning
- Standing wave ratio (SWR)
- Return loss
- Complex impedance
- Resistance and reactance
- Smith chart
- Resonance analysis

### Transmission measurements — S21

- Transmission magnitude
- Transmission phase
- Insertion loss
- Frequency response of RF circuits
- Filter and attenuator characterization

### Combined measurements — S11 + S21

Combined reflection and transmission measurements provide a more comprehensive view of the RF device under test, including input matching and transmission characteristics.

### Advanced measurement tools

Dedicated measurement functions are being developed and refined for practical RF applications, including:

- Antenna testing
- Antenna tuning
- Coaxial cable characterization
- Cable testing
- Ferrite core AL measurements
- Transmission-based RF measurements

The advanced measurement tools are designed to simplify common laboratory and amateur radio measurements without requiring extensive manual calculations.

## User interface

The firmware offers three selectable color themes:

- **DARK** — dark interface for low-light environments.
- **LIGHT** — bright interface for well-lit environments.
- **BLUE** — blue-based interface for everyday operation.

Both English and Polish user interfaces are supported.

## Calibration

The upcoming BETA includes improved calibration management for reflection, transmission and combined measurement modes.

Particular attention is given to measurement repeatability, calibration validity and reliable operation across the supported frequency range.

## Development priorities

- Measurement accuracy and repeatability
- Reliable calibration
- Efficient use of hardware resources
- Fast and responsive operation
- Clear and intuitive user interface
- Practical advanced measurement functions
- Compatibility with DeepVNA 101 HW 3.2

## Firmware releases

The first public BETA release is currently under preparation.

The upcoming release will introduce S21 transmission measurements, combined S11+S21 operation and an increased number of measurement points from 201 to 301.

Firmware binaries, corresponding source code, release notes and installation instructions will be provided through GitHub Releases.

An earlier experimental firmware version is available on the official SP6VWN website.

## Hardware compatibility

This firmware is being developed specifically for:

- **DeepVNA 101**
- **Hardware revision 3.2**
- **Bootloader version 1.1.0**

Compatibility with other hardware revisions or NanoVNA models has not been established.

## Installation and safety

Before installing alternative firmware:

- Verify your hardware revision and bootloader version.
- Obtain the original manufacturer firmware.
- Back up accessible user data and calibration files.
- Read the installation instructions for the selected release.
- Perform a new calibration after updating when required.

Experimental firmware may contain errors and should not be used for critical or safety-related measurements.

## Feedback and contributions

Feedback from amateur radio operators, RF engineers and DeepVNA users is welcome.

Once public testing begins, GitHub Issues will be used for:

- Bug reports
- Measurement results
- Hardware compatibility reports
- Feature suggestions
- Technical feedback

## Acknowledgements

SP6VWN VNA builds upon the work of the NanoVNA and NanoVNA-DipStick open-source communities.

Special thanks to the original developers and contributors whose work has made further development possible.

Upstream project:
https://github.com/HamRadioDude/NanoVNA-DipStick

## License

This project is developed under the GNU General Public License, version 3.

Original copyright notices, author acknowledgements and applicable license terms will be preserved in the distributed source code.

## Official website

**SP6VWN – Ham Radio Projects**


[Wersja polska](README_PL.md) | [Official website](https://sp6vwn.pages.dev/)

Visit the website for project information, firmware updates, screenshots and other amateur radio projects.

---

**73! SP6VWN**

Amateur Radio · RF Electronics · Hardware & Firmware Development
