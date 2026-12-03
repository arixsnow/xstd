#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Check CREDITS against the "Credit:" lines in the source files.

Usage: credits.py ROOT
"""
import os
import re
import sys

import checklib

TAG = re.compile(r'^([NFS]): (.+)$')
CREDIT = re.compile(r'^\s*(?:\*|#|//)\s*Credit: (.+?)\s*$', re.M)
SEARCHED = ('src', 'include', os.path.join('tools', 'gen'))


def read_blocks(path):
    blocks, problems, block = [], [], None
    started = False
    with open(path, encoding='utf-8') as f:
        for n, ln in enumerate(f.read().split('\n'), 1):
            m = TAG.match(ln)
            if not ln.strip():
                block = None
            elif not m:
                if started:
                    problems.append(f'CREDITS:{n}: not a tag line')
            elif m.group(1) == 'N':
                started = True
                block = {'N': m.group(2), 'F': [], 'S': [], 'line': n}
                blocks.append(block)
            elif block is None:
                problems.append(f'CREDITS:{n}: {m.group(1)}: outside a block')
            else:
                block[m.group(1)].append(m.group(2))
    for b in blocks:
        for tag in 'FS':
            if not b[tag]:
                problems.append(
                    f'CREDITS:{b["line"]}: {b["N"]} has no {tag}: line')
    return blocks, problems


def file_credits(root):
    out = {}
    for top in SEARCHED:
        for d, dirs, files in os.walk(os.path.join(root, top)):
            dirs.sort()
            for name in sorted(files):
                path = os.path.join(d, name)
                try:
                    with open(path, encoding='utf-8') as f:
                        found = CREDIT.findall(f.read())
                except UnicodeDecodeError:
                    continue
                if found:
                    out[os.path.relpath(path, root)] = set(found)
    return out


root = sys.argv[1]
tap = checklib.Tap(4)
blocks, problems = read_blocks(os.path.join(root, 'CREDITS'))
tap.point('CREDITS format', problems)

tap.point('listed files exist',
          [f'{b["N"]}: {f} does not exist' for b in blocks for f in b['F']
           if not os.path.isfile(os.path.join(root, f))])

credits = file_credits(root)
listed = {}
for b in blocks:
    for f in b['F']:
        listed.setdefault(f, set()).update(b['S'])
tap.point('credits in files are listed',
          [f'{f} credits "{s}", which CREDITS does not list for it'
           for f in sorted(credits)
           for s in sorted(credits[f] - listed.get(f, set()))])
tap.point('listed sources are credited',
          [f'{f} does not credit "{s}"' for f in sorted(listed)
           if os.path.isfile(os.path.join(root, f))
           for s in sorted(listed[f] - credits.get(f, set()))])
tap.done()
