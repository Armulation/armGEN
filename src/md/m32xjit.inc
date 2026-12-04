/* Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */

// Fast: the SH-2s' recompiler, with the emitter arqSAT's uses (AArch64, or its operations as x86-64 code).
// A block is the instructions from a PC to the first branch and its delay slot (or that can't be
// compiled), done one after another as the interpreter's units would, without what runs between units:
// interrupts, the timers and the DMA controller are looked at before each block (a block runs only when
// none of them has anything to do) and the timers move on by its clocks after it. Instruction fetches
// don't go through the cache. The common instructions are native code; the others that touch only the
// registers are the interpreter's own (shExecute); memory goes through shRead and shWrite, except an
// access that would wait on the 68000 (the ROM in its DMA, the palette while a line is drawn), where the
// block stops before the instruction and leaves it to the interpreter.

#if defined(__aarch64__) || defined(__x86_64__)

#if defined(__x86_64__)
// x0-x30 (-1: a slot): x0-x2 for calls of C, x9-x12 scratch, x19 the SH-2.
#define A64X64_MAP { RDI, RSI, RDX, -1, -1, -1, -1, -1, -1, RAX, RCX, R8, R9, -1, -1, -1, -1, -1, -1, RBX, -1, -1, R12, -1, RBP, R13, -1, -1, R14, R15, -1 }
#include "x64a64.h"
#else
#include "a64emit.h"
#endif

enum { JIT_MAX = 32, JIT_TABLE_BITS = 14, JIT_CODE = 16 << 20 };
enum { JIT_EMPTY, JIT_NATIVE, JIT_INTERPRETED };

struct JitBlock {
	u32 address;
	u8 kind;
	bool loop;  // its branch goes back to its start (where a poll is looked for)
	// A wait it is (parked): a countdown of register wait (dt: turns of it while that's above 1; tst: while
	// above 0) or, wait 16, a "bra" to itself; per: a turn's clocks. 0: none.
	u8 wait, waitReg, waitPer;
	u8 bytes;            // of code that can change (SDRAM, the data array): source, and a copy in jitCopy
	u32 fetched;         // the cache's changes when its fetches last left its lines there
	void (*code)(struct SH2* S);
	const void* source;
};

static struct JitBlock jitTable[2][1 << JIT_TABLE_BITS];
static u8 jitCopy[2][1 << JIT_TABLE_BITS][2 * (JIT_MAX + 1)];
static a64ins *jitCode, *jitNext, *jitEnd;
static u8 jitBail;           // an access not made: the block stops before its instruction
static u32 jitClocks;        // the clocks the block took (left in memory: x0 isn't x86's result register)
bool m32xJitOn = true;

#define OFF(field) ((u32) offsetof(struct SH2, field))
#define OFF_R(n) (OFF(regs.R) + 4 * (n))

static void jitReset(void) {
	memset(jitTable, 0, sizeof(jitTable));
	jitNext = jitCode;
	jitFlush = false;
}

void m32xJitFlush(void) {
	jitFlush = true;
}

// Whether an access would wait on the 68000 (stall).
static bool jitWaits(u32 address) {
	if (address >> 29 > SH2_AREA_UNCACHED) {
		return false;
	}
	address &= 0x1fffffff;
	if (address >= 0x02000000 && address <= 0x03ffffff) {
		return m32x.dreq.vram;
	}
	return address >= 0x4200 && address <= 0x43ff && m32x.vdp.framebufferAccess && paletteEngaged();
}

static u32 jitRead(struct SH2* S, u32 address, unsigned size) {
	if (jitWaits(address)) {
		jitBail = 1;
		return 0;
	}
	CPU(S)->at = CPU(S)->done = 0;
	return shRead(S, size, SH2_FROM_CPU, address);
}

static u32 jitRead8(struct SH2* S, u32 address) {
	return (u32) (s8) jitRead(S, address, SH2_BYTE);
}

static u32 jitRead16(struct SH2* S, u32 address) {
	return (u32) (s16) jitRead(S, address, SH2_WORD);
}

static u32 jitRead32(struct SH2* S, u32 address) {
	return jitRead(S, address, SH2_LONG);
}

static void jitWrite(struct SH2* S, u32 address, u32 data, unsigned size) {
	if (jitWaits(address)) {
		jitBail = 1;
		return;
	}
	CPU(S)->at = CPU(S)->done = 0;
	shWrite(S, size, SH2_FROM_CPU, address, data);
}

static void jitWrite8(struct SH2* S, u32 address, u32 data) {
	jitWrite(S, address, data, SH2_BYTE);
}

static void jitWrite16(struct SH2* S, u32 address, u32 data) {
	jitWrite(S, address, data, SH2_WORD);
}

static void jitWrite32(struct SH2* S, u32 address, u32 data) {
	jitWrite(S, address, data, SH2_LONG);
}

