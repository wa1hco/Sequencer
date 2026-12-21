# Sequencer

A transmit/receive sequencer for ham radio stations: one key input and four sequenced contact-closure outputs, built around an ATtiny1616. Designed by Jeffrey Millar (WA1HCO).

This repository combines the former `Tiny_Sequencer_Hardware` and `Tiny_Sequencer_Software` repositories into one project. Their full git histories are preserved here.

## Layout

- `hardware/`: KiCad 8 schematic, PCB layout, footprints, datasheets and the JLCPCB production files from the December 2024 build. Open the board from `hardware/Sequencer.kicad_pro`. See `hardware/README.md` and `hardware/PREAMP-FAILSAFE.md`.
- `software/`: ATtiny1616 firmware, a PlatformIO project. See `software/README.md` and `software/LoopStateMachine.md`.
- `docs/`: browser setup page (`docs/index.html`) and notes about the combined project.
- `scripts/`: build, flash, and setup-page launchers. See `scripts/README.md`.

## History carried over

- Hardware: `main` of `wa1hco/Tiny_Sequencer_Hardware`, ending with the files used for the JLCPCB Y7 build on Dec 6, 2024. Tag `Released_to_JCLPCB`.
- Software: `main` of `wa1hco/Tiny_Sequencer_Software` (including the July 2025 README updates), merged with the `LoopStateMachine` branch, which holds the newest firmware (Dec 31, 2024), plus the uncommitted edits left in that checkout (Jan 1, 2025). Tag `v0.3`.
- The older software branches `PrecisionTiming` and `SerialMenu_hpp` are kept as branches with the same names.
- The old GitHub repositories `wa1hco/Tiny_Sequencer_Hardware` and `wa1hco/Tiny_Sequencer_Software` are unchanged.

## Build and flash

Use the launchers in `scripts/`. They take no arguments.

- Build: `scripts/build-firmware` or `scripts/build-firmware.bat`
- Flash over UPDI: `scripts/flash-firmware` or `scripts/flash-firmware.bat`
- Upload over USB after Optiboot is installed: `scripts/upload-firmware` or `scripts/upload-firmware.bat`
- Open the setup page: `scripts/open-sequencer-ui` or `scripts/open-sequencer-ui.bat`

The one-time Optiboot and fuse install is in `software/INITIAL-PROGRAMMING.md`.

The setup page also works from GitHub Pages once Pages is enabled for the `docs/` folder. Released firmware is listed in `docs/firmware/manifest.json`. The page can download a release, check its SHA-256, and flash it. Pushing a `v*` tag updates that catalog and publishes a GitHub Release.

## License

GPL-3.0-or-later. See `LICENSE`. The earlier repositories carried Creative Commons BY-SA 4.0 license files, which are kept in `hardware/LICENSE` and `software/LICENSE`.
