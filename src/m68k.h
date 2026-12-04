/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#ifndef ARQ_GEN_M68K_H
#define ARQ_GEN_M68K_H

#include "common.h"

// Motorola MC68000: its registers. The instructions are in m68k.inc, built into each machine that
// has one with that machine's bus and clock.

struct M68000 {
	struct {
		u32 d[8];  // data registers
		u32 a[8];  // address registers (a7 = s ? ssp : usp)
		u32 sp;    // the inactive stack pointer (s ? usp : ssp)
		u32 pc;
		bool c, v, z, n, x;
		u8 i;      // interrupt mask
		bool s;    // supervisor mode
		bool t;    // trace mode
		u16 irc;   // the instruction prefetched from external memory
		u16 ir;    // the instruction being decoded
		u16 ird;   // the instruction being executed
		bool stop, reset;
	} r;
};

enum {
	M68K_VECTOR_LEVEL1 = 25, M68K_VECTOR_LEVEL2, M68K_VECTOR_LEVEL3, M68K_VECTOR_LEVEL4, M68K_VECTOR_LEVEL5, M68K_VECTOR_LEVEL6,
	M68K_VECTOR_LEVEL7,
};

#endif
