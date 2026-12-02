/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#include "ms.h"

#include "../sha256.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

// The console: its Z80, memory, ports, controls and sound chips, and the order its parts run in
// (ares/ms/system, cpu, psg, opll, controller).

struct Ms ms;

static bool deviceGameGear(void) {
	return ms.model == MS_GAME_GEAR;
}

static bool modeGameGear(void) {
	return ms.model == MS_GAME_GEAR && !ms.gameGearMs;
}

// The sound chips, each a thread of ares's: a sample, then on by one of its clocks, until it is ahead
// of the CPU.

static void psgRun(void) {
	do {
		u8 channels[4];
		sn76489Clock(&ms.psg.chip, channels);
		const double* volume = ms.psg.volume;
		if (!deviceGameGear()) {
			double output = 0.0;
			output += volume[channels[0]];
			output += volume[channels[1]];
			output += volume[channels[2]];
			output += volume[channels[3]];
			if (ms.psg.mute) {
				output = 0.0;
			}
			if (ms.psgSample) {
				ms.psgSample(output / 4.0, output / 4.0);
			}
		} else {
			double left = 0.0, right = 0.0;
			for (int n = 0; n < 4; ++n) {
				if (BIT(ms.psg.enable, 4 + n)) {
					left += volume[channels[n]];
				}
			}
			for (int n = 0; n < 4; ++n) {
				if (BIT(ms.psg.enable, n)) {
					right += volume[channels[n]];
				}
			}
			if (ms.psgSample) {
				ms.psgSample(left / 4.0, right / 4.0);
			}
		}
		ms.psgThread.clock += ms.psgThread.scalar;
	} while (!(ms.cpuThread.clock < ms.psgThread.clock));
}

static void opllRun(void) {
	do {
		double output = ym2413Clock(&ms.opll.chip) / 32768.0 * 4.0;
		if (ms.opll.mute) {
			output = 0.0;
		}
		if (ms.opllSample) {
			ms.opllSample(output);
		}
		ms.opllThread.clock += ms.opllThread.scalar;
	} while (!(ms.cpuThread.clock < ms.opllThread.clock));
}

// The CPU's clock moved on, and every other part caught up, in the order ares's scheduler has them.
static inline void cpuStep(u32 clocks) {
	ms.cpuThread.clock += ms.cpuThread.scalar * clocks;
	if (ms.vdpThread.clock < ms.cpuThread.clock) {
		msVdpRun();
	}
	if (ms.psgThread.clock < ms.cpuThread.clock) {
		psgRun();
	}
	if (ms.hasOpll && ms.opllThread.clock < ms.cpuThread.clock) {
		opllRun();
	}
}

// The controls.

static void dpadUpdate(struct MsDpad* d, bool up, bool down, bool left, bool right) {
	if (!(up & down)) {
		d->yHold = 0, d->upLatch = up, d->downLatch = down;
	} else if (!d->yHold) {
		u8 swapped = d->upLatch;
		d->yHold = 1, d->upLatch = d->downLatch, d->downLatch = swapped;
	}
	if (!(left & right)) {
		d->xHold = 0, d->leftLatch = left, d->rightLatch = right;
	} else if (!d->xHold) {
		u8 swapped = d->leftLatch;
		d->xHold = 1, d->leftLatch = d->rightLatch, d->rightLatch = swapped;
	}
}

// A Master System pad as its port reads it: 7 lines, low when pressed.
static u8 gamepadRead(int n) {
	u8 held = ms.pad[n];
	struct MsDpad* d = &ms.port[n].dpad;
	dpadUpdate(d, held & MS_UP, held & MS_DOWN, held & MS_LEFT, held & MS_RIGHT);
	return (u8) ((!d->upLatch) | (!d->downLatch) << 1 | (!d->leftLatch) << 2 | (!d->rightLatch) << 3 | (!(held & MS_1)) << 4 | (!(held & MS_2)) << 5 | 1 << 6);
}

