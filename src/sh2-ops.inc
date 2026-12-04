// Made by tools/sh2gen.py from ares's SH-2 (component/processor/sh2); edit that, not this.

static inline void shADD(struct SH2* S, u32 m, u32 n) {
  R[n] += R[m];
}

static inline void shADDC(struct SH2* S, u32 m, u32 n) {
  u32 a = R[n];
  u32 b = a + R[m];
  R[n] = b + SR.T;
  SR.T = a > b || b > R[n];
}

static inline void shADDI(struct SH2* S, u32 i, u32 n) {
  R[n] += (s8)i;
}

static inline void shADDV(struct SH2* S, u32 m, u32 n) {
  u32 d = ((s32)R[n] < 0);
  u32 s = ((s32)R[m] < 0) + d;
  R[n] += R[m];
  u32 r = ((s32)R[n] < 0) + d;
  SR.T = s != 1 ? r == 1 : 0;
}

static inline void shAND(struct SH2* S, u32 m, u32 n) {
  R[n] &= R[m];
}

static inline void shANDI(struct SH2* S, u32 i) {
  R[0] &= i;
}

static inline void shANDM(struct SH2* S, u32 i) {
  u8 b = readByte(GBR + R[0]);
  writeByte(GBR + R[0], b & i);
}

static inline void shBF(struct SH2* S, u32 d) {
  if(inDelaySlot()) return illegalSlotInstruction();
  if(SR.T == 0) {
    branch(PC + 4 + (s8)d * 2);
  }
}

static inline void shBFS(struct SH2* S, u32 d) {
  if(inDelaySlot()) return illegalSlotInstruction();
  if(SR.T == 0) {
    delaySlot(PC + 4 + (s8)d * 2);
  }
}

static inline void shBRA(struct SH2* S, u32 d) {
  if(inDelaySlot()) return illegalSlotInstruction();
  delaySlot(PC + 4 + i12(d) * 2);
}

static inline void shBRAF(struct SH2* S, u32 m) {
  if(inDelaySlot()) return illegalSlotInstruction();
  delaySlot(PC + 4 + R[m]);
}

static inline void shBSR(struct SH2* S, u32 d) {
  if(inDelaySlot()) return illegalSlotInstruction();
  PR = PC;
  delaySlot(PC + 4 + i12(d) * 2);
}

static inline void shBSRF(struct SH2* S, u32 m) {
  if(inDelaySlot()) return illegalSlotInstruction();
  PR = PC;
  delaySlot(PC + 4 + R[m]);
}

static inline void shBT(struct SH2* S, u32 d) {
  if(inDelaySlot()) return illegalSlotInstruction();
  if(SR.T == 1) {
    branch(PC + 4 + (s8)d * 2);
  }
}

static inline void shBTS(struct SH2* S, u32 d) {
  if(inDelaySlot()) return illegalSlotInstruction();
  if(SR.T == 1) {
    delaySlot(PC + 4 + (s8)d * 2);
  }
}

static inline void shCLRMAC(struct SH2* S) {
  MAC = 0;
}

static inline void shCLRT(struct SH2* S) {
  SR.T = 0;
}

static inline void shCMPEQ(struct SH2* S, u32 m, u32 n) {
  SR.T = R[n] == R[m];
}

static inline void shCMPGE(struct SH2* S, u32 m, u32 n) {
  SR.T = (s32)R[n] >= (s32)R[m];
}

static inline void shCMPGT(struct SH2* S, u32 m, u32 n) {
  SR.T = (s32)R[n] > (s32)R[m];
}

static inline void shCMPHI(struct SH2* S, u32 m, u32 n) {
  SR.T = R[n] > R[m];
}

static inline void shCMPHS(struct SH2* S, u32 m, u32 n) {
  SR.T = R[n] >= R[m];
}

static inline void shCMPIM(struct SH2* S, u32 i) {
  SR.T = R[0] == (s8)i;
}

static inline void shCMPPL(struct SH2* S, u32 n) {
  SR.T = (s32)R[n] > 0;
}

static inline void shCMPPZ(struct SH2* S, u32 n) {
  SR.T = (s32)R[n] >= 0;
}

static inline void shCMPSTR(struct SH2* S, u32 m, u32 n) {
  u32 t = R[n] ^ R[m];
  SR.T = !(t & 0xff << 24)
      || !(t & 0xff << 16)
      || !(t & 0xff << 8)
      || !(t & 0xff);
}

static inline void shDIV0S(struct SH2* S, u32 m, u32 n) {
  SR.Q = R[n] >> 31;
  SR.M = R[m] >> 31;
  SR.T = SR.Q != SR.M;
}

static inline void shDIV0U(struct SH2* S) {
  SR.Q = 0;
  SR.M = 0;
  SR.T = 0;
}

static inline void shDIV1(struct SH2* S, u32 m, u32 n) {
  bool q = SR.Q;
  SR.Q = R[n] >> 31;
  u64 r = R[n] = (u32) (R[n] << 1) | SR.T;
  if(q == SR.M) {
    r -= R[m];
  } else {
    r += R[m];
  }
  R[n] = r;
  SR.Q = (SR.Q ^ SR.M) ^ (r >> 32 & 1);
  SR.T = 1 - (SR.Q ^ SR.M);
}

static inline void shDMULS(struct SH2* S, u32 m, u32 n) {
  MAC = (s64)(s32)R[n] * (s32)R[m];
}

static inline void shDMULU(struct SH2* S, u32 m, u32 n) {
  MAC = (u64)R[n] * (u64)R[m];
}

static inline void shDT(struct SH2* S, u32 n) {
  SR.T = --R[n] == 0;
}

static inline void shEXTSB(struct SH2* S, u32 m, u32 n) {
  R[n] = (s8)R[m];
}

static inline void shEXTSW(struct SH2* S, u32 m, u32 n) {
  R[n] = (s16)R[m];
}

static inline void shEXTUB(struct SH2* S, u32 m, u32 n) {
  R[n] = (u8)R[m];
}

static inline void shEXTUW(struct SH2* S, u32 m, u32 n) {
  R[n] = (u16)R[m];
}

static inline void shILLEGAL(struct SH2* S) {
  illegalInstruction();
}

static inline void shJMP(struct SH2* S, u32 m) {
  if(inDelaySlot()) return illegalSlotInstruction();
  delaySlot(R[m] + 4);
}

static inline void shJSR(struct SH2* S, u32 m) {
  if(inDelaySlot()) return illegalSlotInstruction();
  PR = PC;
  delaySlot(R[m] + 4);
}

static inline void shLDCSR(struct SH2* S, u32 m) {
  srSet(R[m]);
  ID = 1;
}

static inline void shLDCGBR(struct SH2* S, u32 m) {
  GBR = R[m];
  ID = 1;
}

static inline void shLDCVBR(struct SH2* S, u32 m) {
  VBR = R[m];
  ID = 1;
}

static inline void shLDCMSR(struct SH2* S, u32 m) {
  srSet(readLong(R[m]));
  R[m] += 4;
  ID = 1;
}

static inline void shLDCMGBR(struct SH2* S, u32 m) {
  GBR = readLong(R[m]);
  R[m] += 4;
  ID = 1;
}

static inline void shLDCMVBR(struct SH2* S, u32 m) {
  VBR = readLong(R[m]);
  R[m] += 4;
  ID = 1;
}

