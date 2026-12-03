/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#include "ym2413.h"

#include <math.h>
#include <string.h>

enum { TRIGGER, ATTACK, DECAY, SUSTAIN, RELEASE };

// -6 dB/octave, -6 dB/8 units, by fnumber's bits 5 to 8.
static const i8 levelScaling[16] = { 0, 24, 32, 37, 40, 43, 45, 47, 48, 50, 51, 52, 53, 54, 55, 56 };

// { attack sequence, decay sequence }
static const u64 envelopeSteps[17][2] = {
	{ 0x0101010101010101, 0x0101010101010101 },  // 4..44
	{ 0x0101110101011101, 0x0101110101011101 },  // 5..45
	{ 0x0111011101110111, 0x0111011101110111 },  // 6..46
	{ 0x0111111101111111, 0x0111111101111111 },  // 7..47
	{ 0x1111111111111111, 0x0101010101010101 },  // 48
	{ 0x1121112111211121, 0x0101110101011101 },  // 49
	{ 0x1212121212121212, 0x0111011101110111 },  // 50
	{ 0x1222122212221222, 0x0111111101111111 },  // 51
	{ 0x2222222222222222, 0x0101010101010101 },  // 52
	{ 0x2242224222422242, 0x0101010111110101 },  // 53
	{ 0x2424242424242424, 0x0101111101011111 },  // 54
	{ 0x2444244424442444, 0x0101111111111111 },  // 55
	{ 0x4444444444444444, 0x1111111111111111 },  // 56
	{ 0x4484448444844484, 0x1111111122221111 },  // 57
	{ 0x4848484848484848, 0x1111222211112222 },  // 58
	{ 0x4888488848884888, 0x1111222222222222 },  // 59
	{ 0x0000000000000000, 0x2222222222222222 },  // 60+
};

static const u8 melodicTones[15][8] = {
	{ 0x71, 0x61, 0x1e, 0x17, 0xd0, 0x78, 0x00, 0x17 },
	{ 0x13, 0x41, 0x1a, 0x0d, 0xd8, 0xf7, 0x23, 0x13 },
	{ 0x13, 0x01, 0x99, 0x00, 0xf2, 0xc4, 0x11, 0x23 },
	{ 0x31, 0x61, 0x0e, 0x07, 0xa8, 0x64, 0x70, 0x27 },
	{ 0x32, 0x21, 0x1e, 0x06, 0xe0, 0x76, 0x00, 0x28 },
	{ 0x31, 0x22, 0x16, 0x05, 0xe0, 0x71, 0x00, 0x18 },
	{ 0x21, 0x61, 0x1d, 0x07, 0x82, 0x81, 0x10, 0x07 },
	{ 0x23, 0x21, 0x2d, 0x14, 0xa2, 0x72, 0x00, 0x07 },
	{ 0x61, 0x61, 0x1b, 0x06, 0x64, 0x65, 0x10, 0x17 },
	{ 0x41, 0x61, 0x0b, 0x18, 0x85, 0xf7, 0x71, 0x07 },
	{ 0x13, 0x01, 0x83, 0x11, 0xfa, 0xe4, 0x10, 0x04 },
	{ 0x17, 0xc1, 0x24, 0x07, 0xf8, 0xf8, 0x22, 0x12 },
	{ 0x61, 0x50, 0x0c, 0x05, 0xc2, 0xf5, 0x20, 0x42 },
	{ 0x01, 0x01, 0x55, 0x03, 0xc9, 0x95, 0x03, 0x02 },
	{ 0x61, 0x41, 0x89, 0x03, 0xf1, 0xe4, 0x40, 0x13 },
};

static const u8 rhythmTones[3][8] = {
	{ 0x01, 0x01, 0x18, 0x0f, 0xdf, 0xf8, 0x6a, 0x6d },
	{ 0x01, 0x01, 0x00, 0x00, 0xc8, 0xd8, 0xa7, 0x48 },
	{ 0x05, 0x01, 0x00, 0x00, 0xf8, 0xaa, 0x59, 0x55 },
};

