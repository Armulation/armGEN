/* Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */

// z80ref seed instructions: ares's Z80 run on random memory (tests/z80bus.h), printing what
// tests/z80fuzz.c prints for armGEN's, for the two to be compared. TRACE=from prints every
// instruction from that one on.
#include <ares/ares.hpp>
#include <component/processor/z80/z80.hpp>
extern "C" {
#include "z80bus.h"
}
//ares's Master System CPU, built with this, calls it (tools/ref/build.sh)
extern "C" void aresrunInstruction() {}

struct Cpu : ares::Z80, ares::Z80::Bus {
  auto step(u32 clocks) -> void override { fuzzStep(clocks); }
  auto synchronizing() const -> bool override { return false; }
  auto read(n16 address) -> n8 override { return fuzzRead(address, 0); }
  auto fetch(n16 address) -> n8 override { return fuzzRead(address, 1); }
  auto write(n16 address, n8 data) -> void override { fuzzWrite(address, data); }
  auto in(n16 address) -> n8 override { return fuzzIn(address); }
  auto out(n16 address, n8 data) -> void override { fuzzOut(address, data); }
  auto print(uint64_t n) -> void {
    std::printf("%llu pc=%04x sp=%04x af=%04x bc=%04x de=%04x hl=%04x ix=%04x iy=%04x ir=%04x wz=%04x af'=%04x bc'=%04x de'=%04x hl'=%04x "
      "ei=%d p=%d q=%d halt=%d iff=%d%d im=%d clock=%llu hash=%016llx\n", (unsigned long long)n, (u32)PC, (u32)SP, (u32)af.word, (u32)bc.word,
      (u32)de.word, (u32)hl.word, (u32)ix.word, (u32)iy.word, (u32)ir.word, (u32)wz.word, (u32)af_.word, (u32)bc_.word, (u32)de_.word, (u32)hl_.word,
      (int)EI, (int)P, (int)Q, (int)HALT, (int)IFF1, (int)IFF2, (int)IM, (unsigned long long)fuzzClock, (unsigned long long)fuzzHash);
  }
};

#include <nall/main.hpp>
auto nall::main(Arguments arguments) -> void {
  std::vector<string> args;
  for(auto& argument : arguments) args.push_back(argument);
  uint64_t seed = std::strtoull(args[0], nullptr, 10), count = std::strtoull(args[1], nullptr, 10);
  uint64_t trace = std::getenv("TRACE") ? std::strtoull(std::getenv("TRACE"), nullptr, 10) : ~0ull;
  static Cpu cpu;
  cpu.bus = &cpu;
  fuzzSeed(seed);
  cpu.power(seed & 1 ? ares::Z80::MOSFET::CMOS : ares::Z80::MOSFET::NMOS);
  for(uint64_t n = 0; n < count; n++) {
    uint32_t r = fuzzNext();
    if(r % 97 == 0) cpu.nmi();
    else if(r % 13 == 0) cpu.irq(r >> 8);
    //somewhere else every so often, so the run doesn't settle into one loop
    if((r >> 20) % 40 == 0) cpu.PC = fuzzNext();
    cpu.instruction();
    if(n >= trace || (n + 1) % 100000 == 0) cpu.print(n);
  }
  cpu.print(count);
}
