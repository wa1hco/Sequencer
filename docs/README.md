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

Try Demo runs the page with no board. The `?` beside Connect explains the
port chooser: it lists FTDI adapters only (USB vendor ID `0x0403`), which is
the board's FT230XS at 57600 baud. Leave jumper J2 on Comms.

## Firmware updates

The Firmware update list reads `docs/firmware/manifest.json`. On GitHub Pages
that file is loaded from this folder. Opened as a local file, the page loads
the same catalog from the public GitHub repository. Check now reloads the
list and does not flash. Flash selected version checks the file's SHA-256,
then writes the HEX over USB. A local `.hex` file is still there for a build
that is not published.

Demo mode fills the list with sample versions (`v1.1.0`, `v1.0.0`, `v0.9.0`)
and runs a simulated flash with no board attached. Pushing a `v*` tag runs
the release workflow, which adds that build to the catalog and publishes a
GitHub Release.

## Where the files came from

| Old location | Now |
| --- | --- |
| `~/kicad/Tiny_Sequencer_Hardware` (git, `wa1hco/Tiny_Sequencer_Hardware`) | `hardware/` |
| `~/Sketchbook/Tiny_Sequencer_Software` (git, `wa1hco/Tiny_Sequencer_Software`) | `software/` |
| `~/Documents/PlatformIO/Projects/Tiny_Sequencer` (not git, November 2024 sources) | nothing unique to copy; kept in the archive |

The old folders were moved, not deleted, to `~/projects/archive/legacy-sequencer/`.

## Things to check

- `hardware/fp-lib-table` lists a "Sequencer" library at `/home/jeff/KiCad/Sequencer.pretty`, a folder that does not exist on this PC. The footprint libraries actually used are relative to the project folder.