static u16 sinTable[1 << 10];
static i16 expTable[1 << 9];

static i64 max64(i64 a, i64 b) {
	return a > b ? a : b;
}

static i64 min64(i64 a, i64 b) {
	return a < b ? a : b;
}

static u8 releaseRate(const struct Ym2413Operator* o) {
	if (o->state == TRIGGER) return 13;
	if (o->state == ATTACK) return o->attack;
	if (o->state == DECAY) return o->decay;
	if (o->state == SUSTAIN) return o->sustainable ? 0 : o->release;
	// Release.
	if (!o->audible) return 0;   // should never happen
	if (o->sustainOn) return 5;  // carrier only
	return o->sustainable ? o->release : 7;
}

// state: the state it moves to, or -1 to stay.
static void operatorUpdate(struct Ym2413Operator* o, int state) {
	if (state >= 0) {
		o->state = (u8) state;
	}
	int baseRate = releaseRate(o);
	int ksr = (2 * o->block + (int) BIT(o->fnumber, 8)) >> (o->scaleRate ? 0 : 2);
	o->rate = (u8) min64(60, baseRate ? 4 * baseRate + ksr : 0);
	o->divider = (u8) max64(o->state == ATTACK ? 2 : 0, 13 - o->rate / 4);
	o->sequence = envelopeSteps[o->rate < 48 ? o->rate % 4 : o->rate - 44][o->state == ATTACK ? 0 : 1];
	int ksl = levelScaling[BITS(o->fnumber, 5, 8)] + 8 * o->block - 56;
	o->level = o->totalLevel;
	o->level = (u8) ((o->level + ((int) max64(0, o->scaleLevel ? ksl : 0) >> (3 - o->scaleLevel))) & 0x7f);
	int f = (int) BITS(o->fnumber, 6, 8);
	long m = o->multiple;
	long lfo[8] = { 0, -f / 2, -f, -f / 2, 0, +f / 2, +f, +f / 2 };
	m += (m == 14) - (m == 13 || m == 11);  // unimplemented: maps to 15, 12 or 10
	m = max64(1, 2 * m);                     // 0 is 1/2, which truncates fnumber's bit 0
	for (int n = 0; n < 8; ++n) {
		o->pitch[n] = (u32) (((o->fnumber + lfo[n]) * m / 2) << o->block) & 0x7ffff;
	}
}

static void operatorSynchronize(struct Ym2413Operator* o, bool hard, struct Ym2413Operator* modulator) {
	if (o->state == TRIGGER && BITS(o->envelope, 2, 6) == 31) {
		operatorUpdate(o, ATTACK);
		if (o->rate >= 60) {
			operatorUpdate(o, DECAY), o->envelope = 0;
		}
		if (hard) {
			o->phase = 0;
		}
		if (modulator) {
			operatorUpdate(modulator, ATTACK);
			if (modulator->rate >= 60) {
				operatorUpdate(modulator, DECAY), modulator->envelope = 0;
			}
			if (hard) {
				modulator->phase = 0;
			}
		}
	}
	if (o->state == ATTACK && o->envelope == 0x00) {
		operatorUpdate(o, DECAY);
	}
	if (o->state == DECAY && o->envelope >= o->sustain << 3) {
		operatorUpdate(o, SUSTAIN);
	}
	if (modulator) {
		operatorSynchronize(modulator, hard, NULL);
	}
}

// Only carriers (never modulators) are triggered.
static void operatorTrigger(struct Ym2413Operator* o, bool key, bool sustain) {
	o->sustainOn = sustain;
	if (o->keyOn == key) {
		return;
	}
	o->keyOn = key;
	operatorUpdate(o, o->keyOn ? TRIGGER : RELEASE);
}