// An instruction that touches only the registers, as the interpreter does it.
static void jitExecute(struct SH2* S, u32 opcode, u32 address) {
	CPU(S)->at = CPU(S)->done = 0;
	S->regs.PC = address + 4;
	S->regs.ID = 0;
	shExecute(S, (u16) opcode);
}

// The word of code at an address, from where the CPU reads it without the cache: false if it isn't
// from the boot ROM, the cartridge, SDRAM or the cache's data array. from: where in memory it is when it
// can change (SDRAM, the data array), else NULL.
static bool jitWord(struct M32xCpu* c, u32 address, u16* word, const void** from) {
	unsigned area = address >> 29;
	u32 physical = address & 0x1fffffff;
	*from = NULL;
	if (area == SH2_AREA_DATA) {
		*word = (u16) shLineRead(&c->sh.cache.lines[address >> 4 & 255], SH2_WORD, address);
		*from = &c->sh.cache.lines[address >> 4 & 255].bytes[address & 15];
		return (address & 0xfff) != 0xffe;  // (a block doesn't go round its end)
	}
	if (area > SH2_AREA_UNCACHED) {
		return false;
	}
	if (physical <= 0x3fff) {
		*word = c->boot[physical >> 1 & c->bootMask];
	} else if (physical >= 0x02000000 && physical <= 0x03ffffff) {
		*word = mdCartStandardRead(1, 1, physical & 0xffffff, 0);
	} else if (physical >= 0x06000000 && physical <= 0x0603fffd) {
		*word = m32x.sdram[physical >> 1 & 0x1ffff];
		*from = &m32x.sdram[physical >> 1 & 0x1ffff];
	} else {
		return false;
	}
	return true;
}

struct JitCtx {
	struct A64 e;
	a64ins* exits[2 * JIT_MAX + 2];  // branches to the epilogue
	unsigned exitCount;
};

static void jitLoad(struct JitCtx* x, int reg, unsigned n) {
	a64_ldr_w(&x->e, reg, 19, OFF_R(n));
}

static void jitStore(struct JitCtx* x, int reg, unsigned n) {
	a64_str_w(&x->e, reg, 19, OFF_R(n));
}

static void jitSetT(struct JitCtx* x, int cond) {
	a64_cset_w(&x->e, 11, cond);
	a64_str_w(&x->e, 11, 19, OFF(regs.SR.T));
}

// Leaves the block with the instruction at address next and count clocks taken.
static void jitLeave(struct JitCtx* x, u32 address, u32 count) {
	a64_mov_w_imm(&x->e, 9, address + 4);
	a64_str_w(&x->e, 9, 19, OFF(regs.PC));
	a64_mov_w_imm(&x->e, 0, count);
	x->exits[x->exitCount++] = a64_b(&x->e);
}

static void jitCall(struct JitCtx* x, const void* function) {
	a64_mov_x(&x->e, 0, 19);
	a64_mov_x_imm(&x->e, 9, (uintptr_t) function);
	a64_call_c(&x->e, 9);
}

// After a memory helper: the block left before the instruction if the access wasn't made.
static void jitBailCheck(struct JitCtx* x, u32 address, u32 count) {
	a64_mov_x_imm(&x->e, 10, (uintptr_t) &jitBail);
	a64_ldrb_w(&x->e, 10, 10, 0);
	a64ins* made = a64_cbz_w(&x->e, 10);
	jitLeave(x, address, count);
	a64_patch(made, x->e.p);
}

static const void* const jitReads[3] = { (const void*) jitRead8, (const void*) jitRead16, (const void*) jitRead32 };
static const void* const jitWrites[3] = { (const void*) jitWrite8, (const void*) jitWrite16, (const void*) jitWrite32 };

// A load into Rn from the address in w1 (size 0, 1, 2: byte, word, long), Rm then moved on by post.
static void jitLoadFrom(struct JitCtx* x, unsigned size, unsigned n, u32 address, u32 count, int post, unsigned m) {
	jitCall(x, jitReads[size]);
	a64_mov_w(&x->e, 12, 0);
	jitBailCheck(x, address, count);
	jitStore(x, 12, n);
	if (post && n != m) {
		jitLoad(x, 9, m);
		a64_add_w_imm(&x->e, 9, 9, (u32) post);
		jitStore(x, 9, m);
	}
}

// A store of w2 to the address in w1.
static void jitStoreTo(struct JitCtx* x, unsigned size, u32 address, u32 count) {
	jitCall(x, jitWrites[size]);
	jitBailCheck(x, address, count);
}

