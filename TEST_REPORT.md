# TEST REPORT

**Scope:** first public beta; evidence as of 30 December 2026. Results cover the functional baseline and additional tests of V0.1.0-beta.1.

| Area | Result / evidence type |
|---|---|
| Build | Reproducible BIN from the cleaned source package; byte comparison passed. |
| S11 / OSL | Model tests of mathematics, coverage, interpolation and markers passed. |
| S21 | Model tests of correction, phase and display passed. |
| Filter, choke, ferrite, tuning | Model tests of algorithms and UI passed. |
| Storage | CRC, A/B writes, simulated interrupted writes and data-region protection tests passed. |
| Interface | Selected EN/PL, theme, touch and chart configurations passed simulation tests. |
| Hardware | On the development HW 3.2 / BL1.1.0 unit, the new S11 calibration system was reported to work without observed anomalies. |

Full metrological qualification and complete regression of every historical test group have not been performed. Uncertainty at profile boundaries, S21 dynamic range and other hardware revisions remain unverified. Simulation is not physical measurement.

**V0.1.0-beta.1:** rebuild, diagnostic model and refresh tests, EN/PL renders in three themes, QR decoding, repeated S11 and calibration-storage tests — passed. Voltages in illustrations are synthetic. 

## Physical device checks — V0.1.0-beta.1

The development-unit owner reported the following results on 30 December 2026:

| Check | Result |
|---|---|
| Startup screen | PASS |
| ABOUT EN/PL | PASS |
| All three themes | PASS |
| Project website QR | PASS |
| GitHub QR | PASS |
| Existing settings and calibration retained | PASS |
| Battery voltage accuracy and stability | Unconfirmed |
| S11 control measurement | PASS — qualitative owner assessment |
| S21 control measurement | Unconfirmed — precise verification unavailable |

QR scanning confirms readability, not public repository availability. Unconfirmed checks are not failures. Voltage accuracy requires independent measurement.

The S11 result is qualitative; quantitative accuracy across the full range has not been established.
