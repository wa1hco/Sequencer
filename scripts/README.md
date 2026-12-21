# Sequencer launchers

These files are meant to be run with a double-click or by name. They take no arguments.

## Build the firmware

- Linux or macOS: `scripts/build-firmware`
- Windows: `scripts/build-firmware.bat`

## Flash the firmware over UPDI

Keep the J2 jumper in the program position, then:

- Linux or macOS: `scripts/flash-firmware`
- Windows: `scripts/flash-firmware.bat`

This uses the existing SerialUPDI / `pymcuprog` upload.

## Upload the firmware over USB

After Optiboot has been installed once (see `software/INITIAL-PROGRAMMING.md`), leave J2 on Comms, then:

- Linux or macOS: `scripts/upload-firmware`
- Windows: `scripts/upload-firmware.bat`

## Open the setup page

- Linux or macOS: `scripts/open-sequencer-ui`
- Windows: `scripts/open-sequencer-ui.bat`

Use Chrome or Edge. The page talks to the board over USB serial.
