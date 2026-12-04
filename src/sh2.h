/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#ifndef ARQ_GEN_SH2_H
#define ARQ_GEN_SH2_H

#include "common.h"

#if __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "the SH-2's MAC register and cache lines are laid out for a little-endian host"
#endif

// Hitachi SH-2, as the SH7604 with its built-in peripherals (ares/component/processor/sh2).

// What the next instruction is to a branch: nothing, its delay slot, or the one after the slot.
enum { SH2_BRANCH_STEP, SH2_BRANCH_SLOT, SH2_BRANCH_TAKE };
// What an instruction touches (shKind): more than the registers, the registers only, or the registers only
// when it isn't in a delay slot (a branch, which is an illegal instruction there).
enum { SH2_KIND_OTHER, SH2_KIND_REGISTERS, SH2_KIND_REGISTERS_OUTSIDE_SLOT };

enum {
	SH2_RESET_COLD = 1 << 0,
	SH2_RESET_WARM = 1 << 1,
	SH2_ADDRESS_ERROR_CPU = 1 << 2,
	SH2_ADDRESS_ERROR_DMA = 1 << 3,
};

struct SH2Registers {
	u32 R[16];
	u32 PC, PR, GBR, VBR;
	union {
		u64 MAC;
		struct {
			u32 MACL, MACH;
		};
	};
	u32 CCR;
	struct {
		u32 T, S, I, Q, M;
	} SR;
	u32 PPC; // where a delayed branch goes
	u32 PPM; // SH2_BRANCH_*
	u32 ET; // an exception was taken (SLEEP ends)
	u32 ID; // no interrupt before the next instruction
};

union SH2CacheLine {
	u8 bytes[16];
	u16 words[8];
	u32 longs[4];
};

struct SH2 {
	struct SH2Registers regs;
	u32 exceptions;
	struct SH2Cache {
		u8 lrus[64];
		u32 tags[4 * 64];
		union SH2CacheLine lines[4 * 64];
		u8 enable, disableCode, disableData;
		u8 twoWay; // 0 = four ways, 2 = two (ways 2 and 3)
		u8 waySelect;
		u8 lruSelect[64];
		u8 lruUpdate[4][64];
		u32 changes;  // tags changed, counted (compiled code that fetches finds its lines still there)
	} cache;
#include "sh7604-regs.h"
	struct SH2* link; // the processor on the other end of the serial line
	u32 accesses;     // writes and on-chip reads, counted (a wait that turns unchanged has none)
};

#endif
