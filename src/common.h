/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#ifndef ARMGEN_COMMON_H
#define ARMGEN_COMMON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

// One bit, or bits lo to hi, of a value.
#define BIT(x, n) ((unsigned) ((x) >> (n)) & 1u)
#define BITS(x, lo, hi) ((unsigned) ((x) >> (lo)) & ((1u << ((hi) - (lo) + 1)) - 1))

// A part of the machine that keeps its own time, as ares's threads do: clock counts in units of
// 1/(2^63 - 1) second times its frequency's scalar. A part behind another is run until it is strictly
// ahead of it, which is the order ares's cooperative threads run in.
struct Thread {
	u64 clock, scalar;
};

#define THREAD_SECOND ((u64) -1 >> 1)

static inline void threadFrequency(struct Thread* t, double frequency) {
	t->scalar = THREAD_SECOND / (u64) (frequency + 0.5);
}

#endif
