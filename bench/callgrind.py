#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Count the instructions per call of each benchmark with callgrind.

Usage: callgrind.py [-n N] [--save-baseline FILE] [--baseline FILE]
                    PROGRAM [NAME...]

--save-baseline writes the counts to FILE.  --baseline prints a Markdown table
of the change against FILE.  The exit status is 77 if valgrind is missing or
PROGRAM was built without callgrind.
"""
import argparse
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

EXIT_SKIP = 77
BASELINE_VERSION = 1
TRIGGER = re.compile(r'^desc: Trigger: Client Request: (\S+) (\d+)$')
# A dump's summary is its full cost.  Its totals only add up its cost lines,
# which can still hold costs from before CALLGRIND_ZERO_STATS.
SUMMARY = re.compile(r'^summary: (\d+)$')


def read_dump(path):
    name = calls = total = None
    with open(path, encoding='utf-8') as f:
        for line in f:
            m = TRIGGER.match(line)
            if m:
                name, calls = m.group(1), int(m.group(2))
                continue
            m = SUMMARY.match(line)
            if m:
                total = int(m.group(1))
    return name, calls, total


def measure(valgrind, cmd):
    """(exit status, {name: (n, instructions per call)} in run order).

    The count per call is the cost of 2n calls minus that of n, divided by n,
    which cancels the fixed cost of a measurement.
    """
    totals = {}
    with tempfile.TemporaryDirectory() as tmp:
        out = os.path.join(tmp, 'callgrind.out')
        run = subprocess.run(
            [valgrind, '--tool=callgrind', '--quiet',
             f'--callgrind-out-file={out}'] + cmd, check=False)
        if run.returncode != 0:
            return run.returncode, {}
        # Dumps are numbered in the order the program made them.
        dumps = sorted(glob.glob(out + '.*'),
                       key=lambda p: int(p.rsplit('.', 1)[1]))
        for path in dumps:
            name, calls, total = read_dump(path)
            if name is not None and total is not None:
                totals.setdefault(name, {})[calls] = total
    counts = {}
    for name, by_calls in totals.items():
        n, twice = sorted(by_calls)
        counts[name] = (n, (by_calls[twice] - by_calls[n]) / n)
    return 0, counts


def load_baseline(path):
    # A base tree without benchmarks has no baseline.
    if not os.path.exists(path):
        return {}
    with open(path, encoding='utf-8') as f:
        data = json.load(f)
    if data.get('version') != BASELINE_VERSION:
        sys.exit(f'callgrind.py: {path} has baseline format '
                 f'{data.get("version")}, not {BASELINE_VERSION}')
    return data['instructions']


def cell(value):
    return '-' if value is None else f'{value:.2f}'


def print_comparison(base, counts):
    head = {name: per_call for name, (_, per_call) in counts.items()}
    print('### Instructions per call')
    print()
    print('| Benchmark | Base | This change | Difference |')
    print('|---|---:|---:|---:|')
    for name in list(head) + [n for n in base if n not in head]:
        b, h = base.get(name), head.get(name)
        if b is None or h is None:
            diff = 'new' if b is None else 'removed'
        elif b == 0:
            diff = f'{h - b:+.2f}'
        else:
            diff = f'{100 * (h - b) / b:+.1f}%'
        print(f'| `{name}` | {cell(b)} | {cell(h)} | {diff} |')


def main():
    parser = argparse.ArgumentParser(
        description='Count instructions per call with callgrind.')
    parser.add_argument('-n', type=int, help='calls per measurement')
    parser.add_argument('--save-baseline', metavar='FILE',
                        help='write the counts to FILE')
    parser.add_argument('--baseline', metavar='FILE',
                        help='compare with the counts in FILE')
    parser.add_argument('program')
    parser.add_argument('names', nargs='*')
    args = parser.parse_args()

    valgrind = shutil.which('valgrind')
    if not valgrind:
        print('callgrind.py: valgrind not found', file=sys.stderr)
        return EXIT_SKIP
    cmd = [args.program, '-m', 'callgrind']
    if args.n:
        cmd += ['-n', str(args.n)]
    base = load_baseline(args.baseline) if args.baseline else None
    status, counts = measure(valgrind, cmd + args.names)
    if status != 0:
        return status

    if args.save_baseline:
        with open(args.save_baseline, 'w', encoding='utf-8') as f:
            json.dump({'version': BASELINE_VERSION,
                       'instructions': {name: per_call for name, (_, per_call)
                                        in counts.items()}}, f, indent=1)
            f.write('\n')
    if base is not None:
        print_comparison(base, counts)
    else:
        print('# name n instructions')
        for name, (n, per_call) in counts.items():
            print(f'{name} {n} {per_call:.2f}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