// One instruction as native code; false if it isn't one done so.
static bool jitNative(struct JitCtx* x, u16 op, u32 address, u32 count) {
	struct A64* e = &x->e;
	unsigned n = op >> 8 & 15, m = op >> 4 & 15, low = op & 15;
	u32 imm = op & 0xff;
	switch (op >> 12) {
	case 0x0:
		if (op == 0x0009) {
			return true;
		}
		if (op == 0x0008 || op == 0x0018) {
			a64_mov_w_imm(e, 9, op == 0x0018);
			a64_str_w(e, 9, 19, OFF(regs.SR.T));
			return true;
		}
		if ((op & 0xff) == 0x29) {  // movt
			a64_ldr_w(e, 9, 19, OFF(regs.SR.T));
			jitStore(x, 9, n);
			return true;
		}
		if (low >= 4 && low <= 6) {  // mov.x Rm,@(R0,Rn)
			jitLoad(x, 1, 0);
			jitLoad(x, 9, n);
			a64_add_w(e, 1, 1, 9);
			jitLoad(x, 2, m);
			jitStoreTo(x, low - 4, address, count);
			return true;
		}
		if (low >= 0xc && low <= 0xe) {  // mov.x @(R0,Rm),Rn
			jitLoad(x, 1, 0);
			jitLoad(x, 9, m);
			a64_add_w(e, 1, 1, 9);
			jitLoadFrom(x, low - 0xc, n, address, count, 0, m);
			return true;
		}
		return false;
	case 0x1:  // mov.l Rm,@(disp,Rn)
		jitLoad(x, 1, n);
		a64_add_w_imm(e, 1, 1, low * 4);
		jitLoad(x, 2, m);
		jitStoreTo(x, 2, address, count);
		return true;
	case 0x2:
		switch (low) {
		case 0x0: case 0x1: case 0x2:  // mov.x Rm,@Rn
			jitLoad(x, 1, n);
			jitLoad(x, 2, m);
			jitStoreTo(x, low, address, count);
			return true;
		case 0x4: case 0x5: case 0x6:  // mov.x Rm,@-Rn
			jitLoad(x, 2, m);
			jitLoad(x, 1, n);
			a64_sub_w_imm(e, 1, 1, 1u << (low - 4));
			jitStoreTo(x, low - 4, address, count);
			jitLoad(x, 9, n);
			a64_sub_w_imm(e, 9, 9, 1u << (low - 4));
			jitStore(x, 9, n);
			return true;
		case 0x8:  // tst
			jitLoad(x, 9, n);
			jitLoad(x, 10, m);
			a64_tst_w(e, 9, 10);
			jitSetT(x, A64_EQ);
			return true;
		case 0x9: case 0xa: case 0xb:  // and, xor, or
			jitLoad(x, 9, n);
			jitLoad(x, 10, m);
			if (low == 0x9) {
				a64_and_w(e, 9, 9, 10);
			} else if (low == 0xa) {
				a64_eor_w(e, 9, 9, 10);
			} else {
				a64_orr_w(e, 9, 9, 10);
			}
			jitStore(x, 9, n);
			return true;
		}
		return false;
	case 0x3: {
		static const int conds[16] = { A64_EQ, -1, A64_HS, A64_GE, -1, -1, A64_HI, A64_GT, -1, -1, -1, -1, -1, -1, -1, -1 };
		if (conds[low] >= 0) {  // cmp/eq, cmp/hs, cmp/ge, cmp/hi, cmp/gt
			jitLoad(x, 9, n);
			jitLoad(x, 10, m);
			a64_cmp_w(e, 9, 10);
			jitSetT(x, conds[low]);
			return true;
		}
		if (low == 0x8 || low == 0xc) {  // sub, add
			jitLoad(x, 9, n);
			jitLoad(x, 10, m);
			if (low == 0x8) {
				a64_sub_w(e, 9, 9, 10);
			} else {
				a64_add_w(e, 9, 9, 10);
			}
			jitStore(x, 9, n);
			return true;
		}
		return false;
	}
	case 0x4:
		switch (op & 0xff) {
		case 0x00: case 0x20:  // shll, shal
			jitLoad(x, 9, n);
			a64_lsr_w_imm(e, 10, 9, 31);
			a64_lsl_w_imm(e, 9, 9, 1);
			break;
		case 0x01: case 0x21:  // shlr, shar
			jitLoad(x, 9, n);
			a64_and_w_imm(e, 10, 9, 1);
			if (op & 0x20) {
				a64_asr_w_imm(e, 9, 9, 1);
			} else {
				a64_lsr_w_imm(e, 9, 9, 1);
			}
			break;
		case 0x08: case 0x18: case 0x28:  // shll2, shll8, shll16
		case 0x09: case 0x19: case 0x29: {  // shlr2, shlr8, shlr16
			static const u8 shifts[3] = { 2, 8, 16 };
			jitLoad(x, 9, n);
			if (op & 1) {
				a64_lsr_w_imm(e, 9, 9, shifts[(op >> 4) & 3]);
			} else {
				a64_lsl_w_imm(e, 9, 9, shifts[(op >> 4) & 3]);
			}
			jitStore(x, 9, n);
			return true;
		}
		case 0x10:  // dt
			jitLoad(x, 9, n);
			a64_subs_w_imm(e, 9, 9, 1);
			a64_cset_w(e, 10, A64_EQ);
			break;
		case 0x11: case 0x15:  // cmp/pz, cmp/pl
			jitLoad(x, 9, n);
			a64_cmp_w_imm(e, 9, 0);
			jitSetT(x, op & 4 ? A64_GT : A64_GE);
			return true;
		default:
			return false;
		}
		jitStore(x, 9, n);
		a64_str_w(e, 10, 19, OFF(regs.SR.T));
		return true;
	case 0x5:  // mov.l @(disp,Rm),Rn
		jitLoad(x, 1, m);
		a64_add_w_imm(e, 1, 1, low * 4);
		jitLoadFrom(x, 2, n, address, count, 0, m);
		return true;
	case 0x6:
		switch (low) {
		case 0x0: case 0x1: case 0x2:  // mov.x @Rm,Rn
			jitLoad(x, 1, m);
			jitLoadFrom(x, low, n, address, count, 0, m);
			return true;
		case 0x3:  // mov
			jitLoad(x, 9, m);
			jitStore(x, 9, n);
			return true;
		case 0x4: case 0x5: case 0x6:  // mov.x @Rm+,Rn
			jitLoad(x, 1, m);
			jitLoadFrom(x, low - 4, n, address, count, 1 << (low - 4), m);
			return true;
		case 0x7:  // not
			jitLoad(x, 9, m);
			a64_mvn_w(e, 9, 9);
			jitStore(x, 9, n);
			return true;
		case 0xb:  // neg
			jitLoad(x, 9, m);
			a64_neg_w(e, 9, 9);
			jitStore(x, 9, n);
			return true;
		case 0xc: case 0xd: case 0xe: case 0xf:  // extu.b, extu.w, exts.b, exts.w
			jitLoad(x, 9, m);
			if (low == 0xc) {
				a64_uxtb_w(e, 9, 9);
			} else if (low == 0xd) {
				a64_uxth_w(e, 9, 9);
			} else if (low == 0xe) {
				a64_sxtb_w(e, 9, 9);
			} else {
				a64_sxth_w(e, 9, 9);
			}
			jitStore(x, 9, n);
			return true;
		}
		return false;
	case 0x7:  // add #imm,Rn
		jitLoad(x, 9, n);
		if (imm & 0x80) {
			a64_sub_w_imm(e, 9, 9, 0x100 - imm);
		} else {
			a64_add_w_imm(e, 9, 9, imm);
		}
		jitStore(x, 9, n);
		return true;
	case 0x8:
		switch (n) {
		case 0x0: case 0x1:  // mov.b/w R0,@(disp,Rn): n is m's place here
			jitLoad(x, 1, m);
			a64_add_w_imm(e, 1, 1, low << n);
			jitLoad(x, 2, 0);
			jitStoreTo(x, n, address, count);
			return true;
		case 0x4: case 0x5:  // mov.b/w @(disp,Rm),R0
			jitLoad(x, 1, m);
			a64_add_w_imm(e, 1, 1, low << (n - 4));
			jitLoadFrom(x, n - 4, 0, address, count, 0, m);
			return true;
		case 0x8:  // cmp/eq #imm,R0
			jitLoad(x, 9, 0);
			a64_mov_w_imm(e, 10, (u32) (s8) imm);
			a64_cmp_w(e, 9, 10);
			jitSetT(x, A64_EQ);
			return true;
		}
		return false;
	case 0x9:  // mov.w @(disp,PC),Rn
		a64_mov_w_imm(e, 1, address + 4 + imm * 2);
		jitLoadFrom(x, 1, n, address, count, 0, n);
		return true;
	case 0xc:
		switch (n) {
		case 0x0: case 0x1: case 0x2:  // mov.x R0,@(disp,GBR)
			a64_ldr_w(e, 1, 19, OFF(regs.GBR));
			a64_add_w_imm(e, 1, 1, imm << n);
			jitLoad(x, 2, 0);
			jitStoreTo(x, n, address, count);
			return true;
		case 0x4: case 0x5: case 0x6:  // mov.x @(disp,GBR),R0
			a64_ldr_w(e, 1, 19, OFF(regs.GBR));
			a64_add_w_imm(e, 1, 1, imm << (n - 4));
			jitLoadFrom(x, n - 4, 0, address, count, 0, 0);
			return true;
		case 0x7:  // mova
			a64_mov_w_imm(e, 9, ((address + 4) & ~3u) + imm * 4);
			jitStore(x, 9, 0);
			return true;
		case 0x8: case 0x9: case 0xa: case 0xb:  // tst, and, xor, or #imm,R0
			jitLoad(x, 9, 0);
			a64_mov_w_imm(e, 10, imm);
			if (n == 0x8) {
				a64_tst_w(e, 9, 10);
				jitSetT(x, A64_EQ);
				return true;
			}
			if (n == 0x9) {
				a64_and_w(e, 9, 9, 10);
			} else if (n == 0xa) {
				a64_eor_w(e, 9, 9, 10);
			} else {
				a64_orr_w(e, 9, 9, 10);
			}
			jitStore(x, 9, 0);
			return true;
		}
		return false;
	case 0xd:  // mov.l @(disp,PC),Rn
		a64_mov_w_imm(e, 1, ((address + 4) & ~3u) + imm * 4);
		jitLoadFrom(x, 2, n, address, count, 0, n);
		return true;
	case 0xe:  // mov #imm,Rn
		a64_mov_w_imm(e, 9, (u32) (s8) imm);
		jitStore(x, 9, n);
		return true;
	}
	return false;
}

