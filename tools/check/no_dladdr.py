#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Check that no object in a static library calls dladdr or dladdr1.

Usage: no_dladdr.py ARCHIVE
"""
import sys

import checklib

# Both hold the dynamic linker's load lock for the whole lookup.
FORBIDDEN = {'dladdr', 'dladdr1'}

archive = sys.argv[1]
tap = checklib.Tap(1)
symbols = checklib.archive_symbols(archive)
tap.point('dladdr', [f'{member} imports {name}'
                     for member, kind, name in symbols
                     if kind in 'Uwv' and name.split('@', 1)[0] in FORBIDDEN])
tap.done()