// The console's own controls read (ares's System::Controls::poll): once a frame, and by the Game
// Gear's pad port.
static void controlsPoll(void) {
	if (!deviceGameGear()) {
		if (ms.region != MS_NTSC_J) {
			ms.controls.reset = (ms.console & MS_RESET) != 0;
		}
		bool paused = ms.controls.pause;
		ms.controls.pause = (ms.console & MS_PAUSE) != 0;
		if (!paused && ms.controls.pause) {
			ms.state.nmiLine = 1;
		}
		return;
	}
	bool paused = ms.controls.start;
	u8 held = ms.pad[0];
	ms.controls.start = (ms.console & MS_START) != 0;
	if (!paused && ms.controls.start && !modeGameGear()) {
		ms.state.nmiLine = 1;
	}
	dpadUpdate(&ms.controls.dpad, held & MS_UP, held & MS_DOWN, held & MS_LEFT, held & MS_RIGHT);
}

// The memory and the ports (ares/ms/cpu/memory.cpp).

static u8 mdr(void) {
	return (u8) ((ms.bus.mdr | ms.bus.pullup) & ~ms.bus.pulldown);
}

static u8 biosRead(u16 address, u8 data) {
	if (!ms.bios.rom) return data;
	if (address <= 0x03ff) return ms.bios.rom[address & ms.bios.mask];
	if (address <= 0xbfff) return ms.bios.rom[((u32) ms.bios.romBank[address >> 14] << 14 | (address & 0x3fff)) & ms.bios.mask];
	return data;
}

static void biosWrite(u16 address, u8 data) {
	if (ms.bios.rom && address >= 0xfffd) {
		ms.bios.romBank[address - 0xfffd] = data;
	}
}

static u8 cpuRead(u16 address) {
	u8 data = mdr();
	if (address >= 0xc000 && ms.bus.ramEnable) {
		data = ms.ram[address & 0x1fff];
	}
	if (!deviceGameGear()) {
		if (ms.bus.biosEnable) {
			data = biosRead(address, data);
		}
		if (ms.bus.cartridgeEnable) {
			data = msCartRead(address, data);
		}
	} else {
		if (ms.bus.biosEnable && address < 0x400) {
			data = biosRead(address, data);
		}
		if (address >= 0x400 || !ms.bus.biosEnable) {
			data = msCartRead(address, data);
		}
	}
	return ms.bus.mdr = data;
}

static void cpuWrite(u16 address, u8 data) {
	ms.bus.mdr = data;
	if (address >= 0xc000 && ms.bus.ramEnable) {
		ms.ram[address & 0x1fff] = data;
	}
	if (!deviceGameGear()) {
		if (ms.bus.biosEnable) {
			biosWrite(address, data);
		}
		if (ms.bus.cartridgeEnable) {
			msCartWrite(address, data);
		}
	} else {
		if (ms.bus.biosEnable && address < 0x400) {
			biosWrite(address, data);
		}
		if (address >= 0x400 || !ms.bus.biosEnable) {
			msCartWrite(address, data);
		}
	}
}

// A line of the Game Gear's parallel port: high as an input, else what was written.
static unsigned sioLine(int n) {
	return BIT(ms.sio.dataDirection, n) ? 1 : BIT(ms.sio.parallelData, n);
}

