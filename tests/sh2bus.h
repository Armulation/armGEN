/* Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */

// The machine tests/sh2fuzz.c and tools/ref/sh2ref.cpp both run an SH-2 in: 64 KiB of RAM filled from a
// seed and mirrored through the address space. Every access and clock goes into one hash.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static uint8_t fuzzRam[65536];
static uint64_t fuzzHash = 14695981039346656037ull, fuzzRandom, fuzzClock;
static int fuzzTrace;

static inline void fuzzMix(uint64_t value) {
	if (fuzzTrace) printf("  %016llx\n", (unsigned long long) value);
	fuzzHash = (fuzzHash ^ value) * 1099511628211ull;
}

static inline uint32_t fuzzNext(void) {
	fuzzRandom = fuzzRandom * 6364136223846793005ull + 1442695040888963407ull;
	return (uint32_t) (fuzzRandom >> 33);
}

static inline void fuzzSeed(uint64_t seed) {
	fuzzRandom = seed;
	for (int i = 0; i < 65536; ++i) {
		fuzzRam[i] = (uint8_t) fuzzNext();
	}
}

static inline void fuzzStep(uint32_t clocks) {
	fuzzClock += clocks;
	fuzzMix(1ull << 40 | clocks);
}

static inline uint32_t fuzzRead(int size, uint32_t address) {
	uint32_t data = 0;
	for (int i = 0; i < size; ++i) {
		data = data << 8 | fuzzRam[(address + (uint32_t) i) & 65535];
	}
	fuzzMix(0x300000000000ull | (uint64_t) size << 36 | address);
	return data;
}

static inline void fuzzWrite(int size, uint32_t address, uint32_t data) {
	if (size < 4) {
		data &= (1u << size * 8) - 1;
	}
	fuzzMix((0x400000000000ull | (uint64_t) size << 36 | address) ^ (uint64_t) data << 13);
	for (int i = 0; i < size; ++i) {
		fuzzRam[(address + (uint32_t) i) & 65535] = (uint8_t) (data >> (size - 1 - i) * 8);
	}
}

// An address for a register: mostly somewhere an instruction can do something with.
static inline uint32_t fuzzAddress(void) {
	uint32_t r = fuzzNext(), kind = r % 20, low = fuzzNext();
	if (kind < 8) return low & 0xffff;
	if (kind < 11) return 0x20000000 | (low & 0xffff);
	if (kind < 13) return 0xfffffe00 | (low & 0x1ff);
	if (kind < 14) return 0x40000000 | (low & 0xffff);
	if (kind < 15) return 0x60000000 | (low & 0xffff);
	if (kind < 16) return 0xc0000000 | (low & 0xfff);
	return low << 1 ^ r;
}

// What the two programs do the same way: FUZZ_* are theirs.
#define FUZZ_RUN(count, trace) \
	for (uint64_t n = 0; n < count; n++) { \
		uint32_t r = fuzzNext(); \
		fuzzTrace = n >= trace; \
		if ((r >> 20) % 40 == 0) { \
			for (int i = 0; i < 16; i++) if (fuzzNext() % 3 == 0) FUZZ_R(i) = fuzzAddress(); \
			if (fuzzNext() % 4 == 0) FUZZ_GBR = fuzzAddress(); \
			if (fuzzNext() % 4 == 0) FUZZ_VBR = fuzzAddress() & ~3u; \
			if (fuzzNext() % 64 == 0) for (int i = 0; i < 65536; i++) fuzzRam[i] = (uint8_t) fuzzNext(); \
			if (fuzzNext() % 8 == 0) FUZZ_IO(0xfffffe92, fuzzNext() & 0xcf); \
			if (!FUZZ_SLOT) FUZZ_PC = (fuzzNext() % 4 ? fuzzNext() & 0xfffe : fuzzAddress() & ~1u) + 4; \
		} \
		if (r % 97 == 0) FUZZ_DREQ(r >> 8 & 1) = r >> 9 & 1; \
		if (r % 211 == 0) FUZZ_STEP(1 + (r >> 8) % 500); \
		FUZZ_INSTRUCTION(); \
		if (n >= trace || (n + 1) % 100000 == 0) show(n); \
	}
