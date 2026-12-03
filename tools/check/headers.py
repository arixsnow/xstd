#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Check that each public header compiles alone and when included twice.

Usage: headers.py INCLUDE-DIR -- COMPILER [ARG...]
"""
import os
import subprocess
import sys

import checklib

STDS = ('c11', 'gnu11')
FLAGS = ['-x', 'c', '-fsyntax-only', '-pedantic', '-Wall', '-Wextra',
         '-Werror']

split = sys.argv.index('--')
include_dir, compiler = sys.argv[1], sys.argv[split + 1:]
headers = sorted(h for h in os.listdir(os.path.join(include_dir, 'xstd'))
                 if h.endswith('.h'))

tap = checklib.Tap(len(headers) * len(STDS))
for h in headers:
    # ISO C forbids an empty translation unit.
    source = (f'#include <xstd/{h}>\n#include <xstd/{h}>\n'
              'int xstd_header_test;\n')
    for std in STDS:
        run = subprocess.run(
            compiler + FLAGS + [f'-std={std}', '-I', include_dir, '-'],
            input=source, capture_output=True, text=True, env=checklib.ENV,
            check=False)
        tap.point(f'xstd/{h} -std={std}',
                  run.stderr.splitlines()[:10] if run.returncode else [])
tap.done()
