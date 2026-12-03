/* Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */

// sh2fuzz seed instructions: magGEN's SH-2 run on random memory (sh2bus.h), printing its registers and
// a hash of everything it did, to compare with ares's SH-2 doing the same (tools/ref/sh2ref.cpp).
// TRACE=from prints every instruction from that one on.
#include "sh2bus.h"

#include <string.h>

#include "../src/sh2.h"

static void step(struct SH2* S, u32 clocks);
#define SH2_STEP(S, clocks) step(S, clocks)
#define SH2_BUS_READ_BYTE(S, address) fuzzRead(1, address)
#define SH2_BUS_READ_WORD(S, address) fuzzRead(2, address)
#define SH2_BUS_READ_LONG(S, address) fuzzRead(4, address)
#define SH2_BUS_WRITE_BYTE(S, address, data) fuzzWrite(1, address, data)
#define SH2_BUS_WRITE_WORD(S, address, data) fuzzWrite(2, address, data)
#define SH2_BUS_WRITE_LONG(S, address, data) fuzzWrite(4, address, data)
#define SH2_OBSERVE(S, expression) ((u64) (expression))
#define SH2_ONCE(S, statement) \
	do { \
		statement; \
	} while (0)
#include "../src/sh2.inc"

static struct SH2 cpu;

static void step(struct SH2* S, u32 clocks) {
	shFrtRun(S, clocks);
	shWdtRun(S, clocks);
	fuzzStep(clocks);
}

static void show(uint64_t n) {
	const struct SH2Registers* r = &cpu.regs;
	printf("%llu pc=%08x pr=%08x gbr=%08x vbr=%08x mac=%016llx sr=%03x ppc=%08x ppm=%u", (unsigned long long) n, r->PC, r->PR, r->GBR, r->VBR, (unsigned long long) r->MAC,
	       r->SR.T << 0 | r->SR.S << 1 | r->SR.I << 4 | r->SR.Q << 8 | r->SR.M << 9, r->PPC, r->PPM);
	for (int i = 0; i < 16; ++i) {
		printf(" r%d=%08x", i, r->R[i]);
	}
	printf(" dma=%08x,%08x,%06x,%08x,%08x,%06x frc=%04x", cpu.dmac.sar[0], cpu.dmac.dar[0], cpu.dmac.tcr[0], cpu.dmac.sar[1], cpu.dmac.dar[1], cpu.dmac.tcr[1], cpu.frt.frc);
	printf(" clock=%llu hash=%016llx\n", (unsigned long long) fuzzClock, (unsigned long long) fuzzHash);
}

static void instruction(void) {
	shInstruction(&cpu);
	shIntcRun(&cpu);
	shDmacRun(&cpu);
}

#define FUZZ_R(i) cpu.regs.R[i]
#define FUZZ_GBR cpu.regs.GBR
#define FUZZ_VBR cpu.regs.VBR
#define FUZZ_PC cpu.regs.PC
#define FUZZ_SLOT (cpu.regs.PPM != SH2_BRANCH_STEP)
#define FUZZ_IO(address, data) shInternalWriteByte(&cpu, address, (u8) (data))
#define FUZZ_DREQ(c) cpu.dmac.dreq[c]
#define FUZZ_STEP(clocks) step(&cpu, clocks)
#define FUZZ_INSTRUCTION() instruction()

int main(int argc, char** argv) {
	if (argc != 3) {
		return 2;
	}
	uint64_t seed = strtoull(argv[1], NULL, 10), count = strtoull(argv[2], NULL, 10);
	uint64_t trace = getenv("TRACE") ? strtoull(getenv("TRACE"), NULL, 10) : ~0ull;
	fuzzSeed(seed);
	shPower(&cpu, false);
	cpu.link = &cpu;
	FUZZ_RUN(count, trace)
	show(count);
	return 0;
}
