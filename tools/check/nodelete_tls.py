#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Check a shared library's NODELETE flag and static TLS size.

Usage: nodelete_tls.py LIBRARY
"""
import sys

import checklib

TLS_BUDGET = 64

lib = sys.argv[1]
tap = checklib.Tap(2)
flags = [v for t, v in checklib.dynamic(lib) if t == 'FLAGS_1']
tap.point('NODELETE', [] if any('NODELETE' in v.split() for v in flags)
          else ['FLAGS_1 lacks NODELETE'])
tls = [(size, align) for t, size, align in checklib.segments(lib)
       if t == 'TLS']
tap.point('static TLS', [f'PT_TLS size {size} plus alignment {align} exceeds '
                         f'{TLS_BUDGET} bytes'
                         for size, align in tls if size + align > TLS_BUDGET])
tap.done()
