# Third-party notices

| Component | Origin and license |
|---|---|
| DipStick | HamRadioDude / Dude Tested and contributors; GPL-3.0-or-later. https://github.com/HamRadioDude/NanoVNA-DipStick |
| NanoVNA-D | DiSlord and contributors; GPL-3.0-or-later. https://github.com/DiSlord/NanoVNA-D |
| Original NanoVNA | edy555; upstream source attribution retained. https://github.com/ttrftech/NanoVNA |
| DeepVNA port | DipStick contributors, including inksmudge16; published NanoVNA-F work (BH5HNU/flyoob), GPL. https://github.com/flyoob/NanoVNA-F |
| Band presets | NanoAnalyzer by pcpackrat (inspiration). https://github.com/pcpackrat/NanoAnalyzer |
| FatFs R0.14b | Copyright (C) 2021, ChaN. Retained FatFs terms in `FatFs/ff.c` and `FatFs/ff.h`; disk interface notice in `FatFs/diskio.h`. |
| Embedded bitmap glyphs | Atkinson Hyperlegible (Braille Institute of America, Inc., SIL OFL 1.1) and DejaVu Sans (Bitstream Vera / DejaVu terms); see `LICENSES/FONTS-LICENSE.md`. |
| Compiler runtime | Arm GNU Toolchain 13.3.Rel1: libgcc (GCC Runtime Library Exception), newlib/libgloss (libc_nano, libm and libnosys). See `LICENSES/ARM-GNU-TOOLCHAIN-13.3.Rel1-NOTICES.txt`. |

Additional upstream attribution is retained in `LICENSES/UPSTREAM-CREDITS.md` and the source headers. The firmware does not include ChibiOS, mculib, a manufacturer firmware image or a bootloader image. Standard compiler tools are obtained separately.

## VNAxis modifications

SP6VWN adapted the inherited firmware for VNAxis V0.1.0-beta.1. Modification reference date: 2026-12-27 (project milestone, not the last edit date of every file). This notice was added on 2026-12-31. See CHANGELOG.md for the release changes. Existing upstream authorship and license terms are retained. The verified upstream comparison reference is NanoVNA-DipStick commit `27a6f7aec06d8919eec78df01cca0d9134811245`. This is not a claim that it was the sole historical ancestor. See `UPSTREAM_COMPARISON.md`.