static inline void shLDSMACH(struct SH2* S, u32 m) {
  MACH = R[m];
  ID = 1;
}

static inline void shLDSMACL(struct SH2* S, u32 m) {
  MACL = R[m];
  ID = 1;
}

static inline void shLDSPR(struct SH2* S, u32 m) {
  PR = R[m];
  ID = 1;
}

static inline void shLDSMMACH(struct SH2* S, u32 m) {
  MACH = readLong(R[m]);
  R[m] += 4;
  ID = 1;
}

static inline void shLDSMMACL(struct SH2* S, u32 m) {
  MACL = readLong(R[m]);
  R[m] += 4;
  ID = 1;
}

static inline void shLDSMPR(struct SH2* S, u32 m) {
  PR = readLong(R[m]);
  R[m] += 4;
  ID = 1;
}

static inline void shMACW(struct SH2* S, u32 m, u32 n) {
  s16 a = readWord(R[n]);
  R[n] += 2;
  s16 b = readWord(R[m]);
  R[m] += 2;
  if(!SR.S) {
    MAC = MAC + (s64)a * (s64)b;
  } else {
    s64 p = (s64)(s32)MACL + (s64)a * (s64)b;
    if(p != sclamp(32, p)) MACH |= 1;
    MACL = sclamp(32, p);
  }
}

static inline void shMACL_(struct SH2* S, u32 m, u32 n) {
  s32 a = readLong(R[n]);
  R[n] += 4;
  s32 b = readLong(R[m]);
  R[m] += 4;
  u64 sum = MAC + (s64)a * (s64)b;
  if(SR.S && sum > 0x00007fffffffffffull && sum < 0xffff800000000000ull) {
    sum = (s32)(a ^ b) < 0 ? 0xffff800000000000ull : 0x00007fffffffffffull;
  }
  MAC = sum;
}

static inline void shMOV(struct SH2* S, u32 m, u32 n) {
  R[n] = R[m];
}

static inline void shMOVBL(struct SH2* S, u32 m, u32 n) {
  R[n] = (s8)readByte(R[m]);
}

static inline void shMOVBL0(struct SH2* S, u32 m, u32 n) {
  R[n] = (s8)readByte(R[m] + R[0]);
}

static inline void shMOVBL4(struct SH2* S, u32 m, u32 d) {
  R[0] = (s8)readByte(R[m] + d);
}

static inline void shMOVBLG(struct SH2* S, u32 d) {
  R[0] = (s8)readByte(GBR + d);
}

static inline void shMOVBM(struct SH2* S, u32 m, u32 n) {
  u32 t = R[m];
  R[n] -= 1;
  writeByte(R[n], t);
}

static inline void shMOVBP(struct SH2* S, u32 m, u32 n) {
  R[n] = (s8)readByte(R[m]);
  if(n != m) R[m] += 1;
}

static inline void shMOVBS(struct SH2* S, u32 m, u32 n) {
  writeByte(R[n], R[m]);
}

static inline void shMOVBS0(struct SH2* S, u32 m, u32 n) {
  writeByte(R[n] + R[0], R[m]);
}

static inline void shMOVBS4(struct SH2* S, u32 d, u32 n) {
  writeByte(R[n] + d, R[0]);
}

static inline void shMOVBSG(struct SH2* S, u32 d) {
  writeByte(GBR + d, R[0]);
}

static inline void shMOVWL(struct SH2* S, u32 m, u32 n) {
  R[n] = (s16)readWord(R[m]);
}

static inline void shMOVWL0(struct SH2* S, u32 m, u32 n) {
  R[n] = (s16)readWord(R[m] + R[0]);
}

static inline void shMOVWL4(struct SH2* S, u32 m, u32 d) {
  R[0] = (s16)readWord(R[m] + d * 2);
}

static inline void shMOVWLG(struct SH2* S, u32 d) {
  R[0] = (s16)readWord(GBR + d * 2);
}

static inline void shMOVWM(struct SH2* S, u32 m, u32 n) {
  u32 t = R[m];
  R[n] -= 2;
  writeWord(R[n], t);
}

static inline void shMOVWP(struct SH2* S, u32 m, u32 n) {
  R[n] = (s16)readWord(R[m]);
  if(n != m) R[m] += 2;
}

static inline void shMOVWS(struct SH2* S, u32 m, u32 n) {
  writeWord(R[n], R[m]);
}

static inline void shMOVWS0(struct SH2* S, u32 m, u32 n) {
  writeWord(R[n] + R[0], R[m]);
}

static inline void shMOVWS4(struct SH2* S, u32 d, u32 n) {
  writeWord(R[n] + d * 2, R[0]);
}

static inline void shMOVWSG(struct SH2* S, u32 d) {
  writeWord(GBR + d * 2, R[0]);
}

static inline void shMOVLL(struct SH2* S, u32 m, u32 n) {
  R[n] = readLong(R[m]);
}

static inline void shMOVLL0(struct SH2* S, u32 m, u32 n) {
  R[n] = readLong(R[m] + R[0]);
}

static inline void shMOVLL4(struct SH2* S, u32 m, u32 d, u32 n) {
  R[n] = readLong(R[m] + d * 4);
}

static inline void shMOVLLG(struct SH2* S, u32 d) {
  R[0] = readLong(GBR + d * 4);
}

static inline void shMOVLM(struct SH2* S, u32 m, u32 n) {
  u32 t = R[m];
  R[n] -= 4;
  writeLong(R[n], t);
}

static inline void shMOVLP(struct SH2* S, u32 m, u32 n) {
  R[n] = readLong(R[m]);
  if(n != m) R[m] += 4;
}

static inline void shMOVLS(struct SH2* S, u32 m, u32 n) {
  writeLong(R[n], R[m]);
}

static inline void shMOVLS0(struct SH2* S, u32 m, u32 n) {
  writeLong(R[n] + R[0], R[m]);
}

static inline void shMOVLS4(struct SH2* S, u32 m, u32 d, u32 n) {
  writeLong(R[n] + d * 4, R[m]);
}

static inline void shMOVLSG(struct SH2* S, u32 d) {
  writeLong(GBR + d * 4, R[0]);
}

static inline void shMOVI(struct SH2* S, u32 i, u32 n) {
  R[n] = (s8)i;
}

static inline void shMOVWI(struct SH2* S, u32 d, u32 n) {
  u32 pc = inDelaySlot() ? PPC - 2 : PC;
  R[n] = (s16)readWord(pc + d * 2);
}

static inline void shMOVLI(struct SH2* S, u32 d, u32 n) {
  u32 pc = inDelaySlot() ? PPC - 2 : PC;
  R[n] = readLong((pc & ~3) + d * 4);
}

static inline void shMOVA(struct SH2* S, u32 d) {
  u32 pc = inDelaySlot() ? PPC - 2 : PC;
  R[0] = (pc & ~3) + d * 4;
}

static inline void shMOVT(struct SH2* S, u32 n) {
  R[n] = SR.T;
}

static inline void shMULL(struct SH2* S, u32 m, u32 n) {
  MACL = R[n] * R[m];
}

static inline void shMULS(struct SH2* S, u32 m, u32 n) {
  MACL = (s16)R[n] * (s16)R[m];
}

static inline void shMULU(struct SH2* S, u32 m, u32 n) {
  MACL = (u16)R[n] * (u16)R[m];
}

