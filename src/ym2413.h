/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#ifndef ARQ_GEN_YM2413_H
#define ARQ_GEN_YM2413_H

#include "common.h"

// Yamaha YM2413 (OPLL), ares's, by Talarubi.

struct Ym2413Operator {
	u8 slot;  // 1-18
	u8 keyOn, sustainOn, multiple, scaleRate, sustainable, vibrato, tremolo, scaleLevel, waveform;
	u8 attack, decay, sustain, release, totalLevel, audible;
	// The envelope generator.
	u8 state, rate, divider;
	u64 sequence;
	u8 envelope, level;
	// The phase generator.
	u16 fnumber;
	u8 block;
	u32 pitch[8], phase;
	i16 output, prior;
};

struct Ym2413Voice {
	u8 tone;
	u16 fnumber;
	u8 block, level, feedback;
	struct Ym2413Operator modulator, carrier;
};

struct Ym2413 {
	u8 gain[9];  // each voice's volume in percent (100 at power-on, as the chip is); in rhythm mode 6-8 its drums
	u8 customTone[8];
	struct Ym2413Voice voices[9];
	struct {
		u32 clock;
		u8 address, rhythmMode;
		u32 noise;
	} io;
};

void ym2413Power(struct Ym2413* y);
void ym2413Address(struct Ym2413* y, u8 data);
void ym2413Write(struct Ym2413* y, u8 data);
// One sample: the melody and twice the rhythm, of 32768 and times 4 as ares gives it (mix / 32768.0 * 4.0).
int ym2413Clock(struct Ym2413* y);

#endif
