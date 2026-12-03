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
