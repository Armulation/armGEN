#!/usr/bin/env python3
# sh2gen.py <ares checkout> <out.inc>: makes src/sh2-ops.inc, the SH-2's instructions and its decoder,
# from ares's component/processor/sh2 (instructions.cpp and decoder.hpp). The instructions are nearly C
# as they stand: the status register becomes two functions, the sized casts and clamps become macros,
# and each gets a prefix and the processor as its first argument. The decoder is ares's own table, used through three macros (sh2.inc),
# and again for shKind: whether an instruction touches only the registers, and so can't be stopped partway (sh2.h).
import re, sys

ares, out = sys.argv[1], sys.argv[2]
z = ares + '/ares/component/processor/sh2/'
lines = ['// Made by tools/sh2gen.py from ares\'s SH-2 (component/processor/sh2); edit that, not this.', '']
source = open(z + 'instructions.cpp').read()
names = []
kinds = {}
for m in re.finditer(r'^auto SH2::(\w+)\((.*?)\) -> void \{(.*?)^\}', source, re.S | re.M):
	name, params, body = m[1], m[2], m[3]
	names.append(name)
	# address errors aren't raised (Accuracy::AddressErrors is off in ares's builds)
	body = re.sub(r'if constexpr\(Accuracy::AddressErrors\) \{.*?\n  \}\n', '', body, flags=re.S)
	body = body.replace('readByte<Bus::Internal>(', 'readByteInternal(')
	body = re.sub(r'\bSR\s*=(?!=)\s*(.*?);', r'srSet(\1);', body)
	body = re.sub(r'\bSR\b(?!\.)', 'srGet()', body)
	body = re.sub(r'sclamp<(\d+)>\(', r'sclamp(\1, ', body)
	body = body.replace('(i12)d', 'i12(d)')
	body = re.sub(r'\bu32\(', '(u32) (', body)
	# Where ares's instructions differ from the SH-2 (the Hitachi manuals; Mednafen's hardware-checked order
	# for the MACs' reads): MAC.W and MAC.L read @Rm before @Rn; the saturating MAC.W adds MACL signed (ares:
	# unsigned); the saturating MAC.L sums in a 48-bit accumulator (ares: all 64 bits); DIV1 Rn,Rn subtracts
	# or adds Rn as already shifted (ares: as before).
	if name in ('MACW', 'MACL_'):
		size = 2 if name == 'MACW' else 4
		read = 'readWord' if name == 'MACW' else 'readLong'
		kind = 's16' if name == 'MACW' else 's32'
		swapped = '  %s b = %s(R[m]);\n  R[m] += %d;\n  %s a = %s(R[n]);\n  R[n] += %d;\n' % (kind, read, size, kind, read, size)
		original = '  %s a = %s(R[n]);\n  R[n] += %d;\n  %s b = %s(R[m]);\n  R[m] += %d;\n' % (kind, read, size, kind, read, size)
		if original not in body:
			sys.exit('not as expected: ' + name)
		body = body.replace(original, swapped)
	if name == 'MACW':
		body = body.replace('u64 p = (u64)MACL + (s64)a * (s64)b;', 's64 p = (s64)(s32)MACL + (s64)a * (s64)b;')
	if name == 'MACL_':
		old = '  MAC = MAC + (s64)a * (s64)b;\n  if(SR.S) MAC = sclamp(48, MAC);'
		if old not in body:
			sys.exit('not as expected: ' + name)
		body = body.replace(old, '''  if(!SR.S) {
    MAC = MAC + (s64)a * (s64)b;
  } else {
    MAC = sclamp(48, ((s64)(MAC << 16) >> 16) + (s64)a * (s64)b);
  }''')
	if name == 'DIV1':
		old = '  u64 r = (u32) (R[n] << 1) | SR.T;'
		if old not in body:
			sys.exit('not as expected: ' + name)
		body = body.replace(old, '  u64 r = R[n] = (u32) (R[n] << 1) | SR.T;')
	if 'constexpr' in body or '<' in re.sub(r'<<|<=|< |<\d', '', body):
		sys.exit('not understood: ' + name)
	kinds[name] = 'SH2_KIND_OTHER' if re.search(r'\b(read\w*|write\w*|push|illegalInstruction)\(', body) else \
	              'SH2_KIND_REGISTERS_OUTSIDE_SLOT' if 'illegalSlotInstruction(' in body else 'SH2_KIND_REGISTERS'
	lines.append('static inline void sh%s(struct SH2* S%s) {%s}\n' % (name, ', ' + params if params else '', body))
decoder = open(z + 'decoder.hpp').read()
for name in set(re.findall(r'\b(?:op|br)\((?:range\d+\([^)]*\)|[^,]+), (\w+)', decoder)):
	if name not in names:
		sys.exit('no instruction ' + name)
lines.append('static void shExecute(struct SH2* S, u16 opcode)')
lines.append(decoder.rstrip())
lines.append('')
lines.append('enum {\n' + ''.join('\tSH2_KIND_%s = %s,\n' % (name, kinds[name]) for name in names) + '};\n')
lines.append('static inline u8 shKind(u16 opcode)')
kind = re.sub(r'\b(?:op|br)\(', 'kind(', decoder.rstrip())
lines.append(kind[:kind.rindex('}')] + '  return SH2_KIND_OTHER;\n}')
open(out, 'w').write('\n'.join(lines) + '\n')
print(len(names), 'instructions')
