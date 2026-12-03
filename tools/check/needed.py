#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Check that a shared library needs only libc, libgcc_s, and ld.so.

Usage: needed.py LIBRARY [--skip REASON]
"""
import re
import sys

import checklib

LOADER = {'x86_64': 'ld-linux-x86-64.so.2', 'aarch64': 'ld-linux-aarch64.so.1'}

checklib.skip_requested(sys.argv)
lib = sys.argv[1]
tap = checklib.Tap(1)
allowed = {'libc.so.6', 'libgcc_s.so.1', LOADER[checklib.machine(lib)]}
needed = [re.sub(r'^Shared library: \[(.*)\]$', r'\1', v)
          for t, v in checklib.dynamic(lib) if t == 'NEEDED']
tap.point('DT_NEEDED', [f'needs {n}' for n in needed if n not in allowed])
tap.done()
