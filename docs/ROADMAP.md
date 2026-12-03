# Roadmap

Each step ends with its part matching ares in `tools/gate.sh` or a test of its own.

1. **Master System and Game Gear.** Z80, VDP, PSG, FM unit, the cartridge boards, mia's table of
   games, the BIOS, the paddle, Sports Pad, Light Phaser, Mega Drive pads and mouse, save RAM and
   save states. Done; left: what ares doesn't have: the Light Phaser seeing the screen, the Master
   Tap, the Graphic Board, the 3-D glasses, the Game Gear link cable, System E.
2. **Mega Drive.** 68000, the VDP (ares's accurate one first, as the reference for a faster one),
   YM2612, PSG, the Z80 side, cartridge boards and their save memory, controllers, the mouse, the
   TMSS, save states. Done; left: what ares doesn't have: the Team Player and 4-Way Play, the
   Menacer and Justifier, the XE-1AP, the Activator, the Game Genie and Action Replay carts, lock-on
   cartridges, the Pico (pen, pages, keyboard).
   **SG-1000** (ares's own small core, with the TMS9918) and the SC-3000's keyboard and tape are done
   too; left: recording to tape, the Terebi Oekaki tablet, the Othello Multivision, the SF-7000, and
   the arcade board.
3. **Mega CD.** The second 68000, the CD drive and its controller, the graphics ASIC, PCM, CD
   audio. Discs as cue sheets, CHD and m3u lists, changed from the frontend's menu; backup RAM per
   game or per BIOS. Done; left: the RAM cart, subchannel files, ISO with WAV or OGG tracks, CD+G.
4. **32X.** The two SH-2s, its frame buffer and PWM sound. Done; left: 32X games on CD.
5. **Product.** The libretro core is done: save states, cheats (Game Genie, Action Replay and
   address:value codes), soft patches, memory maps for achievements, disc changes, every device in
   the ports, the SC-3000's keyboard, and options for model, region, BIOS, TMSS, borders, the left
   bar, aspect ratio, the Game Gear's wider screen, LCD ghosting, NTSC filters, interlace, chip and
   per-channel volumes, a low-pass filter and EQ, mono, VGM logging, the light-gun crosshair and the
   mouse's and paddle's feel. Left: the Armulators app, touch input. Not exact, so for Balanced and
   Fast: no sprite limit, overclocking, per-tile vertical scroll.
6. **Speed.** Line and span renderers checked against the pixel ones, the sound chips batched,
   recompilers for the SH-2s, and Balanced and Fast modes as in the other Armulators cores.
   Started on Exact: the VDPs are left behind the CPU while nothing could see them, the SH-2s run
   instructions that touch only their registers without the log and hand over to each other in
   place, and a column's pixels are mixed in one pass.
