cmake_minimum_required(VERSION 3.13)
project(armgen C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra)

# The emulator: the chips the consoles share, then each console.
add_library(armgen STATIC src/memory.c src/sha256.c src/sound.c src/sn76489.c src/m24c.c src/ym2413.c src/ym2612.c src/ms/ms.c src/ms/vdp.c src/ms/cart.c src/md/md.c src/md/vdp.c src/md/vdpthread.c src/md/apu.c src/md/apufast.c src/md/svp.c src/md/megasd.c src/md/mcd.c src/md/mcdcpu.c src/md/m32x.c src/disc.c src/discaudio.c src/sg/sg.c src/sg/vdp.c)
target_include_directories(armgen PUBLIC src)
# CHD discs. (libchdr's own warnings aren't ours to fix.)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
add_subdirectory(deps/libchdr EXCLUDE_FROM_ALL)
target_link_libraries(armgen chdr-static m)
# Ogg Vorbis, FLAC and MP3 tracks of cue sheets (public domain / MIT decoders, warnings theirs).
add_library(armgen_audio STATIC deps/audio/decoders.c)
target_compile_options(armgen_audio PRIVATE -w)
target_link_libraries(armgen armgen_audio)
target_link_libraries(armgen m)
find_package(Threads REQUIRED)
target_link_libraries(armgen Threads::Threads)

# genrun, the headless runner the checks against ares use.
add_executable(genrun tools/genrun.c)
target_link_libraries(genrun armgen)

# Each chip alone on random input, to compare with ares's own (tools/ref).
add_executable(z80fuzz tests/z80fuzz.c)
add_executable(m68kfuzz tests/m68kfuzz.c)
add_executable(sh2fuzz tests/sh2fuzz.c)
add_executable(ymfuzz tests/ymfuzz.c src/ym2413.c src/sound.c)
target_link_libraries(ymfuzz m)
add_executable(opnfuzz tests/opnfuzz.c src/ym2612.c src/sound.c)
target_link_libraries(opnfuzz m)

# The libretro core, with the Armulators pieces it uses (libretro.h, core options, soft patches) copied
# into shared/
add_library(armgen_libretro SHARED libretro/libretro.c libretro/composite.c shared/libretro/options.c shared/libretro/patch.c)
target_include_directories(armgen_libretro PRIVATE src shared/libretro)
find_package(ZLIB REQUIRED)
target_link_libraries(armgen_libretro armgen ZLIB::ZLIB m)
set_target_properties(armgen_libretro PROPERTIES PREFIX "" C_VISIBILITY_PRESET hidden)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
	target_link_options(armgen_libretro PRIVATE -Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/shared/libretro/link.T -Wl,--no-undefined)
endif()

# retrorun, which runs any libretro core headless, for checking the core.
add_executable(retrorun tools/retrorun.c)
target_link_libraries(retrorun ${CMAKE_DL_LIBS})