static bool jitIsBranch(u16 op) {
	return kinds[op] == SH2_KIND_REGISTERS_OUTSIDE_SLOT;
}

// The kinds of branch with a delay slot.
static bool jitDelayed(u16 op) {
	unsigned top = op >> 12;
	return top == 0xa || top == 0xb || (op & 0xff00) == 0x8d00 || (op & 0xff00) == 0x8f00
	       || (op & 0xf0ff) == 0x0023 || (op & 0xf0ff) == 0x0003 || (op & 0xf0ff) == 0x402b || (op & 0xf0ff) == 0x400b || op == 0x000b;
}

// The fetches of count instructions from address on (in one cache line), as the interpreter makes them:
// through the cache, or the bus when the code isn't cached.
static void jitFetch(struct SH2* S, u32 address, u32 count) {
	if (jitWaits(address)) {
		jitBail = 1;
		return;
	}
	CPU(S)->at = CPU(S)->done = 0;
	if (address >> 29 == SH2_AREA_CACHED && S->cache.enable && !S->cache.disableCode) {
		count = 1;  // (the rest of the line's fetches find it as the first left it)
	}
	for (u32 n = 0; n < count; n++) {
		shRead(S, SH2_WORD, SH2_FROM_CPU, address + 2 * n);
	}
}

