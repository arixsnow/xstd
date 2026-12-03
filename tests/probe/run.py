#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Probe the compile-time format check with the build's compiler.

Usage: run.py COMPILER-ID QUIET CALLED CASE... -- COMPILER [ARG...]

COMPILER-ID is gcc or clang.  QUIET and each CASE are compiled with -std=c11
and -std=gnu11.  Each file's diagnostics must match its pins one to one
(docs/contributing.md).  QUIET and CALLED are then built with each of BUILDS:
the checker must be absent from QUIET's object and present in CALLED's.
Output is TAP version 14.
"""
import os
import re
import subprocess
import sys
import tempfile

CHECKER = 'xstd__fmt_check'
STDS = ('c11', 'gnu11')
WARNINGS = ['-pedantic', '-Wall', '-Wextra', '-Wformat=2']
EXTRA = {
    'gcc': ['-fdiagnostics-plain-output'],
    'clang': [
        '-Wformat-pedantic',
        '-Wunreachable-code-aggressive',
        '-fno-color-diagnostics',
        '-fno-caret-diagnostics',
    ],
}
# Optimization levels and instrumentation, none of which may keep the checker.
BUILDS = (
    ['-O0'],
    ['-O2'],
    ['-Og'],
    ['-O2', '-flto'],
    ['-O0', '-fsanitize=address,undefined'],
    ['-O2', '-fsanitize=thread'],
    ['-O0', '--coverage'],
)
ENV = dict(os.environ, LC_ALL='C')
LOCATED = re.compile(r'^(.*?):(\d+):\d+: ((?:fatal )?error|warning): (.*)$')
# A diagnostic without a location, such as an unknown option.
ANY = re.compile(r'\b(?:(?:fatal )?error|warning): ')


def pins(path, compiler_id):
    prefix = f'// {compiler_id}: '
    with open(path, encoding='utf-8') as f:
        return [ln[len(prefix):].rstrip('\n') for ln in f
                if ln.startswith(prefix)]


def fields(diagnostic):
    where, severity, text = (diagnostic.split(': ', 2) + ['', ''])[:3]
    return where, severity, text


def unmatched(want, got):
    """Pair pins with diagnostics.  Return the pins and diagnostics left."""
    left = list(got)
    missing = []
    for pin in want:
        where, severity, text = fields(pin)
        for d in left:
            w, s, message = fields(d)
            if w == where and s == severity and text and text in message:
                left.remove(d)
                break
        else:
            missing.append(pin)
    return missing, left


def diagnostics(path, stderr):
    found = []
    for line in stderr.splitlines():
        m = LOCATED.match(line)
        if m:
            where, lineno, severity, message = m.groups()
            if os.path.exists(where) and os.path.samefile(where, path):
                where = lineno
            else:
                where = f'{os.path.basename(where)}:{lineno}'
            found.append(f'{where}: {severity}: {message}')
        elif ANY.search(line):
            found.append(line)
    return sorted(found)


def compile_case(compiler, compiler_id, path, std):
    run = subprocess.run(
        compiler + [f'-std={std}', '-fsyntax-only'] + WARNINGS
        + EXTRA[compiler_id] + [path],
        capture_output=True, text=True, env=ENV, check=False)
    return run.returncode, diagnostics(path, run.stderr)


def symbols(compiler, flags, path, obj):
    run = subprocess.run(
        compiler + ['-std=c11', '-c', '-o', obj] + flags + [path],
        capture_output=True, text=True, env=ENV, check=False)
    if run.returncode != 0:
        print(f'Bail out! cannot compile {os.path.basename(path)} with '
              f'{" ".join(flags)}: {run.stderr.strip()}')
        sys.exit(1)
    run = subprocess.run(['nm', '-P', obj], capture_output=True, text=True,
                         env=ENV, check=False)
    if run.returncode != 0:
        print(f'Bail out! nm {obj}: {run.stderr.strip()}')
        sys.exit(1)
    return {ln.split()[0] for ln in run.stdout.splitlines() if ln.strip()}


def main():
    split = sys.argv.index('--')
    compiler_id, quiet, called = sys.argv[1:4]
    cases, compiler = [quiet] + sys.argv[4:split], sys.argv[split + 1:]

    print('TAP version 14')
    print(f'1..{len(cases) * len(STDS) + len(BUILDS)}')
    ok = True
    n = 0
    for case in cases:
        want = pins(case, compiler_id)
        wants_error = any(': error: ' in p for p in want)
        for std in STDS:
            n += 1
            status, got = compile_case(compiler, compiler_id, case, std)
            name = f'{os.path.basename(case)} -std={std}'
            missing, unexpected = unmatched(want, got)
            if (not missing and not unexpected
                    and (status != 0) == wants_error):
                print(f'ok {n} - {name}')
                continue
            ok = False
            print(f'not ok {n} - {name}')
            for d in missing:
                print(f'# missing:    {d}')
            for d in unexpected:
                print(f'# unexpected: {d}')
            if (status != 0) != wants_error:
                print(f'# compiler exit status {status}')

    with tempfile.TemporaryDirectory() as tmp:
        for i, flags in enumerate(BUILDS):
            n += 1
            name = f'checker dropped with {" ".join(flags)}'
            problems = []
            if CHECKER in symbols(compiler, flags, quiet,
                                  os.path.join(tmp, f'quiet-{i}.o')):
                problems.append(f'{os.path.basename(quiet)} references '
                                f'{CHECKER}')
            if CHECKER not in symbols(compiler, flags, called,
                                      os.path.join(tmp, f'called-{i}.o')):
                problems.append(f'nm finds no {CHECKER} in '
                                f'{os.path.basename(called)}')
            if problems:
                ok = False
                print(f'not ok {n} - {name}')
                for p in problems:
                    print(f'# {p}')
            else:
                print(f'ok {n} - {name}')
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