static inline void shNEG(struct SH2* S, u32 m, u32 n) {
  R[n] = 0 - R[m];
}

static inline void shNEGC(struct SH2* S, u32 m, u32 n) {
  u32 t = 0 - R[m];
  R[n] = t - SR.T;
  SR.T = 0 < t || t < R[n];
}

static inline void shNOP(struct SH2* S) {
}

static inline void shNOT(struct SH2* S, u32 m, u32 n) {
  R[n] = ~R[m];
}

static inline void shOR(struct SH2* S, u32 m, u32 n) {
  R[n] |= R[m];
}

static inline void shORI(struct SH2* S, u32 i) {
  R[0] |= i;
}

static inline void shORM(struct SH2* S, u32 i) {
  u8 b = readByte(GBR + R[0]);
  writeByte(GBR + R[0], b | i);
}

static inline void shROTCL(struct SH2* S, u32 n) {
  bool c = R[n] >> 31;
  R[n] = R[n] << 1 | SR.T;
  SR.T = c;
}

static inline void shROTCR(struct SH2* S, u32 n) {
  bool c = R[n] & 1;
  R[n] = R[n] >> 1 | SR.T << 31;
  SR.T = c;
}

static inline void shROTL(struct SH2* S, u32 n) {
  SR.T = R[n] >> 31;
  R[n] = R[n] << 1 | R[n] >> 31;
}

static inline void shROTR(struct SH2* S, u32 n) {
  SR.T = R[n] & 1;
  R[n] = R[n] >> 1 | R[n] << 31;
}

static inline void shRTE(struct SH2* S) {
  if(inDelaySlot()) return illegalSlotInstruction();
  delaySlot(readLong(SP + 0) + 4);
  srSet(readLong(SP + 4));
  SP += 8;
}

static inline void shRTS(struct SH2* S) {
  if(inDelaySlot()) return illegalSlotInstruction();
  delaySlot(PR + 4);
}

static inline void shSETT(struct SH2* S) {
  SR.T = 1;
}

static inline void shSHAL(struct SH2* S, u32 n) {
  SR.T = R[n] >> 31;
  R[n] <<= 1;
}

static inline void shSHAR(struct SH2* S, u32 n) {
  SR.T = R[n] & 1;
  R[n] = (s32)R[n] >> 1;
}

static inline void shSHLL(struct SH2* S, u32 n) {
  SR.T = R[n] >> 31;
  R[n] <<= 1;
}

static inline void shSHLL2(struct SH2* S, u32 n) {
  R[n] <<= 2;
}

static inline void shSHLL8(struct SH2* S, u32 n) {
  R[n] <<= 8;
}

static inline void shSHLL16(struct SH2* S, u32 n) {
  R[n] <<= 16;
}

static inline void shSHLR(struct SH2* S, u32 n) {
  SR.T = R[n] & 1;
  R[n] >>= 1;
}

static inline void shSHLR2(struct SH2* S, u32 n) {
  R[n] >>= 2;
}

static inline void shSHLR8(struct SH2* S, u32 n) {
  R[n] >>= 8;
}

static inline void shSHLR16(struct SH2* S, u32 n) {
  R[n] >>= 16;
}

static inline void shSLEEP(struct SH2* S) {
  if(!ET) {
    PC -= 2;
  } else {
    ET = 0;
  }
}

static inline void shSTCSR(struct SH2* S, u32 n) {
  R[n] = srGet();
  ID = 1;
}

static inline void shSTCGBR(struct SH2* S, u32 n) {
  R[n] = GBR;
  ID = 1;
}

static inline void shSTCVBR(struct SH2* S, u32 n) {
  R[n] = VBR;
  ID = 1;
}

static inline void shSTCMSR(struct SH2* S, u32 n) {
  R[n] -= 4;
  writeLong(R[n], srGet());
  ID = 1;
}

static inline void shSTCMGBR(struct SH2* S, u32 n) {
  R[n] -= 4;
  writeLong(R[n], GBR);
  ID = 1;
}

static inline void shSTCMVBR(struct SH2* S, u32 n) {
  R[n] -= 4;
  writeLong(R[n], VBR);
  ID = 1;
}

static inline void shSTSMACH(struct SH2* S, u32 n) {
  R[n] = MACH;
  ID = 1;
}

static inline void shSTSMACL(struct SH2* S, u32 n) {
  R[n] = MACL;
  ID = 1;
}

static inline void shSTSPR(struct SH2* S, u32 n) {
  R[n] = PR;
  ID = 1;
}

static inline void shSTSMMACH(struct SH2* S, u32 n) {
  R[n] -= 4;
  writeLong(R[n], MACH);
  ID = 1;
}

static inline void shSTSMMACL(struct SH2* S, u32 n) {
  R[n] -= 4;
  writeLong(R[n], MACL);
  ID = 1;
}

static inline void shSTSMPR(struct SH2* S, u32 n) {
  R[n] -= 4;
  writeLong(R[n], PR);
  ID = 1;
}

static inline void shSUB(struct SH2* S, u32 m, u32 n) {
  R[n] -= R[m];
}

static inline void shSUBC(struct SH2* S, u32 m, u32 n) {
  u32 a = R[n];
  u32 b = a - R[m];
  R[n] = b - SR.T;
  SR.T = a < b || b < R[n];
}

static inline void shSUBV(struct SH2* S, u32 m, u32 n) {
  u32 d = ((s32)R[n] < 0);
  u32 s = ((s32)R[m] < 0) + d;
  R[n] -= R[m];
  u32 r = ((s32)R[n] < 0) + d;
  SR.T = s == 1 ? r == 1 : 0;
}

static inline void shSWAPB(struct SH2* S, u32 m, u32 n) {
  R[n] = R[m] & ~0xffff | R[m] >> 8 & 0x00ff | R[m] << 8 & 0xff00;
}

static inline void shSWAPW(struct SH2* S, u32 m, u32 n) {
  R[n] = R[m] << 16 | R[m] >> 16;
}

static inline void shTAS(struct SH2* S, u32 n) {
  
  u8 b = readByteInternal(R[n]);
  SR.T = b == 0;
  writeByte(R[n], b | 0x80);
}

static inline void shTRAPA(struct SH2* S, u32 i) {
  if(inDelaySlot()) return illegalSlotInstruction();
  push(srGet());
  push(PC - 2);
  branch(readLong(VBR + i * 4) + 4);
}

static inline void shTST(struct SH2* S, u32 m, u32 n) {
  SR.T = (R[n] & R[m]) == 0;
}

static inline void shTSTI(struct SH2* S, u32 i) {
  SR.T = (R[0] & i) == 0;
}

static inline void shTSTM(struct SH2* S, u32 i) {
  u8 b = readByte(GBR + R[0]);
  SR.T = (b & i) == 0;
}

static inline void shXOR(struct SH2* S, u32 m, u32 n) {
  R[n] ^= R[m];
}

static inline void shXORI(struct SH2* S, u32 i) {
  R[0] ^= i;
}

static inline void shXORM(struct SH2* S, u32 i) {
  u8 b = readByte(GBR + R[0]);
  writeByte(GBR + R[0], b ^ i);
}

static inline void shXTRCT(struct SH2* S, u32 m, u32 n) {
  R[n] = R[n] >> 16 | R[m] << 16;
}

