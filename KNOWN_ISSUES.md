# KNOWN ISSUES AND LIMITATIONS

| Area | Limitation and guidance |
|---|---|
| Compatibility | Target: DeepVNA 101 HW 3.2 / BL1.1.0 only; other revisions are not qualified. |
| Metrology | Full independent S11/S21 accuracy qualification across the range is incomplete. No unsupported accuracy, dynamic-range or uncertainty claims are made. |
| S11 | New profiles require fresh OSL. Multi-profile correction is available only in Filter Check. Other modules need one profile covering the measurement. |
| Profile boundaries | Independent calibrations may differ at their boundaries; no artificial smoothing is applied. Check standards on both sides. |
| S21 | THRU must exactly match range and points. Check status after changing the grid; use caution at high attenuation. |
| Filter | Classification depends on the range and samples; ambiguous responses produce no edges. Interval parameters depend on marker settings. |
| Choke | 50 Ω series model, not direct common-mode suppression measurement. Sample minima may miss narrow minima between points. |
| Ferrite | L, AL and Q depend on frequency, winding and measurement conditions. Work below self-resonance. |
| Storage | CAL backups and safe drive ejection are recommended. Saved comparison curves have fewer points than live measurements. |
| Update | Keep original firmware; do not update with unresolved save errors. Do not modify the bootloader. |
| Diagnostics | Battery and PC0 voltages are estimates using a nominal 3.3 V reference; VDDA and VREFINT are unavailable. Voltage accuracy and stability require independent measurement. |

Beta software may contain unknown defects. Report issues using the template. Absence from this list does not guarantee measurement correctness.
