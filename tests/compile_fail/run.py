#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Check that each compile-fail case fails with its pinned first diagnostic.

Usage: run.py COMPILER-ID INCLUDE-DIR CASE... -- COMPILER [ARG...]

COMPILER-ID is gcc or clang.  Each case is compiled with -std=c11 and
-std=gnu11.  docs/contributing.md gives the pin format.  Output is TAP
version 14.
"""
import os
import re
import subprocess
import sys

STDS = ('c11', 'gnu11')
FLAGS = ['-fsyntax-only', '-Wall', '-Wextra', '-Werror']
PLAIN = {
    'gcc': ['-fdiagnostics-plain-output'],
    'clang': ['-fno-color-diagnostics', '-fno-caret-diagnostics'],
}
DIAGNOSTIC = re.compile(
    r'^(.*?):(\d+):\d+: ((?:fatal )?error|warning): (.*)$')


def pin(case, compiler_id):
    prefix = f'// {compiler_id}: '
    with open(case, encoding='utf-8') as f:
        pins = [ln[len(prefix):].rstrip('\n') for ln in f
                if ln.startswith(prefix)]
    return pins[0] if len(pins) == 1 else None


def first_diagnostic(case, stderr):
    for line in stderr.splitlines():
        m = DIAGNOSTIC.match(line)
        if m:
            path, lineno, severity, message = m.groups()
            if os.path.exists(path) and os.path.samefile(path, case):
                where = lineno
            else:
                where = f'{os.path.basename(path)}:{lineno}'
            return f'{where}: {severity}: {message}'
    return None


def fields(diagnostic):
    where, severity, text = (diagnostic.split(': ', 2) + ['', ''])[:3]
    return where, severity, text


def matches(pin, diagnostic):
    if diagnostic is None:
        return False
    where, severity, text = fields(pin)
    w, s, message = fields(diagnostic)
    return w == where and s == severity and text != '' and text in message


def main():
    split = sys.argv.index('--')
    compiler_id, include = sys.argv[1], sys.argv[2]
    cases, compiler = sys.argv[3:split], sys.argv[split + 1:]
    env = dict(os.environ, LC_ALL='C')

    print('TAP version 14')
    print(f'1..{len(cases) * len(STDS)}')
    ok = True
    n = 0
    for case in cases:
        want = pin(case, compiler_id)
        for std in STDS:
            n += 1
            name = f'{os.path.basename(case)} -std={std}'
            if want is None:
                ok = False
                print(f'not ok {n} - {name}')
                print(f'# no single {compiler_id} pin')
                continue
            run = subprocess.run(
                compiler + [f'-std={std}', '-I', include] + FLAGS
                + PLAIN[compiler_id] + [case],
                capture_output=True, text=True, env=env, check=False)
            got = first_diagnostic(case, run.stderr)
            if run.returncode != 0 and matches(want, got):
                print(f'ok {n} - {name}')
                continue
            ok = False
            print(f'not ok {n} - {name}')
            if run.returncode == 0:
                print('# compiled without an error')
            print(f'# expected: {want}')
            print(f'# got:      {got or "no diagnostic"}')
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
