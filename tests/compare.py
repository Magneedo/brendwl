#!/usr/bin/env python3
"""compare.py [--any-order] OLD NEW: compare the logs and screenshots of two sessions. Differences of
at most 2/255 per channel, or only in the last column or row of a scaled screen, are GPU rounding."""
import glob
import os
import re
import sys

from PIL import Image, ImageChops

any_order = sys.argv[1] == '--any-order'
old, new = sys.argv[-2:]


def load(folder):
    steps = []
    for line in open(folder + '/log', errors='replace'):
        if line.startswith('=='):
            steps.append([line.rstrip('\n')])
        elif steps and not re.match(r'[0-9a-f]{32}  -$', line):  # pixels are compared below
            steps[-1].append(line.rstrip('\n'))
    return steps


def image(a, b):
    raw = open(a, 'rb').read()
    if raw and raw == open(b, 'rb').read():
        return None
    p, q = Image.open(a).convert('RGB'), Image.open(b).convert('RGB')
    if p.size != q.size:
        return f'size {p.size} {q.size}'
    d = ImageChops.difference(p, q)
    box = d.getbbox()
    if not box or max(hi for _, hi in d.getextrema()) <= 2:
        return None
    if box[0] >= p.width - 1 or box[1] >= p.height - 1:
        return None
    return f'differs in {box}'


a, b = load(old), load(new)
diffs = []
for p, q in zip(a, b):
    if p != q and not (any_order and sorted(p) == sorted(q)):
        lines = [(m, n) for m, n in zip(p, q) if m != n] or [f'{len(p)} and {len(q)} lines']
        diffs.append(f'{p[0]}: {lines[:3]}')
shots = sorted({os.path.basename(f) for d in (old, new) for f in glob.glob(d + '/shots/*.png')})
for s in shots:
    f, g = f'{old}/shots/{s}', f'{new}/shots/{s}'
    r = image(f, g) if os.path.exists(f) and os.path.exists(g) else 'missing on one side'
    if r:
        diffs.append(f'{g}: {r}')
if not shots or any('SCREENSHOT FAILED' in p for p in a + b):
    diffs.append('screenshots failed')
done = a and b and len(a) == len(b) and a[-1][-1] == b[-1][-1] == 'done'
print(f"{os.path.basename(new)}: {len(a)} old and {len(b)} new steps, {len(diffs)} differences"
      + ('' if done else ', STOPPED EARLY'))
for d in diffs[:5]:
    print('    ' + d[:400])
sys.exit(bool(diffs) or not done)
