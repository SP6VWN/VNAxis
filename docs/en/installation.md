# Installation and safety

**Before updating:** confirm the hardware and bootloader versions. Do not use an image intended for another model. Back up the entire device drive, including CAL, and retain the correct original manufacturer firmware package. Ensure a stable power supply and a data-capable USB cable. Compare the downloaded BIN's SHA-256 with the published checksum.

1. Switch the analyzer off and connect USB.
2. Hold the rotary knob pressed while switching on to enter the updater.
3. Copy the correct BIN to the updater drive as `update.bin`.
4. Safely eject the drive and restart as required by the updater. Do not interrupt power during programming.
5. Open ABOUT in Settings and check the version. Perform the new S11 calibrations and check S21 calibration against the selected grid.

**Returning to stock firmware:** use the original package for your particular device and follow the manufacturer's instructions. Do not format the drive or attempt to overwrite the bootloader. If the updater does not appear or the update does not proceed normally, stop further experiments and use the manufacturer's recovery procedure. A CAL backup is not a firmware backup.

**Port protection:** connect only a device under test (DUT) without external voltage or RF power. Disconnect transmitters, discharge components and never measure a transmitting antenna. Check the hardware documentation for permissible input levels; this manual does not specify those limits.

