#!/usr/bin/env python3
# cuesplit.py in.cue outdir: a cue sheet with one .bin for several tracks rewritten as one file per track
# (outdir/disc.cue), which is the only form of an all-audio disc that ares lays out the way the cue
# sheet says. For the checks against ares; magGEN reads either.
import os, re, sys

cue, out = sys.argv[1], sys.argv[2]
folder = os.path.dirname(cue)
os.makedirs(out, exist_ok=True)
files, lines = [], []
for line in open(cue, errors='replace'):
	m = re.match(r'\s*FILE\s+"(.*)"\s+(\w+)', line)
	if m:
		files.append({'name': m[1], 'type': m[2].upper(), 'tracks': []})
		continue
	m = re.match(r'\s*TRACK\s+(\d+)\s+(\S+)', line)
	if m and files:
		files[-1]['tracks'].append({'number': int(m[1]), 'type': m[2], 'start': None})
		continue
	m = re.match(r'\s*INDEX\s+01\s+(\d+):(\d+):(\d+)', line)
	if m and files and files[-1]['tracks']:
		files[-1]['tracks'][-1]['start'] = int(m[1]) * 4500 + int(m[2]) * 75 + int(m[3])
for f in files:
	path = os.path.join(folder, f['name'])
	if f['type'] != 'BINARY' or len(f['tracks']) == 1:
		target = os.path.join(out, os.path.basename(f['name']))
		if not os.path.exists(target):
			os.symlink(os.path.abspath(path), target)
		for t in f['tracks']:
			lines.append('FILE "%s" %s\n  TRACK %02d %s\n    INDEX 01 00:00:00\n' % (os.path.basename(f['name']), f['type'], t['number'], t['type']))
		continue
	sectors = os.path.getsize(path) // 2352
	with open(path, 'rb') as source:
		for i, t in enumerate(f['tracks']):
			end = f['tracks'][i + 1]['start'] if i + 1 < len(f['tracks']) else sectors
			source.seek(t['start'] * 2352)
			name = 't%02d.bin' % t['number']
			open(os.path.join(out, name), 'wb').write(source.read((end - t['start']) * 2352))
			lines.append('FILE "%s" BINARY\n  TRACK %02d %s\n    INDEX 01 00:00:00\n' % (name, t['number'], t['type']))
open(os.path.join(out, 'disc.cue'), 'w').write(''.join(lines))
