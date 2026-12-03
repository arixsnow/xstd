# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

# fmt's compile-time format check, probed with the build's compiler.
test(
    'fmt_check',
    python,
    args: [
        files('run.py'),
        cc.get_id(),
        files(
            'quiet.c',
            'called.c',
            'mismatch.c',
            'percent_n.c',
            'pointer.c',
            'pedantic.c',
        ),
        '--',
        cc.cmd_array(),
    ],
    protocol: 'tap',
    suite: 'probe',
)
