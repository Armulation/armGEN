#!/usr/bin/env python3
# audiocmp.py ares.pcm arq_gen.pcm channels [late]: whether the two 16-bit streams are the same, ares's
# coming two samples late (its resampler's delay) unless late says otherwise. Prints "same" or where they first differ. One may run on
# past the other: ares stops in the middle of the last frame's last instruction and arqGEN after it,
# and on a Mega Drive a DMA can hold that instruction for a millisecond or more.
import array, sys

a = array.array('h', open(sys.argv[1], 'rb').read())
m = array.array('h', open(sys.argv[2], 'rb').read())
lead = (int(sys.argv[4]) if len(sys.argv) > 4 else 2) * int(sys.argv[3])
if any(a[:lead]):
	print('ares does not start with %d samples of silence' % lead)
	sys.exit(1)
n = min(len(a) - lead, len(m))
if abs(len(a) - len(m)) > 8192 * int(sys.argv[3]):
	print('lengths %d and %d' % (len(a), len(m)))
	sys.exit(1)
if a[lead:lead + n] == m[:n]:
	print('same')
	sys.exit(0)
for i in range(n):
	if a[lead + i] != m[i]:
		print('differ at sample %d of %d: %d and %d' % (i, n, a[lead + i], m[i]))
		sys.exit(1)
