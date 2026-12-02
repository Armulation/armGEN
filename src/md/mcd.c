/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#include "mcd.h"

#include <string.h>

// Sega Mega CD: the CD controller, the graphics chip and the PCM chip (ares/md/mcd). UNFINISHED: see mcd.h.

struct Mcd mcd;

// The CD controller, a Sanyo LC8951x: one that never meets a read error.

#define cdc mcd.cdc

// Whenever the state of its interrupt line may have changed.
static void cdcPoll(void) {
	bool pending = false;
	pending |= cdc.irq.decoder.enable && cdc.irq.decoder.pending;
	pending |= cdc.irq.transfer.enable && cdc.irq.transfer.pending;
	pending |= cdc.irq.command.enable && cdc.irq.command.pending;
	if (pending) {
		mcdIrqRaise(&cdc.irq.line);
	} else {
		mcdIrqLower(&cdc.irq.line);
	}
}

void mcdCdcClock(void) {
	cdc.stopwatch = (cdc.stopwatch + 1) & 0xfff;
}

static inline u8 bcd(unsigned value) {
	return (u8) (value / 10 << 4 | value % 10);
}

void mcdCdcDecode(i32 sector) {
	u8 data[2352];
	if (!cdc.decoder.enable || !mcdDiscRead(sector, data)) {
		return;
	}
	// The time of the sector, counted from two seconds before the first (a time before that counts
	// back from a hundred minutes; one out of range is 0:0 and frame 255, as an empty MSF of ares is).
	i32 time = sector + 150;
	if (time < 0) {
		time += 100 * 60 * 75;
	}
	u32 minute = 0, second = 0, frame = 0xff;
	if (time >= 0 && time < 100 * 60 * 75) {
		minute = (u32) time / (75 * 60) % 100, second = (u32) time / 75 % 60, frame = (u32) time % 75;
	}
	cdc.header.minute = bcd(minute);
	cdc.header.second = bcd(second);
	cdc.header.frame = bcd(frame);
	cdc.header.mode = 0x01;

	cdc.decoder.valid = 1;
	cdc.irq.decoder.pending = 1;
	cdcPoll();

	if (cdc.control.writeRequest) {
		cdc.transfer.pointer += 2352;
		cdc.transfer.target += 2352;
		// The sync pattern goes at the tail, not the head.
		for (u32 index = 0; index < 12; index += 2) {
			cdc.ram[(cdc.transfer.pointer + index + 2340) >> 1 & 0x1fff] = (u16) (data[index] << 8 | data[index + 1]);
		}
		for (u32 index = 0; index < 2340; index += 2) {
			cdc.ram[(cdc.transfer.pointer + index) >> 1 & 0x1fff] = (u16) (data[12 + index] << 8 | data[13 + index]);
		}
	}
}

static void transferStop(void) {
	cdc.transfer.active = 0;
	cdc.transfer.busy = 0;
	cdc.transfer.ready = 0;
}

static void transferComplete(void) {
	cdc.transfer.active = 0;
	cdc.transfer.busy = 0;
	cdc.transfer.ready = 0;
	cdc.transfer.completed = 1;
	cdc.irq.transfer.pending = 1;
	cdcPoll();
}

static void transferStart(void) {
	if (!cdc.transfer.enable) {
		return;
	}
	cdc.transfer.active = 1;
	cdc.transfer.busy = 1;
	cdc.transfer.ready = cdc.transfer.destination == 2 || cdc.transfer.destination == 3;
	cdc.transfer.completed = 0;
	cdc.irq.transfer.pending = 0;
	cdcPoll();
}

// Two bytes counted off the length, each of which can end the transfer.
static inline void transferCount(void) {
	for (int n = 0; n < 2; ++n) {
		bool done = !cdc.transfer.length;
		cdc.transfer.length = (cdc.transfer.length - 1) & 0xfff;
		if (done) {
			transferComplete();
		}
	}
}

