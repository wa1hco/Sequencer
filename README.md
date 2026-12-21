# Sequencer

A transmit/receive sequencer for ham radio stations: one key input and four sequenced contact-closure outputs, built around an ATtiny1616. Designed by Jeffrey Millar (WA1HCO).

This repository combines the former `Tiny_Sequencer_Hardware` and `Tiny_Sequencer_Software` repositories into one project. Their full git histories are preserved here.

## Layout

- `hardware/`: KiCad 8 schematic, PCB layout, footprints, datasheets and the JLCPCB production files from the December 2024 build. Open the board from `hardware/Sequencer.kicad_pro`. See `hardware/README.md`.
- `software/`: ATtiny1616 firmware, a PlatformIO project built with VS Code. See `software/README.md`, `software/LoopStateMachine.md` and `software/Sequencer Datasheet.odt`.
- `docs/`: notes about the combined project.

## History carried over

- Hardware: `main` of `wa1hco/Tiny_Sequencer_Hardware`, ending with the files used for the JLCPCB Y7 build on Dec 6, 2024. Tag `Released_to_JCLPCB`.
- Software: `main` of `wa1hco/Tiny_Sequencer_Software` (including the July 2025 README updates), merged with the `LoopStateMachine` branch, which holds the newest firmware (Dec 31, 2024), plus the uncommitted edits left in that checkout (Jan 1, 2025). Tag `v0.3`.
- The older software branches `PrecisionTiming` and `SerialMenu_hpp` are kept as branches with the same names.
- The old GitHub repositories `wa1hco/Tiny_Sequencer_Hardware` and `wa1hco/Tiny_Sequencer_Software` are unchanged.

## Building the firmware

```
cd software
pio run
```

## License

GPL-3.0-or-later. See `LICENSE`. The earlier repositories carried Creative Commons BY-SA 4.0 license files, which are kept in `hardware/LICENSE` and `software/LICENSE`.
