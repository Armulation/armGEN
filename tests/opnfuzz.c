/* Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */

// opnfuzz seed samples: arqGEN's YM2612 given random register writes between samples, printing a hash
// of what it played, to compare with ares's (tools/ref/opnref.cpp).
#include "../src/ym2612.h"

#include <stdio.h>
#include <stdlib.h>

static uint64_t fuzzRandom;

static uint32_t next(void) {
	fuzzRandom = fuzzRandom * 6364136223846793005ull + 1442695040888963407ull;
	return (uint32_t) (fuzzRandom >> 33);
}

int main(int argc, char** argv) {
	if (argc != 3) {
		return 2;
	}
	fuzzRandom = strtoull(argv[1], NULL, 10);
	uint64_t count = strtoull(argv[2], NULL, 10), hash = 14695981039346656037ull;
	static struct Ym2612 chip;
	ym2612Power(&chip);
	for (uint64_t n = 0; n < count; ++n) {
		uint32_t r = next();
		if (r % 4 == 0) {
			// Mostly the registers that exist, sometimes any; now and then a restart.
			uint32_t a = next();
			ym2612WriteAddress(&chip, (u16) ((a % 8 ? 0x20 + (a >> 8) % 0x98 : a >> 8 & 0xff) | (a >> 20 & 1) << 8));
			ym2612WriteData(&chip, (u8) (next() >> 4));
		}
		if (r % 500000 == 7) {
			ym2612Power(&chip);
		}
		i16 out[2];
		ym2612Clock(&chip, out);
		hash = (hash ^ (uint16_t) out[0]) * 1099511628211ull;
		hash = (hash ^ (uint16_t) out[1]) * 1099511628211ull;
		hash = (hash ^ ym2612ReadStatus(&chip)) * 1099511628211ull;
		if ((n + 1) % 100000 == 0 || n + 1 == count) {
			printf("%llu %d %d %016llx\n", (unsigned long long) (n + 1), out[0], out[1], (unsigned long long) hash);
		}
	}
	return 0;
}
