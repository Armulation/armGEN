/* Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ARQ_GEN_DISCAUDIO_H
#define ARQ_GEN_DISCAUDIO_H

#include "common.h"

// A cue sheet's audio file that is compressed (Ogg Vorbis, FLAC or MP3), read as the 16-bit stereo
// samples at 44100 Hz a disc has, decoded as they are wanted. Not in ares.
struct DiscAudio;
// NULL if the file isn't one of them (or isn't at 44100 Hz); bytes: how long it is as samples.
struct DiscAudio* discAudioOpen(const char* path, u64* bytes);
// The samples from a byte of them on (a whole number of samples), little-endian; silence past the end.
void discAudioRead(struct DiscAudio* audio, u64 offset, u8* out, u32 size);
void discAudioClose(struct DiscAudio* audio);

#endif
