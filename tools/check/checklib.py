# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""TAP output and binutils parsing for the build-output checks."""
import os
import re
import subprocess
import sys

ENV = dict(os.environ, LC_ALL='C')


class Tap:
    def __init__(self, n):
        self.n = 0
        self.failed = False
        print('TAP version 14')
        print(f'1..{n}')

    def point(self, name, problems):
        self.n += 1
        if problems:
            self.failed = True
            print(f'not ok {self.n} - {name}')
            for p in problems:
                print(f'# {p}')
        else:
            print(f'ok {self.n} - {name}')

    def done(self):
        sys.exit(1 if self.failed else 0)


def skip_requested(argv):
    """Skip every point if argv ends with '--skip REASON'."""
    if len(argv) >= 2 and argv[-2] == '--skip':
        print('TAP version 14')
        print(f'1..0 # SKIP {argv[-1]}')
        sys.exit(0)


def bail(reason):
    print(f'Bail out! {reason}')
    sys.exit(1)


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True, env=ENV,
                       check=False)
    if r.returncode != 0:
        bail(f'{" ".join(cmd)}: {r.stderr.strip()}')
    return r.stdout


def machine(path):
    header = run(['readelf', '-W', '-h', path])
    m = re.search(r'^\s*Machine:\s+(.*)$', header, re.M)
    name = m.group(1) if m else ''
    if 'X86-64' in name:
        return 'x86_64'
    if 'AArch64' in name:
        return 'aarch64'
    bail(f'{path}: unsupported machine {name!r}')


def dynamic(path):
    """[(tag, value)] of the dynamic section."""
    out = []
    for ln in run(['readelf', '-W', '-d', path]).splitlines():
        m = re.match(r'^\s*0x[0-9a-f]+\s+\((\w+)\)\s+(.*)$', ln)
        if m:
            out.append((m.group(1), m.group(2).strip()))
    return out


def segments(path):
    """[(type, memsz, align)] of the program headers."""
    out = []
    for ln in run(['readelf', '-W', '-l', path]).splitlines():
        m = re.match(r'^\s*(\w+)\s+(?:0x[0-9a-f]+\s+){4}(0x[0-9a-f]+)\s+.*?'
                     r'(0x[0-9a-f]+)$', ln)
        if m:
            out.append((m.group(1), int(m.group(2), 16), int(m.group(3), 16)))
    return out


def section(path, name):
    """(address, size) of a section, or None."""
    for ln in run(['readelf', '-W', '-S', path]).splitlines():
        m = re.match(r'^\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-f]+)\s+'
                     r'[0-9a-f]+\s+([0-9a-f]+)\s', ln)
        if m and m.group(1) == name:
            return int(m.group(2), 16), int(m.group(3), 16)
    return None


def words(path, name):
    """{address: value} of the 64-bit words stored in a section."""
    out = {}
    data = bytearray()
    start = None
    for ln in run(['readelf', '-W', '-x', name, path]).splitlines():
        m = re.match(r'^\s*0x([0-9a-f]+)\s+((?:[0-9a-f]{2,8}\s)+)', ln)
        if m:
            if start is None:
                start = int(m.group(1), 16)
            data += bytes.fromhex(''.join(m.group(2).split()))
    for i in range(0, len(data) - 7, 8):
        out[start + i] = int.from_bytes(data[i:i + 8], 'little')
    return out


def relative_relocs(path):
    """{offset: addend} of the R_*_RELATIVE relocations."""
    out = {}
    for ln in run(['readelf', '-W', '-r', path]).splitlines():
        m = re.match(r'^([0-9a-f]+)\s+[0-9a-f]+\s+R_\w+_RELATIVE\s+'
                     r'([0-9a-f]+)$', ln)
        if m:
            out[int(m.group(1), 16)] = int(m.group(2), 16)
    return out


def symbol_names(path):
    """{address: [names]} of the defined symbols."""
    out = {}
    for ln in run(['nm', '--defined-only', path]).splitlines():
        m = re.match(r'^([0-9a-f]+) \S (\S+)$', ln)
        if m:
            out.setdefault(int(m.group(1), 16), []).append(m.group(2))
    return out


def dynamic_symbols(path, undefined):
    """Names of the defined or undefined dynamic symbols, without versions."""
    flag = '--undefined-only' if undefined else '--defined-only'
    out = []
    for ln in run(['nm', '-D', flag, path]).splitlines():
        parts = ln.split()
        if parts:
            out.append(parts[-1].split('@', 1)[0])
    return out


def archive_symbols(path):
    """[(member, type, name)] of every object in an archive."""
    out = []
    for ln in run(['nm', '-P', '-A', path]).splitlines():
        m = re.match(r'^.*\[(.+)\]: (\S+) (\S)', ln)
        if m:
            out.append((m.group(1), m.group(3), m.group(2)))
    return out
