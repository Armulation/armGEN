/* Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */

// ymfuzz seed samples: arqGEN's YM2413 given random register writes between samples, printing a hash
// of what it played, to compare with ares's (tools/ref/ymref.cpp).
#include "../src/ym2413.h"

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
	static struct Ym2413 chip;
	ym2413Power(&chip);
	for (uint64_t n = 0; n < count; ++n) {
		uint32_t r = next();
		if (r % 5 == 0) {
			uint32_t a = next();
			ym2413Address(&chip, (u8) (a % 4 ? (a >> 8) % 0x40 : a >> 8));
			ym2413Write(&chip, (u8) (next() >> 4));
		}
		int mix = ym2413Clock(&chip);
		hash = (hash ^ (uint32_t) mix) * 1099511628211ull;
		if ((n + 1) % 100000 == 0 || n + 1 == count) {
			printf("%llu %d %016llx\n", (unsigned long long) (n + 1), mix, (unsigned long long) hash);
		}
	}
	return 0;
}
