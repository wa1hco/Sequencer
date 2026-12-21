# Sequencer notes

## Where the files came from

| Old location | Now |
| --- | --- |
| `~/kicad/Tiny_Sequencer_Hardware` (git, `wa1hco/Tiny_Sequencer_Hardware`) | `hardware/` |
| `~/Sketchbook/Tiny_Sequencer_Software` (git, `wa1hco/Tiny_Sequencer_Software`) | `software/` |
| `~/Documents/PlatformIO/Projects/Tiny_Sequencer` (not git, November 2024 sources) | nothing unique to copy; kept in the archive |

The old folders were moved, not deleted, to `~/projects/archive/legacy-sequencer/`.

## Things to check

- The uncommitted `platformio.ini` edit carried over from the software checkout removed the `lib_deps` lines (CRC, ATtiny_TimerInterrupt, serial-readline). Confirm the firmware still builds.
- `hardware/fp-lib-table` lists a "Sequencer" library at `/home/jeff/KiCad/Sequencer.pretty`, a folder that does not exist on this PC. The footprint libraries actually used are relative to the project folder.