static void jitFetchCall(struct JitCtx* x, u32 address, u32 count, u32 done) {
	a64_mov_x(&x->e, 0, 19);
	a64_mov_w_imm(&x->e, 1, address);
	a64_mov_w_imm(&x->e, 2, count);
	a64_mov_x_imm(&x->e, 9, (uintptr_t) jitFetch);
	a64_call_c(&x->e, 9);
	jitBailCheck(x, address, done);
}

// The block's branch and its delay slot as native code: the branch's target in PPC (computed before the
// slot, as the interpreter does; it leaves it there too), the slot, then PC. done: the clocks before it.
static void jitBranchNative(struct JitCtx* x, u16 op, u32 address, u16 slot, u32 done, bool* id) {
	struct A64* e = &x->e;
	unsigned m = op >> 8 & 15;
	a64ins* notTaken = NULL;
	switch (op >> 12) {
	case 0x8: {  // bt, bf, bt/s, bf/s
		u32 target = address + 8 + (u32) (i32) (s8) op * 2;
		bool onTrue = !(op & 0x0200), delayed = op & 0x0400;
		a64_ldr_w(e, 9, 19, OFF(regs.SR.T));
		notTaken = onTrue ? a64_cbz_w(e, 9) : a64_cbnz_w(e, 9);
		a64_mov_w_imm(e, 9, target);
		a64_str_w(e, 9, 19, OFF(regs.PPC));
		if (!delayed) {
			a64_str_w(e, 9, 19, OFF(regs.PC));
			a64_mov_w_imm(e, 0, done + 1);
			x->exits[x->exitCount++] = a64_b(e);
			a64_patch(notTaken, e->p);
			jitLeave(x, address + 2, done + 1);
			return;
		}
		break;
	}
	case 0xa: case 0xb:  // bra, bsr
		if (op >> 12 == 0xb) {
			a64_mov_w_imm(e, 9, address + 4);
			a64_str_w(e, 9, 19, OFF(regs.PR));
		}
		a64_mov_w_imm(e, 9, address + 8 + (u32) ((i32) ((u32) op << 20) >> 20) * 2);
		a64_str_w(e, 9, 19, OFF(regs.PPC));
		break;
	case 0x0:  // rts, braf, bsrf
		if (op == 0x000b) {
			a64_ldr_w(e, 9, 19, OFF(regs.PR));
			a64_add_w_imm(e, 9, 9, 4);
		} else {
			a64_ldr_w(e, 9, 19, OFF_R(m));
			a64_mov_w_imm(e, 10, address + 8);
			a64_add_w(e, 9, 9, 10);
			if ((op & 0xff) == 0x03) {
				a64_mov_w_imm(e, 10, address + 4);
				a64_str_w(e, 10, 19, OFF(regs.PR));
			}
		}
		a64_str_w(e, 9, 19, OFF(regs.PPC));
		break;
	default:  // jmp, jsr
		a64_ldr_w(e, 9, 19, OFF_R(m));
		a64_add_w_imm(e, 9, 9, 4);
		a64_str_w(e, 9, 19, OFF(regs.PPC));
		if ((op & 0xff) == 0x0b) {
			a64_mov_w_imm(e, 10, address + 4);
			a64_str_w(e, 10, 19, OFF(regs.PR));
		}
		break;
	}
	if (*id) {
		a64_str_w(e, WZR, 19, OFF(regs.ID));
		*id = false;
	}
	if (!jitNative(x, slot, address + 2, done + 1)) {
		a64_mov_x(e, 0, 19);
		a64_mov_w_imm(e, 1, slot);
		a64_mov_w_imm(e, 2, address + 2);
		a64_mov_x_imm(e, 9, (uintptr_t) jitExecute);
		a64_call_c(e, 9);
	}
	a64_ldr_w(e, 9, 19, OFF(regs.PPC));
	a64_str_w(e, 9, 19, OFF(regs.PC));
	a64_mov_w_imm(e, 0, done + 2);
	x->exits[x->exitCount++] = a64_b(e);
	if (notTaken) {
		a64_patch(notTaken, e->p);
		jitLeave(x, address + 2, done + 1);
	}
}

