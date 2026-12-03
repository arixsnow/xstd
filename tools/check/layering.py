#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Check that no layer references or includes a higher one.

Usage: layering.py ARCHIVE INCLUDE-DIR SOURCE-DIR
"""
import os
import re
import sys

import checklib

LOWER = {
    'base': set(),
    'mem': {'base'},
    'hash': {'base'},
    'fmt': {'base', 'mem'},
    'str': {'base', 'mem', 'fmt', 'hash'},
}
INCLUDE = re.compile(r'^\s*#\s*include\s*<xstd/(\w+)\.h>', re.M)


def allowed(layer, other):
    return other == layer or other in LOWER[layer]


def include_problems(path, layer):
    with open(path, encoding='utf-8') as f:
        text = f.read()
    return [f'{path} ({layer}) includes <xstd/{h}.h>'
            for h in INCLUDE.findall(text)
            if h not in LOWER or not allowed(layer, h)]


archive, include_dir, source_dir = sys.argv[1:4]
tap = checklib.Tap(3)

symbols = [(os.path.basename(m), kind, name)
           for m, kind, name in checklib.archive_symbols(archive)]
layer_of = {}
problems = []
for member in sorted({m for m, _, _ in symbols}):
    # Meson names the object of SOURCE-DIR/mem/x.c mem_x.c.o.
    layer = member.split('_', 1)[0]
    if layer in LOWER:
        layer_of[member] = layer
    else:
        problems.append(f'{member} is in no layer')
defined = {name: layer_of[m] for m, kind, name in symbols
           if m in layer_of and kind not in 'Uwv'}
for member, kind, name in symbols:
    if member in layer_of and kind in 'Uwv' and name in defined:
        if not allowed(layer_of[member], defined[name]):
            problems.append(f'{member} ({layer_of[member]}) references {name} '
                            f'({defined[name]})')
tap.point('symbols', problems)

# xstd.h includes every layer.
problems = []
for name in sorted(os.listdir(os.path.join(include_dir, 'xstd'))):
    layer = name[:-2]
    if name == 'xstd.h' or not name.endswith('.h'):
        continue
    if layer not in LOWER:
        problems.append(f'xstd/{name} is in no layer')
        continue
    path = os.path.join(include_dir, 'xstd', name)
    problems += include_problems(path, layer)
tap.point('public headers', problems)

problems = []
for root, dirs, files in os.walk(source_dir):
    dirs.sort()
    rel = os.path.relpath(root, source_dir)
    for name in sorted(f for f in files if f.endswith(('.c', '.h'))):
        layer = rel.split(os.sep, 1)[0]
        if layer not in LOWER:
            problems.append(f'{os.path.join(rel, name)} is in no layer')
            continue
        problems += include_problems(os.path.join(root, name), layer)
tap.point('sources', problems)
tap.done()
