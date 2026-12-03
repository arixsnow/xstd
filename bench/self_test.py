#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Check that nop16 costs 16 instructions per call more than empty.

Usage: self_test.py PROGRAM CALLGRIND-PY [--no-callgrind REASON]

The perf count must be within TOLERANCE of 16, the callgrind count exact.
Output is TAP version 14.
"""
import subprocess
import sys

EXIT_SKIP = 77
EXPECTED = 16.0
TOLERANCE = 0.05


def instructions(output, column):
    """{name: count} from the program's output, which has a header line."""
    counts = {}
    for line in output.splitlines():
        fields = line.split()
        if len(fields) > column and not line.startswith('#'):
            counts[fields[0]] = float(fields[column])
    return counts


def check(n, name, cmd, column, tolerance, skip):
    if skip:
        print(f'ok {n} - {name} # SKIP {skip}')
        return True
    run = subprocess.run(cmd, capture_output=True, text=True, check=False)
    if run.returncode == EXIT_SKIP:
        reason = run.stderr.strip().splitlines()[-1] if run.stderr else ''
        print(f'ok {n} - {name} # SKIP {reason}')
        return True
    if run.returncode != 0:
        print(f'not ok {n} - {name}')
        print(f'# exit status {run.returncode}: {run.stderr.strip()}')
        return False
    counts = instructions(run.stdout, column)
    if 'empty' not in counts or 'nop16' not in counts:
        print(f'not ok {n} - {name}')
        print('# no counts for empty and nop16 in:')
        for line in run.stdout.splitlines():
            print(f'#   {line}')
        return False
    diff = counts['nop16'] - counts['empty']
    if abs(diff - EXPECTED) <= tolerance:
        print(f'ok {n} - {name}')
        return True
    print(f'not ok {n} - {name}')
    print(f'# nop16 - empty = {diff:.2f} instructions, expected {EXPECTED}')
    return False


def main():
    program, callgrind = sys.argv[1], sys.argv[2]
    no_callgrind = sys.argv[4] if sys.argv[3:4] == ['--no-callgrind'] else None

    print('TAP version 14')
    print('1..2')
    ok = check(1, 'perf counters', [program, '-r', '5', 'empty', 'nop16'],
               4, TOLERANCE, None)
    ok &= check(2, 'callgrind', [sys.executable, callgrind, program,
                                 'empty', 'nop16'],
                2, 0.0, no_callgrind)
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