// Whether an instruction can be in a block (and isn't its branch): native, or one of the interpreter's
// that touch only the registers (not sleep, which stays where it is).
static bool jitCompilable(u16 op, u32 address) {
	static a64ins scratch[4096];
	struct JitCtx x = { .e = { .p = scratch, .end = scratch + sizeof(scratch) / sizeof(a64ins) } };
	return jitNative(&x, op, address, 0) || (kinds[op] == SH2_KIND_REGISTERS && op != 0x001b);
}

static void jitCompile(struct M32xCpu* c, u32 start, struct JitBlock* b) {
	if (!jitCode) {
		jitCode = a64_code_alloc(JIT_CODE);
		if (!jitCode) {
			m32xJitOn = false;
			b->address = start;
			b->kind = JIT_INTERPRETED;
			return;
		}
		jitNext = jitCode;
		jitEnd = jitCode + JIT_CODE / sizeof(a64ins);
	}
	if (jitEnd - jitNext < (ptrdiff_t) (64 << 10)) {
		jitReset();
	}
	b->address = start;
	b->kind = JIT_INTERPRETED;
	b->loop = false;
	b->wait = 0;
	b->fetched = ~0u;
	// Which instructions: up to the first branch and its delay slot, or one that can't be in a block.
	u16 ops[JIT_MAX + 1];
	const void* source = NULL;
	u32 count = 0, slot = 0;
	bool branch = false, registersOnly = true;
	while (count < JIT_MAX) {
		u32 address = start + 2 * count;
		const void* from;
		if (!jitWord(c, address, &ops[count], &from) || (count && (from != NULL) != (source != NULL))) {
			break;
		}
		if (!count) {
			source = from;
		}
		u16 op = ops[count];
		if (jitIsBranch(op)) {
			const void* slotFrom;
			if (jitDelayed(op) && (!jitWord(c, address + 2, &ops[count + 1], &slotFrom) || (slotFrom != NULL) != (source != NULL)
			                       || kinds[ops[count + 1]] != SH2_KIND_REGISTERS || (ops[count + 1] & 0xff00) == 0xc700)) {
				break;
			}
			// A loop of register instructions back to its start (a countdown, a wait for an interrupt) is
			// left to the interpreter, which parks it.
			b->loop = false;
			if ((op & 0xf000) != 0x0000 && (op & 0xf000) != 0x4000) {
				u32 target = (op >> 12) == 0xa || (op >> 12) == 0xb ? address + 4 + (u32) ((i32) ((u32) op << 20) >> 20) * 2
				                                                     : address + 4 + (u32) (i32) (s8) op * 2;
				b->loop = target == start;
				if (b->loop && registersOnly) {
					// Only the waits the interpreter would park: a countdown or a "bra" to itself.
					bool nops = true;
					for (u32 k = 0; k + 1 < count; k++) {
						nops &= ops[k] == 0x0009;
					}
					if (count && (op & 0xff00) == 0x8b00 && (ops[count - 1] & 0xf0ff) == 0x4010 && nops) {
						b->wait = 1, b->waitReg = ops[count - 1] >> 8 & 15, b->waitPer = (u8) (count + 1);
					} else if (count == 1 && (op & 0xff00) == 0x8f00 && (ops[0] & 0xf00f) == 0x2008 && (ops[0] >> 4 & 15) == (ops[0] >> 8 & 15)
					           && jitWord(c, address + 2, &ops[2], &from) && ops[2] == (0x70ff | (ops[0] & 0x0f00))) {
						b->wait = 2, b->waitReg = ops[0] >> 8 & 15, b->waitPer = 3;
					} else if (!count && op == 0xaffe && jitWord(c, address + 2, &ops[1], &from) && ops[1] == 0x0009) {
						b->wait = 16, b->waitPer = 2;
					} else {
						return;  // (left to the interpreter)
					}
				}
			}
			slot = jitDelayed(op);
			branch = true;
			count++;
			break;
		}
		if (!jitCompilable(op, address)) {
			break;
		}
		registersOnly &= kinds[op] == SH2_KIND_REGISTERS;
		count++;
	}
	if (!count) {
		return;
	}
	// Code that can change is compared with this copy before each run.
	u32 words = count + slot;
	b->source = source;
	b->bytes = (u8) (source ? words * 2 : 0);
	if (source) {
		memcpy(jitCopy[c == &m32x.shs][b - jitTable[c == &m32x.shs]], source, b->bytes);
	}
	bool fetched = start >> 29 <= SH2_AREA_UNCACHED;
	struct JitCtx x = { .e = { .p = jitNext, .end = jitEnd } };
	struct A64* e = &x.e;
	a64ins* entry = e->p;
	a64_stp_x_pre(e, 29, 30, SP, -48);
	a64_stp_x(e, 19, 20, SP, 16);
	a64_stp_x(e, 21, 22, SP, 32);
	a64_mov_x(e, 19, 0);
	// Its fetches are left out (x22 set) while the cache holds code as they last left it: no tag changed
	// since, and the cache on for code. (Its LRU bits then aren't moved as they would be.)
	u32 lastFetch = 0;
	if (fetched) {
		for (u32 n = 0; n < count; n++) {
			lastFetch = !n || !((start + 2 * n) & 15) ? n : lastFetch;
		}
		a64_mov_w_imm(e, 22, 0);
		a64_ldrh_w(e, 9, 19, OFF(cache.enable));
		a64_cmp_w_imm(e, 9, 1);
		a64ins* off = a64_bcond(e, A64_NE);
		a64_ldr_w(e, 9, 19, OFF(cache.changes));
		a64_mov_x_imm(e, 10, (uintptr_t) &b->fetched);
		a64_ldr_w(e, 10, 10, 0);
		a64_cmp_w(e, 9, 10);
		a64_cset_w(e, 22, A64_EQ);
		a64_patch(off, e->p);
	}
	bool id = true;  // ID may be set, by the last instruction or before the block
	for (u32 n = 0; n < count; n++) {
		u32 address = start + 2 * n;
		u16 op = ops[n];
		if (fetched && (!n || !(address & 15))) {
			u32 inLine = 1;
			while (n + inLine < words && ((address + 2 * inLine) & 15)) {
				inLine++;
			}
			a64ins* skip = a64_cbnz_w(e, 22);
			jitFetchCall(&x, address, inLine, n);
			if (n == lastFetch) {
				a64_ldr_w(e, 9, 19, OFF(cache.changes));
				a64_mov_x_imm(e, 10, (uintptr_t) &b->fetched);
				a64_str_w(e, 9, 10, 0);
			}
			a64_patch(skip, e->p);
		}
		if (branch && n == count - 1) {
			if (slot && fetched && !((address + 2) & 15)) {
				a64ins* skip = a64_cbnz_w(e, 22);
				jitFetchCall(&x, address + 2, 1, n);
				a64_patch(skip, e->p);
			}
			jitBranchNative(&x, op, address, ops[n + 1], n, &id);
			break;
		}
		if (id) {
			a64_str_w(e, WZR, 19, OFF(regs.ID));  // (each instruction clears it as it starts)
			id = false;
		}
		if (!jitNative(&x, op, address, n)) {
			a64_mov_x(e, 0, 19);
			a64_mov_w_imm(e, 1, op);
			a64_mov_w_imm(e, 2, address);
			a64_mov_x_imm(e, 9, (uintptr_t) jitExecute);
			a64_call_c(e, 9);
			id = true;
		}
	}
	if (!branch) {
		jitLeave(&x, start + 2 * count, count);
	}
	a64ins* epilogue = e->p;
	a64_mov_x_imm(e, 10, (uintptr_t) &jitClocks);
	a64_str_w(e, 0, 10, 0);
	a64_ldp_x(e, 19, 20, SP, 16);
	a64_ldp_x(e, 21, 22, SP, 32);
	a64_ldp_x_post(e, 29, 30, SP, 48);
	a64_ret(e);
	for (unsigned i = 0; i < x.exitCount; i++) {
		a64_patch(x.exits[i], epilogue);
	}
	if (e->full) {
		jitReset();
		return;
	}
	__builtin___clear_cache((char*) entry, (char*) e->p);
	jitNext = e->p;
	b->code = (void (*)(struct SH2*)) (void*) entry;
	b->kind = JIT_NATIVE;
}

