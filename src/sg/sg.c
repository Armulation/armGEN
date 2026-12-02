/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#include "sg.h"

#include "../sha256.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

// Sega SG-1000: the system, its Z80, the cartridge and the pads (ares/sg).

struct Sg sg;

static void psgRun(void) {
	do {
		u8 channels[4];
		sn76489Clock(&sg.psg.chip, channels);
		double output = 0.0;
		output += sg.psg.volume[channels[0]];
		output += sg.psg.volume[channels[1]];
		output += sg.psg.volume[channels[2]];
		output += sg.psg.volume[channels[3]];
		if (sg.psgSample) {
			sg.psgSample(output / 4.0);
		}
		sg.psgThread.clock += sg.psgThread.scalar;
	} while (!(sg.cpuThread.clock < sg.psgThread.clock));
}

// The Z80's clock moved on, and the others catch up, in the order ares's scheduler has them.
static inline void cpuStep(u32 clocks) {
	sg.cpuThread.clock += sg.cpuThread.scalar * clocks;
	if (sg.vdpThread.clock < sg.cpuThread.clock) {
		sgVdpRun();
	}
	if (sg.psgThread.clock < sg.cpuThread.clock) {
		psgRun();
	}
}

// The cartridge. True if it answers at the address.

static bool cartRead(u16 address, u8* data) {
	switch (sg.cart.board) {
	case SG_BOARD_LINEAR:
		if (address <= 0x7fff || address < sg.cart.romSize) {
			*data = sg.cart.rom[address & sg.cart.romMask];
			return true;
		}
		if (sg.cart.ram && address >= 0x8000 && address <= sg.cart.ramEnd) {
			*data = sg.cart.ram[(address - 0x8000) & sg.cart.ramMask];
			return true;
		}
		return false;
	case SG_BOARD_TAIWAN_A:
		if (address >= 0x2000 && address <= 0x3fff) {
			*data = sg.cart.ram[(address - 0x2000) & sg.cart.ramMask];
			return true;
		}
		if (address < sg.cart.romSize) {
			*data = sg.cart.rom[address & sg.cart.romMask];
			return true;
		}
		return false;
	default:
		// (ares's own bounds: nothing answers at $bfff.)
		if (address < 0xbfff) {
			*data = sg.cart.rom[address & sg.cart.romMask];
			return true;
		}
		if (address >= 0xc000) {
			*data = sg.cart.ram[(address - 0xc000) & sg.cart.ramMask];
			return true;
		}
		return false;
	}
}

static bool cartWrite(u16 address, u8 data) {
	switch (sg.cart.board) {
	case SG_BOARD_LINEAR:
		if (address <= 0x7fff || address < sg.cart.romSize) {
			return true;
		}
		if (sg.cart.ram && address >= 0x8000 && address <= sg.cart.ramEnd) {
			sg.cart.ram[(address - 0x8000) & sg.cart.ramMask] = data;
			return true;
		}
		return false;
	case SG_BOARD_TAIWAN_A:
		if (address >= 0x2000 && address <= 0x3fff) {
			sg.cart.ram[(address - 0x2000) & sg.cart.ramMask] = data;
			return true;
		}
		return address < sg.cart.romSize;
	default:
		if (address < 0xbfff) {
			return true;
		}
		if (address >= 0xc000) {
			sg.cart.ram[(address - 0xc000) & sg.cart.ramMask] = data;
			return true;
		}
		return false;
	}
}

// The pads: read when the port is.

static u8 padRead(unsigned n) {
	u8 held = sg.pads[n];
	bool up = held & SG_UP, down = held & SG_DOWN, left = held & SG_LEFT, right = held & SG_RIGHT;
	if (!(up & down)) {
		sg.pad[n].yHold = 0, sg.pad[n].upLatch = up, sg.pad[n].downLatch = down;
	} else if (!sg.pad[n].yHold) {
		u8 swapped = sg.pad[n].upLatch;
		sg.pad[n].yHold = 1, sg.pad[n].upLatch = sg.pad[n].downLatch, sg.pad[n].downLatch = swapped;
	}
	if (!(left & right)) {
		sg.pad[n].xHold = 0, sg.pad[n].leftLatch = left, sg.pad[n].rightLatch = right;
	} else if (!sg.pad[n].xHold) {
		u8 swapped = sg.pad[n].leftLatch;
		sg.pad[n].xHold = 1, sg.pad[n].leftLatch = sg.pad[n].rightLatch, sg.pad[n].rightLatch = swapped;
	}
	u8 data = 0xff;
	data &= (u8) ~(sg.pad[n].upLatch << 0 | sg.pad[n].downLatch << 1 | sg.pad[n].leftLatch << 2 | sg.pad[n].rightLatch << 3);
	data &= (u8) ~(!!(held & SG_1) << 4 | !!(held & SG_2) << 5);
	return data;
}

// The Z80's bus.

static u8 cpuRead(u16 address) {
	u8 data = 0xff;
	if (cartRead(address, &data)) {
		return data;
	}
	if (address >= 0xc000) {
		data = sg.ram[address & 0x3ff];
	}
	return data;
}

static void cpuWrite(u16 address, u8 data) {
	if (cartWrite(address, data)) {
		return;
	}
	if (address >= 0xc000) {
		sg.ram[address & 0x3ff] = data;
	}
}