static void shExecute(struct SH2* S, u16 opcode)
{
  #define n   (opcode >> 8 & 0x00f)
  #define m   (opcode >> 4 & 0x00f)
  #define i   (opcode >> 0 & 0x0ff)
  #define d4  (opcode >> 0 & 0x00f)
  #define d8  (opcode >> 0 & 0x0ff)
  #define d12 (opcode >> 0 & 0xfff)
  switch(opcode >> 8 & 0x00f0 | opcode & 0x000f) {
  op(0x04, MOVBS0, m, n);                     //MOV.B   Rm,@(R0,Rn)
  op(0x05, MOVWS0, m, n);                     //MOV.W   Rm,@(R0,Rn)
  op(0x06, MOVLS0, m, n);                     //MOV.L   Rm,@(R0,Rn)
  op(0x07, MULL, m, n);                       //MUL.L   Rm,Rn
  op(0x0c, MOVBL0, m, n);                     //MOV.B   @(R0,Rm),Rn
  op(0x0d, MOVWL0, m, n);                     //MOV.W   @(R0,Rm),Rn
  op(0x0e, MOVLL0, m, n);                     //MOV.L   @(R0,Rm),Rn
  op(0x0f, MACL_, m, n);                      //MAC.L   @Rm+,@Rn+
  op(range16(0x10, 0x1f), MOVLS4, m, d4, n);  //MOV.L   Rm,@(disp,Rn)
  op(0x20, MOVBS, m, n);                      //MOV.B   Rm,@Rn
  op(0x21, MOVWS, m, n);                      //MOV.W   Rm,@Rn
  op(0x22, MOVLS, m, n);                      //MOV.L   Rm,@Rn
  op(0x24, MOVBM, m, n);                      //MOV.B   Rm,@-Rn
  op(0x25, MOVWM, m, n);                      //MOV.W   Rm,@-Rn
  op(0x26, MOVLM, m, n);                      //MOV.L   Rm,@-Rn
  op(0x27, DIV0S, m, n);                      //DIV0S   Rm,Rn
  op(0x28, TST, m, n);                        //TST     Rm,Rn
  op(0x29, AND, m, n);                        //AND     Rm,Rn
  op(0x2a, XOR, m, n);                        //XOR     Rm,Rn
  op(0x2b, OR, m, n);                         //OR      Rm,Rn
  op(0x2c, CMPSTR, m, n);                     //CMP/STR Rm,Rn
  op(0x2d, XTRCT, m, n);                      //XTRCT   Rm,Rn
  op(0x2e, MULU, m, n);                       //MULU    Rm,Rn
  op(0x2f, MULS, m, n);                       //MULS    Rm,Rn
  op(0x30, CMPEQ, m, n);                      //CMP/EQ  Rm,Rn
  op(0x32, CMPHS, m, n);                      //CMP/HS  Rm,Rn
  op(0x33, CMPGE, m, n);                      //CMP/GE  Rm,Rn
  op(0x34, DIV1, m, n);                       //DIV1    Rm,Rn
  op(0x35, DMULU, m, n);                      //DMULU.L Rm,Rn
  op(0x36, CMPHI, m, n);                      //CMP/HI  Rm,Rn
  op(0x37, CMPGT, m, n);                      //CMP/GT  Rm,Rn
  op(0x38, SUB, m, n);                        //SUB     Rm,Rn
  op(0x3a, SUBC, m, n);                       //SUBC    Rm,Rn
  op(0x3b, SUBV, m, n);                       //SUBV    Rm,Rn
  op(0x3c, ADD, m, n);                        //ADD     Rm,Rn
  op(0x3d, DMULS, m, n);                      //DMULS.L Rm,Rn
  op(0x3e, ADDC, m, n);                       //ADDC    Rm,Rn
  op(0x3f, ADDV, m, n);                       //ADDV    Rm,Rn
  op(0x4f, MACW, m, n);                       //MAC.W   @Rm+,@Rn+
  op(range16(0x50, 0x5f), MOVLL4, m, d4, n);  //MOV.L   @(disp,Rm),Rn
  op(0x60, MOVBL, m, n);                      //MOV.B   @Rm,Rn
  op(0x61, MOVWL, m, n);                      //MOV.W   @Rm,Rn
  op(0x62, MOVLL, m, n);                      //MOV.L   @Rm,Rn
  op(0x63, MOV, m, n);                        //MOV     Rm,Rn
  op(0x64, MOVBP, m, n);                      //MOV.B   @Rm+,Rn
  op(0x65, MOVWP, m, n);                      //MOV.W   @Rm+,Rn
  op(0x66, MOVLP, m, n);                      //MOV.L   @Rm+,Rn
  op(0x67, NOT, m, n);                        //NOT     Rm,Rn
  op(0x68, SWAPB, m, n);                      //SWAP.B  Rm,Rn
  op(0x69, SWAPW, m, n);                      //SWAP.W  Rm,Rn
  op(0x6a, NEGC, m, n);                       //NEGC    Rm,Rn
  op(0x6b, NEG, m, n);                        //NEG     Rm,Rn
  op(0x6c, EXTUB, m, n);                      //EXTU.B  Rm,Rn
  op(0x6d, EXTUW, m, n);                      //EXTU.W  Rm,Rn
  op(0x6e, EXTSB, m, n);                      //EXTS.B  Rm,Rn
  op(0x6f, EXTSW, m, n);                      //EXTS.W  Rm,Rn
  op(range16(0x70, 0x7f), ADDI, i, n);        //ADD     #imm,Rn
  op(range16(0x90, 0x9f), MOVWI, d8, n);      //MOV.W   @(disp,PC),Rn
  br(range16(0xa0, 0xaf), BRA, d12);          //BRA     disp
  br(range16(0xb0, 0xbf), BSR, d12);          //BSR     disp
  op(range16(0xd0, 0xdf), MOVLI, d8, n);      //MOV.L   @(disp.PC),Rn
  op(range16(0xe0, 0xef), MOVI, i, n);        //MOV     #imm,Rn
  }
  #undef n
  #undef m
  #undef i
  #undef d4
  #undef d8
  #undef d12

  #define n  (opcode >> 8 & 0x0f)
  #define m  (opcode >> 4 & 0x0f)  //n for 0x80,0x81,0x84,0x85
  #define i  (opcode >> 0 & 0xff)
  #define d4 (opcode >> 0 & 0x0f)
  #define d8 (opcode >> 0 & 0xff)
  switch(opcode >> 8) {
  op(0x80, MOVBS4, d4, m);  //MOV.B  R0,@(disp,Rn)
  op(0x81, MOVWS4, d4, m);  //MOV.W  R0,@(disp,Rn)
  op(0x84, MOVBL4, m, d4);  //MOV.B  @(disp,Rm),R0
  op(0x85, MOVWL4, m, d4);  //MOV.W  @(disp,Rm),R0
  op(0x88, CMPIM, i);       //CMP/EQ #imm,R0
  br(0x89, BT, d8);         //BT     disp
  br(0x8b, BF, d8);         //BF     disp
  br(0x8d, BTS, d8);        //BT/S   disp
  br(0x8f, BFS, d8);        //BF/S   disp
  op(0xc0, MOVBSG, d8);     //MOV.B  R0,@(disp,GBR)
  op(0xc1, MOVWSG, d8);     //MOV.W  R0,@(disp,GBR)
  op(0xc2, MOVLSG, d8);     //MOV.L  R0,@(disp,GBR)
  br(0xc3, TRAPA, i);       //TRAPA  #imm
  op(0xc4, MOVBLG, d8);     //MOV.B  @(disp,GBR),R0
  op(0xc5, MOVWLG, d8);     //MOV.W  @(disp,GBR),R0
  op(0xc6, MOVLLG, d8);     //MOV.L  @(disp,GBR),R0
  op(0xc7, MOVA, d8);       //MOVA   @(disp,PC),R0
  op(0xc8, TSTI, i);        //TST    #imm,R0
  op(0xc9, ANDI, i);        //AND    #imm,R0
  op(0xca, XORI, i);        //XOR    #imm,R0
  op(0xcb, ORI, i);         //OR     #imm,R0
  op(0xcc, TSTM, i);        //TST.B  #imm,@(R0,GBR)
  op(0xcd, ANDM, i);        //AND.B  #imm,@(R0,GBR)
  op(0xce, XORM, i);        //XOR.B  #imm,@(R0,GBR)
  op(0xcf, ORM, i);         //OR.B   #imm,@(R0,GBR)
  }
  #undef n
  #undef m
  #undef i
  #undef d4
  #undef d8

  #define n (opcode >> 8 & 0xf)
  #define m (opcode >> 8 & 0xf)
  switch(opcode >> 4 & 0x0f00 | opcode & 0x00ff) {
  op(0x002, STCSR, n);     //STC    SR,Rn
  br(0x003, BSRF, m);      //BSRF   Rm
  op(0x00a, STSMACH, n);   //STS    MACH,Rn
  op(0x012, STCGBR, n);    //STC    GBR,Rn
  op(0x01a, STSMACL, n);   //STS    MACL,Rn
  op(0x022, STCVBR, n);    //STC    VBR,Rn
  br(0x023, BRAF, m);      //BRAF   Rm
  op(0x029, MOVT, n);      //MOVT   Rn
  op(0x02a, STSPR, m);     //STS    PR,Rn
  op(0x400, SHLL, n);      //SHLL   Rn
  op(0x401, SHLR, n);      //SHLR   Rn
  op(0x402, STSMMACH, n);  //STS.L  MACH,@-Rn
  op(0x403, STCMSR, n);    //STC.L  SR,@-Rn
  op(0x404, ROTL, n);      //ROTL   Rn
  op(0x405, ROTR, n);      //ROTR   Rn
  op(0x406, LDSMMACH, m);  //LDS.L  @Rm+,MACH
  op(0x407, LDCMSR, m);    //LDC.L  @Rm+,SR
  op(0x408, SHLL2, n);     //SHLL2  Rn
  op(0x409, SHLR2, n);     //SHLR2  Rn
  op(0x40a, LDSMACH, m);   //LDS    Rm,MACH
  br(0x40b, JSR, m);       //JSR    @Rm
  op(0x40e, LDCSR, m);     //LDC    Rm,SR
  op(0x410, DT, n);        //DT     Rn
  op(0x411, CMPPZ, n);     //CMP/PZ Rn
  op(0x412, STSMMACL, n);  //STS.L  MACL,@-Rn
  op(0x413, STCMGBR, n);   //STC.L  GBR,@-Rn
  op(0x415, CMPPL, n);     //CMP/PL Rn
  op(0x416, LDSMMACL, m);  //LDS.L  @Rm+,MACL
  op(0x417, LDCMGBR, m);   //LDC.L  @Rm+,GBR
  op(0x418, SHLL8, n);     //SHLL8  Rn
  op(0x419, SHLR8, n);     //SHLR8  Rn
  op(0x41a, LDSMACL, m);   //LDS    Rm,MACL
  op(0x41b, TAS, n);       //TAS    @Rn
  op(0x41e, LDCGBR, m);    //LDC    Rm,GBR
  op(0x420, SHAL, n);      //SHAL   Rn
  op(0x421, SHAR, n);      //SHAR   Rn
  op(0x422, STSMPR, n);    //STS.L  PR,@-Rn
  op(0x423, STCMVBR, n);   //STC.L  VBR,@-Rn
  op(0x424, ROTCL, n);     //ROTCL  Rn
  op(0x425, ROTCR, n);     //ROTCR  Rn
  op(0x426, LDSMPR, m);    //LDS.L  @Rm+,PR
  op(0x427, LDCMVBR, m);   //LDC.L  @Rm+,VBR
  op(0x428, SHLL16, n);    //SHLL16 Rn
  op(0x429, SHLR16, n);    //SHLR16 Rn
  op(0x42a, LDSPR, m);     //LDS    Rm,PR
  br(0x42b, JMP, m);       //JMP    @Rm
  op(0x42e, LDCVBR, m);    //LDC    Rm,VBR
  }
  #undef n
  #undef m

  switch(opcode) {
  op(0x0008, CLRT);    //CLRT
  op(0x0009, NOP);     //NOP
  br(0x000b, RTS);     //RTS
  op(0x0018, SETT);    //SETT
  op(0x0019, DIV0U);   //DIV0U
  br(0x001b, SLEEP);   //SLEEP
  op(0x0028, CLRMAC);  //CLRMAC
  br(0x002b, RTE);     //RTE
  }

  switch(0) {
  br(0, ILLEGAL);
  }
}

