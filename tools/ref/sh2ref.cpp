/* Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */

// sh2ref seed instructions: ares's SH-2 interpreter run on random memory (tests/sh2bus.h), printing
// what tests/sh2fuzz.c prints for armGEN's. TRACE=from prints every instruction from that one on.
#include <ares/ares.hpp>
#include <component/processor/sh2/sh2.hpp>
extern "C" {
#include "sh2bus.h"
}
extern "C" void aresrunInstruction() {}

struct Cpu : ares::SH2 {
  auto instructionPrologue(u16 instruction) -> void override {}
  auto step(u32 clocks) -> void override { frt.run(clocks); wdt.run(clocks); fuzzStep(clocks); }
  auto busReadByte(u32 address) -> u32 override { return fuzzRead(1, address); }
  auto busReadWord(u32 address) -> u32 override { return fuzzRead(2, address); }
  auto busReadLong(u32 address) -> u32 override { return fuzzRead(4, address); }
  auto busWriteByte(u32 address, u32 data) -> void override { fuzzWrite(1, address, data); }
  auto busWriteWord(u32 address, u32 data) -> void override { fuzzWrite(2, address, data); }
  auto busWriteLong(u32 address, u32 data) -> void override { fuzzWrite(4, address, data); }
  auto run() -> void { instruction(); intc.run(); dmac.run(); }
};
static Cpu cpu;

static auto show(uint64_t n) -> void {
  auto& r = cpu.regs;
  std::printf("%llu pc=%08x pr=%08x gbr=%08x vbr=%08x mac=%016llx sr=%03x ppc=%08x ppm=%u", (unsigned long long)n, r.PC, r.PR, r.GBR, r.VBR, (unsigned long long)r.MAC,
    (u32)r.SR, r.PPC, r.PPM);
  for(int i = 0; i < 16; i++) std::printf(" r%d=%08x", i, r.R[i]);
  std::printf(" dma=%08x,%08x,%06x,%08x,%08x,%06x frc=%04x", (u32)cpu.dmac.sar[0], (u32)cpu.dmac.dar[0], (u32)cpu.dmac.tcr[0], (u32)cpu.dmac.sar[1], (u32)cpu.dmac.dar[1], (u32)cpu.dmac.tcr[1], (u32)cpu.frt.frc);
  std::printf(" clock=%llu hash=%016llx\n", (unsigned long long)fuzzClock, (unsigned long long)fuzzHash);
}

#define FUZZ_R(i) cpu.regs.R[i]
#define FUZZ_GBR cpu.regs.GBR
#define FUZZ_VBR cpu.regs.VBR
#define FUZZ_PC cpu.regs.PC
#define FUZZ_SLOT cpu.inDelaySlot()
#define FUZZ_IO(address, data) cpu.internalWriteByte(address, data)
#define FUZZ_DREQ(c) cpu.dmac.dreq[c]
#define FUZZ_STEP(clocks) cpu.step(clocks)
#define FUZZ_INSTRUCTION() cpu.run()

#include <nall/main.hpp>
auto nall::main(Arguments arguments) -> void {
  std::vector<string> args;
  for(auto& argument : arguments) args.push_back(argument);
  uint64_t seed = std::strtoull(args[0], nullptr, 10), count = std::strtoull(args[1], nullptr, 10);
  uint64_t trace = std::getenv("TRACE") ? std::strtoull(std::getenv("TRACE"), nullptr, 10) : ~0ull;
  fuzzSeed(seed);
  cpu.power(false);
  cpu.sci.link = cpu;
  FUZZ_RUN(count, trace)
  show(count);
}
