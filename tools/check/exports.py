#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Check that a shared library exports only xstd_* symbols.

Usage: exports.py LIBRARY
"""
import sys

import checklib

lib = sys.argv[1]
tap = checklib.Tap(1)
names = checklib.dynamic_symbols(lib, undefined=False)
tap.point('exports',
          [f'exports {n}' for n in names if not n.startswith('xstd_')])
tap.done()