void mcdCdcTransferDma(void) {
	if (!cdc.transfer.active) {
		return;
	}
	if (cdc.transfer.destination != 4 && cdc.transfer.destination != 5 && cdc.transfer.destination != 7) {
		return;
	}
	u16 data = cdc.ram[cdc.transfer.source >> 1 & 0x1fff];
	switch (cdc.transfer.destination) {
	case 4:  // the PCM chip's RAM, the 4 KiB bank selected
		mcdPcmWrite(0x1000 | (cdc.transfer.address >> 1 & 0xfff) | 1, (u8) (data >> 8));
		mcdPcmWrite(0x1000 | (cdc.transfer.address >> 1 & 0xfff) | 0, (u8) data);
		cdc.transfer.address = (cdc.transfer.address + 2) & 0x7ffff;  // two writes of a byte each time
		break;
	case 5:  // program RAM
		mcdWrite(1, 1, cdc.transfer.address & 0x7fffe, data);
		break;
	case 7:  // word RAM
		if (mcd.io.wramMode == 0) {
			mcdWrite(1, 1, 0x080000 | (cdc.transfer.address & 0x3fffe), data);
		} else {
			mcdWrite(1, 1, 0x0c0000 | (cdc.transfer.address & 0x1fffe), data);
		}
		break;
	}
	cdc.transfer.address = (cdc.transfer.address + 2) & 0x7ffff;
	cdc.transfer.source += 2;
	transferCount();
}

u16 mcdCdcTransferRead(void) {
	if (!cdc.transfer.ready) {
		return 0xffff;
	}
	u16 data = cdc.ram[cdc.transfer.source >> 1 & 0x1fff];
	cdc.transfer.source += 2;
	transferCount();
	return data;
}

u8 mcdCdcRead(void) {
	u8 data = 0;
	switch (cdc.address) {
	case 0x0:  // COMIN: command input
		if (cdc.command.empty) {
			data = 0xff;
			break;
		}
		data = cdc.command.fifo[cdc.command.read];
		cdc.command.read = (cdc.command.read + 1) & 7;
		if (cdc.command.read == cdc.command.write) {
			cdc.command.empty = 1;
			cdc.irq.command.pending = 0;
			cdcPoll();
		}
		break;
	case 0x1:  // IFSTAT: interface status
		data = (u8) (!cdc.status.active << 0 | !cdc.transfer.active << 1 | !cdc.status.busy << 2 | !cdc.transfer.busy << 3 | 1 << 4 |
		             !cdc.irq.decoder.pending << 5 | !cdc.irq.transfer.pending << 6 | !cdc.irq.command.pending << 7);
		break;
	case 0x2:  // DBCL: data byte counter
		data = (u8) cdc.transfer.length;
		break;
	case 0x3:  // DBCH
		data = (u8) (cdc.transfer.length >> 8 & 15);
		break;
	case 0x4:  // HEAD0-3: the header, or the subheader
		data = cdc.control.head == 0 ? cdc.header.minute : cdc.subheader.file;
		break;
	case 0x5:
		data = cdc.control.head == 0 ? cdc.header.second : cdc.subheader.channel;
		break;
	case 0x6:
		data = cdc.control.head == 0 ? cdc.header.frame : cdc.subheader.submode;
		break;
	case 0x7:
		data = cdc.control.head == 0 ? cdc.header.mode : cdc.subheader.coding;
		break;
	case 0x8:  // PTL: block pointer
		data = (u8) cdc.transfer.pointer;
		break;
	case 0x9:  // PTH
		data = (u8) (cdc.transfer.pointer >> 8);
		break;
	case 0xa:  // WAL: write address
		data = (u8) cdc.transfer.target;
		break;
	case 0xb:  // WAH
		data = (u8) (cdc.transfer.target >> 8);
		break;
	case 0xc:  // STAT0: no errors; CRCOK while the decoder is on
		data = (u8) (cdc.decoder.enable << 7);
		break;
	case 0xd:  // STAT1: no errors reading the header
		data = 0;
		break;
	case 0xe:  // STAT2
		data = (u8) (cdc.decoder.form << 2 | cdc.decoder.mode << 3);
		break;
	case 0xf:  // STAT3
		data = (u8) (!cdc.decoder.valid << 7);
		cdc.decoder.valid = 0;
		cdc.irq.decoder.pending = 0;
		cdcPoll();
		break;
	}
	// Reading COMIN doesn't move the address on.
	if (cdc.address) {
		cdc.address = (cdc.address + 1) & 31;
	}
	return data;
}

