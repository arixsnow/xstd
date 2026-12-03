#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Check that a shared library adds no constructors, destructors or handlers.

Usage: no_runtime.py LIBRARY [--skip REASON]
"""
import sys

import checklib

# crtbeginS.o's entries, and on aarch64 libgcc's LSE atomics probe.
TOOLCHAIN = {
    '.init_array': {'frame_dummy'},
    '.fini_array': {'__do_global_dtors_aux'},
}
TOOLCHAIN_AARCH64 = {'.init_array': {'init_have_lse_atomics'}}
HANDLERS = {'atexit', 'at_quick_exit', 'on_exit', '__cxa_atexit',
            'pthread_atfork', 'sigaction'}

checklib.skip_requested(sys.argv)
lib = sys.argv[1]
tap = checklib.Tap(2)

aarch64 = checklib.machine(lib) == 'aarch64'
names = checklib.symbol_names(lib)
if not names:
    checklib.bail(f'{lib} has no symbol table')
relocs = checklib.relative_relocs(lib)
problems = []
for array in ('.init_array', '.fini_array'):
    sec = checklib.section(lib, array)
    if not sec:
        continue
    allowed = TOOLCHAIN[array]
    if aarch64:
        allowed |= TOOLCHAIN_AARCH64.get(array, set())
    stored = checklib.words(lib, array)
    for slot in range(sec[0], sec[0] + sec[1], 8):
        # RELA keeps the target in the addend, RELR in the slot.
        target = relocs.get(slot, stored.get(slot))
        found = names.get(target, [f'{target:#x}'])
        if not set(found) & allowed:
            problems.append(f'{array} calls {"/".join(found)}')
tap.point('init and fini arrays', problems)

imports = checklib.dynamic_symbols(lib, undefined=True)
tap.point('exit and fork handlers',
          [f'imports {n}' for n in imports if n in HANDLERS])
tap.done()
