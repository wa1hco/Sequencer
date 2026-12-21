# Sequencer notes

## Setup page

`docs/index.html` is the browser configuration page. Open it with
`scripts/open-sequencer-ui` or `scripts/open-sequencer-ui.bat`, or from
GitHub Pages after Pages is enabled for this folder. Use Chrome or Edge.

Live status groups inputs (`KEY`, `RTS`, preamp contact on X6) and outputs
(`CTS`, step contacts 1–4). Disabled RTS, CTS, and fail-safe signals use a
dashed muted pill. Status colors are paired with glyphs so the page stays
readable without relying on red versus green.

`KEY` and `RTS` default to active low, matching the existing wiring. Each
can be set active high. Step `o`/`c` store the RX contact; TX drives the
opposite contact.

Try Demo runs the page with no board. Firmware update accepts an Optiboot
HEX linked at `0x200` and flashes it over USB. The `?` buttons explain each
setting.

## Where the files came from

| Old location | Now |
| --- | --- |
| `~/kicad/Tiny_Sequencer_Hardware` (git, `wa1hco/Tiny_Sequencer_Hardware`) | `hardware/` |
| `~/Sketchbook/Tiny_Sequencer_Software` (git, `wa1hco/Tiny_Sequencer_Software`) | `software/` |
| `~/Documents/PlatformIO/Projects/Tiny_Sequencer` (not git, November 2024 sources) | nothing unique to copy; kept in the archive |

The old folders were moved, not deleted, to `~/projects/archive/legacy-sequencer/`.

## Things to check

- `hardware/fp-lib-table` lists a "Sequencer" library at `/home/jeff/KiCad/Sequencer.pretty`, a folder that does not exist on this PC. The footprint libraries actually used are relative to the project folder.