// Note (ares's): the Japanese Mark III and Master System supposedly decode a0-a7 fully for I/O.
static u8 cpuIn(u16 address) {
	u8 data = mdr();
	u8 const port = (u8) address;
	bool const lcd = deviceGameGear(), gg = modeGameGear();
	if (port == 0x00 && gg) {
		ms.controls.start = (ms.console & MS_START) != 0;
		data = (u8) ((ms.region == MS_PAL) << 5 | (ms.region != MS_NTSC_J) << 6 | !ms.controls.start << 7);
	} else if (port == 0x01 && gg) {
		data = (u8) (sioLine(0) | sioLine(1) << 1 | sioLine(2) << 2 | sioLine(3) << 3 | sioLine(4) << 4 | sioLine(5) << 5 | sioLine(6) << 6 |
		             BIT(ms.sio.parallelData, 7) << 7);
	} else if (port == 0x02 && gg) {
		data = (u8) (ms.sio.dataDirection | ms.sio.nmiEnable << 7);
	} else if (port == 0x03 && gg) {
		data = ms.sio.transmitData;
	} else if (port == 0x04 && gg) {
		data = ms.sio.receiveData;
	} else if (port == 0x05 && gg) {
		data = (u8) (ms.sio.transmitFull | ms.sio.receiveFull << 1 | ms.sio.framingError << 2 | ms.sio.unknown << 3 | ms.sio.baudRate << 6);
	} else if (port == 0x06 && lcd) {
		data = mdr();
	} else if ((port & 0xc1) == 0x00) {
		data = mdr();
	} else if ((port & 0xc1) == 0x01 && !lcd) {
		if (ms.bus.ioEnable && ms.region != MS_NTSC_J) {
			data = (u8) (ms.port[0].trDirection | ms.port[0].thDirection << 1 | ms.port[1].trDirection << 2 | ms.port[1].thDirection << 3 |
			             ms.port[0].trLevel << 4 | ms.port[0].thLevel << 5 | ms.port[1].trLevel << 6 | ms.port[1].thLevel << 7);
		} else {
			data = mdr();
		}
	} else if ((port & 0xc1) == 0x40) {
		data = msVdpVcounterQuery();
	} else if ((port & 0xc1) == 0x41) {
		data = msVdpHcounterQuery();
	} else if ((port & 0xc1) == 0x80) {
		data = msVdpDataRead();
	} else if ((port & 0xc1) == 0x81) {
		data = msVdpStatus();
	} else if (port == 0xf2 && ms.hasOpll) {
		static const u8 mutes[2][2] = { { 3, 0 }, { 1, 2 } };  // by the PSG's mute, then the FM unit's
		data = (u8) (mutes[ms.psg.mute][ms.opll.mute] | BIT(ms.vdp.io.ccounter, 3) << 5 | BIT(ms.vdp.io.ccounter, 7) << 6 | BIT(ms.vdp.io.ccounter, 11) << 7);
	} else if ((port & 0xc1) == 0xc0 && !lcd) {
		u8 port1 = gamepadRead(0), port2 = gamepadRead(1);
		data = (u8) (BITS(port1, 0, 5) | BITS(port2, 0, 1) << 6);
		if (ms.port[0].trDirection == 0) {
			data = (u8) ((data & ~0x20) | ms.port[0].trLevel << 5);
		}
	} else if ((port & 0xc1) == 0xc1 && !lcd) {
		u8 port1 = gamepadRead(0), port2 = gamepadRead(1);
		data = (u8) (BITS(port2, 2, 5) | (ms.region == MS_NTSC_J ? 1 : !ms.controls.reset) << 4 | 1 << 5 | BIT(port1, 6) << 6 | BIT(port2, 6) << 7);
		if (ms.port[1].trDirection == 0) {
			data = (u8) ((data & ~0x08) | ms.port[1].trLevel << 3);
		}
		if (ms.port[0].thDirection == 0) {
			data = (u8) ((data & ~0x40) | ms.port[0].thLevel << 6);
		}
		if (ms.port[1].thDirection == 0) {
			data = (u8) ((data & ~0x80) | ms.port[1].thLevel << 7);
		}
	} else if ((port == 0xc0 || port == 0xdc) && lcd) {
		controlsPoll();
		const struct MsDpad* d = &ms.controls.dpad;
		data = (u8) ((!d->upLatch) | (!d->downLatch) << 1 | (!d->leftLatch) << 2 | (!d->rightLatch) << 3 | (!(ms.pad[0] & MS_1)) << 4 | (!(ms.pad[0] & MS_2)) << 5 |
		             sioLine(0) << 6 | sioLine(1) << 7);
	} else if ((port == 0xc1 || port == 0xdd) && lcd) {
		data = (u8) (sioLine(2) | sioLine(3) << 1 | sioLine(4) << 2 | sioLine(5) << 3 | 1 << 4 | 1 << 5 | 1 << 6 | sioLine(6) << 7);
	}
	return data;
}

