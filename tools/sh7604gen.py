#!/usr/bin/env python3
# sh7604gen.py <ares checkout> <out-regs.h> <out-io.inc>: makes the SH7604's built-in peripherals from
# ares's component/processor/sh2/sh7604: their registers (sh7604.hpp, as the members of a C struct) and
# the byte-wide register file at $fffffe00-$ffffffff (io.cpp). nall's sized integers become plain ones,
# which is safe here because every register is assigned from a bit range of its own width.
import re, sys

ares, regs, io = sys.argv[1], sys.argv[2], sys.argv[3]
z = ares + '/ares/component/processor/sh2/sh7604/'
NOTE = '// Made by tools/sh7604gen.py from ares\'s SH7604 (component/processor/sh2/sh7604); edit that, not this.\n'


def width(m):
	bits = int(m[1])
	return 'u8' if bits <= 8 else 'u16' if bits <= 16 else 'u32'


source = open(z + 'sh7604.hpp').read()
source = source[source.index('  //interrupt controller'):source.index('//};')]
out = []
for line in source.split('\n'):
	code = line.split('//')[0].rstrip()
	if not code.strip() or 'auto ' in code or 'maybe<' in code:
		continue
	code = re.sub(r'\bn(\d+)\b', width, code)
	code = re.sub(r' = \w+;', ';', code)
	out.append(code.replace('  ', '\t'))
open(regs, 'w').write(NOTE + '\n'.join(out) + '\n')

source = open(z + 'io.cpp').read()
source = re.sub(r"(?<=[0-9a-fx])'(?=[0-9a-f])", '', source)
source = re.sub(r'^.*debug\(.*\n', '', source, flags=re.M)
source = re.sub(r'cache\.purge<(\d)>\(\)', r'shCachePurge(S, \1)', source)
source = source.replace('sci.run()', 'shSciRun(S)')
X = r'[\w.\[\]]+'
source = re.sub(r'data\.bit\((\d+), *(\d+)\) *= *(.*?);', r'IO_SET(data, \1, \2, \3);', source)
source = re.sub(r'data\.bit\( *(\d+)\) *= *(.*?);', r'IO_SET(data, \1, \1, \2);', source)
source = re.sub(r'(' + X + r')\.bit\((\d+)\) = (.*?);', r'IO_SET(\1, \2, \2, \3);', source)
source = re.sub(r'(' + X + r')\.byte\((\d)\) = data;', r'IO_BYTE(\1, \2, data);', source)
source = re.sub(r'(' + X + r')\.byte\((\d)\)', r'((u8) (\1 >> \2 * 8))', source)
source = re.sub(r'(' + X + r')\.bit\((\d+), *(\d+)\)', r'BITS(\1, \2, \3)', source)
source = re.sub(r'(' + X + r')\.bit\((\d+)\)', r'BIT(\1, \2)', source)
source = re.sub(r'(?<![\w.>])(sci|frt|intc|wdt|bsc|sbycr|divu|ubc|dmac|cache)\.', r'S->\1.', source)
source = re.sub(r'\bs(32|64)\b', r'i\1', source)
# a quotient that doesn't fit traps on x86 and wraps on ARM; here it wraps
source = re.sub(r'dividend +([/%]) \(i32\)S->divu\.dvsr', lambda m: 'sh%s(dividend, (i32) S->divu.dvsr)' % ('Quotient' if m[1] == '/' else 'Remainder'), source)
source = source.replace('auto SH2::internalReadByte(u32 address, n8 data) -> n8 {', 'static u8 shInternalReadByte(struct SH2* S, u32 address, u8 data) {')
source = source.replace('auto SH2::internalWriteByte(u32 address, n8 data) -> void {', 'static void shInternalWriteByte(struct SH2* S, u32 address, u8 data) {')
# The divisions as the SH7604 makes them, overflow included (shDivide32, shDivide64 in sh2.inc): ares's
# leaves DVDNTH alone on division by zero and misses a 64-bit quotient past 32 bits.
for case, function in (('case 0xffffff07: ', 'shDivide32'), ('case 0xffffff17: case 0xffffff1f: ', 'shDivide64')):
	source, count = re.subn(r'(' + re.escape(case) + r'IO_BYTE\(S->divu\.dvdntl, 0, data\); )\{.*?\n    return;\n  \}', lambda m: m[1] + function + '(S); return;', source, flags=re.S)
	if count != 1:
		sys.exit('not as expected: the division at ' + case)
if re.search(r'\.bit\(|\.byte\(|auto |\bn\d+\b|<\d>', source):
	sys.exit('not understood: ' + re.search(r'.*(?:\.bit\(|\.byte\(|auto |\bn\d+\b|<\d>).*', source)[0])
open(io, 'w').write(NOTE + source)
