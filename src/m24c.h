/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#ifndef ARQ_GEN_M24C_H
#define ARQ_GEN_M24C_H

#include "common.h"

// Serial EEPROMs on two wires (X24C01 and the M24C family), ares's.

enum {
	M24C_NONE, M24C_X24C01, M24C_M24C01, M24C_M24C02, M24C_M24C04, M24C_M24C08, M24C_M24C16, M24C_M24C32, M24C_M24C64, M24C_M24C65,
	M24C_M24C128, M24C_M24C256, M24C_M24C512,
};

struct M24cLine {
	u8 latch, value;
};

struct M24c {
	struct M24cLine clock, data;  // SCL and SDA
	u8 writable;
	u8 memory[65536];
	u8 idpage[32];
	u8 locked;
	u8 type, mode;
	u8 counter, device, bank, address, input, output, response;
	u8 page[4];
	u8 pending;
};

u32 m24cSize(const struct M24c* m);
void m24cLoad(struct M24c* m, int type);  // erased
void m24cPower(struct M24c* m);
bool m24cRead(const struct M24c* m);
// After one of the lines was set.
void m24cWrite(struct M24c* m);

static inline void m24cSet(struct M24cLine* line, bool data) {
	line->latch = line->value;
	line->value = data;
}

#endif
