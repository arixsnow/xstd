#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Check a harness self-test: stdout must equal GOLDEN, the exit status STATUS.

Usage: check_tap.py PROGRAM GOLDEN STATUS

Output is TAP version 14.
"""
import difflib
import subprocess
import sys


def main():
    program, golden, status = sys.argv[1], sys.argv[2], int(sys.argv[3])
    with open(golden, 'rb') as f:
        want = f.read()
    run = subprocess.run([program], stdout=subprocess.PIPE, check=False)

    print('TAP version 14')
    print('1..2')
    ok = True
    if run.stdout == want:
        print('ok 1 - stdout')
    else:
        ok = False
        print('not ok 1 - stdout')
        diff = difflib.unified_diff(
            want.decode(errors='replace').splitlines(),
            run.stdout.decode(errors='replace').splitlines(),
            golden, 'stdout', lineterm='')
        for line in diff:
            print('# ' + line)
    if run.returncode == status:
        print('ok 2 - exit status')
    else:
        ok = False
        print('not ok 2 - exit status')
        print(f'# expected {status}, got {run.returncode}')
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
