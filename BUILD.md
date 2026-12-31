# Build

Requirements: GNU Make, shell utilities, and Arm GNU Toolchain 13.3.Rel1 (`arm-none-eabi-gcc` 13.3.1, bare-metal target, with newlib-nano). The toolchain is not bundled.

From the source root, with the toolchain `bin` directory on `PATH`:

```sh
make -C NANOVNA_F_V2 clean
make -C NANOVNA_F_V2
```

The firmware is `NANOVNA_F_V2/build/VNAxis-<version>-DeepVNA101.bin`.

Maximum permitted image: 266240 bytes. Do not increase the distribution limit without verifying the hardware updater.

Reference build SHA-256 (V0.1.0-beta.1, 240568 bytes):

```
da6b46a037d5ea55a6f337611f96444badfc5133b4fc1c9fff24350bbb50d95a
```

## Optional asset generation

The checked-in C tables are sufficient for building. No external fonts or Python packages are needed for the firmware build.

Regenerate the compact bitmap header from the editable raster tables (host Python 3 and GCC):

```sh
python3 tools/optimize_fonts.py
python3 tools/optimize_fonts.py --output /tmp/dt_fonts_deepvna_compact.h
```

After editing raster data, use the generator's `--repack` mode to produce a matching header and encoding recipe. Review changes before replacing the checked-in files.

Regenerate the numeric subset:

```sh
cc -O2 -DDT_DEEPVNA -I vna_modules -I NANOVNA_F_V2 \
  tools/gen_fe55.c NANOVNA_F_V2/dt_fonts_x15.c -o /tmp/gen_fe55
/tmp/gen_fe55 > /tmp/dt_fe55_digits.h
```

Regenerate both About QR codes with `python3 tools/dtqr_project.py` (Python `qrcode`). Original font rasterization and alternate QR utilities are also included; see their source for inputs. The exact historical external TTF revisions are not established. The editable C rasters are the reference for this release.
