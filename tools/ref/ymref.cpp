/* Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */

// ymref seed samples: ares's YM2413 given random register writes between samples, printing a hash of
// what it played, as tests/ymfuzz.c does for armGEN's.
#include <ares/ares.hpp>
#include <component/audio/ym2413/ym2413.hpp>
#include <cmath>
extern "C" void aresrunInstruction() {}

#include <nall/main.hpp>
auto nall::main(Arguments arguments) -> void {
  std::vector<string> args;
  for(auto& argument : arguments) args.push_back(argument);
  uint64_t random = std::strtoull(args[0], nullptr, 10), count = std::strtoull(args[1], nullptr, 10);
  uint64_t hash = 14695981039346656037ull;
  auto next = [&]() -> uint32_t { random = random * 6364136223846793005ull + 1442695040888963407ull; return random >> 33; };
  static ares::YM2413 chip;
  chip.power();
  for(uint64_t n = 0; n < count; n++) {
    uint32_t r = next();
    if(r % 5 == 0) {
      //mostly the registers that exist, sometimes any
      uint32_t a = next();
      chip.address(a % 4 ? (a >> 8) % 0x40 : a >> 8);
      chip.write(next() >> 4);
    }
    int mix = (int)std::lround(chip.clock() * 8192.0);
    hash = (hash ^ (uint32_t)mix) * 1099511628211ull;
    if((n + 1) % 100000 == 0 || n + 1 == count) std::printf("%llu %d %016llx\n", (unsigned long long)(n + 1), mix, (unsigned long long)hash);
  }
}