static int operatorClock(struct Ym2413Operator* o, u64 clock, i64 offset, i64 modulation) {
	u32 y = sinTable[(offset + modulation) & 0x3ff];
	if (o->waveform && !BIT(y, 0)) {
		y = sinTable[0];
	}
	u64 w = clock / 64 % 210 * o->tremolo;
	u64 lfo = (w < 105 ? w : 210 - w) >> 3;
	y += (u32) o->envelope << 5;
	y += (u32) o->level << 6;
	y += (u32) lfo << 5;
	y &= 0x3fff;
	o->prior = o->output;
	// The result as a signed 12-bit value.
	long value = (expTable[BITS(y, 0, 8)] * 1L) >> BITS(y, 9, 13);
	o->output = (i16) (((value & 0xfff) ^ 0x800) - 0x800);
	o->phase = (o->phase + o->pitch[clock / 1024 % 8 * o->vibrato]) & 0x7ffff;
	u64 lsbs = o->divider ? clock & ((1ull << o->divider) - 1) : 0;
	if (o->rate && (o->state == ATTACK ? lsbs & (u64) -4 : lsbs) == 0) {
		u64 msbs = (clock >> o->divider) & 15;
		i64 step = (i64) ((o->sequence << 4 * msbs >> 60) & 15);
		if (o->state == ATTACK) {
			step = (~(int) o->envelope * step) >> 4;
		}
		o->envelope = (u8) max64(0x00, min64(0x7f, o->envelope + step));
	}
	return o->output;
}

// data: the tone's 8 bytes, or NULL to keep the tone.
static void voiceUpdate(struct Ym2413Voice* v, const u8* data) {
	struct Ym2413Operator* modulator = &v->modulator;
	struct Ym2413Operator* carrier = &v->carrier;
	if (data) {
		modulator->multiple = BITS(data[0], 0, 3);
		modulator->scaleRate = BIT(data[0], 4);
		modulator->sustainable = BIT(data[0], 5);
		modulator->vibrato = BIT(data[0], 6);
		modulator->tremolo = BIT(data[0], 7);
		carrier->multiple = BITS(data[1], 0, 3);
		carrier->scaleRate = BIT(data[1], 4);
		carrier->sustainable = BIT(data[1], 5);
		carrier->vibrato = BIT(data[1], 6);
		carrier->tremolo = BIT(data[1], 7);
		modulator->totalLevel = BITS(data[2], 0, 5);
		// The scale level's bits are swapped.
		modulator->scaleLevel = (u8) (BIT(data[2], 6) << 1 | BIT(data[2], 7));
		v->feedback = BITS(data[3], 0, 2);
		modulator->waveform = BIT(data[3], 3);
		carrier->waveform = BIT(data[3], 4);
		carrier->scaleLevel = (u8) (BIT(data[3], 6) << 1 | BIT(data[3], 7));
		modulator->decay = BITS(data[4], 0, 3);
		modulator->attack = BITS(data[4], 4, 7);
		carrier->decay = BITS(data[5], 0, 3);
		carrier->attack = BITS(data[5], 4, 7);
		modulator->release = BITS(data[6], 0, 3);
		modulator->sustain = BITS(data[6], 4, 7);
		carrier->release = BITS(data[7], 0, 3);
		carrier->sustain = BITS(data[7], 4, 7);
	}
	modulator->block = v->block;
	modulator->fnumber = v->fnumber;
	if (modulator->audible) {
		modulator->totalLevel = (u8) (v->tone << 2);
	}
	operatorUpdate(modulator, -1);
	carrier->block = v->block;
	carrier->fnumber = v->fnumber;
	carrier->totalLevel = (u8) (v->level << 2);
	operatorUpdate(carrier, -1);
}

static void reload(struct Ym2413* y, unsigned index) {
	struct Ym2413Voice* voice = &y->voices[index];
	voice->modulator.audible = y->io.rhythmMode && index > 6;
	voice->carrier.audible = true;
	if (y->io.rhythmMode && index >= 6) {
		voiceUpdate(voice, rhythmTones[index - 6]);
	} else if (voice->tone) {
		voiceUpdate(voice, melodicTones[voice->tone - 1]);
	} else {
		voiceUpdate(voice, y->customTone);
	}
}