void mcdCdcWrite(u8 data) {
	switch (cdc.address) {
	case 0x0:  // SBOUT: status byte output
		if (cdc.status.wait && cdc.transfer.busy) {
			break;
		}
		if (cdc.status.read == cdc.status.write && !cdc.status.empty) {
			cdc.status.read = (cdc.status.read + 1) & 7;
		}
		cdc.status.fifo[cdc.status.write] = data;
		cdc.status.write = (cdc.status.write + 1) & 7;
		cdc.status.empty = 0;
		cdc.status.active = 1;
		cdc.status.busy = 1;
		break;
	case 0x1:  // IFCTRL
		cdc.status.enable = BIT(data, 0);
		cdc.transfer.enable = BIT(data, 1);
		cdc.status.wait = !BIT(data, 2);
		cdc.transfer.wait = !BIT(data, 3);
		cdc.control.commandBreak = !BIT(data, 4);
		cdc.irq.decoder.enable = BIT(data, 5);
		cdc.irq.transfer.enable = BIT(data, 6);
		cdc.irq.command.enable = BIT(data, 7);
		cdcPoll();
		// A transfer is abandoned if data output is turned off.
		if (!cdc.transfer.enable) {
			transferStop();
		}
		break;
	case 0x2:  // DBCL
		cdc.transfer.length = (u16) ((cdc.transfer.length & 0xf00) | data);
		break;
	case 0x3:  // DBCH
		cdc.transfer.length = (u16) ((cdc.transfer.length & 0x0ff) | (data & 15) << 8);
		break;
	case 0x4:  // DACL: data address counter
		cdc.transfer.source = (u16) ((cdc.transfer.source & 0xff00) | data);
		break;
	case 0x5:  // DACH
		cdc.transfer.source = (u16) ((cdc.transfer.source & 0x00ff) | data << 8);
		break;
	case 0x6:  // DTRG: data trigger
		transferStart();
		break;
	case 0x7:  // DTACK
		cdc.irq.transfer.pending = 0;
		cdcPoll();
		break;
	case 0x8:  // WAL
		cdc.transfer.target = (u16) ((cdc.transfer.target & 0xff00) | data);
		break;
	case 0x9:  // WAH
		cdc.transfer.target = (u16) ((cdc.transfer.target & 0x00ff) | data << 8);
		break;
	case 0xa:  // CTRL0
		cdc.control.pCodeCorrection = BIT(data, 0);
		cdc.control.qCodeCorrection = BIT(data, 1);
		cdc.control.writeRequest = BIT(data, 2);
		cdc.control.erasureRequest = BIT(data, 3);
		cdc.control.autoCorrection = BIT(data, 4);
		cdc.control.errorCorrection = BIT(data, 5);
		cdc.control.edcCorrection = BIT(data, 6);
		cdc.decoder.enable = BIT(data, 7);
		cdc.decoder.mode = cdc.control.mode;
		cdc.decoder.form = cdc.control.form & cdc.control.autoCorrection;
		break;
	case 0xb:  // CTRL1
		cdc.control.head = BIT(data, 0);
		cdc.control.modeByteCheck = BIT(data, 1);
		cdc.control.form = BIT(data, 2);
		cdc.control.mode = BIT(data, 3);
		cdc.control.correctionWrite = BIT(data, 4);
		cdc.control.descramble = BIT(data, 5);
		cdc.control.syncDetection = BIT(data, 6);
		cdc.control.syncInterrupt = BIT(data, 7);
		cdc.decoder.mode = cdc.control.mode;
		cdc.decoder.form = cdc.control.form & cdc.control.autoCorrection;
		break;
	case 0xc:  // PTL
		cdc.transfer.pointer = (u16) ((cdc.transfer.pointer & 0xff00) | data);
		break;
	case 0xd:  // PTH
		cdc.transfer.pointer = (u16) ((cdc.transfer.pointer & 0x00ff) | data << 8);
		break;
	case 0xe:  // CTRL2
		cdc.control.statusTrigger = BIT(data, 0);
		cdc.control.statusControl = BIT(data, 1);
		cdc.control.erasureCorrection = BIT(data, 2);
		break;
	case 0xf:  // RESET
		cdc.status.active = 0;
		cdc.transfer.active = 0;
		cdc.status.busy = 0;
		cdc.transfer.busy = 0;
		cdc.irq.decoder.pending = 0;
		cdc.irq.transfer.pending = 0;
		cdc.irq.command.pending = 0;
		cdc.status.enable = 0;
		cdc.transfer.enable = 0;
		cdc.status.wait = 1;
		cdc.transfer.wait = 1;
		cdc.irq.decoder.enable = 0;
		cdc.irq.transfer.enable = 0;
		cdc.irq.command.enable = 0;
		memset(&cdc.control, 0, sizeof(cdc.control));
		cdc.control.commandBreak = 1;
		cdc.decoder.enable = 0;
		cdc.decoder.form = 0;
		cdc.decoder.mode = 0;
		memset(&cdc.header, 0, sizeof(cdc.header));
		memset(&cdc.subheader, 0, sizeof(cdc.subheader));
		transferStop();
		cdcPoll();
		break;
	}
	// Writing SBOUT doesn't move the address on.
	if (cdc.address) {
		cdc.address = (cdc.address + 1) & 31;
	}
}

