/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#include "memory.h"

#include <stdlib.h>
#include <string.h>

u32 memoryMirror(u32 address, u32 size) {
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

u8* memoryMake(const u8* data, u32 size, u32* mask) {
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
		memory[address] = memory[memoryMirror(address, size)];
	}
	*mask = rounded - 1;
	return memory;
}