static void cpuOut(u16 address, u8 data) {
	u8 const port = (u8) address;
	bool const lcd = deviceGameGear();
	if (lcd) {
		switch (port) {
		case 0x01:
			ms.sio.parallelData = data;
			break;
		case 0x02:
			ms.sio.dataDirection = BITS(data, 0, 6);
			ms.sio.nmiEnable = BIT(data, 7);
			break;
		case 0x03:
			ms.sio.transmitData = data;
			break;
		case 0x05:
			ms.sio.transmitFull = 0;
			ms.sio.receiveFull = 0;
			ms.sio.framingError = 0;
			ms.sio.unknown = BITS(data, 3, 5);
			ms.sio.baudRate = BITS(data, 6, 7);
			break;
		case 0x06:
			ms.psg.enable = data;
			break;
		}
	}
	// Fully decoded on a Game Gear.
	if (port == 0x3e || (!lcd && (port & 0xc1) == 0x00)) {
		ms.bus.ioEnable = !BIT(data, 2);
		ms.bus.biosEnable = !BIT(data, 3);
		ms.bus.ramEnable = !BIT(data, 4);
		ms.bus.cardEnable = !BIT(data, 5);
		ms.bus.cartridgeEnable = !BIT(data, 6);
		ms.bus.expansionEnable = !BIT(data, 7);
	} else if ((port & 0xc1) == 0x01 && !lcd) {
		u8 thLevel1 = ms.port[0].thLevel, thLevel2 = ms.port[1].thLevel;
		ms.port[0].trDirection = BIT(data, 0);
		ms.port[0].thDirection = BIT(data, 1);
		ms.port[1].trDirection = BIT(data, 2);
		ms.port[1].thDirection = BIT(data, 3);
		if (ms.region == MS_NTSC_J) {
			// The NTSC-J region sets the TH level to its direction.
			ms.port[0].thLevel = ms.port[0].thDirection;
			ms.port[1].thLevel = ms.port[1].thDirection;
		} else {
			// The NTSC-U and PAL regions let the values be set.
			ms.port[0].trLevel = BIT(data, 4);
			ms.port[0].thLevel = BIT(data, 5);
			ms.port[1].trLevel = BIT(data, 6);
			ms.port[1].thLevel = BIT(data, 7);
		}
		if (!thLevel1 && ms.port[0].thLevel) {
			msVdpHcounterLatch();
		}
		if (!thLevel2 && ms.port[1].thLevel) {
			msVdpHcounterLatch();
		}
	} else if ((port & 0xc0) == 0x40) {
		sn76489Write(&ms.psg.chip, data);
	} else if ((port & 0xc1) == 0x80) {
		msVdpDataWrite(data);
	} else if ((port & 0xc1) == 0x81) {
		msVdpControl(data);
	} else if (port == 0xf0 && ms.hasOpll) {
		ym2413Address(&ms.opll.chip, data);
	} else if (port == 0xf1 && ms.hasOpll) {
		ym2413Write(&ms.opll.chip, data);
	} else if (port == 0xf2 && ms.hasOpll) {
		if (ms.model == MS_MARK_III) {
			data &= (u8) ~2;
		}
		static const u8 psgMute[4] = { 0, 1, 1, 0 }, opllMute[4] = { 1, 0, 1, 0 };
		ms.psg.mute = psgMute[data & 3];
		ms.opll.mute = opllMute[data & 3];
	}
}

#define z80 ms.z80
#define Z80_STEP(clocks) cpuStep(clocks)
#define Z80_READ(address) cpuRead(address)
#define Z80_FETCH(address) cpuRead(address)
#define Z80_WRITE(address, data) cpuWrite((address), (data))
#define Z80_IN(address) cpuIn(address)
#define Z80_OUT(address, data) cpuOut((address), (data))
#include "../z80.inc"
#undef z80

// The frame is done: shown, the console's controls read, and the clocks taken down by the least of
// them, as ares's scheduler does on the way out.
void msFrameEvent(void) {
	ms.frame = true;
	u32* shown = ms.canvas;
	ms.canvas = ms.picture;
	ms.picture = shown;
	// ares's screen clears a picture once it has been shown, so a frame is drawn on a blank one.
	memset(ms.canvas, 0, sizeof(u32) * MS_SCREEN_WIDTH * (size_t) msScreenHeight());
	controlsPoll();
	struct Thread* threads[4] = { &ms.cpuThread, &ms.vdpThread, &ms.psgThread, &ms.opllThread };
	unsigned const count = ms.hasOpll ? 4 : 3;
	u64 minimum = (u64) -1;
	for (unsigned n = 0; n < count; ++n) {
		minimum = threads[n]->clock - n < minimum ? threads[n]->clock - n : minimum;
	}
	for (unsigned n = 0; n < count; ++n) {
		threads[n]->clock -= minimum;
	}
}

void msRunFrame(void) {
	ms.frame = false;
	do {
		if (ms.state.nmiLine) {
			ms.state.nmiLine = 0;  // edge-sensitive
			z80Nmi();
		}
		if (ms.state.irqLine) {
			z80Irq(0xff);  // level-sensitive
		}
		z80Instruction();
	} while (!ms.frame);
}

