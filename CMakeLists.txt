cmake_minimum_required(VERSION 3.13)
project(maggen C)

set(CMAKE_C_STANDARD 11)
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra)

# The emulator: the chips the consoles share, then each console.
add_library(maggen STATIC src/memory.c src/sha256.c src/sn76489.c src/m24c.c src/ym2413.c src/ym2612.c src/ms/ms.c src/ms/vdp.c src/ms/cart.c src/md/md.c src/md/vdp.c src/md/apu.c src/md/svp.c src/md/megasd.c src/md/mcd.c src/md/mcdcpu.c src/md/m32x.c src/disc.c src/sg/sg.c src/sg/vdp.c)
target_include_directories(maggen PUBLIC src)
# CHD discs. (libchdr's own warnings aren't ours to fix.)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
add_subdirectory(deps/libchdr EXCLUDE_FROM_ALL)
target_link_libraries(maggen chdr-static m)
target_link_libraries(maggen m)

# genrun, the headless runner the checks against ares use.
add_executable(genrun tools/genrun.c)
target_link_libraries(genrun maggen)

# Each chip alone on random input, to compare with ares's own (tools/ref).
add_executable(z80fuzz tests/z80fuzz.c)
add_executable(m68kfuzz tests/m68kfuzz.c)
add_executable(sh2fuzz tests/sh2fuzz.c)
add_executable(ymfuzz tests/ymfuzz.c src/ym2413.c)
target_link_libraries(ymfuzz m)
add_executable(opnfuzz tests/opnfuzz.c src/ym2612.c)
target_link_libraries(opnfuzz m)