enum {
	SH2_KIND_ADD = SH2_KIND_REGISTERS,
	SH2_KIND_ADDC = SH2_KIND_REGISTERS,
	SH2_KIND_ADDI = SH2_KIND_REGISTERS,
	SH2_KIND_ADDV = SH2_KIND_REGISTERS,
	SH2_KIND_AND = SH2_KIND_REGISTERS,
	SH2_KIND_ANDI = SH2_KIND_REGISTERS,
	SH2_KIND_ANDM = SH2_KIND_OTHER,
	SH2_KIND_BF = SH2_KIND_REGISTERS_OUTSIDE_SLOT,
	SH2_KIND_BFS = SH2_KIND_REGISTERS_OUTSIDE_SLOT,
	SH2_KIND_BRA = SH2_KIND_REGISTERS_OUTSIDE_SLOT,
	SH2_KIND_BRAF = SH2_KIND_REGISTERS_OUTSIDE_SLOT,
	SH2_KIND_BSR = SH2_KIND_REGISTERS_OUTSIDE_SLOT,
	SH2_KIND_BSRF = SH2_KIND_REGISTERS_OUTSIDE_SLOT,
	SH2_KIND_BT = SH2_KIND_REGISTERS_OUTSIDE_SLOT,
	SH2_KIND_BTS = SH2_KIND_REGISTERS_OUTSIDE_SLOT,
	SH2_KIND_CLRMAC = SH2_KIND_REGISTERS,
	SH2_KIND_CLRT = SH2_KIND_REGISTERS,
	SH2_KIND_CMPEQ = SH2_KIND_REGISTERS,
	SH2_KIND_CMPGE = SH2_KIND_REGISTERS,
	SH2_KIND_CMPGT = SH2_KIND_REGISTERS,
	SH2_KIND_CMPHI = SH2_KIND_REGISTERS,
	SH2_KIND_CMPHS = SH2_KIND_REGISTERS,
	SH2_KIND_CMPIM = SH2_KIND_REGISTERS,
	SH2_KIND_CMPPL = SH2_KIND_REGISTERS,
	SH2_KIND_CMPPZ = SH2_KIND_REGISTERS,
	SH2_KIND_CMPSTR = SH2_KIND_REGISTERS,
	SH2_KIND_DIV0S = SH2_KIND_REGISTERS,
	SH2_KIND_DIV0U = SH2_KIND_REGISTERS,
	SH2_KIND_DIV1 = SH2_KIND_REGISTERS,
	SH2_KIND_DMULS = SH2_KIND_REGISTERS,
	SH2_KIND_DMULU = SH2_KIND_REGISTERS,
	SH2_KIND_DT = SH2_KIND_REGISTERS,
	SH2_KIND_EXTSB = SH2_KIND_REGISTERS,
	SH2_KIND_EXTSW = SH2_KIND_REGISTERS,
	SH2_KIND_EXTUB = SH2_KIND_REGISTERS,
	SH2_KIND_EXTUW = SH2_KIND_REGISTERS,
	SH2_KIND_ILLEGAL = SH2_KIND_OTHER,
	SH2_KIND_JMP = SH2_KIND_REGISTERS_OUTSIDE_SLOT,
	SH2_KIND_JSR = SH2_KIND_REGISTERS_OUTSIDE_SLOT,
	SH2_KIND_LDCSR = SH2_KIND_REGISTERS,
	SH2_KIND_LDCGBR = SH2_KIND_REGISTERS,
	SH2_KIND_LDCVBR = SH2_KIND_REGISTERS,
	SH2_KIND_LDCMSR = SH2_KIND_OTHER,
	SH2_KIND_LDCMGBR = SH2_KIND_OTHER,
	SH2_KIND_LDCMVBR = SH2_KIND_OTHER,
	SH2_KIND_LDSMACH = SH2_KIND_REGISTERS,
	SH2_KIND_LDSMACL = SH2_KIND_REGISTERS,
	SH2_KIND_LDSPR = SH2_KIND_REGISTERS,
	SH2_KIND_LDSMMACH = SH2_KIND_OTHER,
	SH2_KIND_LDSMMACL = SH2_KIND_OTHER,
	SH2_KIND_LDSMPR = SH2_KIND_OTHER,
	SH2_KIND_MACW = SH2_KIND_OTHER,
	SH2_KIND_MACL_ = SH2_KIND_OTHER,
	SH2_KIND_MOV = SH2_KIND_REGISTERS,
	SH2_KIND_MOVBL = SH2_KIND_OTHER,
	SH2_KIND_MOVBL0 = SH2_KIND_OTHER,
	SH2_KIND_MOVBL4 = SH2_KIND_OTHER,
	SH2_KIND_MOVBLG = SH2_KIND_OTHER,
	SH2_KIND_MOVBM = SH2_KIND_OTHER,
	SH2_KIND_MOVBP = SH2_KIND_OTHER,
	SH2_KIND_MOVBS = SH2_KIND_OTHER,
	SH2_KIND_MOVBS0 = SH2_KIND_OTHER,
	SH2_KIND_MOVBS4 = SH2_KIND_OTHER,
	SH2_KIND_MOVBSG = SH2_KIND_OTHER,
	SH2_KIND_MOVWL = SH2_KIND_OTHER,
	SH2_KIND_MOVWL0 = SH2_KIND_OTHER,
	SH2_KIND_MOVWL4 = SH2_KIND_OTHER,
	SH2_KIND_MOVWLG = SH2_KIND_OTHER,
	SH2_KIND_MOVWM = SH2_KIND_OTHER,
	SH2_KIND_MOVWP = SH2_KIND_OTHER,
	SH2_KIND_MOVWS = SH2_KIND_OTHER,
	SH2_KIND_MOVWS0 = SH2_KIND_OTHER,
	SH2_KIND_MOVWS4 = SH2_KIND_OTHER,
	SH2_KIND_MOVWSG = SH2_KIND_OTHER,
	SH2_KIND_MOVLL = SH2_KIND_OTHER,
	SH2_KIND_MOVLL0 = SH2_KIND_OTHER,
	SH2_KIND_MOVLL4 = SH2_KIND_OTHER,
	SH2_KIND_MOVLLG = SH2_KIND_OTHER,
	SH2_KIND_MOVLM = SH2_KIND_OTHER,
	SH2_KIND_MOVLP = SH2_KIND_OTHER,
	SH2_KIND_MOVLS = SH2_KIND_OTHER,
	SH2_KIND_MOVLS0 = SH2_KIND_OTHER,
	SH2_KIND_MOVLS4 = SH2_KIND_OTHER,
	SH2_KIND_MOVLSG = SH2_KIND_OTHER,
	SH2_KIND_MOVI = SH2_KIND_REGISTERS,
	SH2_KIND_MOVWI = SH2_KIND_OTHER,
	SH2_KIND_MOVLI = SH2_KIND_OTHER,
	SH2_KIND_MOVA = SH2_KIND_REGISTERS,
	SH2_KIND_MOVT = SH2_KIND_REGISTERS,
	SH2_KIND_MULL = SH2_KIND_REGISTERS,
	SH2_KIND_MULS = SH2_KIND_REGISTERS,
	SH2_KIND_MULU = SH2_KIND_REGISTERS,
	SH2_KIND_NEG = SH2_KIND_REGISTERS,
	SH2_KIND_NEGC = SH2_KIND_REGISTERS,
	SH2_KIND_NOP = SH2_KIND_REGISTERS,
	SH2_KIND_NOT = SH2_KIND_REGISTERS,
	SH2_KIND_OR = SH2_KIND_REGISTERS,
	SH2_KIND_ORI = SH2_KIND_REGISTERS,
	SH2_KIND_ORM = SH2_KIND_OTHER,
	SH2_KIND_ROTCL = SH2_KIND_REGISTERS,
	SH2_KIND_ROTCR = SH2_KIND_REGISTERS,
	SH2_KIND_ROTL = SH2_KIND_REGISTERS,
	SH2_KIND_ROTR = SH2_KIND_REGISTERS,
	SH2_KIND_RTE = SH2_KIND_OTHER,
	SH2_KIND_RTS = SH2_KIND_REGISTERS_OUTSIDE_SLOT,
	SH2_KIND_SETT = SH2_KIND_REGISTERS,
	SH2_KIND_SHAL = SH2_KIND_REGISTERS,
	SH2_KIND_SHAR = SH2_KIND_REGISTERS,
	SH2_KIND_SHLL = SH2_KIND_REGISTERS,
	SH2_KIND_SHLL2 = SH2_KIND_REGISTERS,
	SH2_KIND_SHLL8 = SH2_KIND_REGISTERS,
	SH2_KIND_SHLL16 = SH2_KIND_REGISTERS,
	SH2_KIND_SHLR = SH2_KIND_REGISTERS,
	SH2_KIND_SHLR2 = SH2_KIND_REGISTERS,
	SH2_KIND_SHLR8 = SH2_KIND_REGISTERS,
	SH2_KIND_SHLR16 = SH2_KIND_REGISTERS,
	SH2_KIND_SLEEP = SH2_KIND_REGISTERS,
	SH2_KIND_STCSR = SH2_KIND_REGISTERS,
	SH2_KIND_STCGBR = SH2_KIND_REGISTERS,
	SH2_KIND_STCVBR = SH2_KIND_REGISTERS,
	SH2_KIND_STCMSR = SH2_KIND_OTHER,
	SH2_KIND_STCMGBR = SH2_KIND_OTHER,
	SH2_KIND_STCMVBR = SH2_KIND_OTHER,
	SH2_KIND_STSMACH = SH2_KIND_REGISTERS,
	SH2_KIND_STSMACL = SH2_KIND_REGISTERS,
	SH2_KIND_STSPR = SH2_KIND_REGISTERS,
	SH2_KIND_STSMMACH = SH2_KIND_OTHER,
	SH2_KIND_STSMMACL = SH2_KIND_OTHER,
	SH2_KIND_STSMPR = SH2_KIND_OTHER,
	SH2_KIND_SUB = SH2_KIND_REGISTERS,
	SH2_KIND_SUBC = SH2_KIND_REGISTERS,
	SH2_KIND_SUBV = SH2_KIND_REGISTERS,
	SH2_KIND_SWAPB = SH2_KIND_REGISTERS,
	SH2_KIND_SWAPW = SH2_KIND_REGISTERS,
	SH2_KIND_TAS = SH2_KIND_OTHER,
	SH2_KIND_TRAPA = SH2_KIND_OTHER,
	SH2_KIND_TST = SH2_KIND_REGISTERS,
	SH2_KIND_TSTI = SH2_KIND_REGISTERS,
	SH2_KIND_TSTM = SH2_KIND_OTHER,
	SH2_KIND_XOR = SH2_KIND_REGISTERS,
	SH2_KIND_XORI = SH2_KIND_REGISTERS,
	SH2_KIND_XORM = SH2_KIND_OTHER,
	SH2_KIND_XTRCT = SH2_KIND_REGISTERS,
};

