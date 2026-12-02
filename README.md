# armGEN

An emulator for Sega's 8- and 16-bit consoles, built for ARM and x86 handhelds: SG-1000, Master
System, Game Gear, Mega Drive (Genesis), Mega CD (Sega CD) and 32X. It is a C port of
[ares](https://github.com/ares-emulator/ares)'s cores, which stay the reference: each part is
checked against ares itself, frame by frame and sample by sample.

## Status

| System | State |
|---|---|
| Master System, Game Gear | Runs. Pictures and sound match ares on the games checked. |
| SG-1000 | Runs. Pictures and sound match ares on the cartridge games checked. |
| Mega Drive | Runs: 68000, Z80, VDP, YM2612, PSG, three- and six-button pads, save RAM, serial EEPROMs, the J-Cart and Realtec boards and Virtua Racing's SVP chip. The chip's own 2 KiB ROM isn't included or needed: it only starts the chip, which here starts in the state that ROM is seen to leave. (A copy is used if one is given.) Pictures and sound match ares on the games checked. Not yet: the mouse, the TMSS. |
| Mega CD | Not started |
| 32X | Not started |

There is no frontend yet: `genrun` runs a game headless for the checks. A libretro core and the
Armulators app come later, with save files and save states.

## Building

```sh
cmake -S . -B build
cmake --build build
```

## Checking against ares

`tools/ref/build.sh` builds the references from ares at the commit the port was made from:
`aresrun` (whole games), and `z80ref`, `m68kref`, `ymref` and `opnref` (the Z80, the 68000, the YM2413
and the YM2612 alone).

- `tools/gate.sh list [frames]` runs each game of a list in `aresrun` and `genrun` and compares
  every frame's picture and every sound chip's samples.
- `z80fuzz seed count`, `m68kfuzz seed count`, `ymfuzz seed count` and `opnfuzz seed count` print
  what `z80ref`, `m68kref`, `ymref` and `opnref` print for the same arguments: the processors on random
  code and interrupts, the sound chips on random register writes.
- When a game differs, `PCLOG=file` makes both runners write how many instructions the Mega Drive's
  68000 ran in each frame with a hash of where they were, and `PCTRACE=file PCFRAME=n` every
  instruction of frame n, to find the first one that differs.

## Licence

GPL-2.0-or-later (`LICENSE`). The cores are ported from ares, which is under the ISC licence
(`LICENSES/ISC-ares.txt`).