static u8 cpuIn(u16 address) {
	switch (address >> 6 & 3) {
	case 2:
		return !(address & 1) ? sgVdpDataRead() : sgVdpStatus();
	case 3: {
		u8 output = 0xff;
		if (!(address & 1)) {
			output = (u8) ((padRead(0) & 0x3f) | (padRead(1) & 3) << 6);
		} else {
			output = (u8) ((output & 0xf0) | (padRead(1) >> 2 & 15));
		}
		return output;
	}
	}
	return 0xff;
}

static void cpuOut(u16 address, u8 data) {
	switch (address >> 6 & 3) {
	case 1:
		sn76489Write(&sg.psg.chip, data);
		return;
	case 2:
		if (!(address & 1)) {
			sgVdpDataWrite(data);
		} else {
			sgVdpControl(data);
		}
		return;
	}
}

#define z80 sg.z80
#define Z80_STEP(clocks) cpuStep(clocks)
#define Z80_READ(address) cpuRead(address)
#define Z80_FETCH(address) cpuRead(address)
#define Z80_WRITE(address, data) cpuWrite((address), (data))
#define Z80_IN(address) cpuIn(address)
#define Z80_OUT(address, data) cpuOut((address), (data))
#include "../z80.inc"
#undef z80

void sgRunFrame(void) {
	sg.frame = false;
	while (!sg.frame) {
		if (sg.nmiLine) {
			sg.nmiLine = 0;  // edge-sensitive
			z80Nmi();
		}
		if (sg.irqLine) {
			z80Irq(0xff);  // level-sensitive
		}
		z80Instruction();
	}
}

void sgPower(void) {
	z80Power(MOSFET_NMOS);
	threadFrequency(&sg.cpuThread, sg.colorburst);
	sg.z80.pc = 0x0000;
	sg.nmiLine = sg.irqLine = false;

	sgVdpPower();
	threadFrequency(&sg.vdpThread, sg.colorburst * 3);
	memset(sg.canvas, 0, sizeof(u32) * SG_SCREEN_WIDTH * SG_SCREEN_HEIGHT);
	memset(sg.picture, 0, sizeof(u32) * SG_SCREEN_WIDTH * SG_SCREEN_HEIGHT);

	sn76489Power(&sg.psg.chip);
	threadFrequency(&sg.psgThread, sg.colorburst / 16.0);
	for (int level = 0; level < 15; ++level) {
		sg.psg.volume[level] = pow(2, level * -2.0 / 6.0);
	}
	sg.psg.volume[15] = 0;

	// Each part's clock starts at its place in ares's scheduler.
	sg.cpuThread.clock = 0;
	sg.vdpThread.clock = 1;
	sg.psgThread.clock = 2;
}

static const struct {
	u8 sha256[32];
	u8 board;
	u32 ram;
} sgGames[] = {
#include "games.inc"
};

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

// A memory of ares's: room for a power of two, the rest filled with copies of what there is.
static u8* memoryMake(const u8* data, u32 size, u32* mask) {
	u32 rounded = 1;
	while (rounded < size) {
		rounded <<= 1;
	}
	u8* memory = malloc(rounded);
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

bool sgLoad(const u8* rom, size_t size, int region) {
	void (*psgSample)(double) = sg.psgSample;
	sgUnload();
	sg.psgSample = psgSample;
	if (!size) {
		return false;
	}
	sg.region = (u8) (region == SG_PAL ? SG_PAL : SG_NTSC);
	sg.colorburst = sg.region == SG_PAL ? 4433618.75 * 4.0 / 5.0 : 315.0 / 88.0 * 1000000.0;

	u8 digest[32];
	sha256(rom, size, digest);
	u32 ram = 0;
	for (size_t n = 0; n < sizeof(sgGames) / sizeof(sgGames[0]); ++n) {
		if (!memcmp(sgGames[n].sha256, digest, 32)) {
			sg.cart.board = sgGames[n].board;
			ram = sgGames[n].ram;
		}
	}
	sg.cart.romSize = (u32) size;
	sg.cart.rom = memoryMake(rom, (u32) size, &sg.cart.romMask);
	if (sg.cart.board != SG_BOARD_LINEAR) {
		ram = 8192;
	}
	if (ram) {
		sg.cart.ramSize = ram;
		sg.cart.ram = memoryMake(NULL, ram, &sg.cart.ramMask);
		sg.cart.ramEnd = ram == 32768 ? 0xffff : 0xbfff;
	}

	memset(sg.ram, 0xff, sizeof(sg.ram));
	sg.canvas = calloc(SG_SCREEN_WIDTH * SG_SCREEN_HEIGHT, sizeof(u32));
	sg.picture = calloc(SG_SCREEN_WIDTH * SG_SCREEN_HEIGHT, sizeof(u32));
	sgPower();
	return true;
}

void sgUnload(void) {
	free(sg.cart.rom);
	free(sg.cart.ram);
	free(sg.canvas);
	free(sg.picture);
	memset(&sg, 0, sizeof(sg));
}

u32 sgColor(u32 index) {
	static const u32 colors[16] = {
		0x000000, 0x000000, 0x21c842, 0x5edc78, 0x5455ed, 0x7d76fc, 0xd4524d, 0x42ebf5,
		0xfc5554, 0xff7978, 0xd4c154, 0xe6ce80, 0x21b03b, 0xc95bba, 0xcccccc, 0xffffff,
	};
	return colors[index & 15];
}
