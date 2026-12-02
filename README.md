# armGEN

An emulator for Sega's 8- and 16-bit consoles, built for ARM and x86 handhelds: SG-1000, Master
System, Game Gear, Mega Drive (Genesis), Mega CD (Sega CD) and 32X. It is a C port of
[ares](https://github.com/ares-emulator/ares)'s cores, which stay the reference: each part is
checked against ares itself, frame by frame and sample by sample.

## Status

| System | State |
|---|---|
| Master System, Game Gear | Runs. Pictures and sound match ares on the games checked. |
| SG-1000 | Not started |
| Mega Drive | The 68000 is done and matches ares's; the rest not started |
| Mega CD | Not started |
| 32X | Not started |

There is no frontend yet: `genrun` runs a game headless for the checks. A libretro core and the
Armulators app come after the Mega Drive.

## Building

```sh
cmake -S . -B build
cmake --build build
```

## Checking against ares

`tools/ref/build.sh` builds the references from ares at the commit the port was made from:
`aresrun` (whole games), and `z80ref`, `m68kref` and `ymref` (the Z80, the 68000 and the YM2413 alone).

- `tools/gate.sh list [frames]` runs each game of a list in `aresrun` and `genrun` and compares
  every frame's picture and every sound chip's samples.
- `z80fuzz seed count`, `m68kfuzz seed count` and `ymfuzz seed count` print what `z80ref`, `m68kref`
  and `ymref` print for the same arguments: the processors on random code and interrupts, the YM2413
  on random register writes.

## Licence

GPL-2.0-or-later (`LICENSE`). The cores are ported from ares, which is under the ISC licence
(`LICENSES/ISC-ares.txt`).