static inline int scaled(int value, u8 gain) {
	return gain == 100 ? value : value * gain / 100;
}

int ym2413Clock(struct Ym2413* y) {
	int melody = 0, rhythm = 0;
	int const mask = -(1 << (12 - 9));
	u64 const clock = y->io.clock;
	for (unsigned index = 0; index < (y->io.rhythmMode ? 6u : 9u); ++index) {
		struct Ym2413Voice* voice = &y->voices[index];
		int input = (voice->modulator.output + voice->modulator.prior) >> (8 - voice->feedback);
		operatorClock(&voice->modulator, clock, voice->modulator.phase >> 9, voice->feedback ? input : 0);
		operatorClock(&voice->carrier, clock, voice->carrier.phase >> 9, voice->modulator.output * 2);
		operatorSynchronize(&voice->carrier, true, &voice->modulator);
		melody += scaled(mask & voice->carrier.output, y->gain[index]);
	}
	if (y->io.rhythmMode) {
		struct Ym2413Voice* bass = &y->voices[6];
		struct Ym2413Operator* hihat = &y->voices[7].modulator;
		struct Ym2413Operator* snare = &y->voices[7].carrier;
		struct Ym2413Operator* tomtom = &y->voices[8].modulator;
		struct Ym2413Operator* cymbal = &y->voices[8].carrier;
		int noise = (int) BIT(y->io.noise, 0);
		int m = (int) ((BIT(hihat->phase, 16) ^ BIT(hihat->phase, 11)) | BIT(hihat->phase, 12) | BIT(cymbal->phase, 14) | BIT(cymbal->phase, 12));
		int input = (bass->modulator.output + bass->modulator.prior) >> (8 - bass->feedback);
		operatorClock(&bass->modulator, clock, bass->modulator.phase >> 9, bass->feedback ? input : 0);
		operatorClock(&bass->carrier, clock, bass->carrier.phase >> 9, bass->modulator.output * 2);
		operatorSynchronize(&bass->carrier, true, &bass->modulator);
		rhythm += scaled(mask & bass->carrier.output, y->gain[6]);
		rhythm += scaled(mask & operatorClock(hihat, clock, m << 9 | (m ^ noise ? 52 : 208), 0), y->gain[7]);
		rhythm += scaled(mask & operatorClock(tomtom, clock, tomtom->phase >> 9, 0), y->gain[8]);
		rhythm += scaled(mask & operatorClock(snare, clock, (1 << ((int) BIT(snare->phase, 17) + 8)) ^ (noise << 8), 0), y->gain[7]);
		rhythm += scaled(mask & operatorClock(cymbal, clock, m << 9 | 256, 0), y->gain[8]);
		operatorSynchronize(hihat, false, NULL);
		operatorSynchronize(snare, true, NULL);
		operatorSynchronize(tomtom, true, NULL);
		operatorSynchronize(cymbal, false, NULL);
	}
	int mix = melody + 2 * rhythm;
	y->io.noise = ((y->io.noise >> 1) ^ (BIT(y->io.noise, 0) * (1u << 22 | 1u << 8 | 1u << 7 | 1u << 0))) & 0x7fffff;
	if (++y->io.clock == 210 << 12) {
		y->io.clock -= 210 << 12;
	}
	return mix;
}

void ym2413Address(struct Ym2413* y, u8 data) {
	y->io.address = data;
}