void mcdCdcPower(void) {
	memset(&cdc, 0, sizeof(cdc));
	cdc.command.empty = 1;
	cdc.status.empty = 1;
}

#undef cdc

// The graphics chip: it rotates and scales stamps into an image in word RAM, a line at a time.

#define gpu mcd.gpu

static inline u32 gpuRead(u32 address) {
	address &= 0x7ffff;
	return mcd.wram[address >> 2] >> (12 - ((address & 3) << 2)) & 15;
}

static inline void gpuWrite(u32 address, u32 data) {
	address &= 0x7ffff;
	u32 shift = 12 - ((address & 3) << 2);
	mcd.wram[address >> 2] = (u16) ((mcd.wram[address >> 2] & ~(15u << shift)) | (data & 15) << shift);
}

static void gpuRender(u32 address, u32 width) {
	u32 stampShift = 4;
	u32 mapShift = 4u << gpu.stamp.map.size;
	u32 indexMask = 0x7ff;
	u32 pixelOffsetMask = 0x0f;
	if (gpu.stamp.tile.size) {
		stampShift++;
		mapShift--;
		indexMask &= ~3u;
		pixelOffsetMask |= 0x10;
	}
	u32 imageWidth = ((gpu.image.vcells + 1u) << 6) & 0x7ffff;
	u32 mapMask = !gpu.stamp.map.size ? 0x07ffff : 0x7fffff;

	// 13.3 fixed point made 13.11.
	u32 x = ((u32) mcd.wram[gpu.vector.address] << 8) & 0xffffff;
	gpu.vector.address = (gpu.vector.address + 1) & 0x1ffff;
	u32 y = ((u32) mcd.wram[gpu.vector.address] << 8) & 0xffffff;
	gpu.vector.address = (gpu.vector.address + 1) & 0x1ffff;
	i16 xstep = (i16) mcd.wram[gpu.vector.address];
	gpu.vector.address = (gpu.vector.address + 1) & 0x1ffff;
	i16 ystep = (i16) mcd.wram[gpu.vector.address];
	gpu.vector.address = (gpu.vector.address + 1) & 0x1ffff;

	while (width--) {
		if (gpu.stamp.repeat) {
			x &= mapMask;
			y &= mapMask;
		}
		u32 output = 0;
		if (!((x | y) & ~mapMask)) {
			u32 xtrunc = x >> 11, ytrunc = y >> 11;
			u32 xstamp = xtrunc >> stampShift, ystamp = ytrunc >> stampShift;
			u16 mapEntry = mcd.wram[(gpu.stamp.map.address + (ystamp << mapShift) + xstamp) & 0x1ffff];
			u32 index = mapEntry & indexMask;
			bool lroll = BIT(mapEntry, 13);  // 90 degrees
			bool hroll = BIT(mapEntry, 14);  // 180 degrees
			bool hflip = BIT(mapEntry, 15);
			if (index) {
				if (hflip) {
					xtrunc = ~xtrunc;
				}
				if (hroll) {
					xtrunc = ~xtrunc;
					ytrunc = ~ytrunc;
				}
				if (lroll) {
					u32 t = xtrunc;
					xtrunc = ~ytrunc;
					ytrunc = t;
				}
				u32 xpixel = xtrunc & pixelOffsetMask, ypixel = ytrunc & pixelOffsetMask;
				output = gpuRead(index << 8 | (xpixel & ~7u) << stampShift | ypixel << 3 | (xpixel & 7));
			}
		}
		u32 input = gpuRead(address);
		switch (mcd.io.wramPriority) {
		case 1:
			output = input ? input : output;
			break;
		case 2:
			output = output ? output : input;
			break;
		case 3:
			output = input;
			break;
		}
		gpuWrite(address, output);
		address = (address + 1) & 0x7ffff;
		if (!(address & 7)) {
			address = (address + imageWidth - 8) & 0x7ffff;
		}
		x = (x + (u32) (i32) xstep) & 0xffffff;
		y = (y + (u32) (i32) ystep) & 0xffffff;
	}
}