// Whether nothing between units has work for the CPU, so a block can run.
static bool jitReady(struct M32xCpu* c) {
	struct SH2* S = &c->sh;
	return !c->nested && !c->stage && m32x.io.adapterReset && S->regs.PPM == SH2_BRANCH_STEP && !S->exceptions && leanResumable(S)
	       && (S->regs.ID || !irqPending(c));
}

// Fast's units from a CPU's next one on: blocks for as long as nothing between units has work (looked at
// again after a block touches memory) and no handover or timer's interrupt is due, their clocks counted
// together; polls parked (pollSkip) at blocks that loop to themselves. False when it ran none (the
// interpreter takes the unit, the poll looked at first).
static bool fastUnits(struct M32xCpu* c) {
	struct SH2* S = &c->sh;
	if (!m32xJitOn || m32x.trace) {
		pollSkip(c);
		return false;
	}
	bool ran = false;
	u32 budget = 0, pending = 0, seen = ~0u;
	u64 gap = 0;  // to the 68000's clock (pending counted in the thread's units against it: no division)
	while (true) {
		u32 touched = S->accesses + c->touches;
		if (touched != seen || pending >= budget || pending * c->thread.scalar > gap) {
			if (pending) {
				advance(c, pending);
				pending = 0;
				if (md.cpuThread.clock < c->thread.clock || c->cyclesUntilSh2Sync <= 0) {
					break;  // (a handover: fastHandover)
				}
			}
			if (!jitReady(c)) {
				break;
			}
			// (up to the 68000 or a handover, and short of the timers' interrupts: their counts aren't
			// looked at without an access that has the clocks counted first)
			gap = md.cpuThread.clock > c->thread.clock ? md.cpuThread.clock - c->thread.clock : 0;
			u32 sync = c->cyclesUntilSh2Sync > 1 ? (u32) c->cyclesUntilSh2Sync - 1 : 0;
			budget = timerBudget(c, sync, S->frt.tier.ovie | S->frt.tier.ociae | S->frt.tier.ocibe);
			budget += !budget;
			gap = gap > c->thread.scalar ? gap : c->thread.scalar;  // (one block at least)
			seen = touched;
		}
		if (jitFlush) {
			jitReset();
		}
		u32 address = S->regs.PC - 4;
		u32 index = address >> 1 & ((1 << JIT_TABLE_BITS) - 1);
		struct JitBlock* b = &jitTable[c == &m32x.shs][index];
		if (b->address != address || b->kind == JIT_EMPTY || (b->bytes && memcmp(b->source, jitCopy[c == &m32x.shs][index], b->bytes))) {
			jitCompile(c, address, b);
		}
		if (b->kind != JIT_NATIVE) {
			if (!ran) {
				pollSkip(c);
			}
			break;
		}
		if (b->wait && !c->nested) {
			// Parked over the turns that don't end it, then (or if that can't be) run as it is.
			u32 r = S->regs.R[b->waitReg];
			u32 turns = b->wait == 16 ? ~0u : b->wait == 1 ? r - 1 : r;
			if (pending) {
				advance(c, pending);
				pending = 0;
			}
			if (turns && turns <= (b->wait == 1 ? ~1u : ~0u) && park(c, b->waitPer, turns, b->wait == 16 ? 16 : b->waitReg)) {
				ran = true;
				break;
			}
		} else if (b->loop) {
			if (pending) {
				advance(c, pending);
				pending = 0;
				if (md.cpuThread.clock < c->thread.clock || c->cyclesUntilSh2Sync <= 0) {
					break;
				}
			}
			pollSkip(c);
			if (c->parked || c->cyclesUntilSh2Sync <= 0) {
				break;
			}
		}
		jitBail = 0;
		b->code(S);
		S->dmac.dreq[1] = 0;
		if (!jitClocks) {
			break;
		}
		pending += jitClocks;
		ran = true;
	}
	if (pending) {
		advance(c, pending);
	}
	return ran;
}

#else

bool m32xJitOn;

void m32xJitFlush(void) {
}

static bool fastUnits(struct M32xCpu* c) {
	pollSkip(c);
	return false;
}

#endif
