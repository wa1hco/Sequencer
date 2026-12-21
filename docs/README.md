# Sequencer notes

## Setup page

`docs/index.html` is the browser configuration page. Open it with
`scripts/open-sequencer-ui` or `scripts/open-sequencer-ui.bat`, or from
GitHub Pages after Pages is enabled for this folder. Use Chrome or Edge.

## Where the files came from

| Old location | Now |
| --- | --- |
| `~/kicad/Tiny_Sequencer_Hardware` (git, `wa1hco/Tiny_Sequencer_Hardware`) | `hardware/` |
| `~/Sketchbook/Tiny_Sequencer_Software` (git, `wa1hco/Tiny_Sequencer_Software`) | `software/` |
| `~/Documents/PlatformIO/Projects/Tiny_Sequencer` (not git, November 2024 sources) | nothing unique to copy; kept in the archive |

The old folders were moved, not deleted, to `~/projects/archive/legacy-sequencer/`.

## Things to check

- `hardware/fp-lib-table` lists a "Sequencer" library at `/home/jeff/KiCad/Sequencer.pretty`, a folder that does not exist on this PC. The footprint libraries actually used are relative to the project folder.
