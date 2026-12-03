# Roadmap

Each step ends with its part matching ares in `tools/gate.sh` or a test of its own.

1. **Master System and Game Gear.** Z80, VDP, PSG, FM unit, the cartridge boards, mia's table of
   games. Done; left: the BIOS, the paddle, Sports Pad, Light Phaser, the Mega Drive pads and the
   mouse on the Master System's ports (all in ares); the Master Tap, the Graphic Board, the 3-D
   glasses, the Game Gear link cable, System E, and save RAM and save states.
2. **Mega Drive.** 68000, the VDP (ares's accurate one first, as the reference for a faster one),
   YM2612, PSG, the Z80 side, cartridge boards and their save memory, controllers. Done; left:
   the mouse (in ares), the TMSS, save files and save states; then what ares doesn't have: the Team
   Player and 4-Way Play, the Menacer and Justifier, the XE-1AP, the Activator, the Game Genie and
   Action Replay, Sonic & Knuckles lock-on, the Pico (pen, pages, keyboard).
   **SG-1000** (ares's own small core, with the TMS9918) is done too; left: the SC-3000's keyboard
   and tape (in ares), the Terebi Oekaki tablet, the Othello Multivision, the SF-7000, and the
   arcade board.
3. **Mega CD.** The second 68000, the CD drive and its controller, the graphics ASIC, PCM, CD
   audio. Discs as cue sheets and CHD. Done; left: backup RAM files (internal and the RAM cart,
   per BIOS or per game), subchannel files, ISO with WAV or OGG tracks, CD+G, m3u disc lists.
4. **32X.** The two SH-2s, its frame buffer and PWM sound. Done; left: 32X games on CD.
5. **Product.** A libretro core, the Armulators app, save states, run-ahead, rewind, netplay,
   achievements, cheats (Game Genie and Action Replay codes), soft patches, options: model and
   region, 50/60 Hz, BIOS on or off, borders and aspect ratio, the Game Gear's wider screen, LCD
   ghosting, NTSC filters, interlace as one field or two, chip volumes and per-channel volumes, a
   low-pass filter and EQ, mono, light-gun crosshairs and touch input, mouse inversion, VGM
   logging. Not exact, so for Balanced and Fast: no sprite limit, overclocking, per-tile vertical
   scroll.
6. **Speed.** Line and span renderers checked against the pixel ones, the sound chips batched,
   recompilers for the SH-2s, and Balanced and Fast modes as in the other Armulators cores.
   Started on Exact: the VDPs are left behind the CPU while nothing could see them, the SH-2s run
   instructions that touch only their registers without the log and hand over to each other in
   place, and a column's pixels are mixed in one pass.
