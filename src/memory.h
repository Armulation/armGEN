/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#ifndef ARQ_GEN_MEMORY_H
#define ARQ_GEN_MEMORY_H

#include "common.h"

// ares's mirror(): where an address past a memory's size lands in it.
u32 memoryMirror(u32 address, u32 size);
// A memory of ares's: room for a power of two (mask is that less one), 0xff where there is no data
// and the rest filled with copies of what there is. NULL if there is no room.
u8* memoryMake(const u8* data, u32 size, u32* mask);

#endif