void mcdGpuStep(u32 clocks) {
	if (!gpu.active) {
		return;
	}
	gpu.counter += clocks;
	while (gpu.counter >= gpu.period) {
		gpu.counter -= gpu.period;
		gpuRender(gpu.image.address, gpu.image.hdots);
		gpu.image.address = (gpu.image.address + 8) & 0x7ffff;
		if (!--gpu.image.vdots) {
			gpu.active = 0;
			mcdIrqRaise(&gpu.irq);
			break;
		}
	}
}

void mcdGpuStart(void) {
	if (mcd.io.wramMode) {
		return;  // only with word RAM in its 2 Mbit mode
	}
	gpu.active = 1;
	gpu.period = 5u * gpu.image.hdots;
	gpu.counter = 0;
	gpu.image.address = ((gpu.image.base << 1) + gpu.image.offset) & 0x7ffff;
	gpu.vector.address = (gpu.vector.base >> 1) & 0x1ffff;
	gpu.stamp.map.address = gpu.stamp.map.base >> 1;
	if (gpu.stamp.map.size == 0 && gpu.stamp.tile.size == 0) {
		gpu.stamp.map.address &= 0x1ff00;
	}
	if (gpu.stamp.map.size == 0 && gpu.stamp.tile.size == 1) {
		gpu.stamp.map.address &= 0x1ffc0;
	}
	if (gpu.stamp.map.size == 1 && gpu.stamp.tile.size == 0) {
		gpu.stamp.map.address &= 0x10000;
	}
	if (gpu.stamp.map.size == 1 && gpu.stamp.tile.size == 1) {
		gpu.stamp.map.address &= 0x1c000;
	}
}

void mcdGpuPower(void) {
	memset(&gpu, 0, sizeof(gpu));
}

