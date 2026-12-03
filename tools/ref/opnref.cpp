/* Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */

// opnref seed samples: ares's YM2612 given random register writes between samples, printing a hash of
// what it played, as tests/opnfuzz.c does for armGEN's.
#include <ares/ares.hpp>
#include <component/audio/ym2612/ym2612.hpp>
extern "C" void aresrunInstruction() {}

#include <nall/main.hpp>
auto nall::main(Arguments arguments) -> void {
  std::vector<string> args;
  for(auto& argument : arguments) args.push_back(argument);
  uint64_t random = std::strtoull(args[0], nullptr, 10), count = std::strtoull(args[1], nullptr, 10);
  uint64_t hash = 14695981039346656037ull;
  auto next = [&]() -> uint32_t { random = random * 6364136223846793005ull + 1442695040888963407ull; return random >> 33; };
  static ares::YM2612 chip;
  chip.power();
  for(uint64_t n = 0; n < count; n++) {
    uint32_t r = next();
    if(r % 4 == 0) {
      uint32_t a = next();
      chip.writeAddress((a % 8 ? 0x20 + (a >> 8) % 0x98 : a >> 8 & 0xff) | (a >> 20 & 1) << 8);
      chip.writeData(next() >> 4);
    }
    if(r % 500000 == 7) chip.power();
    auto out = chip.clock();
    hash = (hash ^ (uint16_t)out[0]) * 1099511628211ull;
    hash = (hash ^ (uint16_t)out[1]) * 1099511628211ull;
    hash = (hash ^ (uint8_t)chip.readStatus()) * 1099511628211ull;
    if((n + 1) % 100000 == 0 || n + 1 == count) std::printf("%llu %d %d %016llx\n", (unsigned long long)(n + 1), (int)out[0], (int)out[1], (unsigned long long)hash);
  }
}