void ym2413Write(struct Ym2413* y, u8 data) {
	if (soundWrite) {
		soundWrite(SOUND_YM2413, y->io.address, data);
	}
	unsigned const index = BITS(y->io.address, 0, 3) % 9;
	struct Ym2413Voice* voice = &y->voices[index];
	u8 const address = y->io.address;
	if (address <= 0x07) {
		y->customTone[address] = data;
		for (unsigned n = 0; n < 9; ++n) {
			if (y->voices[n].tone == 0) {
				reload(y, n);
			}
		}
		return;
	}
	if (address == 0x0e) {
		if (y->io.rhythmMode != BIT(data, 5)) {
			y->io.rhythmMode = BIT(data, 5);
			for (unsigned n = 0; n < 9; ++n) {
				reload(y, n);
			}
		}
		if (y->io.rhythmMode) {
			operatorTrigger(&y->voices[7].modulator, BIT(data, 0), 0);  // hi-hat
			operatorTrigger(&y->voices[8].carrier, BIT(data, 1), 0);    // cymbal
			operatorTrigger(&y->voices[8].modulator, BIT(data, 2), 0);  // tom-tom
			operatorTrigger(&y->voices[7].carrier, BIT(data, 3), 0);    // snare
			operatorTrigger(&y->voices[6].carrier, BIT(data, 4), 0);    // bass
		}
		return;
	}
	if (address == 0x0f) {
		// The test register, not emulated.
		return;
	}
	if (address >= 0x10 && address <= 0x1f) {  // 0x19+ mirrors 0x10+
		voice->fnumber = (u16) ((voice->fnumber & 0x100) | data);
		voiceUpdate(voice, NULL);
		return;
	}
	if (address >= 0x20 && address <= 0x2f) {  // 0x29+ mirrors 0x20+
		voice->fnumber = (u16) ((voice->fnumber & 0xff) | BIT(data, 0) << 8);
		voice->block = BITS(data, 1, 3);
		voiceUpdate(voice, NULL);
		operatorTrigger(&voice->carrier, BIT(data, 4), BIT(data, 5));
		return;
	}
	if (address >= 0x30 && address <= 0x3f) {  // 0x39+ mirrors 0x30+
		voice->level = BITS(data, 0, 3);
		voice->tone = BITS(data, 4, 7);
		if (y->io.rhythmMode && index >= 6) {
			voiceUpdate(voice, NULL);
		} else if (voice->tone) {
			voiceUpdate(voice, melodicTones[voice->tone - 1]);
		} else {
			voiceUpdate(voice, y->customTone);
		}
		return;
	}
}

void ym2413Power(struct Ym2413* y) {
	if (!sinTable[0] || !expTable[0]) {
		for (int x = 0; x < 0x100; ++x) {
			// 10.9 fixed point phases: 0x400 units to 2 pi radians, then to -6 dB/256 units.
			double sine = sin((2 * x + 1) * 3.141592653589793238462643383279502884197 / 1024.0);
			double z = -(1 << 8) * log(sine) / log(2);
			double s = (1 << 10) * pow(2, (u8) ~x / 256.0);  // 0x7fa .. 0x400
			sinTable[0x000 + x] = sinTable[0x1ff - x] = (u16) ((u32) (z + 0.5) * 2 + 1);
			sinTable[0x200 + x] = sinTable[0x3ff - x] = (u16) ((u32) (z + 0.5) * 2 + 0);
			expTable[x * 2 + 1] = (i16) +(u32) (s + 0.5);
			expTable[x * 2 + 0] = (i16) ~(u32) (s + 0.5);
		}
	}
	memset(y, 0, sizeof(*y));
	memset(y->gain, 100, sizeof(y->gain));
	y->io.noise = 1;
	for (unsigned n = 0; n < 9; ++n) {
		y->voices[n].modulator.state = y->voices[n].carrier.state = RELEASE;
		y->voices[n].modulator.envelope = y->voices[n].carrier.envelope = 0x7f;
		reload(y, n);
	}
	for (unsigned n = 0; n < 3; ++n) {
		y->voices[3 * n + 0].modulator.slot = (u8) (1 + 6 * n);
		y->voices[3 * n + 1].modulator.slot = (u8) (2 + 6 * n);
		y->voices[3 * n + 2].modulator.slot = (u8) (3 + 6 * n);
		y->voices[3 * n + 0].carrier.slot = (u8) (4 + 6 * n);
		y->voices[3 * n + 1].carrier.slot = (u8) (5 + 6 * n);
		y->voices[3 * n + 2].carrier.slot = (u8) (6 + 6 * n);
	}
}
