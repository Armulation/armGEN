/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#ifndef ARQ_GEN_Z80_H
#define ARQ_GEN_Z80_H

#include "common.h"

// Zilog Z80: its registers. The instructions are in z80.inc, built into each machine that has one
// with that machine's bus and clock.

_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, "the register pairs are laid out for a little-endian host");

union Z80Pair {
	u16 word;
	struct {
		u8 lo, hi;
	} byte;
};

// CMOS: out (c) writes 0x00. NMOS: out (c) writes 0xff, and an interrupt during "ld a,i" or "ld a,r"
// clears PF. (As ares has them.)
enum { MOSFET_CMOS, MOSFET_NMOS };
enum { PREFIX_HL, PREFIX_IX, PREFIX_IY };

struct Z80 {
	u8 mosfet, prefix;
	// AF's low byte is only the flags while they are packed (z80PackFlags): they are kept apart below.
	union Z80Pair af, af_, bc, bc_, de, de_, hl, hl_, ix, iy, ir, wz;
	u16 sp, pc;
	u8 cf, nf, pf, xf, hf, yf, zf, sf;
	u8 ei;    // "ei" executed last
	u8 p;     // "ld a,i" or "ld a,r" executed last
	u8 q;     // an opcode that updated the flags executed last
	u8 halt;  // "halt" executed
	u8 iff1, iff2;
	u8 im;    // interrupt mode (0-2)
};

#endif