#undef gpu

// The PCM chip, a Ricoh RF5C164: eight channels of 8-bit samples from its own 64 KiB.

#define pcm mcd.pcm

static inline i32 clamp16(i32 x) {
	return x > 32767 ? 32767 : x < -32768 ? -32768 : x;
}

void mcdPcmClock(void) {
	i32 left = 0, right = 0;
	for (int n = 0; pcm.io.enable && n < 8; ++n) {
		if (!pcm.channels[n].enable) {
			continue;
		}
		i32 data = pcm.ram[pcm.channels[n].address >> 11 & 0xffff];
		if (data == 0xff) {  // the loop mark
			pcm.channels[n].address = (u32) pcm.channels[n].loop << 11;
			data = pcm.ram[pcm.channels[n].loop];
			if (data == 0xff) {
				continue;  // a loop of nothing: silence
			}
		} else {
			pcm.channels[n].address = (pcm.channels[n].address + pcm.channels[n].step) & 0x7ffffff;
		}
		data = data & 0x80 ? +(data & 0x7f) : -(data & 0x7f);
		left += data * pcm.channels[n].envelope * (pcm.channels[n].pan & 15) >> 5;
		right += data * pcm.channels[n].envelope * (pcm.channels[n].pan >> 4) >> 5;
	}
	// The DAC takes ten bits.
	left = clamp16(left) >> 2 & ~15;
	right = clamp16(right) >> 2 & ~15;
	if (mcd.pcmSample) {
		mcd.pcmSample(left / 32768.0, right / 32768.0);
	}
}

u8 mcdPcmRead(u32 address, u8 data) {
	address &= 0x1fff;
	if (address >= 0x1000) {
		return pcm.ram[pcm.io.bank << 12 | (address & 0xfff)];
	}
	if (address >= 0x0010 && address <= 0x001f) {
		u16 offset = (u16) (pcm.channels[address >> 1 & 7].address >> 11);
		return (u8) (address & 1 ? offset >> 8 : offset);
	}
	(void) data;
	return 0xff;
}

void mcdPcmWrite(u32 address, u8 data) {
	address &= 0x1fff;
	if (address >= 0x1000) {
		pcm.ram[pcm.io.bank << 12 | (address & 0xfff)] = data;
		return;
	}
	__typeof__(pcm.channels[0])* channel = &pcm.channels[pcm.io.channel];
	switch (address) {
	case 0x0:  // ENV
		channel->envelope = data;
		break;
	case 0x1:  // PAN
		channel->pan = data;
		break;
	case 0x2:  // FDL
		channel->step = (u16) ((channel->step & 0xff00) | data);
		break;
	case 0x3:  // FDH
		channel->step = (u16) ((channel->step & 0x00ff) | data << 8);
		break;
	case 0x4:  // LSL
		channel->loop = (u16) ((channel->loop & 0xff00) | data);
		break;
	case 0x5:  // LSH
		channel->loop = (u16) ((channel->loop & 0x00ff) | data << 8);
		break;
	case 0x6:  // ST
		channel->start = data;
		if (!channel->enable) {
			channel->address = (u32) channel->start << 19;
		}
		break;
	case 0x7:  // CTRL
		if (BIT(data, 6)) {
			pcm.io.channel = data & 7;
		} else {
			pcm.io.bank = data & 15;
		}
		pcm.io.enable = BIT(data, 7);
		break;
	case 0x8:  // ONOFF
		for (int n = 0; n < 8; ++n) {
			pcm.channels[n].enable = !(data & 1);
			data >>= 1;
			if (!pcm.channels[n].enable) {
				pcm.channels[n].address = (u32) pcm.channels[n].start << 19;
			}
		}
		break;
	}
}

void mcdPcmPower(void) {
	memset(&pcm, 0, sizeof(pcm));
	for (int n = 0; n < 8; ++n) {
		pcm.channels[n].pan = 0xff;
	}
}

#undef pcm