static inline u8 shKind(u16 opcode)
{
  #define n   (opcode >> 8 & 0x00f)
  #define m   (opcode >> 4 & 0x00f)
  #define i   (opcode >> 0 & 0x0ff)
  #define d4  (opcode >> 0 & 0x00f)
  #define d8  (opcode >> 0 & 0x0ff)
  #define d12 (opcode >> 0 & 0xfff)
  switch(opcode >> 8 & 0x00f0 | opcode & 0x000f) {
  kind(0x04, MOVBS0, m, n);                     //MOV.B   Rm,@(R0,Rn)
  kind(0x05, MOVWS0, m, n);                     //MOV.W   Rm,@(R0,Rn)
  kind(0x06, MOVLS0, m, n);                     //MOV.L   Rm,@(R0,Rn)
  kind(0x07, MULL, m, n);                       //MUL.L   Rm,Rn
  kind(0x0c, MOVBL0, m, n);                     //MOV.B   @(R0,Rm),Rn
  kind(0x0d, MOVWL0, m, n);                     //MOV.W   @(R0,Rm),Rn
  kind(0x0e, MOVLL0, m, n);                     //MOV.L   @(R0,Rm),Rn
  kind(0x0f, MACL_, m, n);                      //MAC.L   @Rm+,@Rn+
  kind(range16(0x10, 0x1f), MOVLS4, m, d4, n);  //MOV.L   Rm,@(disp,Rn)
  kind(0x20, MOVBS, m, n);                      //MOV.B   Rm,@Rn
  kind(0x21, MOVWS, m, n);                      //MOV.W   Rm,@Rn
  kind(0x22, MOVLS, m, n);                      //MOV.L   Rm,@Rn
  kind(0x24, MOVBM, m, n);                      //MOV.B   Rm,@-Rn
  kind(0x25, MOVWM, m, n);                      //MOV.W   Rm,@-Rn
  kind(0x26, MOVLM, m, n);                      //MOV.L   Rm,@-Rn
  kind(0x27, DIV0S, m, n);                      //DIV0S   Rm,Rn
  kind(0x28, TST, m, n);                        //TST     Rm,Rn
  kind(0x29, AND, m, n);                        //AND     Rm,Rn
  kind(0x2a, XOR, m, n);                        //XOR     Rm,Rn
  kind(0x2b, OR, m, n);                         //OR      Rm,Rn
  kind(0x2c, CMPSTR, m, n);                     //CMP/STR Rm,Rn
  kind(0x2d, XTRCT, m, n);                      //XTRCT   Rm,Rn
  kind(0x2e, MULU, m, n);                       //MULU    Rm,Rn
  kind(0x2f, MULS, m, n);                       //MULS    Rm,Rn
  kind(0x30, CMPEQ, m, n);                      //CMP/EQ  Rm,Rn
  kind(0x32, CMPHS, m, n);                      //CMP/HS  Rm,Rn
  kind(0x33, CMPGE, m, n);                      //CMP/GE  Rm,Rn
  kind(0x34, DIV1, m, n);                       //DIV1    Rm,Rn
  kind(0x35, DMULU, m, n);                      //DMULU.L Rm,Rn
  kind(0x36, CMPHI, m, n);                      //CMP/HI  Rm,Rn
  kind(0x37, CMPGT, m, n);                      //CMP/GT  Rm,Rn
  kind(0x38, SUB, m, n);                        //SUB     Rm,Rn
  kind(0x3a, SUBC, m, n);                       //SUBC    Rm,Rn
  kind(0x3b, SUBV, m, n);                       //SUBV    Rm,Rn
  kind(0x3c, ADD, m, n);                        //ADD     Rm,Rn
  kind(0x3d, DMULS, m, n);                      //DMULS.L Rm,Rn
  kind(0x3e, ADDC, m, n);                       //ADDC    Rm,Rn
  kind(0x3f, ADDV, m, n);                       //ADDV    Rm,Rn
  kind(0x4f, MACW, m, n);                       //MAC.W   @Rm+,@Rn+
  kind(range16(0x50, 0x5f), MOVLL4, m, d4, n);  //MOV.L   @(disp,Rm),Rn
  kind(0x60, MOVBL, m, n);                      //MOV.B   @Rm,Rn
  kind(0x61, MOVWL, m, n);                      //MOV.W   @Rm,Rn
  kind(0x62, MOVLL, m, n);                      //MOV.L   @Rm,Rn
  kind(0x63, MOV, m, n);                        //MOV     Rm,Rn
  kind(0x64, MOVBP, m, n);                      //MOV.B   @Rm+,Rn
  kind(0x65, MOVWP, m, n);                      //MOV.W   @Rm+,Rn
  kind(0x66, MOVLP, m, n);                      //MOV.L   @Rm+,Rn
  kind(0x67, NOT, m, n);                        //NOT     Rm,Rn
  kind(0x68, SWAPB, m, n);                      //SWAP.B  Rm,Rn
  kind(0x69, SWAPW, m, n);                      //SWAP.W  Rm,Rn
  kind(0x6a, NEGC, m, n);                       //NEGC    Rm,Rn
  kind(0x6b, NEG, m, n);                        //NEG     Rm,Rn
  kind(0x6c, EXTUB, m, n);                      //EXTU.B  Rm,Rn
  kind(0x6d, EXTUW, m, n);                      //EXTU.W  Rm,Rn
  kind(0x6e, EXTSB, m, n);                      //EXTS.B  Rm,Rn
  kind(0x6f, EXTSW, m, n);                      //EXTS.W  Rm,Rn
  kind(range16(0x70, 0x7f), ADDI, i, n);        //ADD     #imm,Rn
  kind(range16(0x90, 0x9f), MOVWI, d8, n);      //MOV.W   @(disp,PC),Rn
  kind(range16(0xa0, 0xaf), BRA, d12);          //BRA     disp
  kind(range16(0xb0, 0xbf), BSR, d12);          //BSR     disp
  kind(range16(0xd0, 0xdf), MOVLI, d8, n);      //MOV.L   @(disp.PC),Rn
  kind(range16(0xe0, 0xef), MOVI, i, n);        //MOV     #imm,Rn
  }
  #undef n
  #undef m
  #undef i
  #undef d4
  #undef d8
  #undef d12

  #define n  (opcode >> 8 & 0x0f)
  #define m  (opcode >> 4 & 0x0f)  //n for 0x80,0x81,0x84,0x85
  #define i  (opcode >> 0 & 0xff)
  #define d4 (opcode >> 0 & 0x0f)
  #define d8 (opcode >> 0 & 0xff)
  switch(opcode >> 8) {
  kind(0x80, MOVBS4, d4, m);  //MOV.B  R0,@(disp,Rn)
  kind(0x81, MOVWS4, d4, m);  //MOV.W  R0,@(disp,Rn)
  kind(0x84, MOVBL4, m, d4);  //MOV.B  @(disp,Rm),R0
  kind(0x85, MOVWL4, m, d4);  //MOV.W  @(disp,Rm),R0
  kind(0x88, CMPIM, i);       //CMP/EQ #imm,R0
  kind(0x89, BT, d8);         //BT     disp
  kind(0x8b, BF, d8);         //BF     disp
  kind(0x8d, BTS, d8);        //BT/S   disp
  kind(0x8f, BFS, d8);        //BF/S   disp
  kind(0xc0, MOVBSG, d8);     //MOV.B  R0,@(disp,GBR)
  kind(0xc1, MOVWSG, d8);     //MOV.W  R0,@(disp,GBR)
  kind(0xc2, MOVLSG, d8);     //MOV.L  R0,@(disp,GBR)
  kind(0xc3, TRAPA, i);       //TRAPA  #imm
  kind(0xc4, MOVBLG, d8);     //MOV.B  @(disp,GBR),R0
  kind(0xc5, MOVWLG, d8);     //MOV.W  @(disp,GBR),R0
  kind(0xc6, MOVLLG, d8);     //MOV.L  @(disp,GBR),R0
  kind(0xc7, MOVA, d8);       //MOVA   @(disp,PC),R0
  kind(0xc8, TSTI, i);        //TST    #imm,R0
  kind(0xc9, ANDI, i);        //AND    #imm,R0
  kind(0xca, XORI, i);        //XOR    #imm,R0
  kind(0xcb, ORI, i);         //OR     #imm,R0
  kind(0xcc, TSTM, i);        //TST.B  #imm,@(R0,GBR)
  kind(0xcd, ANDM, i);        //AND.B  #imm,@(R0,GBR)
  kind(0xce, XORM, i);        //XOR.B  #imm,@(R0,GBR)
  kind(0xcf, ORM, i);         //OR.B   #imm,@(R0,GBR)
  }
  #undef n
  #undef m
  #undef i
  #undef d4
  #undef d8

  #define n (opcode >> 8 & 0xf)
  #define m (opcode >> 8 & 0xf)
  switch(opcode >> 4 & 0x0f00 | opcode & 0x00ff) {
  kind(0x002, STCSR, n);     //STC    SR,Rn
  kind(0x003, BSRF, m);      //BSRF   Rm
  kind(0x00a, STSMACH, n);   //STS    MACH,Rn
  kind(0x012, STCGBR, n);    //STC    GBR,Rn
  kind(0x01a, STSMACL, n);   //STS    MACL,Rn
  kind(0x022, STCVBR, n);    //STC    VBR,Rn
  kind(0x023, BRAF, m);      //BRAF   Rm
  kind(0x029, MOVT, n);      //MOVT   Rn
  kind(0x02a, STSPR, m);     //STS    PR,Rn
  kind(0x400, SHLL, n);      //SHLL   Rn
  kind(0x401, SHLR, n);      //SHLR   Rn
  kind(0x402, STSMMACH, n);  //STS.L  MACH,@-Rn
  kind(0x403, STCMSR, n);    //STC.L  SR,@-Rn
  kind(0x404, ROTL, n);      //ROTL   Rn
  kind(0x405, ROTR, n);      //ROTR   Rn
  kind(0x406, LDSMMACH, m);  //LDS.L  @Rm+,MACH
  kind(0x407, LDCMSR, m);    //LDC.L  @Rm+,SR
  kind(0x408, SHLL2, n);     //SHLL2  Rn
  kind(0x409, SHLR2, n);     //SHLR2  Rn
  kind(0x40a, LDSMACH, m);   //LDS    Rm,MACH
  kind(0x40b, JSR, m);       //JSR    @Rm
  kind(0x40e, LDCSR, m);     //LDC    Rm,SR
  kind(0x410, DT, n);        //DT     Rn
  kind(0x411, CMPPZ, n);     //CMP/PZ Rn
  kind(0x412, STSMMACL, n);  //STS.L  MACL,@-Rn
  kind(0x413, STCMGBR, n);   //STC.L  GBR,@-Rn
  kind(0x415, CMPPL, n);     //CMP/PL Rn
  kind(0x416, LDSMMACL, m);  //LDS.L  @Rm+,MACL
  kind(0x417, LDCMGBR, m);   //LDC.L  @Rm+,GBR
  kind(0x418, SHLL8, n);     //SHLL8  Rn
  kind(0x419, SHLR8, n);     //SHLR8  Rn
  kind(0x41a, LDSMACL, m);   //LDS    Rm,MACL
  kind(0x41b, TAS, n);       //TAS    @Rn
  kind(0x41e, LDCGBR, m);    //LDC    Rm,GBR
  kind(0x420, SHAL, n);      //SHAL   Rn
  kind(0x421, SHAR, n);      //SHAR   Rn
  kind(0x422, STSMPR, n);    //STS.L  PR,@-Rn
  kind(0x423, STCMVBR, n);   //STC.L  VBR,@-Rn
  kind(0x424, ROTCL, n);     //ROTCL  Rn
  kind(0x425, ROTCR, n);     //ROTCR  Rn
  kind(0x426, LDSMPR, m);    //LDS.L  @Rm+,PR
  kind(0x427, LDCMVBR, m);   //LDC.L  @Rm+,VBR
  kind(0x428, SHLL16, n);    //SHLL16 Rn
  kind(0x429, SHLR16, n);    //SHLR16 Rn
  kind(0x42a, LDSPR, m);     //LDS    Rm,PR
  kind(0x42b, JMP, m);       //JMP    @Rm
  kind(0x42e, LDCVBR, m);    //LDC    Rm,VBR
  }
  #undef n
  #undef m

  switch(opcode) {
  kind(0x0008, CLRT);    //CLRT
  kind(0x0009, NOP);     //NOP
  kind(0x000b, RTS);     //RTS
  kind(0x0018, SETT);    //SETT
  kind(0x0019, DIV0U);   //DIV0U
  kind(0x001b, SLEEP);   //SLEEP
  kind(0x0028, CLRMAC);  //CLRMAC
  kind(0x002b, RTE);     //RTE
  }

  switch(0) {
  kind(0, ILLEGAL);
  }
  return SH2_KIND_OTHER;
}
