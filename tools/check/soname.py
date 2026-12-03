#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Check a shared library's SONAME against VERSION.

Usage: soname.py LIBRARY VERSION
"""
import re
import sys

import checklib

lib, version = sys.argv[1], sys.argv[2]
major, minor = version.split('.')[:2]
want = f'libxstd.so.0.{minor}' if major == '0' else f'libxstd.so.{major}'

tap = checklib.Tap(1)
got = [re.sub(r'^Library soname: \[(.*)\]$', r'\1', v)
       for t, v in checklib.dynamic(lib) if t == 'SONAME']
tap.point('SONAME', [] if got == [want]
          else [f'expected {want}, found {", ".join(got) or "none"}'])
tap.done()
