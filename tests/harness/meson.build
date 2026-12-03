# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

# Each program's stdout is compared with its golden file.  The value is the
# expected exit status.
self_tests = {
    'pass': [['pass.c'], 0],
    'fail': [['fail.c'], 1],
    'todo': [['todo.c'], 0],
    'skip': [['skip.c'], 0],
    'skip_all': [['skip_all.c'], 0],
    'bail': [['bail.c'], 1],
    'order': [['order_a.c', 'order_b.c'], 0],
    'death': [['death.c'], 0],
}

# Meson also reads these programs' TAP itself.
meson_parsed = ['pass', 'skip', 'skip_all', 'order']

foreach name, t : self_tests
    exe = executable(
        'xt_' + name,
        t[0],
        dependencies: xt_dep,
    )
    test(
        'xt_' + name,
        python,
        args: [
            files('check_tap.py'),
            exe,
            files(name + '.tap'),
            t[1].to_string(),
        ],
        protocol: 'tap',
        suite: 'harness',
    )
    if name in meson_parsed
        test('xt_' + name + '_tap', exe, protocol: 'tap', suite: 'harness')
    endif
endforeach
