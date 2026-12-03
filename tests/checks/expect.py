#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Run a check on a negative control: exactly the named points must fail.

Usage: expect.py [--fail NAME]... -- CHECK [ARG...]
"""
import re
import subprocess
import sys

split = sys.argv.index('--')
opts, check = sys.argv[1:split], sys.argv[split + 1:]
want = {opts[i + 1] for i in range(0, len(opts), 2) if opts[i] == '--fail'}
run = subprocess.run([sys.executable] + check, capture_output=True, text=True,
                     check=False)

print('TAP version 14')
skip = re.search(r'^1\.\.0 # SKIP (.*)$', run.stdout, re.M)
if skip:
    print(f'1..0 # SKIP {skip.group(1)}')
    sys.exit(0)
points = re.findall(r'^(not ok|ok) \d+ - (.*)$', run.stdout, re.M)
failed = {name for status, name in points if status == 'not ok'}
names = {name for _, name in points}

print('1..1')
problems = [f'expected to fail: {n}' for n in sorted(want - failed)]
problems += [f'not expected to fail: {n}' for n in sorted(failed - want)]
problems += [f'no such point: {n}' for n in sorted(want - names)]
if 'Bail out!' in run.stdout or not points:
    problems.append('the check did not run')
if problems:
    print(f'not ok 1 - {" ".join(check[:1])}')
    for line in problems + ['output:'] + run.stdout.splitlines():
        print(f'# {line}')
    sys.exit(1)
print(f'ok 1 - {" ".join(check[:1])}')