int msScreenHeight(void) {
	return ms.region == MS_PAL ? MS_SCREEN_HEIGHT_PAL : MS_SCREEN_HEIGHT_NTSC;
}

void msPower(void) {
	// bios, cartridge
	ms.bios.romBank[0] = 0, ms.bios.romBank[1] = 1, ms.bios.romBank[2] = 2;
	msCartPower();
	// cpu
	z80Power(MOSFET_NMOS);
	threadFrequency(&ms.cpuThread, ms.colorburst);
	ms.z80.pc = 0x0000;  // the reset vector
	ms.z80.sp = 0xfffd;  // the initial stack pointer
	memset(ms.ram, 0, sizeof(ms.ram));  // fixes a hang in one Game Gear game (ares); the BIOS usually clears RAM
	ms.ram[0xc000 & 0x1fff] = 0xab;     // CPU $3e's initial value
	ms.ram[0xc700 & 0x1fff] = 0x9b;     // VDP $01's initial value
	memset(&ms.state, 0, sizeof(ms.state));
	memset(&ms.bus, 0, sizeof(ms.bus));
	ms.bus.ioEnable = ms.bus.ramEnable = ms.bus.cardEnable = ms.bus.expansionEnable = 1;
	ms.bus.biosEnable = ms.bios.rom != NULL;
	ms.bus.cartridgeEnable = ms.bios.rom == NULL;
	if (ms.model == MS_MASTER_SYSTEM_II || ms.model == MS_GAME_GEAR) {
		ms.bus.pullup = 0xff;
	}
	memset(&ms.sio, 0, sizeof(ms.sio));
	ms.sio.parallelData = 0x7f, ms.sio.dataDirection = 0x7f, ms.sio.nmiEnable = 1, ms.sio.receiveData = 0xff;
	// vdp
	threadFrequency(&ms.vdpThread, ms.colorburst * 15.0 / 5.0);
	memset(ms.screens, 0, sizeof(ms.screens));
	ms.canvas = ms.screens[0], ms.picture = ms.screens[1];
	msVdpPower();
	// psg
	sn76489Power(&ms.psg.chip);
	threadFrequency(&ms.psgThread, ms.colorburst / 16.0);
	ms.psg.mute = 0, ms.psg.enable = 0xff;
	for (int level = 0; level < 15; ++level) {
		ms.psg.volume[level] = pow(2, level * -2.0 / 6.0);
	}
	ms.psg.volume[15] = 0;
	// the controller ports
	for (int n = 0; n < 2; ++n) {
		ms.port[n].trDirection = ms.port[n].thDirection = ms.port[n].trLevel = ms.port[n].thLevel = 1;
	}
	// opll
	if (ms.hasOpll) {
		ym2413Power(&ms.opll.chip);
		threadFrequency(&ms.opllThread, ms.colorburst / 72.0);
		ms.opll.mute = 1;
	}
	// The scheduler: each part's clock starts at its place in the order.
	ms.cpuThread.clock = 0, ms.vdpThread.clock = 1, ms.psgThread.clock = 2, ms.opllThread.clock = 3;
	ms.frame = false;
}

// mia.

struct KnownGame {
	u8 hash[32];
	u8 regions, board;
	i32 ram;
	u8 paddle, sportsPad, ms;
};
#include "games.inc"

// Whether the ROM has "TMR SEGA" and an export region code: without them it only runs on Japanese
// consoles.
static bool validHeader(const u8* rom, size_t size) {
	if (size < 0x200) {
		return false;
	}
	u32 offset;
	if (size >= 0x8000 && !memcmp(rom + 0x7ff0, "TMR SEGA", 8)) {
		offset = 0x7ff0;
	} else if (size >= 0x4000 && !memcmp(rom + 0x3ff0, "TMR SEGA", 8)) {
		offset = 0x3ff0;
	} else if (size >= 0x2000 && !memcmp(rom + 0x1ff0, "TMR SEGA", 8)) {
		offset = 0x1ff0;
	} else {
		return false;
	}
	return rom[offset + 0xf] >> 4 == 4;
}

