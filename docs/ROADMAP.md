# Roadmap

Each step ends with its part matching ares in `tools/gate.sh` or a test of its own.

1. **Master System and Game Gear.** Z80, VDP, PSG, FM unit, the cartridge boards, mia's table of
   games. Done; left: the BIOS, the paddle, Sports Pad and Light Phaser, save RAM and save states.
2. **Mega Drive.** 68000, the VDP (ares's accurate one first, as the reference for a faster one),
   YM2612, PSG, the Z80 side, cartridge boards and their save memory, controllers. Done; left:
   the mouse, the TMSS, save files and save states.
   **SG-1000** (ares's own small core, with the TMS9918) is done too; left: the SC-3000's keyboard
   and tape, and the arcade board.
3. **Mega CD.** The second 68000, the CD drive and its controller, the graphics ASIC, PCM, CD
   audio. Discs as cue sheets and CHD. Done; left: backup RAM files, subchannel files.
4. **32X.** The two SH-2s, its frame buffer and PWM sound. Done; left: 32X games on CD.
5. **Product.** A libretro core, the Magulators app, save states, run-ahead, rewind, netplay,
   achievements, options.
6. **Speed.** Line and span renderers checked against the pixel ones, the sound chips batched,
   recompilers for the SH-2s, and Balanced and Fast modes as in the other Magulators cores.
   Started on Exact: the VDPs are left behind the CPU while nothing could see them, the SH-2s run
   instructions that touch only their registers without the log and hand over to each other in
   place, and a column's pixels are mixed in one pass.