void msIdentify(const u8* rom, size_t size, bool gameGear, bool smsExtension, struct MsGame* game) {
	u8 digest[32];
	sha256(rom, size, digest);
	*game = (struct MsGame) { .board = MS_BOARD_SEGA, .ram = 32 * 1024 };
	const struct KnownGame* table = gameGear ? gameGearGames : masterSystemGames;
	size_t const count = gameGear ? sizeof(gameGearGames) / sizeof(*gameGearGames) : sizeof(masterSystemGames) / sizeof(*masterSystemGames);
	if (gameGear) {
		game->regions = 1 << MS_NTSC_J | 1 << MS_NTSC_U;
		game->ms = smsExtension;
	} else {
		// Games without "TMR SEGA" and a correct region code only run on Japanese systems.
		game->regions = validHeader(rom, size) ? 1 << MS_NTSC_J | 1 << MS_NTSC_U | 1 << MS_PAL : 1 << MS_NTSC_J;
	}
	for (size_t n = 0; n < count; ++n) {
		const struct KnownGame* known = &table[n];
		if (memcmp(known->hash, digest, 32)) {
			continue;
		}
		game->regions = known->regions ? known->regions : game->regions;
		game->board = known->board ? known->board : game->board;
		game->ram = known->ram >= 0 ? (u32) known->ram : game->ram;
		game->paddle |= known->paddle;
		game->sportsPad |= known->sportsPad;
		game->ms |= known->ms;
	}
}

int msRegion(u8 regions) {
	return regions & 1 << MS_NTSC_U ? MS_NTSC_U : regions & 1 << MS_NTSC_J ? MS_NTSC_J : MS_PAL;
}

// ares's mirror(): where an address past a memory's size lands in it.
static u32 mirror(u32 address, u32 size) {
	if (size == 0) {
		return 0;
	}
	u32 base = 0, mask = 1u << 31;
	while (address >= size) {
		while (!(address & mask)) {
			mask >>= 1;
		}
		address -= mask;
		if (size > mask) {
			size -= mask;
			base += mask;
		}
		mask >>= 1;
	}
	return base + address;
}

// A memory of ares's: its size rounded up to a power of two, the rest mirrored.
static u8* memoryMake(const u8* data, u32 size, u32* mask) {
	u32 rounded = 1;
	while (rounded < size) {
		rounded <<= 1;
	}
	u8* memory = malloc(rounded);
	if (!memory) {
		return NULL;
	}
	memset(memory, 0xff, rounded);
	if (data) {
		memcpy(memory, data, size);
	}
	for (u32 address = size; address < rounded; ++address) {
		memory[address] = memory[mirror(address, size)];
	}
	*mask = rounded - 1;
	return memory;
}

void msUnload(void) {
	free(ms.cart.rom);
	free(ms.cart.ram);
	free(ms.bios.rom);
	void (*psgSample)(double, double) = ms.psgSample;
	void (*opllSample)(double) = ms.opllSample;
	memset(&ms, 0, sizeof(ms));
	ms.psgSample = psgSample, ms.opllSample = opllSample;
}

bool msLoad(int model, int region, const u8* rom, size_t size, const struct MsGame* game, const u8* save, size_t saveSize) {
	msUnload();
	if (!size || size > 64u << 20) {
		return false;
	}
	ms.model = (u8) model;
	ms.region = (u8) region;
	ms.colorburst = region == MS_PAL ? (283.75 * 15625.0 + 25.0) * 4.0 / 5.0 : 315.0 / 88.0 * 1000000.0;
	ms.gameGearMs = model == MS_GAME_GEAR && game->ms;
	// The FM unit is in Japanese consoles (the Mark III's goes in its expansion port).
	ms.hasOpll = model != MS_GAME_GEAR && region == MS_NTSC_J;
	ms.vdp.revision = (model == MS_MARK_III || model == MS_MASTER_SYSTEM_I) && region == MS_NTSC_J ? 1 : 2;
	ms.cart.board = game->board;
	ms.cart.romSize = (u32) size;
	ms.cart.rom = memoryMake(rom, (u32) size, &ms.cart.romMask);
	if (!ms.cart.rom) {
		return false;
	}
	// Save RAM, on the boards that have it: as saved, or new, all 0xff.
	if (game->ram && (game->board == MS_BOARD_SEGA || game->board == MS_BOARD_CODEMASTERS)) {
		ms.cart.ramSize = game->ram;
		ms.cart.ram = memoryMake(NULL, game->ram, &ms.cart.ramMask);
		if (!ms.cart.ram) {
			return false;
		}
		if (save) {
			memcpy(ms.cart.ram, save, saveSize < game->ram ? saveSize : game->ram);
		}
	}
	msPower();
	return true;
}
